#pragma once

#include <QWidget>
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

    std::function<bool(const QUrl&)> navigationRequested;
    std::function<void(const QString&)> downloadFinished;

private:
    void* webView_ = nullptr;
    void* delegate_ = nullptr;
};
