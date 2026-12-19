#include "nativewebview.h"

#include <QDesktopServices>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QDir>

#import <AppKit/AppKit.h>
#import <WebKit/WebKit.h>

@interface KitsasWebDelegate : NSObject <WKNavigationDelegate, WKUIDelegate, WKDownloadDelegate>
{
@public
    NativeWebView* owner;
    NSMutableDictionary* downloadPaths;
}
@end

@implementation KitsasWebDelegate
- (instancetype)init
{
    self = [super init];
    if (self) downloadPaths = [[NSMutableDictionary alloc] init];
    return self;
}

- (void)dealloc
{
    [downloadPaths release];
    [super dealloc];
}

- (void)webView:(WKWebView*)webView decidePolicyForNavigationAction:(WKNavigationAction*)action
 decisionHandler:(void (^)(WKNavigationActionPolicy))decisionHandler
{
    Q_UNUSED(webView);
    QUrl url(QString::fromNSString(action.request.URL.absoluteString));
    if (owner && owner->navigationRequested && !owner->navigationRequested(url)) {
        decisionHandler(WKNavigationActionPolicyCancel);
    } else if (action.shouldPerformDownload) {
        decisionHandler(WKNavigationActionPolicyDownload);
    } else {
        decisionHandler(WKNavigationActionPolicyAllow);
    }
}

- (void)webView:(WKWebView*)webView decidePolicyForNavigationResponse:(WKNavigationResponse*)response
 decisionHandler:(void (^)(WKNavigationResponsePolicy))decisionHandler
{
    Q_UNUSED(webView);
    decisionHandler(response.canShowMIMEType ? WKNavigationResponsePolicyAllow : WKNavigationResponsePolicyDownload);
}

- (WKWebView*)webView:(WKWebView*)webView createWebViewWithConfiguration:(WKWebViewConfiguration*)configuration
 forNavigationAction:(WKNavigationAction*)action windowFeatures:(WKWindowFeatures*)windowFeatures
{
    Q_UNUSED(webView); Q_UNUSED(configuration); Q_UNUSED(windowFeatures);
    if (action.request.URL)
        QDesktopServices::openUrl(QUrl(QString::fromNSString(action.request.URL.absoluteString)));
    return nil;
}

- (void)webView:(WKWebView*)webView navigationAction:(WKNavigationAction*)action didBecomeDownload:(WKDownload*)download
{
    Q_UNUSED(webView); Q_UNUSED(action);
    download.delegate = self;
}

- (void)webView:(WKWebView*)webView navigationResponse:(WKNavigationResponse*)response didBecomeDownload:(WKDownload*)download
{
    Q_UNUSED(webView); Q_UNUSED(response);
    download.delegate = self;
}

- (void)download:(WKDownload*)download decideDestinationUsingResponse:(NSURLResponse*)response
 suggestedFilename:(NSString*)suggestedFilename completionHandler:(void (^)(NSURL*))completionHandler
{
    Q_UNUSED(response);
    QString dir = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    QString name = QString::fromNSString(suggestedFilename).section('/', -1);
    QString path = QDir(dir).filePath(name);
    QFileInfo info(path);
    for (int i = 1; QFile::exists(path); ++i)
        path = QDir(dir).filePath(info.completeBaseName() + QString(" (%1)").arg(i)
                                  + (info.suffix().isEmpty() ? QString() : "." + info.suffix()));
    NSURL* destination = [NSURL fileURLWithPath:path.toNSString()];
    [downloadPaths setObject:destination forKey:[NSValue valueWithNonretainedObject:download]];
    completionHandler(destination);
}

- (void)downloadDidFinish:(WKDownload*)download
{
    NSValue* key = [NSValue valueWithNonretainedObject:download];
    NSURL* destination = [downloadPaths objectForKey:key];
    if (owner && owner->downloadFinished && destination)
        owner->downloadFinished(QString::fromNSString(destination.lastPathComponent));
    [downloadPaths removeObjectForKey:key];
}

- (void)download:(WKDownload*)download didFailWithError:(NSError*)error resumeData:(NSData*)resumeData
{
    Q_UNUSED(error); Q_UNUSED(resumeData);
    [downloadPaths removeObjectForKey:[NSValue valueWithNonretainedObject:download]];
}
@end

NativeWebView::NativeWebView(QWidget* parent) : QWidget(parent)
{
    setAttribute(Qt::WA_NativeWindow);
    NSView* container = reinterpret_cast<NSView*>(winId());
    WKWebView* view = [[WKWebView alloc] initWithFrame:container.bounds];
    KitsasWebDelegate* delegate = [[KitsasWebDelegate alloc] init];
    delegate->owner = this;
    view.navigationDelegate = delegate;
    view.UIDelegate = delegate;
    view.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    [container addSubview:view];
    webView_ = view;
    delegate_ = delegate;
}

NativeWebView::~NativeWebView()
{
    WKWebView* view = static_cast<WKWebView*>(webView_);
    KitsasWebDelegate* delegate = static_cast<KitsasWebDelegate*>(delegate_);
    delegate->owner = nullptr;
    view.navigationDelegate = nil;
    view.UIDelegate = nil;
    [view stopLoading];
    [view removeFromSuperview];
    [view release];
    [delegate release];
}

void NativeWebView::load(const QUrl& url)
{
    WKWebView* view = static_cast<WKWebView*>(webView_);
    if (url.scheme() == "qrc") {
        QFile file(":" + url.path());
        if (file.open(QIODevice::ReadOnly))
            [view loadHTMLString:QString::fromUtf8(file.readAll()).toNSString() baseURL:nil];
        return;
    }
    NSURL* nativeUrl = [NSURL URLWithString:url.toString(QUrl::FullyEncoded).toNSString()];
    if (nativeUrl) [view loadRequest:[NSURLRequest requestWithURL:nativeUrl]];
}

QUrl NativeWebView::url() const
{
    WKWebView* view = static_cast<WKWebView*>(webView_);
    return view.URL ? QUrl(QString::fromNSString(view.URL.absoluteString)) : QUrl();
}

void NativeWebView::setZoomFactor(double zoom)
{
    WKWebView* view = static_cast<WKWebView*>(webView_);
    view.pageZoom = zoom;
}
