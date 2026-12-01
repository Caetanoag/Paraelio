#include "PlayerController.h"

#include <QCommandLineParser>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName("QuickMuse");
    QGuiApplication::setApplicationVersion("0.1.0");
    QGuiApplication::setDesktopFileName("quickmuse");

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
    PlayerController controller(parser.value(socketOption));
    QQmlEngine::setObjectOwnership(&controller, QQmlEngine::CppOwnership);
    QQmlApplicationEngine engine;
    engine.addImageProvider("artwork", controller.createArtworkProvider());
    engine.setInitialProperties({{"player", QVariant::fromValue(&controller)},
                                 {"startFullscreen", parser.isSet(fullscreenOption)}});
    engine.loadFromModule("QuickMuse", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;

    return app.exec();
}
