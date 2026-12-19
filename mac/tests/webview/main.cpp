#include "nativewebview.h"
#include <QApplication>
#include <QLabel>
#include <QTimer>
#include <QDebug>
#include <QSlider>
#include <QVBoxLayout>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    const bool automatic = app.arguments().contains("--self-test");
    int received = 0;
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
    view->navigationRequested = [status, automatic, &received](const QUrl &url) {
        if (url.scheme() == "kitsas" || url.scheme() == "office") {
            status->setText("C++ received " + url.toString());
            if (automatic) {
                qInfo() << "Received" << url;
                if (url != QUrl(received == 0 ? "office:demo" : "kitsas:demo")) {
                    QTimer::singleShot(0, [] { QApplication::exit(1); });
                } else if (++received == 2) {
                    QTimer::singleShot(0, [] { QApplication::quit(); });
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
    view->load(QUrl(automatic ? "qrc:/automatic.html" : "qrc:/test.html"));
    return app.exec();
}
