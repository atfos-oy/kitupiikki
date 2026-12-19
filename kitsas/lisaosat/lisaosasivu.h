#ifndef LISAOSASIVU_H
#define LISAOSASIVU_H


#include <kitupiikkisivu.h>
#include <QObject>
#ifndef Q_OS_MACOS
#include <QWebEngineNewWindowRequest>

#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
#include <QWebEnginePermission>
#endif
#endif

#ifdef Q_OS_MACOS
class NativeWebView;
#else
class QWebEngineView;
#endif
class QListView;
class QLabel;
class QPushButton;
class LisaosaListModel;
class QAction;
class QWebEngineDownloadRequest;
class QSlider;
class QSplitter;
class LisaosaSivu : public KitupiikkiSivu
{
public:
    LisaosaSivu(QWidget* parent = nullptr);

    void siirrySivulle() override;

protected:
    enum Toiminto { NAYTA, AKTIVOI };

    void initSlider();
    void initUi();

    void valittu();
    void aktivoi();
    void yksityinen();
    void naytaLoki();

    void passivoi();

    void hae(const QString lisaosaId, Toiminto toiminto = NAYTA);

    void infoSaapuu(QVariant* data);
    void aktivointiInfoSaapuu(QVariant* data);

    void kuvakeVaihtui(const QIcon& icon);

    void listReseted();

#ifndef Q_OS_MACOS
    void openLinkInNewWindow(QWebEngineNewWindowRequest &request);
    void downloadRequested(QWebEngineDownloadRequest *download);
    void downloadFinished();
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    void permissionRequest(QWebEnginePermission permission);
#endif
#endif
    void zoomChanged(int value);

protected:
    LisaosaListModel* listModel_;
    QSplitter* splitter_;
#ifdef Q_OS_MACOS
    NativeWebView* webView_;
#else
    QWebEngineView* webView_;
#endif
    QListView* listView_;
    QLabel* logoLabel_;
    QLabel* nameLabel_;
    QPushButton* aktivoiNappi_;
    QPushButton* passivoiNappi_;
    QPushButton* toiminnotNappi_;
    QAction* yksityinenAktio_;
    QAction* lokiAktio_;
    QLabel* zoomLabel_;
    QSlider* zoomSlider_;

    QPushButton* kotiNappi_;



    QString currentId_;


};

#endif // LISAOSASIVU_H
