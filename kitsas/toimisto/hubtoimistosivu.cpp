#include "hubtoimistosivu.h"

#ifdef Q_OS_MACOS
#include "nativewebview.h"
#else
#include <QWebEngineView>
#endif
#include <QHBoxLayout>

#include "db/kirjanpito.h"
#include "pilvi/pilvimodel.h"
#ifndef Q_OS_MACOS
#include "hubwebpage.h"
#endif
#include <QtGlobal>
#include <QApplication>
#include <QDesktopServices>

HubToimistoSivu::HubToimistoSivu(QWidget* parent, Jarjestelma jarjestelma)
    :  KitupiikkiSivu(parent),    
    jarjestelma_(jarjestelma)
{

}



void HubToimistoSivu::siirrySivulle()
{    
    if( qApp->property("noweb").toBool()) {
        QString url = kp()->pilvi()->service(jarjestelma_ == MAJAVA ? "majava" : "admin");
        url.replace("client=desktop","client=web");
        QDesktopServices::openUrl(url);
    } else if( !view_ ) {
        alusta();
        naytaSivu();
    } else if( jarjestelma_ == ADMIN || view_->url().isEmpty()) {
        naytaSivu();
    }
}

void HubToimistoSivu::alustaSivu()
{
    if( view_) {
        view_->load(QUrl("qrc:/loading.html"));
        if( jarjestelma_ == MAJAVA ) {
            const QString url = kp()->pilvi()->service("majava");
            if(!url.isEmpty()) view_->load(url);
        }
    }
}

void HubToimistoSivu::naytaSivu()
{
    view_->load(QUrl("qrc:/loading.html"));
    const QString url = kp()->pilvi()->service(jarjestelma_ == MAJAVA ? "majava" : "admin");
    if( !url.isEmpty()) view_->load(url);
}

void HubToimistoSivu::alusta()
{
#ifdef Q_OS_MACOS
    view_ = new NativeWebView(this);
    view_->restrictHistoryToHttp = true;
    view_->navigationRequested = [this](const QUrl& url) {
        if (url.scheme() == "kitsas") {
            QString id = url.path();
            const bool support = id.startsWith("SU-");
            if (support) id = id.mid(3);
            KpKysely* query = kp()->pilvi()->loginKysely(
                QString(support ? "/auth/support/%1" : "/auth/%1").arg(id));
            connect(query, &KpKysely::vastaus, this, [](QVariant* response) {
                kp()->pilvi()->alustaPilvi(response, false);
            });
            query->kysy();
            return false;
        }
        if (url.scheme() == "office") {
            if (jarjestelma_ == MAJAVA) emit toimistoLinkki(url.path());
            return false;
        }
        return true;
    };
#else
    HubWebPage* webPage = new HubWebPage(this);
    view_ = new QWebEngineView(webPage, this);
#endif

    QHBoxLayout* layout = new QHBoxLayout;
    layout->addWidget(view_);
    setLayout(layout);

    view_->load(QUrl("qrc:/loading.html"));
    connect( kp()->pilvi(), &PilviModel::kirjauduttu, this, &HubToimistoSivu::alustaSivu);

#ifndef Q_OS_MACOS
    if( jarjestelma_ == MAJAVA ) {
        connect( webPage, &HubWebPage::toimistoLinkki, this, &HubToimistoSivu::toimistoLinkki);
    }
#endif
}

void HubToimistoSivu::naytaToimisto(const QString &id)
{    
    view_->load(QUrl("qrc:/loading.html"));
    const QString url = kp()->pilvi()->service("admin");
    if( !url.isEmpty()) view_->load(url + "&office=" + id);
}


