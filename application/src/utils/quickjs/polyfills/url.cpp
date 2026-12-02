#include "url.hpp"
#include <quickjs++/context.h>

namespace
{
    struct URLParseResult
    {
        ada::result<ada::url_aggregator> result;
        std::string_view culprit;
    };

    URLParseResult parseUrl(std::string_view url, std::optional<std::string_view> base)
    {
        if (base.has_value())
        {
            if (auto baseResult = ada::parse(base.value()))
                return { ada::parse(url, &baseResult.value()), url };
            else
                return { {}, base.value() };
        }

        return { ada::parse(url), url };
    }
}

namespace Polyfills
{
    URL::URL(JSContext* ctx, std::string_view url, std::optional<std::string_view> base)
        : m_ctx(ctx)
    {
        URLParseResult parsed = parseUrl(url, base);
        if (!parsed.result)
            throw qjs::exception(m_ctx, JS_TYPE_ERROR, "%s is not a valid URL.", parsed.culprit.data());
        m_url = std::move(parsed.result.value());
    }

    bool URL::canParse(std::string_view url, std::optional<std::string_view> base)
    {
        if (base.has_value())
            return ada::can_parse(url, &base.value());
        else
            return ada::can_parse(url);
    }

    std::shared_ptr<URLSearchParams> URL::getSearchParams()
    {
        return std::make_shared<URLSearchParams>(m_ctx, &m_url);
    }

    std::shared_ptr<URL> URL::parse(
        JSContext* ctx, std::string_view url, std::optional<std::string_view> base)
    {
        URLParseResult parsed = parseUrl(url, base);
        if (!parsed.result)
            return nullptr;
        return std::make_shared<URL>(ctx, std::move(parsed.result.value()));
    }

    std::string URL::toString()
    {
        return m_url.to_string();
    }

    void URL::registerFor(qjs::context& ctx)
    {
        qjs::class_registrar<URL>(ctx)
            .constructor<JSContext*, std::string_view, std::optional<std::string_view>>()
            .property<&URL::getHash, &URL::setHash>("hash")
            .property<&URL::getHost, &URL::setHost>("host")
            .property<&URL::getHostname, &URL::setHostname>("hostname")
            .property<&URL::getHref, &URL::setHref>("href")
            .property<&URL::getOrigin>("origin")
            .property<&URL::getPassword, &URL::setPassword>("password")
            .property<&URL::getPathname, &URL::setPathname>("pathname")
            .property<&URL::getPort, &URL::setPort>("port")
            .property<&URL::getProtocol, &URL::setProtocol>("protocol")
            .property<&URL::getSearch, &URL::setSearch>("search")
            .property<&URL::getSearchParams>("searchParams")
            .property<&URL::getUsername, &URL::setUsername>("username")
            .member<&URL::toString>("toJSON")
            .member<&URL::toString>("toString")
            .static_member<&URL::canParse>()
            .static_member<&URL::parse>();
    }
}