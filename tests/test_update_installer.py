"""Exercise the Linux bundle helper with controlled release archives."""

import contextlib
import fcntl
import hashlib
import json
import os
import resource
from pathlib import Path
import shutil
import signal
import stat
import subprocess
import tarfile
import tempfile
import time
import unittest


HELPER = os.environ.get("QUICKMUSIC_TEST_UPDATER")
SOURCE = Path(__file__).resolve().parents[1]


@unittest.skipUnless(HELPER and os.getuid() != 0, "requires the built Linux updater")
class UpdateInstallerTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.data = self.root / "data"
        self.data.mkdir()
        self.env = {
            **os.environ,
            "XDG_DATA_HOME": str(self.data),
            "XDG_CONFIG_HOME": str(self.root / "config"),
            "XDG_CACHE_HOME": str(self.root / "cache"),
            "QUICKMUSIC_TEST_RESTART": str(self.root / "restarted"),
        }
        self.installation = self.data / "quickmusic-installation"
        self.install_legacy()

    def bundle(self, root, version, *, fail_after_switch=False):
        self.write(root / "bin/quickmusic", (
            '#!/bin/sh\n'
            'case "${1-}" in\n'
            f'--version | --update-probe) '
            + ('case "$0" in */quickmusic-installation/*) [ "$1" != --update-probe ] || exit 1;; esac; '
               if fail_after_switch else '')
            + f'printf "QuickMusic {version}\\n";;\n'
            '--update-result) printf "%s" "$2" > "$QUICKMUSIC_TEST_RESTART";;\n'
            'esac\n'
        ), 0o755)
        self.write(root / "bin/quickmusic-runtime/muse-backend",
                   '#!/bin/sh\nprintf "muse-backend, version 2.1.0\\n"\n', 0o755)
        self.write(root / "bin/quickmusic-runtime/LICENSE", "backend license\n")
        updater = root / "bin/quickmusic-updater"
        shutil.copy2(HELPER, updater)
        self.write(root / "share/licenses/quickmusic/LICENSE", "license\n")
        self.write(root / "share/licenses/quickmusic/ARTWORK.md", "credits\n")
        self.write(root / "share/quickmusic/quickmusic.desktop", "[Desktop Entry]\n")
        self.write(root / "share/quickmusic/quickmusic.png", "icon\n")
        shutil.copy2(SOURCE / "scripts/install-desktop.sh", root / "install.sh")
        self.write(root / "build-info.json", json.dumps({
            "quickmusic": {"version": version, "sha": "a" * 40},
            "muse_backend": {"version": "2.1.0", "sha": "b" * 40},
        }))

    @staticmethod
    def write(path, contents, mode=0o644):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(contents)
        path.chmod(mode)

    def install_legacy(self):
        legacy = self.root / "legacy"
        self.bundle(legacy, "1.3.0")
        (legacy / "bin/quickmusic-updater").unlink()
        (legacy / "build-info.json").unlink()
        self.run_command(legacy / "install.sh")
        self.write(self.root / "config/muse-backend/auth.json", "preserve\n")
        self.write(self.data / "muse-backend/downloads/audio", "offline\n")

    def run_command(self, *args, check=True):
        return subprocess.run(args, env=self.env, check=check, text=True, capture_output=True, timeout=30)

    def installed_version(self):
        return self.run_command(self.installation / "bin/quickmusic", "--version").stdout.strip()

    def prepare(self, candidate, version, *, corrupt_checksum=False, extra=None, check=True):
        stage = Path(tempfile.mkdtemp(dir=self.data, prefix=".quickmusic-update-"))
        archive = stage / "download.tar.gz"
        with tarfile.open(archive, "w:gz") as package:
            package.add(candidate, arcname="quickmusic-linux")
            if extra:
                package.add(extra[0], arcname=extra[1])
        digest = "0" * 64 if corrupt_checksum else hashlib.sha256(archive.read_bytes()).hexdigest()
        (stage / "download.sha256").write_text(
            f"{digest}  quickmusic-{version}-linux-x86_64.tar.gz\n"
        )
        return stage, self.run_command(HELPER, "prepare", stage, version, check=check)

    def commit(self, stage, version, *, check=True):
        parent = subprocess.Popen(["sleep", "0.1"])
        try:
            # Reap the fake launcher so the helper sees its PID disappear.
            with subprocess.Popen([HELPER, "commit", stage, version, str(parent.pid)],
                                  env=self.env, text=True, stdout=subprocess.PIPE,
                                  stderr=subprocess.PIPE) as updater:
                parent.wait(timeout=3)
                stdout, stderr = updater.communicate(timeout=25)
                result = subprocess.CompletedProcess(updater.args, updater.returncode, stdout, stderr)
                if check:
                    result.check_returncode()
                return result
        finally:
            with contextlib.suppress(ProcessLookupError):
                parent.kill()

    def test_migration_and_update_preserve_launcher_and_user_data(self):
        candidate = self.root / "new"
        self.bundle(candidate, "1.4.0")
        self.run_command(candidate / "install.sh", "--update")
        self.assertEqual(self.installed_version(), "QuickMusic 1.4.0")

        next_release = self.root / "next"
        self.bundle(next_release, "1.4.1")
        stage, _ = self.prepare(next_release, "1.4.1")
        self.commit(stage, "1.4.1")
        self.assertEqual(self.installed_version(), "QuickMusic 1.4.1")
        self.assertEqual((self.root / "restarted").read_text(), "success")
        self.assertEqual((self.root / "config/muse-backend/auth.json").read_text(), "preserve\n")
        self.assertEqual((self.data / "muse-backend/downloads/audio").read_text(), "offline\n")
        self.assertEqual((self.data / "applications/quickmusic.desktop").resolve(),
                         self.installation / "quickmusic.desktop")
        self.assertEqual((self.data / "icons/hicolor/scalable/apps/quickmusic.png").resolve(),
                         self.installation / "quickmusic.png")
        self.assertFalse(stage.exists())

    def test_update_under_symlinked_data_directory(self):
        storage = self.root / "storage"
        storage.mkdir()
        linked = self.root / "linked-data"
        linked.symlink_to(storage, target_is_directory=True)
        self.env["XDG_DATA_HOME"] = str(linked)
        self.data = linked
        self.installation = linked / "quickmusic-installation"

        initial = self.root / "initial"
        self.bundle(initial, "1.4.3")
        self.run_command(initial / "install.sh")

        migrated = self.root / "migrated"
        self.bundle(migrated, "1.4.4")
        self.run_command(migrated / "install.sh", "--update")
        self.assertEqual(self.installed_version(), "QuickMusic 1.4.4")

        candidate = self.root / "new"
        self.bundle(candidate, "1.4.5")
        stage, _ = self.prepare(candidate, "1.4.5")
        self.commit(stage, "1.4.5")
        self.assertEqual(self.installed_version(), "QuickMusic 1.4.5")
        self.assertEqual((self.root / "restarted").read_text(), "success")
        self.assertEqual((self.data / "applications/quickmusic.desktop").resolve(),
                         self.installation.resolve() / "quickmusic.desktop")
        self.assertEqual((self.data / "icons/hicolor/scalable/apps/quickmusic.png").resolve(),
                         self.installation.resolve() / "quickmusic.png")
        self.assertFalse(stage.exists())

    def test_detects_running_bundle_under_symlinked_parent(self):
        storage = self.root / "storage"
        storage.mkdir()
        linked = self.root / "linked-data"
        linked.symlink_to(storage, target_is_directory=True)
        self.env["XDG_DATA_HOME"] = str(linked)
        self.data = linked
        self.installation = linked / "quickmusic-installation"

        initial = self.root / "initial"
        self.bundle(initial, "1.4.3")
        self.run_command(initial / "install.sh")

        candidate = self.root / "new"
        self.bundle(candidate, "1.4.4")
        stage, _ = self.prepare(candidate, "1.4.4")

        sleep = shutil.which("sleep")
        self.assertTrue(sleep)
        shutil.copy2(sleep, self.installation / "bin/quickmusic")
        process = subprocess.Popen([str(self.installation / "bin/quickmusic"), "30"])
        try:
            expected = (self.installation / "bin/quickmusic").resolve()
            deadline = time.monotonic() + 3
            while time.monotonic() < deadline:
                try:
                    if Path(os.readlink(f"/proc/{process.pid}/exe")) == expected:
                        break
                except OSError:
                    pass
                time.sleep(0.02)
            else:
                self.fail("the test process did not start")

            result = self.commit(stage, "1.4.4", check=False)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("Close all QuickMusic windows", result.stderr)
        finally:
            process.kill()
            process.wait(timeout=3)

    def test_rejects_symlinked_installation_root(self):
        real = self.root / "real-installation"
        self.bundle(real, "1.4.3")
        shutil.rmtree(self.installation)
        self.installation.symlink_to(real, target_is_directory=True)

        candidate = self.root / "new"
        self.bundle(candidate, "1.4.4")
        _, result = self.prepare(candidate, "1.4.4", check=False)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("cannot be updated", result.stderr)

    def test_rollback_after_failed_installed_startup(self):
        candidate = self.root / "new"
        self.bundle(candidate, "1.4.0", fail_after_switch=True)
        stage, _ = self.prepare(candidate, "1.4.0")
        self.assertNotEqual(self.commit(stage, "1.4.0", check=False).returncode, 0)
        self.assertEqual(self.installed_version(), "QuickMusic 1.3.0")
        self.assertEqual((self.root / "restarted").read_text(), "rollback")

    def test_only_backend_probe_uses_private_extraction_cache(self):
        candidate = self.root / "new"
        self.bundle(candidate, "1.4.1")
        blocked = self.root / "blocked-tmp"
        blocked.touch()
        self.env["TMPDIR"] = self.env["QUICKMUSIC_TEST_BLOCKED_TMP"] = str(blocked)
        cache = self.root / "cache/quickmusic/backend-tmp"
        self.env["QUICKMUSIC_TEST_EXTRACTION_CACHE"] = str(cache)
        app = candidate / "bin/quickmusic"
        self.write(app, app.read_text().replace(
            "#!/bin/sh\n", '#!/bin/sh\n[ "$TMPDIR" = "$QUICKMUSIC_TEST_BLOCKED_TMP" ] || exit 1\n'
        ), 0o755)
        self.write(candidate / "bin/quickmusic-runtime/muse-backend", (
            '#!/bin/sh\n'
            '[ "$TMPDIR" = "$QUICKMUSIC_TEST_EXTRACTION_CACHE" ] || exit 1\n'
            '[ "$XDG_CACHE_HOME" != "${TMPDIR%/quickmusic/backend-tmp}" ] || exit 1\n'
            'test -w "$TMPDIR" || exit 1\n'
            'printf "muse-backend, version 2.1.0\\n"\n'
        ), 0o755)

        self.prepare(candidate, "1.4.1")
        self.assertEqual(stat.S_IMODE(cache.stat().st_mode), 0o700)
        cache.rmdir()
        cache.symlink_to(self.root, target_is_directory=True)
        _, result = self.prepare(candidate, "1.4.1", check=False)
        self.assertEqual(result.returncode, 2)
        self.assertIn("cache for extracting", result.stderr)
        self.assertEqual(self.installed_version(), "QuickMusic 1.3.0")

    def test_rejects_checksum_paths_links_and_metadata(self):
        candidate = self.root / "new"
        self.bundle(candidate, "1.4.0")
        _, result = self.prepare(candidate, "1.4.0", corrupt_checksum=True, check=False)
        self.assertIn("checksum", result.stderr)
        unexpected = self.root / "unexpected"
        unexpected.write_text("outside")
        _, result = self.prepare(candidate, "1.4.0", extra=(unexpected, "../outside"), check=False)
        self.assertIn("unexpected path", result.stderr)
        link = self.root / "link"
        link.symlink_to(unexpected)
        _, result = self.prepare(candidate, "1.4.0", extra=(link, "quickmusic-linux/link"), check=False)
        self.assertIn("contains a link", result.stderr)
        _, result = self.prepare(candidate, "1.5.0", check=False)
        self.assertIn("build information", result.stderr)
        self.assertEqual(self.installed_version(), "QuickMusic 1.3.0")

    def test_rejects_occupied_runtime_lock(self):
        candidate = self.root / "new"
        self.bundle(candidate, "1.4.0")
        stage, _ = self.prepare(candidate, "1.4.0")
        lock = self.data / "quickmusic-installation.lock"
        with lock.open("w") as handle:
            fcntl.flock(handle, fcntl.LOCK_SH | fcntl.LOCK_NB)
            result = self.commit(stage, "1.4.0", check=False)
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(self.installed_version(), "QuickMusic 1.3.0")

    def test_interrupted_wait_leaves_the_previous_bundle_runnable(self):
        candidate = self.root / "new"
        self.bundle(candidate, "1.4.0")
        stage, _ = self.prepare(candidate, "1.4.0")
        with subprocess.Popen(["sleep", "10"]) as launcher:
            try:
                with subprocess.Popen([HELPER, "commit", stage, "1.4.0", str(launcher.pid)],
                                      env=self.env) as updater:
                    time.sleep(.1)
                    updater.terminate()
                    updater.wait(timeout=3)
            finally:
                launcher.terminate()
        self.assertEqual(self.installed_version(), "QuickMusic 1.3.0")

    def test_staging_write_failure_preserves_existing_installation(self):
        candidate = self.root / "new"
        self.bundle(candidate, "1.4.0")
        stage, _ = self.prepare(candidate, "1.4.0")
        shutil.rmtree(stage / "bundle")

        def limit_writes():
            signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
            resource.setrlimit(resource.RLIMIT_FSIZE, (1024, 1024))

        result = subprocess.run([HELPER, "prepare", stage, "1.4.0"], env=self.env,
                                capture_output=True, text=True, timeout=15, preexec_fn=limit_writes)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("release file", result.stderr)
        self.assertEqual(self.installed_version(), "QuickMusic 1.3.0")
