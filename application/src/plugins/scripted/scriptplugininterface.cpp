#include "scriptplugininterface.hpp"
#include "scriptpluginproviders.hpp"

struct BoundMethod { qjs::value v; bool required; };
struct MethodInput { const char* name; bool required; };

constexpr MethodInput operator""_opt(const char* str, size_t) { return { str, false }; }
constexpr MethodInput operator""_req(const char* str, size_t) { return { str, true }; }

template<typename Provider>
void registerProvider(
    QtTubePlugin::ProviderRegistry& reg,
    qjs::value& moduleNamespace,
    const char* providerName,
    std::same_as<MethodInput> auto... methodNames)
{
    qjs::value provider = moduleNamespace[providerName];
    if (!provider.is_object())
        return;

    auto methods = std::make_tuple(BoundMethod { provider[methodNames.name], methodNames.required }...);

    bool ok = std::apply([](auto&... m) {
        return (... && (!m.required || m.v.is_function()));
    }, methods);
    if (!ok)
        return;

    std::apply([&](auto&... m) { reg.emplace<Provider>(std::move(m.v)...); }, methods);
}

void ScriptPluginInterface::init()
{
    if (qjs::value init_v = moduleNamespace["init"]; init_v.is_function())
        init_v.invoke();
}

void ScriptPluginInterface::registerProviders(QtTubePlugin::ProviderRegistry& reg)
{
    if (qjs::value authp = moduleNamespace["authenticationProvider"]; authp.is_object())
    {
        qjs::value autho = moduleNamespace["auth"];
        qjs::value getActiveAccount = authp["getActiveAccount"];
        if (autho.is_object() && getActiveAccount.is_function())
        {
            reg.emplace<ScriptAuthenticationProvider>(
                pluginName, std::move(autho), std::move(getActiveAccount));
        }
    }

    if (qjs::value settings = moduleNamespace["settings"]; settings.is_object())
        reg.emplace<ScriptSettingsProvider>(pluginName, std::move(settings));

    if (qjs::value watchp = moduleNamespace["watchProvider"]; watchp.is_object())
    {
        qjs::value playero = moduleNamespace["player"];
        qjs::value getVideo = watchp["getVideo"];
        if (playero.is_object() && getVideo.is_function())
        {
            reg.emplace<ScriptWatchProvider>(
                watchp["continueRecommended"], std::move(getVideo), std::move(playero), watchp["rate"]);
        }
    }

    registerProvider<ScriptChannelProvider>(reg, moduleNamespace, "channelProvider", "getChannel"_req);
    registerProvider<ScriptChannelSubscriptionProvider>(
        reg, moduleNamespace, "channelSubscriptionProvider",
        "setNotificationPreference"_opt, "subscribe"_req, "unsubscribe"_req);
    registerProvider<ScriptHistoryProvider>(reg, moduleNamespace, "historyProvider", "getHistory"_req);
    registerProvider<ScriptHomeProvider>(reg, moduleNamespace, "homeProvider", "getHome"_req);
    registerProvider<ScriptLiveChatProvider>(
        reg, moduleNamespace, "liveChatProvider",
        "getChat"_req, "getChatReplay"_opt, "sendMessage"_opt);
    registerProvider<ScriptNotificationsProvider>(
        reg, moduleNamespace, "notificationsProvider",
        "getNotifications"_req);
    registerProvider<ScriptSearchProvider>(
        reg, moduleNamespace, "searchProvider",
        "getSearch"_req, "resolveUrlOrID"_req, "searchFilters"_opt);
    registerProvider<ScriptSubFeedProvider>(reg, moduleNamespace, "subFeedProvider", "getSubFeed"_req);
    registerProvider<ScriptTrendingProvider>(reg, moduleNamespace, "trendingProvider", "getTrending"_req);
}