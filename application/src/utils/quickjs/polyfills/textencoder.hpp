#pragma once
#include <quickjs++/context.h>

namespace Polyfills
{
    struct TextEncoder
    {
        JSValue encode(JSContext* ctx, std::u16string_view string);
        JSValue encodeInto(JSContext* ctx, std::u16string_view string, JSValue uint8Array);
        static void registerFor(qjs::context& ctx);
    };
}