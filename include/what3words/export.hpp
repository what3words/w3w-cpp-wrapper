#pragma once

#if defined(_WIN32) && defined(WHAT3WORDS_API_SHARED)
#if defined(WHAT3WORDS_API_BUILDING_LIBRARY)
#define WHAT3WORDS_API __declspec(dllexport)
#else
#define WHAT3WORDS_API __declspec(dllimport)
#endif
#else
#define WHAT3WORDS_API
#endif

#if defined(_MSC_VER) && defined(WHAT3WORDS_API_SHARED)
#define WHAT3WORDS_API_MSVC_WARNING_PUSH                                                           \
    __pragma(warning(push)) __pragma(warning(disable : 4251 4275))
#define WHAT3WORDS_API_MSVC_WARNING_POP __pragma(warning(pop))
#else
#define WHAT3WORDS_API_MSVC_WARNING_PUSH
#define WHAT3WORDS_API_MSVC_WARNING_POP
#endif
