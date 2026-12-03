#include "scriptpluginproviders.hpp"
#include "scriptpluginwebplayer.hpp"
#include "utils/quickjs/plugin_js_traits.hpp"
#include <qttube-plugin/utils/replyutils.h>

template<typename T>
QtTubePlugin::Reply<T>* makeReply(const qjs::value& func, auto&&... args)
{
    using ReplyType = QtTubePlugin::Reply<T>;
    ReplyType* reply = ReplyType::create();

    try
    {
        if constexpr (std::is_void_v<T>)
        {
            func.invoke_then([=] {
                QtTubePlugin::invokeQueued(reply, &ReplyType::finished);
            }, std::forward<decltype(args)>(args)...);
        }
        else
        {
            func.invoke_then([=](const qjs::value& data) {
                if (qjs::value innerData = data["$data"]; !innerData.is_nullish())
                {
                    if (qjs::value contData = data["$continuationData"]; !contData.is_nullish())
                        reply->continuationData = contData;
                    QtTubePlugin::invokeQueued(reply, &ReplyType::finished, innerData.as<T>());
                }
                else
                {
                    QtTubePlugin::invokeQueued(reply, &ReplyType::finished, data.as<T>());
                }
            }, std::forward<decltype(args)>(args)...);
        }
    }
    catch (const qjs::exception& ex)
    {
        QtTubePlugin::invokeQueued(reply, &ReplyType::exception,
            QtTubePlugin::Exception(QString::fromStdString(ex.get_message())));
    }

    return reply;
}

QtTubePlugin::AccountReply* ScriptAuthenticationProvider::getActiveAccount()
{
    if (QPointer<ScriptPluginAuthRoutine> routine = authStore->activeRoutine())
        return makeReply<QtTubePlugin::InitialAccountData>(getActiveAccount_v, routine->searchCookies(), routine->searchHeaders());
    else if (ScriptPluginAuthUser* login = authStore->activeLogin())
        return makeReply<QtTubePlugin::InitialAccountData>(getActiveAccount_v, login->cookies, login->headers);
    else
        return nullptr;
}

QtTubePlugin::AuthStoreBase* ScriptAuthenticationProvider::getAuthStore()
{
    return authStore.get();
}

QtTubePlugin::ChannelReply* ScriptChannelProvider::getChannel(
    const QString& channelId, const std::any& tabData, const std::any& continuationData)
{
    return makeReply<QtTubePlugin::ChannelData>(get_v, channelId, tabData, continuationData);
}

QtTubePlugin::Reply<void>* ScriptChannelSubscriptionProvider::setNotificationPreference(
    const QString& channelId, const std::any& data)
{
    return setNotificationPreference_v.is_function()
        ? makeReply<void>(setNotificationPreference_v, channelId, data)
        : nullptr;
}

QtTubePlugin::Reply<void>* ScriptChannelSubscriptionProvider::subscribe(
    const QString& channelId, const std::any& data)
{
    return makeReply<void>(subscribe_v, channelId, data);
}

QtTubePlugin::Reply<void>* ScriptChannelSubscriptionProvider::unsubscribe(
    const QString& channelId, const std::any& data)
{
    return makeReply<void>(unsubscribe_v, channelId, data);
}

QtTubePlugin::BrowseReply* ScriptHistoryProvider::getHistory(
    const QString& query, const std::any& continuationData)
{
    return makeReply<QtTubePlugin::BrowseData>(get_v, query, continuationData);
}

QtTubePlugin::BrowseReply* ScriptHomeProvider::getHome(const std::any& continuationData)
{
    return makeReply<QtTubePlugin::BrowseData>(get_v, continuationData);
}

QtTubePlugin::LiveChatReply* ScriptLiveChatProvider::getChat(const std::any& data)
{
    return makeReply<QtTubePlugin::LiveChat>(get_v, data);
}

QtTubePlugin::LiveChatReplayReply* ScriptLiveChatProvider::getChatReplay(
    const std::any& data, qint64 videoOffsetMs)
{
    return getReplay_v.is_function()
        ? makeReply<QtTubePlugin::LiveChatReplay>(getReplay_v, data, videoOffsetMs)
        : nullptr;
}

QtTubePlugin::Reply<void>* ScriptLiveChatProvider::sendMessage(const QString& text)
{
    return sendMessage_v.is_function() ? makeReply<void>(sendMessage_v, text) : nullptr;
}

QtTubePlugin::NotificationsReply* ScriptNotificationsProvider::getNotifications(
    const std::any& continuationData)
{
    return makeReply<QtTubePlugin::NotificationsData>(get_v, continuationData);
}

QtTubePlugin::BrowseReply* ScriptSearchProvider::getSearch(
    const QString& query,
    const std::unordered_map<QString, int>& activeFilters,
    const std::any& continuationData)
{
    return makeReply<QtTubePlugin::BrowseData>(get_v, query, activeFilters, continuationData);
}

QtTubePlugin::ResolveUrlReply* ScriptSearchProvider::resolveUrlOrID(const QString& in)
{
    return makeReply<QtTubePlugin::ResolveUrlData>(resolveUrlOrID_v, in);
}

std::vector<std::pair<QString, QStringList>> ScriptSearchProvider::searchFilters()
{
    if (searchFilters_v.is_object())
        return searchFilters_v.property_entries<QString, QStringList>();
    else
        return {};
}

QtTubePlugin::SettingsStore* ScriptSettingsProvider::getSettingsStore()
{
    return settingsStore.get();
}

QtTubePlugin::BrowseReply* ScriptSubFeedProvider::getSubFeed(const std::any& continuationData)
{
    return makeReply<QtTubePlugin::BrowseData>(get_v, continuationData);
}

QtTubePlugin::BrowseReply* ScriptTrendingProvider::getTrending(const std::any& continuationData)
{
    return makeReply<QtTubePlugin::BrowseData>(get_v, continuationData);
}

QtTubePlugin::RecommendedReply* ScriptWatchProvider::continueRecommended(
    const QString& videoId, const std::any& continuationData)
{
    return continueRecommended_v.is_function()
        ? makeReply<QtTubePlugin::RecommendedData>(continueRecommended_v, videoId, continuationData)
        : nullptr;
}

QtTubePlugin::Player* ScriptWatchProvider::createPlayer(
    QtTubePlugin::PlayerSettings* settings, QWidget* parent)
{
    return new ScriptPluginWebPlayer(settings, player_v, parent);
}

QtTubePlugin::VideoReply* ScriptWatchProvider::getVideo(const QString& videoId)
{
    return makeReply<QtTubePlugin::VideoData>(get_v, videoId);
}

QtTubePlugin::Reply<void>* ScriptWatchProvider::rate(
    const QString& videoId, bool like, bool removing, const std::any& data)
{
    return rate_v.is_function() ? makeReply<void>(rate_v, videoId, like, removing, data) : nullptr;
}