#include "urlsearchparams.hpp"
#include <quickjs++/context.h>

namespace
{
    bool isPlainObject(const qjs::value& val)
    {
        qjs::value objectProto = qjs::context::get(val.ctx).global()["Object"]["prototype"];
        qjs::value inputProto(val.ctx, JS_GetPrototype(val.ctx, val.v));
        return JS_IsStrictEqual(val.ctx, inputProto.v, objectProto.v);
    }
}

namespace Polyfills
{
    URLSearchParams::URLSearchParams(JSContext* ctx, const std::optional<qjs::value>& options)
        : m_ctx(ctx)
    {
        if (!options.has_value() || options->is_undefined())
            return;

        if (options->is_array())
        {
            for (const auto& [key, value] : options->as<std::vector<ada::key_value_view_pair>>())
                m_params.append(key, value);
        }
        else if (options->is_null())
        {
            m_params.append("null", "");
        }
        else if (isPlainObject(options.value()))
        {
            for (const auto& [key, value] : options->property_entries<std::string, std::string>())
                m_params.append(key, value);
        }
        else
        {
            m_params.reset(options->as<std::string_view>());
        }
    }

    void URLSearchParams::append(std::string_view name, std::string_view value)
    {
        m_params.append(name, value);
        updateParentUrl();
    }

    void URLSearchParams::delete_(std::string_view name, std::optional<std::string_view> value)
    {
        if (value.has_value())
            m_params.remove(name, value.value());
        else
            m_params.remove(name);
        updateParentUrl();
    }

    std::vector<ada::key_value_view_pair> URLSearchParams::entries()
    {
        std::vector<ada::key_value_view_pair> result;
        for (auto it = m_params.get_entries(); it.has_next();)
            if (std::optional<ada::key_value_view_pair> entry = it.next())
                result.push_back(entry.value());
        return result;
    }

    void URLSearchParams::forEach(const qjs::value& callback, const std::optional<qjs::value>& thisArg)
    {
        auto func = qjs::detail::unwrap_function<void, std::string_view, std::string_view>(
            m_ctx, callback.v, thisArg.value_or(qjs::value(JS_UNDEFINED)));
        for (auto it = m_params.get_entries(); it.has_next();)
            if (std::optional<ada::key_value_view_pair> entry = it.next())
                func(entry->first, entry->second);
    }

    JSValue URLSearchParams::get(std::string_view name)
    {
        if (std::optional<std::string_view> value = m_params.get(name))
            return qjs::js_traits<std::string_view>::wrap(m_ctx, value.value());
        else
            return JS_NULL;
    }

    std::vector<std::string> URLSearchParams::getAll(std::string_view name)
    {
        return m_params.get_all(name);
    }

    bool URLSearchParams::has(std::string_view name, std::optional<std::string_view> value)
    {
        if (value.has_value())
            return m_params.has(name, value.value());
        else
            return m_params.has(name);
    }

    std::vector<std::string_view> URLSearchParams::keys()
    {
        std::vector<std::string_view> result;
        for (auto it = m_params.get_keys(); it.has_next();)
            if (std::optional<std::string_view> key = it.next())
                result.push_back(key.value());
        return result;
    }

    void URLSearchParams::set(std::string_view name, std::string_view value)
    {
        m_params.set(name, value);
        updateParentUrl();
    }

    void URLSearchParams::sort()
    {
        m_params.sort();
        updateParentUrl();
    }

    std::string URLSearchParams::toString()
    {
        return m_params.to_string();
    }

    std::vector<std::string_view> URLSearchParams::values()
    {
        std::vector<std::string_view> result;
        for (auto it = m_params.get_values(); it.has_next();)
            if (std::optional<std::string_view> value = it.next())
                result.push_back(value.value());
        return result;
    }

    void URLSearchParams::updateParentUrl()
    {
        if (m_parentUrl)
            m_parentUrl->set_search(m_params.to_string());
    }

    void URLSearchParams::registerFor(qjs::context& ctx)
    {
        qjs::class_registrar<URLSearchParams>(ctx)
            .constructor<JSContext*, const std::optional<qjs::value>&>()
            .member<&URLSearchParams::append>()
            .member<&URLSearchParams::delete_>("delete")
            .member<&URLSearchParams::entries>()
            .member<&URLSearchParams::forEach>()
            .member<&URLSearchParams::get>()
            .member<&URLSearchParams::getAll>()
            .member<&URLSearchParams::has>()
            .member<&URLSearchParams::keys>()
            .member<&URLSearchParams::set>()
            .member<&URLSearchParams::sort>()
            .member<&URLSearchParams::toString>()
            .member<&URLSearchParams::values>();
    }
}