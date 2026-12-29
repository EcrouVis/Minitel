#ifndef M12_MACROS_H
#define M12_MACROS_H

#if defined(__GNUC__)||defined(__clang__)
#define M12_LIKELY(x) __builtin_expect(!!(x), 1)
#define M12_UNLIKELY(x) __builtin_expect(!!(x), 0)
#else
#define M12_LIKELY(x) x
#define M12_UNLIKELY(x) x
#endif

#ifdef _MSC_VER
#define M12_FORCE_INLINE __forceinline inline
#elif defined(__GNUC__)||defined(__clang__)
#define M12_FORCE_INLINE __attribute__((always_inline)) inline
#else
#define M12_FORCE_INLINE
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846264338327950288
#endif

#ifndef M_E
#define M_E  2.7182818284590452354
#endif

#if defined(__SSE__)||(defined(_M_IX86_FP)&&_M_IX86_FP>=1)||defined(__x86_64__)||defined(_M_X64)
#define M12_SSE1
#endif

#ifdef _MSC_VER
#define M12_EXPORT __declspec(dllexport)
#elif defined(__GNUC__)||defined(__clang__)
#define M12_EXPORT __attribute__((visibility("default")))
#endif

#endif