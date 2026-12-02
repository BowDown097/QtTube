#pragma once
#include <ada.h>
#include "urlsearchparams.hpp"

#define URL_GETTER(component, title) \
    std::string get##title() { return std::string(m_url.get_##component()); }

#define URL_GETTER_SETTER(component, title) \
    URL_GETTER(component, title) \
    void set##title(std::string_view input) { m_url.set_##component(input); }

namespace Polyfills
{
    class URL
    {
    public:
        URL(JSContext* ctx, ada::url_aggregator url) : m_ctx(ctx), m_url(std::move(url)) {}
        URL(JSContext* ctx, std::string_view url, std::optional<std::string_view> base);
        static void registerFor(qjs::context& ctx);

        URL_GETTER_SETTER(hash, Hash)
        URL_GETTER_SETTER(host, Host)
        URL_GETTER_SETTER(hostname, Hostname)
        URL_GETTER_SETTER(href, Href)
        URL_GETTER(origin, Origin)
        URL_GETTER_SETTER(password, Password)
        URL_GETTER_SETTER(pathname, Pathname)
        URL_GETTER_SETTER(port, Port)
        URL_GETTER_SETTER(protocol, Protocol)
        URL_GETTER_SETTER(search, Search)
        URL_GETTER_SETTER(username, Username)
        std::shared_ptr<URLSearchParams> getSearchParams();
        std::string toString();

        static bool canParse(
            std::string_view url, std::optional<std::string_view> base);
        static std::shared_ptr<URL> parse(
            JSContext* ctx, std::string_view url, std::optional<std::string_view> base);
    private:
        JSContext* m_ctx;
        ada::url_aggregator m_url;
    };
}