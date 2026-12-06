"""Exercise release retries without GitHub credentials or network access."""

import hashlib
import json
import os
import subprocess
import tempfile
import unittest
from pathlib import Path
from textwrap import dedent

SCRIPT = Path(__file__).resolve().parents[1] / "scripts/publish-release.sh"
ARCHIVE = "paraelio-0.1.0-linux-x86_64.tar.gz"
CHECKSUM = ARCHIVE + ".sha256"
MANIFEST = "update.json"
MARKER = "<!-- paraelio-release-workflow -->"


class PublishReleaseTest(unittest.TestCase):
    def setUp(self):
        temp_dir = tempfile.TemporaryDirectory()
        self.addCleanup(temp_dir.cleanup)
        self.root = Path(temp_dir.name)
        gh = self.root / "gh"
        gh.write_text(
            "#!/usr/bin/env python3\n"
            + dedent("""\
            import hashlib
            import json
            import os
            import sys
            from pathlib import Path

            state = Path(os.environ["TEST_RELEASE"])
            release = json.loads(state.read_text())
            args = sys.argv[1:]
            if args[:2] == ["api", "--paginate"]:
                if release is not None and os.getenv("TEST_DRAFT_DELAY"):
                    delay = state.with_suffix(".delay")
                    if not delay.exists():
                        delay.touch()
                        print("[]")
                        sys.exit(0)
                print(json.dumps([] if release is None else [release]))
            elif args[:2] == ["release", "create"]:
                assert "--draft" in args and "--verify-tag" in args
                assert release is None
                release = {
                    "id": 1,
                    "draft": True,
                    "tag_name": args[2],
                    "title": args[args.index("--title") + 1],
                    "body": args[args.index("--notes") + 1],
                    "assets": [],
                }
            elif args[:2] == ["release", "upload"]:
                assert release["draft"] and "--clobber" in args
                for index, file in enumerate(args[3:6]):
                    release["assets"] = [asset for asset in release["assets"] if asset["name"] != file]
                    release["assets"].append({
                        "name": file,
                        "state": "uploaded",
                        "digest": "sha256:" + hashlib.sha256(Path(file).read_bytes()).hexdigest(),
                    })
                    if index == 0 and os.getenv("TEST_UPLOAD_FAILURE"):
                        state.write_text(json.dumps(release))
                        sys.exit(1)
            elif args[:3] == ["api", "--method", "PATCH"]:
                assert release["draft"] and len(release["assets"]) == 3
                release["draft"] = False
                print("https://example.test/release")
            elif args[0] == "api" and args[1].endswith("/releases/1"):
                print(json.dumps(release))
            else:
                raise AssertionError(args)

            state.write_text(json.dumps(release))
            """)
        )
        gh.chmod(0o755)
        self.state = self.root / "release.json"
        self.state.write_text("null")
        self.changelog = self.root / "CHANGELOG.md"
        self.changelog.write_text(dedent("""\
            # Changelog

            ## [0.1.0]

            ### Added

            - Example change.

            ## [0.0.9]

            ### Fixed

            - Older change.
        """))
        self.env = {
            **os.environ,
            "PATH": str(self.root) + os.pathsep + os.environ["PATH"],
            "TEST_RELEASE": str(self.state),
            "PARAELIO_CHANGELOG": str(self.changelog),
        }
        self.write_assets(b"initial archive")

    def write_assets(self, data):
        (self.root / ARCHIVE).write_bytes(data)
        digest = hashlib.sha256(data).hexdigest()
        (self.root / CHECKSUM).write_text(f"{digest}  {ARCHIVE}\n")

    def publish(self, **env):
        return subprocess.run(
            [SCRIPT, "owner/repo", "v0.1.0", self.root],
            env={**self.env, **env},
            check=False,
            capture_output=True,
            text=True,
            timeout=10,
        )

    def test_publishes_assets_together_and_preserves_published_release(self):
        result = self.publish()
        self.assertEqual(result.returncode, 0, result.stderr)
        published = self.state.read_text()
        self.assertFalse(json.loads(published)["draft"])
        self.write_assets(b"new archive")
        result = self.publish()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(self.state.read_text(), published)

    def test_manifest_matches_validated_package(self):
        result = self.publish(TEST_DRAFT_DELAY="1")
        self.assertEqual(result.returncode, 0, result.stderr)
        manifest = json.loads((self.root / MANIFEST).read_text())
        self.assertEqual(manifest, {
            "schema": 1,
            "version": "0.1.0",
            "platform": "linux-x86_64",
            "archive_size": (self.root / ARCHIVE).stat().st_size,
            "checksum_size": (self.root / CHECKSUM).stat().st_size,
        })
        self.assertFalse(json.loads(self.state.read_text())["draft"])

    def test_retries_partial_upload_with_one_builds_assets(self):
        self.assertNotEqual(self.publish(TEST_UPLOAD_FAILURE="1").returncode, 0)
        incomplete = json.loads(self.state.read_text())
        self.assertTrue(incomplete["draft"])
        self.assertEqual(len(incomplete["assets"]), 1)
        self.write_assets(b"replacement archive")
        result = self.publish()
        self.assertEqual(result.returncode, 0, result.stderr)
        release = json.loads(self.state.read_text())
        self.assertFalse(release["draft"])
        expected = {
            name: "sha256:" + hashlib.sha256((self.root / name).read_bytes()).hexdigest()
            for name in (ARCHIVE, CHECKSUM, MANIFEST)
        }
        self.assertEqual({asset["name"]: asset["digest"] for asset in release["assets"]}, expected)

    def test_rejects_a_corrupt_archive_before_creating_a_release(self):
        (self.root / ARCHIVE).write_bytes(b"corrupt archive")
        self.assertNotEqual(self.publish().returncode, 0)
        self.assertIsNone(json.loads(self.state.read_text()))

    def test_release_body_uses_the_version_changelog(self):
        result = self.publish()
        self.assertEqual(result.returncode, 0, result.stderr)
        release = json.loads(self.state.read_text())
        self.assertEqual(release["title"], "Paraelio Music v0.1.0")
        body = release["body"]
        self.assertIn(MARKER, body)
        self.assertIn("Example change.", body)
        self.assertNotIn("Older change.", body)
        self.assertIn("Install or update", body)
        self.assertIn("./paraelio-linux/install.sh --update", body)
        self.assertIn("Paraelio 1.5.3", body)

    def test_rejects_a_missing_changelog_section(self):
        self.changelog.write_text("# Changelog\n\n## [0.0.9]\n\n- Older change.\n")
        self.assertNotEqual(self.publish().returncode, 0)
        self.assertIsNone(json.loads(self.state.read_text()))

    def test_preserves_a_draft_with_unexpected_assets(self):
        draft = {
            "id": 1,
            "draft": True,
            "tag_name": "v0.1.0",
            "body": MARKER,
            "assets": [{"name": "notes.txt"}],
        }
        self.state.write_text(json.dumps(draft))
        self.assertNotEqual(self.publish().returncode, 0)
        self.assertEqual(json.loads(self.state.read_text()), draft)


if __name__ == "__main__":
    unittest.main()
