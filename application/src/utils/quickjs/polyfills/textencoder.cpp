#include "textencoder.hpp"
#include <QStringEncoder>

namespace Polyfills
{
    JSValue TextEncoder::encode(JSContext* ctx, std::u16string_view string)
    {
        const QByteArray utf8String = QStringView(
            reinterpret_cast<const QChar*>(string.data()),
            string.size()
        ).toUtf8();
        return JS_NewUint8ArrayCopy(
            ctx,
            reinterpret_cast<const uint8_t*>(utf8String.data()),
            static_cast<size_t>(utf8String.size())
        );
    }

    JSValue TextEncoder::encodeInto(JSContext* ctx, std::u16string_view string, JSValue uint8Array)
    {
        if (JS_GetTypedArrayType(uint8Array) != JS_TYPED_ARRAY_UINT8)
            throw qjs::exception(ctx, JS_TYPE_ERROR, "destination must be a Uint8Array");

        size_t offset, destLength, bytesPerElement;
        qjs::value buffer(ctx, JS_GetTypedArrayBuffer(
            ctx, uint8Array, &offset, &destLength, &bytesPerElement));

        size_t bufferLength;
        auto data = reinterpret_cast<char*>(JS_GetArrayBuffer(ctx, &bufferLength, buffer.v));
        if (!data || offset > bufferLength || destLength > bufferLength - offset)
            throw qjs::exception(ctx, JS_TYPE_ERROR, "invalid destination buffer");

        size_t read = 0, written = 0;
        QStringEncoder encoder(QStringEncoder::Utf8);
        auto* qstr = reinterpret_cast<const QChar*>(string.data());

        while (read < string.size())
        {
            bool isSurrogatePair =
                read < string.size() - 1 &&
                qstr[read].isHighSurrogate() &&
                qstr[read + 1].isLowSurrogate();
            size_t units = isSurrogatePair ? 2 : 1;

            if (encoder.requiredSpace(units) > destLength - written)
                break;

            char* out = data + offset + written;
            char* end = encoder.appendToBuffer(out, QStringView(qstr + read, units));

            written += end - out;
            read += units;
        }

        qjs::value result(ctx, JS_NewObject(ctx));
        result["read"] = read;
        result["written"] = written;
        return result.release(); // MSVC will not use the implicit JSValue() operator here ._.
    }

    void TextEncoder::registerFor(qjs::context& ctx)
    {
        qjs::class_registrar<TextEncoder>(ctx)
            .constructor<>()
            .member<&TextEncoder::encode>()
            .member<&TextEncoder::encodeInto>();
    }
}