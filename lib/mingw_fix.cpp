#include <stdint.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

// MSVC Security Cookie
uintptr_t __security_cookie = 0xBB40E64E;
void __fastcall __security_check_cookie(uintptr_t cookie) {}

// MSVC Stack Check (dummy for MinGW)
void _chkstk() {}

// MSVC Secure CRT stubs
typedef int errno_t;

errno_t gmtime_s(struct tm* _Tm, const time_t* _Time) {
    struct tm* t = gmtime(_Time);
    if (t) {
        *_Tm = *t;
        return 0;
    }
    return 1;
}

errno_t localtime_s(struct tm* _Tm, const time_t* _Time) {
    struct tm* t = localtime(_Time);
    if (t) {
        *_Tm = *t;
        return 0;
    }
    return 1;
}

#ifdef __cplusplus
}
#endif
