#pragma once
#include <qttube-plugin/components/player/webplayer.h>
#include <quickjs++/value.h>
#include <QWebEngineUrlRequestInterceptor>

// A wrapper around QWebEngineUrlRequestInfo for the QJS runtime,
// since the type's move and copy constructors are private.
class RequestInfoWrapper
{
public:
    explicit RequestInfoWrapper(QWebEngineUrlRequestInfo& info) : m_info(info) {}
    void block(bool shouldBlock) { m_info.block(shouldBlock); }
    QUrl firstPartyUrl() const { return m_info.firstPartyUrl(); }
    QHash<QByteArray, QByteArray> httpHeaders() const { return m_info.httpHeaders(); }
    QUrl initiator() const { return m_info.initiator(); }
    void redirect(const QUrl& url) { m_info.redirect(url); }
    QByteArray requestMethod() const { return m_info.requestMethod(); }
    QUrl requestUrl() const { return m_info.requestUrl(); }
    void setHttpHeader(const QByteArray& n, const QByteArray& v) { m_info.setHttpHeader(n, v); }
private:
    QWebEngineUrlRequestInfo& m_info;
};

class ScriptPluginWebPlayer : public QtTubePlugin::WebPlayer
{
    friend class ScriptPluginEntry;
public:
    using InterceptFunction = std::function<void(std::shared_ptr<RequestInfoWrapper>)>;
    ScriptPluginWebPlayer(
        QtTubePlugin::PlayerSettings* settings, const qjs::value& player_v, QWidget* parent);
    void play(const QString& videoId, int progress) override;
    void seek(int progress) override;
private:
    qjs::value player_v;
    std::unordered_map<QString, std::unique_ptr<QObject>> webChannelObjects;

    qjs::value makeSelfObject() const;
};

class ScriptPluginPlayerInterceptor : public QWebEngineUrlRequestInterceptor
{
    Q_OBJECT
public:
    explicit ScriptPluginPlayerInterceptor(const qjs::value& interceptor, QObject* parent = nullptr)
        : QWebEngineUrlRequestInterceptor(parent),
          m_func(interceptor.as<ScriptPluginWebPlayer::InterceptFunction>()) {}
    void interceptRequest(QWebEngineUrlRequestInfo& info) override;
private:
    ScriptPluginWebPlayer::InterceptFunction m_func;
};