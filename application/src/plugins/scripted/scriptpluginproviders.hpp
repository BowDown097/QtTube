#pragma once
#include "scriptpluginauthstore.hpp"
#include "scriptpluginsettings.hpp"
#include <qttube-plugin/providers/providertypes.h>

struct ScriptAuthenticationProvider : QtTubePlugin::AuthenticationProvider
{
    std::unique_ptr<ScriptPluginAuthStore> authStore;
    qjs::value getActiveAccount_v;

    ScriptAuthenticationProvider(
        const QString& pluginName, qjs::value&& auth_v, qjs::value&& getActiveAccount_v)
        : authStore(QtTubePlugin::AuthStoreBase::create<ScriptPluginAuthStore>(
              pluginName, std::move(auth_v))),
          getActiveAccount_v(std::move(getActiveAccount_v)) {}

    QtTubePlugin::AccountReply* getActiveAccount() override;
    QtTubePlugin::AuthStoreBase* getAuthStore() override;
};

struct ScriptChannelProvider : QtTubePlugin::ChannelProvider
{
    qjs::value get_v;

    explicit ScriptChannelProvider(qjs::value&& get_v)
        : get_v(get_v) {}

    QtTubePlugin::ChannelReply* getChannel(
        const QString& channelId, const std::any& tabData, const std::any& continuationData) override;
};

struct ScriptChannelSubscriptionProvider : QtTubePlugin::ChannelSubscriptionProvider
{
    qjs::value setNotificationPreference_v;
    qjs::value subscribe_v;
    qjs::value unsubscribe_v;

    ScriptChannelSubscriptionProvider(
        qjs::value&& setNotificationPreference_v, qjs::value&& subscribe_v, qjs::value&& unsubscribe_v)
        : setNotificationPreference_v(std::move(setNotificationPreference_v)),
          subscribe_v(std::move(subscribe_v)),
          unsubscribe_v(std::move(unsubscribe_v)) {}

    QtTubePlugin::Reply<void>* setNotificationPreference(
        const QString& channelId, const std::any& data) override;
    QtTubePlugin::Reply<void>* subscribe(const QString& channelId, const std::any& data) override;
    QtTubePlugin::Reply<void>* unsubscribe(const QString& channelId, const std::any& data) override;
};

struct ScriptHistoryProvider : QtTubePlugin::HistoryProvider
{
    qjs::value get_v;

    explicit ScriptHistoryProvider(qjs::value&& get_v)
        : get_v(std::move(get_v)) {}

    QtTubePlugin::BrowseReply* getHistory(
        const QString& query, const std::any& continuationData) override;
};

struct ScriptHomeProvider : QtTubePlugin::HomeProvider
{
    qjs::value get_v;

    explicit ScriptHomeProvider(qjs::value&& get_v)
        : get_v(std::move(get_v)) {}

    QtTubePlugin::BrowseReply* getHome(const std::any& continuationData) override;
};

struct ScriptLiveChatProvider : QtTubePlugin::LiveChatProvider
{
    qjs::value get_v;
    qjs::value getReplay_v;
    qjs::value sendMessage_v;

    ScriptLiveChatProvider(qjs::value&& get_v, qjs::value&& getReplay_v, qjs::value&& sendMessage_v)
        : get_v(std::move(get_v)),
          getReplay_v(std::move(getReplay_v)),
          sendMessage_v(std::move(sendMessage_v)) {}

    QtTubePlugin::LiveChatReply* getChat(const std::any& data) override;
    QtTubePlugin::LiveChatReplayReply* getChatReplay(const std::any& data, qint64 videoOffsetMs) override;
    QtTubePlugin::Reply<void>* sendMessage(const QString& text) override;
};

struct ScriptNotificationsProvider : QtTubePlugin::NotificationsProvider
{
    qjs::value get_v;

    explicit ScriptNotificationsProvider(qjs::value&& get_v)
        : get_v(std::move(get_v)) {}

    QtTubePlugin::NotificationsReply* getNotifications(const std::any& continuationData) override;
};

struct ScriptSearchProvider : QtTubePlugin::SearchProvider
{
    qjs::value get_v;
    qjs::value resolveUrlOrID_v;
    qjs::value searchFilters_v;

    ScriptSearchProvider(qjs::value&& get_v, qjs::value&& resolveUrlOrID_v, qjs::value&& searchFilters_v)
        : get_v(std::move(get_v)),
          resolveUrlOrID_v(std::move(resolveUrlOrID_v)),
          searchFilters_v(std::move(searchFilters_v)) {}

    QtTubePlugin::BrowseReply* getSearch(
        const QString& query,
        const std::unordered_map<QString, int>& activeFilters,
        const std::any& continuationData) override;
    QtTubePlugin::ResolveUrlReply* resolveUrlOrID(const QString& in) override;
    std::vector<std::pair<QString, QStringList>> searchFilters() override;
};

struct ScriptSettingsProvider : QtTubePlugin::SettingsProvider
{
    std::unique_ptr<ScriptPluginSettingsStore> settingsStore;

    explicit ScriptSettingsProvider(const QString& pluginName, qjs::value&& settings_v)
        : settingsStore(QtTubePlugin::SettingsStore::create<ScriptPluginSettingsStore>(
              pluginName, std::move(settings_v))) {}

    QtTubePlugin::SettingsStore* getSettingsStore() override;
};

struct ScriptSubFeedProvider : QtTubePlugin::SubFeedProvider
{
    qjs::value get_v;

    explicit ScriptSubFeedProvider(qjs::value&& get_v)
        : get_v(std::move(get_v)) {}

    QtTubePlugin::BrowseReply* getSubFeed(const std::any& continuationData) override;
};

struct ScriptTrendingProvider : QtTubePlugin::TrendingProvider
{
    qjs::value get_v;

    explicit ScriptTrendingProvider(qjs::value&& get_v)
        : get_v(std::move(get_v)) {}

    QtTubePlugin::BrowseReply* getTrending(const std::any& continuationData) override;
};

struct ScriptWatchProvider : QtTubePlugin::WatchProvider
{
    qjs::value continueRecommended_v;
    qjs::value get_v;
    qjs::value player_v;
    qjs::value rate_v;

    ScriptWatchProvider(
        qjs::value&& continueRecommended_v, qjs::value&& get_v, qjs::value&& player_v, qjs::value&& rate_v)
        : continueRecommended_v(std::move(continueRecommended_v)),
          get_v(std::move(get_v)),
          player_v(std::move(player_v)),
          rate_v(std::move(rate_v)) {}

    QtTubePlugin::RecommendedReply* continueRecommended(
        const QString& videoId, const std::any& continuationData) override;
    QtTubePlugin::Player* createPlayer(
        QtTubePlugin::PlayerSettings* settings, QWidget* parent) override;
    QtTubePlugin::VideoReply* getVideo(const QString& videoId) override;
    QtTubePlugin::Reply<void>* rate(
        const QString& videoId, bool like, bool removing, const std::any& data) override;
};