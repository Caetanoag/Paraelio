#include "Appearance.h"
#include "PlayerController.h"

#include <QCommandLineParser>
#include <QDir>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName("QuickMusic");
    QGuiApplication::setApplicationVersion("1.0.0");
    QGuiApplication::setDesktopFileName("quickmusic");
    QGuiApplication::setWindowIcon(QIcon::fromTheme(QStringLiteral("quickmusic")));

    QCommandLineParser parser;
    parser.setApplicationDescription("Qt music player for muse-backend");
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption socketOption("socket", "Connect to a specific Unix socket.", "path",
                                          SocketClient::defaultPath());
    const QCommandLineOption fullscreenOption("fullscreen", "Start in fullscreen mode.");
    parser.addOptions({socketOption, fullscreenOption});
    parser.process(app);

    if (QFontDatabase::hasFamily("Noto Sans"))
        QGuiApplication::setFont(QFont("Noto Sans"));
    QQuickStyle::setStyle("Basic");
    QString backendPath;
#ifdef QUICKMUSIC_BACKEND_PATH
    if (!parser.isSet(socketOption))
        backendPath = QDir(app.applicationDirPath()).filePath(QStringLiteral(QUICKMUSIC_BACKEND_PATH));
#endif
    Appearance appearance;
    PlayerController controller(parser.value(socketOption), backendPath);
    app.setQuitOnLastWindowClosed(false);
    QObject::connect(&app, &QGuiApplication::lastWindowClosed, &controller, &PlayerController::shutdown);
    QObject::connect(&controller, &PlayerController::shutdownFinished, &app, &QCoreApplication::quit,
                     Qt::QueuedConnection);
    QQmlEngine::setObjectOwnership(&controller, QQmlEngine::CppOwnership);
    QQmlEngine::setObjectOwnership(&appearance, QQmlEngine::CppOwnership);
    QQmlApplicationEngine engine;
    engine.addImageProvider("artwork", controller.createArtworkProvider());
    engine.setInitialProperties({{"player", QVariant::fromValue(&controller)},
                                 {"appearance", QVariant::fromValue(&appearance)},
                                 {"startFullscreen", parser.isSet(fullscreenOption)}});
    engine.loadFromModule("QuickMusic", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;

    return app.exec();
}
