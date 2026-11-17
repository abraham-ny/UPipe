#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "Application.h"

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("UPipe"));
    app.setApplicationVersion(QStringLiteral("0.1.0"));
    app.setOrganizationName(QStringLiteral("abraham-ny"));
    app.setOrganizationDomain(QStringLiteral("abrahamonline.netlify.app"));

    UPipeApplication upipeApplication;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("upipeApp"), &upipeApplication);

    const QUrl url(QStringLiteral("qrc:/ui/Main.qml"));
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreated,
        &app,
        [url](QObject* object, const QUrl& objUrl) {
            if (!object && objUrl == url) {
                QCoreApplication::exit(-1);
            }
        },
        Qt::QueuedConnection);

    engine.load(url);
    return app.exec();
}
