#pragma once

#include "Engine/Core/Base.h"
#include "Engine/Core/Log.h"

#if defined(ENGINE_ENABLE_ASSERTS)

    #define ENGINE_INTERNAL_ASSERT_IMPL(logger_call, check, ...)               \
        do                                                                      \
        {                                                                        \
            if (!(check))                                                        \
            {                                                                     \
                logger_call("Assertion failed: {}", #check);                       \
                __VA_OPT__(logger_call(__VA_ARGS__);)                               \
                ENGINE_DEBUGBREAK();                                                 \
            }                                                                         \
        } while (false)

    #define ENGINE_ASSERT(check, ...)      ENGINE_INTERNAL_ASSERT_IMPL(ENGINE_ERROR, check, __VA_ARGS__)
    #define ENGINE_CORE_ASSERT(check, ...) ENGINE_INTERNAL_ASSERT_IMPL(ENGINE_CORE_ERROR, check, __VA_ARGS__)

#else

    #define ENGINE_ASSERT(check, ...)
    #define ENGINE_CORE_ASSERT(check, ...)

#endif
