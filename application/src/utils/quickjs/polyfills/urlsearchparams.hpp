#pragma once
#include <ada.h>
#include <quickjs++/value.h>

namespace ada { struct url_aggregator; }

namespace Polyfills
{
    class URLSearchParams
    {
        friend class URL;
    public:
        URLSearchParams(JSContext* ctx, ada::url_aggregator* parentUrl)
            : m_ctx(ctx), m_params(parentUrl->get_search()), m_parentUrl(parentUrl) {}
        URLSearchParams(JSContext* ctx, const std::optional<qjs::value>& options);
        static void registerFor(qjs::context& ctx);

        void append(std::string_view name, std::string_view value);
        void delete_(std::string_view name, std::optional<std::string_view> value);
        std::vector<ada::key_value_view_pair> entries();
        void forEach(const qjs::value& callback, const std::optional<qjs::value>& thisArg);
        JSValue get(std::string_view name);
        std::vector<std::string> getAll(std::string_view name);
        bool has(std::string_view name, std::optional<std::string_view> value);
        std::vector<std::string_view> keys();
        void set(std::string_view name, std::string_view value);
        void sort();
        std::string toString();
        std::vector<std::string_view> values();
    private:
        JSContext* m_ctx;
        ada::url_search_params m_params;
        ada::url_aggregator* m_parentUrl{};

        void updateParentUrl();
    };
}