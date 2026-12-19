#pragma once

#include <QWidget>
#include <QIcon>
#include <QUrl>
#include <functional>

class NativeWebView : public QWidget
{
public:
    explicit NativeWebView(QWidget* parent = nullptr);
    ~NativeWebView() override;

    void load(const QUrl& url);
    QUrl url() const;
    void setZoomFactor(double zoom);

    bool restrictHistoryToHttp = false;
    bool allowsNavigation(const QUrl& url, bool backForward) const;
    std::function<void(const QIcon&)> iconChanged;
    std::function<bool(const QUrl&)> navigationRequested;
    std::function<void(const QString&)> downloadFinished;

private:
    void* webView_ = nullptr;
    void* delegate_ = nullptr;
};
