#include "nativewebview.h"
#include <QApplication>
#include <QLabel>
#include <QFile>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QDebug>
#include <QSlider>
#include <QVBoxLayout>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    const bool automatic = app.arguments().contains("--self-test");
    int received = 0;
    bool iconReceived = false;
    bool clipboardAvailable = false;
    QWidget window;
    window.setWindowTitle("Kitsas – WebKit test");
    auto layout = new QVBoxLayout(&window);
    auto status = new QLabel("Click a link to test the C++ callback.");
    auto zoom = new QSlider(Qt::Horizontal);
    zoom->setRange(50, 200);
    zoom->setValue(100);
    zoom->setAccessibleName("Page zoom");
    auto view = new NativeWebView;
    layout->addWidget(status);
    layout->addWidget(zoom);
    layout->addWidget(view, 1);

    QObject::connect(zoom, &QSlider::valueChanged, view, [view](int percent) {
        view->setZoomFactor(percent / 100.0);
    });
    view->restrictHistoryToHttp = true;
    if (automatic && (view->allowsNavigation(QUrl("about:blank"), true)
        || !view->allowsNavigation(QUrl("about:blank"), false)
        || !view->allowsNavigation(QUrl("https://example.org"), true)
        || !view->allowsNavigation(QUrl("http://example.org"), true))) return 3;

    auto checkDone = [&] {
        if (automatic && received == 2 && iconReceived && clipboardAvailable)
            QTimer::singleShot(0, [] { QApplication::quit(); });
    };
    view->iconChanged = [&](const QIcon &icon) {
        window.setWindowIcon(icon);
        iconReceived = !icon.isNull();
        if (iconReceived) qInfo() << "Received favicon";
        checkDone();
    };
    view->navigationRequested = [&](const QUrl &url) {
        if (url.scheme() == "probe") {
            qInfo() << "Clipboard API" << url.path();
            clipboardAvailable = url.path() == "available";
            checkDone();
            return false;
        }
        if (url.scheme() == "kitsas" || url.scheme() == "office") {
            status->setText("C++ received " + url.toString());
            if (automatic) {
                qInfo() << "Received" << url;
                if (url != QUrl(received == 0 ? "office:demo" : "kitsas:demo")) {
                    QTimer::singleShot(0, [] { QApplication::exit(1); });
                } else {
                    ++received;
                    checkDone();
                }
            }
            return false;
        }
        return true;
    };
    window.resize(720, 480);
    window.show();
    if (automatic) {
        QTimer::singleShot(15000, [] {
            qWarning() << "Timed out waiting for WebKit navigation";
            QApplication::exit(2);
        });
    }
    // Loopback provides a trustworthy origin for the WebKit clipboard API.
    QFile page(automatic ? ":/automatic.html" : ":/test.html");
    QTcpServer server;
    if (!page.open(QIODevice::ReadOnly) || !server.listen(QHostAddress::LocalHost)) return 4;
    QObject::connect(&server, &QTcpServer::newConnection, &server, [&server, html = page.readAll()] {
        auto socket = server.nextPendingConnection();
        QObject::connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        QObject::connect(socket, &QTcpSocket::readyRead, socket, [socket, html] {
            if (!socket->peek(8192).contains("\r\n\r\n")) return;
            socket->readAll();
            socket->write("HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nConnection: close\r\n\r\n");
            socket->write(html);
            socket->disconnectFromHost();
        });
    });
    view->load(QUrl(QString("http://127.0.0.1:%1/").arg(server.serverPort())));
    return app.exec();
}
