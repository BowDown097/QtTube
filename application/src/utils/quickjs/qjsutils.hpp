#pragma once
#include <quickjs++/value.h>

namespace QJSUtils
{
    template<typename T>
    T getStringStrict(const qjs::value& val)
    {
        if (!val.is_string())
            throw qjs::exception(val.ctx, JS_TYPE_ERROR, "expected string");
        return val.as<T>();
    }
}