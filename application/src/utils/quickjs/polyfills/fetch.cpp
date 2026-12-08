#include "fetch.hpp"
#include "utils/quickjs/qjsutils.hpp"
#include "utils/quickjs/qt_js_traits.hpp"
#include <quickjs++/context.h>
#include <quickjs++/promise.h>

namespace Polyfills
{
    namespace Fetch
    {
        struct RequestInit
        {
            QByteArray method = "GET";
            HttpReply::HeaderList headers;
            QByteArray body;
            bool spoofUserAgent{};

            RequestInit() = default;
            explicit RequestInit(const qjs::value& options)
                : method(QJSUtils::getStringStrict<QByteArray>(options["method"], "", "GET")),
                  body(QJSUtils::unwrapObjectProperty<QByteArray>(options, "body")),
                  spoofUserAgent(options["spoofUserAgent"].as<bool>())
            {
                if (qjs::value headersVal = options["headers"]; headersVal.is_object())
                    headers = headersVal.property_entries<QByteArray, QByteArray, QList>();
            }
        };

        Response::Response(JSContext* ctx, const qjs::rest<qjs::value>& args)
            : m_body(!args.empty() ? args[0].as<QByteArray>() : QByteArray()),
              m_ctx(ctx)
        {
            if (args.size() < 2 || !args[1].is_object())
                return;

            if (qjs::value statusVal = args[1]["status"]; statusVal.is_number())
                status = statusVal.as<int>();
            if (qjs::value statusTextVal = args[1]["statusText"]; statusTextVal.is_string())
                statusText = statusTextVal.as<QByteArray>();
            if (qjs::value headersVal = args[1]["headers"]; headersVal.is_object())
                headers = headersVal.property_entries<QByteArray, QByteArray, QList>();
        }

        Response::Response(JSContext* ctx, const HttpReply& reply, int status)
            : headers(reply.headers()),
              ok(status >= 200 && status < 300),
              redirected(reply.attribute(QNetworkRequest::RedirectionTargetAttribute).isValid()),
              status(status),
              statusText(reply.attribute(QNetworkRequest::HttpReasonPhraseAttribute).value<QByteArray>()),
              url(reply.url().toString(QUrl::PrettyDecoded | QUrl::RemoveFragment).toUtf8()),
              m_body(reply.readAll()),
              m_ctx(ctx) {}

        JSValue Response::arrayBuffer()
        {
            consumeBody();
            return JS_NewArrayBufferCopy(m_ctx, reinterpret_cast<const uint8_t*>(m_body.data()), m_body.size());
        }

        void Response::consumeBody()
        {
            if (bodyUsed)
                throw qjs::exception(m_ctx, JS_TYPE_ERROR, "Body has already been consumed.");
            bodyUsed = true;
        }

        JSValue Response::json()
        {
            consumeBody();
            return JS_ParseJSON(m_ctx, m_body.data(), m_body.size(), "<dump>");
        }

        QByteArray Response::text()
        {
            return m_body;
        }

        void fetchRequest(
            const QUrl& resource, const RequestInit& options,
            JSContext* ctx, const qjs::promise& promise)
        {
            const HttpReply* reply = HttpRequest()
                .withHeaders(options.headers)
                .withUserAgentSpoofing(options.spoofUserAgent)
                .request(resource, options.method, options.body);

            QObject::connect(reply, &HttpReply::finished, reply, [=](const HttpReply& reply) {
                if (reply.error() != QNetworkReply::NoError)
                {
                    promise.reject(
                        JS_TYPE_ERROR,
                        "NetworkError when attempting to fetch resource: %s",
                        reply.errorString().toUtf8().constData());
                    return;
                }

                int status = reply.attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
                if (status < 200 || status > 599)
                {
                    promise.reject(JS_RANGE_ERROR, "Invalid status code.");
                    return;
                }

                promise.resolve(std::make_shared<Response>(ctx, reply, status));
            });
        }

        qjs::promise fetch(
            JSContext* ctx, const QUrl& resource, const std::optional<qjs::value>& options)
        {
            if (resource.scheme() != "http" && resource.scheme() != "https")
                throw qjs::exception(ctx, JS_TYPE_ERROR, "fetch: Scheme must be HTTP(S)");

            qjs::promise promise(ctx);
            RequestInit init = options ? RequestInit(options.value()) : RequestInit{};
            fetchRequest(resource, init, ctx, promise);
            return promise;
        }

        void registerFor(qjs::context& ctx, qjs::module* mod)
        {
            qjs::class_registrar<Response>(ctx, mod)
                .constructor<JSContext*, const qjs::rest<qjs::value>&>()
                .member<&Response::bodyUsed>()
                .member<&Response::headers>()
                .member<&Response::ok>()
                .member<&Response::redirected>()
                .member<&Response::status>()
                .member<&Response::statusText>()
                .member<&Response::url>()
                .member<&Response::arrayBuffer>()
                .member<&Response::json>()
                .member<&Response::text>();

            if (mod)
                mod->add("fetch", &fetch);
            else
                ctx.global()["fetch"] = fetch;
        }
    }
}