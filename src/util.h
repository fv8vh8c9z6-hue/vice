// util.h - tiny allocation-free helpers.
#pragma once
#include <cstdio>
#include <cstring>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#ifndef _WIN32
#include <strings.h>
#define _stricmp strcasecmp
#endif

namespace vi {

template <class T> inline T clampT(T v, T lo, T hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float clamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
inline int   clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline float absf(float v) { return v < 0.f ? -v : v; }

// snprintf that always terminates and never overflows a fixed buffer.
template <size_t N> inline int fmt(char (&buf)[N], const char* f, ...) {
    va_list ap; va_start(ap, f);
    int n = vsnprintf(buf, N, f, ap);
    va_end(ap);
    buf[N - 1] = 0;
    return n;
}
template <size_t N> inline void copyz(char (&dst)[N], const char* src) {
    if (!src) { dst[0] = 0; return; }
    strncpy(dst, src, N - 1); dst[N - 1] = 0;
}
// Upper-case ASCII copy (names, titles).
template <size_t N> inline void upperz(char (&dst)[N], const char* src) {
    size_t i = 0;
    for (; src && src[i] && i < N - 1; ++i) { char c = src[i]; dst[i] = (c >= 'a' && c <= 'z') ? (char)(c - 32) : c; }
    dst[i] = 0;
}
inline bool streq(const char* a, const char* b) { return a && b && !strcmp(a, b); }

// Jenkins one-at-a-time, used for ped-look fingerprints and name caches.
inline uint32_t hashStr(const char* s) {
    uint32_t h = 0;
    for (; *s; ++s) { h += (uint8_t)*s; h += h << 10; h ^= h >> 6; }
    h += h << 3; h ^= h >> 11; h += h << 15;
    return h;
}
// GTA joaat (lower-cased), for weapon / model names.
inline uint32_t joaat(const char* s) {
    uint32_t h = 0;
    for (; *s; ++s) { char c = *s; if (c >= 'A' && c <= 'Z') c = (char)(c + 32); h += (uint8_t)c; h += h << 10; h ^= h >> 6; }
    h += h << 3; h ^= h >> 11; h += h << 15;
    return h;
}

} // namespace vi
