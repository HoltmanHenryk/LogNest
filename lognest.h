/*
Copyright Henryk S. Holtman - LeaoMartelo (github.com/LeaoMartelo2)

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS “AS IS” AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

/*
===============================================================================
LOGNEST CONFIGURATION MACROS
===============================================================================

#define these macros BEFORE #include "lognest.h" (or before defining
LOGNEST_IMPLEMENTATION) to customize build behavior, output prefixes, log
stripping, and thread safety:

1. IMPLEMENTATION AND EXPORT
  - LOGNEST_IMPLEMENTATION
        Must be defined in ONE translation unit before #include "lognest.h"
        to compile the function and state definitions. Otherwise, serves as a
        regular header.

- LOGNEST_API
        Controls function linkage/visibility on public API functions.
        Default: empty (standard linkage).

2. THREAD SAFETY
- LOGNEST_THREADSAFE
        Enables mutex locking so multiple threads do not interleave messages
        or race on global logger state.
        Default: disabled.

3. LEVEL PREFIX STRINGS
- LOGNEST_TRACE_PREFIX    (default: "[LOG]  ")
  - LOGNEST_DEBUG_PREFIX    (default: "[DEBUG]")
  - LOGNEST_WARN_PREFIX     (default: "[WARN] ")
  - LOGNEST_ERROR_PREFIX    (default: "[ERROR]")
  - LOGNEST_UNKNOWN_PREFIX  (default: "[UNKNOWN]")

4. COMPILE-TIME LOG LEVEL STRIPPING
- LOGNEST_DISABLE_TRACE   (strips lognest_trace)
  - LOGNEST_DISABLE_DEBUG   (strips lognest_debug)
  - LOGNEST_DISABLE_WARN    (strips lognest_warn)
  - LOGNEST_DISABLE_ERROR   (strips lognest_error)

5. TIMESTAMP, DATESTAMP, FLUSHING & PATH LIMITS
- LOGNEST_DISABLE_TIMESTAMP
        Omits the [HH:MM:SS] time tag from each log line.
- LOGNEST_DISABLE_DATESTAMP
        Omits the [yy/mm/dd] date tag from each log line.
- LOGNEST_AUTO_FLUSH
        Set to 1 (default) to fflush() after every log write, or 0 to buffer
        writes until lognest_flush() / lognest_shutdown().
- LOGNEST_MAX_PATH
        Maximum file path buffer size (including NULL terminator) to its platform size or 4096 if neither is defined.

===============================================================================
*/

#ifndef LOGNEST_H_
#define LOGNEST_H_

#define LOGNEST_VERSION_MAJOR 3
#define LOGNEST_VERSION_MINOR 3
#define LOGNEST_VERSION_PATCH 0

#ifndef _POSIX_C_SOURCE
    #define _POSIX_C_SOURCE 200809L
#endif

#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
#endif

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202311L
    #define LOGNEST_ATLEAST_C23
#elif !defined(__cplusplus)
    #ifndef nullptr
        #define nullptr NULL
    #endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

#ifndef LOGNEST_MAX_PATH
    #if defined(_WIN32) && defined(MAX_PATH)
        #define LOGNEST_MAX_PATH MAX_PATH
    #elif defined(PATH_MAX)
        #define LOGNEST_MAX_PATH PATH_MAX
    #else
        #define LOGNEST_MAX_PATH 4096
    #endif
#endif

#ifndef LOGNEST_AUTO_FLUSH
    #define LOGNEST_AUTO_FLUSH 1
#endif

#ifndef LOGNEST_MAYBE_UNUSED
    #if defined(LOGNEST_ATLEAST_C23)
        #if defined(__has_c_attribute)
            #if __has_c_attribute(maybe_unused)
                #define LOGNEST_MAYBE_UNUSED [[maybe_unused]]
            #endif
        #endif
    #endif

    #ifndef LOGNEST_MAYBE_UNUSED
        #if defined(__GNUC__) || defined(__clang__)
            #define LOGNEST_MAYBE_UNUSED __attribute__((unused))
        #elif defined(_MSC_VER)
            #define LOGNEST_MAYBE_UNUSED __pragma(warning(suppress: 4505))
        #else
            #define LOGNEST_MAYBE_UNUSED
        #endif
    #endif
#endif

#ifndef LOGNEST_PRINTF_FORMAT
    #if defined(__GNUC__) || defined(__clang__)
        #define LOGNEST_PRINTF_FORMAT(fmt_idx, arg_idx) \
            __attribute__((format(printf, fmt_idx, arg_idx)))
    #else
        #define LOGNEST_PRINTF_FORMAT(fmt_idx, arg_idx)
    #endif
#endif

#ifndef LOGNEST_TRACE_PREFIX
    #define LOGNEST_TRACE_PREFIX "[LOG]  "
#endif

#ifndef LOGNEST_DEBUG_PREFIX
    #define LOGNEST_DEBUG_PREFIX "[DEBUG]"
#endif

#ifndef LOGNEST_WARN_PREFIX
    #define LOGNEST_WARN_PREFIX  "[WARN] "
#endif

#ifndef LOGNEST_ERROR_PREFIX
    #define LOGNEST_ERROR_PREFIX "[ERROR]"
#endif

#ifndef LOGNEST_UNKNOWN_PREFIX
    #define LOGNEST_UNKNOWN_PREFIX "[UNKNOWN]"
#endif

#ifndef LOGNEST_API
    #define LOGNEST_API
#endif

typedef enum {
    LN_TRACE = 0,
    LN_DEBUG,
    LN_WARN,
    LN_ERROR,
    LN_NONE
} LOGNEST_LOGTYPES;

LOGNEST_API bool lognest_init(const char *filename);
LOGNEST_API bool lognest_init_file(FILE *stream);
LOGNEST_API bool lognest_shutdown(void);
LOGNEST_API bool lognest_flush(void);

LOGNEST_API bool lognest_set_level(LOGNEST_LOGTYPES min_level);
LOGNEST_API bool lognest_set_max_size(uint64_t max_bytes);
LOGNEST_API bool lognest_set_max_backups(uint32_t max_backups);

LOGNEST_API bool lognest(LOGNEST_LOGTYPES level, const char *fmt, ...)
    LOGNEST_PRINTF_FORMAT(2, 3);

#ifdef LOGNEST_DISABLE_TRACE
    #define lognest_trace(...) ((void)0)
#else
    #define lognest_trace(...) lognest(LN_TRACE, __VA_ARGS__)
#endif

#ifdef LOGNEST_DISABLE_DEBUG
    #define lognest_debug(...) ((void)0)
#else
    #define lognest_debug(...) lognest(LN_DEBUG, __VA_ARGS__)
#endif

#ifdef LOGNEST_DISABLE_WARN
    #define lognest_warn(...) ((void)0)
#else
    #define lognest_warn(...) lognest(LN_WARN, __VA_ARGS__)
#endif

#ifdef LOGNEST_DISABLE_ERROR
    #define lognest_error(...) ((void)0)
#else
    #define lognest_error(...) lognest(LN_ERROR, __VA_ARGS__)
#endif

#ifdef __cplusplus
}
#endif

#endif /* LOGNEST_H_ */

#ifdef LOGNEST_IMPLEMENTATION

#ifdef LOGNEST_THREADSAFE
    #ifdef _WIN32
        static INIT_ONCE lognest__init_once = INIT_ONCE_STATIC_INIT;
        static CRITICAL_SECTION lognest__mutex;

        static BOOL CALLBACK lognest__init_cs(PINIT_ONCE once, PVOID param, PVOID *ctx) {
            (void)once;
            (void)param;
            (void)ctx;
            InitializeCriticalSection(&lognest__mutex);
            return TRUE;
        }

        static void lognest__lock(void) {
            InitOnceExecuteOnce(&lognest__init_once, lognest__init_cs, nullptr, nullptr);
            EnterCriticalSection(&lognest__mutex);
        }

        static void lognest__unlock(void) {
            LeaveCriticalSection(&lognest__mutex);
        }
    #else
        #include <pthread.h>
        static pthread_mutex_t lognest__mutex = PTHREAD_MUTEX_INITIALIZER;
        static void lognest__lock(void) { pthread_mutex_lock(&lognest__mutex); }
        static void lognest__unlock(void) { pthread_mutex_unlock(&lognest__mutex); }
    #endif
#else
    static void lognest__lock(void) {}
    static void lognest__unlock(void) {}
#endif

static FILE *lognest__file = nullptr;
static char lognest__filename[LOGNEST_MAX_PATH] = {0};
static bool lognest__has_filename = false;
static bool lognest__owns_file = false;
static LOGNEST_LOGTYPES lognest__min_level = LN_TRACE;
static uint64_t lognest__max_size = 0;
static uint32_t lognest__max_backups = 0;

static size_t lognest__strnlen(const char *s, size_t maxlen) {
    if (!s || maxlen == 0) return 0;
#if defined(_WIN32)
    return strnlen_s(s, maxlen);
#elif defined(_POSIX_C_SOURCE) && _POSIX_C_SOURCE >= 200809L
    return strnlen(s, maxlen);
#else
    size_t len = 0;
    while (len < maxlen && s[len] != '\0') {
        ++len;
    }
    return len;
#endif
}

static void lognest__get_errno(int errnum, char *buf, size_t cap) {
    if (!buf || cap == 0) return;
    buf[0] = '\0';
#if defined(_WIN32)
    if (strerror_s(buf, cap, errnum) != 0) {
        (void)snprintf(buf, cap, "errno %d", errnum);
    }
#elif defined(_GNU_SOURCE)
    char *msg = strerror_r(errnum, buf, cap);
    if (msg != buf && msg != nullptr) {
        (void)snprintf(buf, cap, "%s", msg);
    }
#else
    if (strerror_r(errnum, buf, cap) != 0) {
        (void)snprintf(buf, cap, "errno %d", errnum);
    }
#endif
}

static FILE *lognest__fopen_safe(const char *path, const char *mode) {
    if (!path || !mode) return nullptr;
#if defined(_WIN32)
    FILE *fp = nullptr;
    if (fopen_s(&fp, path, mode) != 0) {
        return nullptr;
    }
    return fp;
#else
    return fopen(path, mode);
#endif
}

static bool lognest__copy_path(char *dst, size_t dst_cap, const char *src) {
    if (!dst || dst_cap == 0 || !src) return false;

    size_t len = lognest__strnlen(src, dst_cap);

    if (len >= dst_cap) return false;

    memcpy(dst, src, len + 1);

    return true;
}

static void lognest__reset_state(void) {
    lognest__filename[0] = '\0';
    lognest__has_filename = false;
    lognest__file = nullptr;
    lognest__owns_file = false;
    lognest__min_level = LN_TRACE;
    lognest__max_size = 0;
    lognest__max_backups = 0;
}

LOGNEST_API bool lognest_init(const char *filename) {
    lognest__lock();

    if (lognest__file != nullptr) {
        lognest__unlock();
        return false;
    }

    const char *target = filename ? filename : "latest.log";
    if (!lognest__copy_path(lognest__filename, sizeof(lognest__filename), target)) {

        fprintf(stderr, "[LogNest]: logfile path exceeds LOGNEST_MAX_PATH (%d).\n",
                (int)LOGNEST_MAX_PATH);

        lognest__unlock();

        return false;
    }

    errno = 0;

    lognest__file = lognest__fopen_safe(lognest__filename, "a");
    if (lognest__file == nullptr) {
        char err_buf[128];
        lognest__get_errno(errno, err_buf, sizeof(err_buf));
        lognest__filename[0] = '\0';
        fprintf(stderr, "[LogNest]: failed to open logfile (%s).\n", err_buf);
        lognest__unlock();
        return false;
    }

    lognest__has_filename = true;
    lognest__owns_file = true;
    lognest__unlock();
    return true;
}

LOGNEST_API bool lognest_init_file(FILE *stream) {
    lognest__lock();

    if (lognest__file != nullptr) {
        lognest__unlock();
        return false;
    }

    if (stream == nullptr) {
        fprintf(stderr, "[LogNest]: invalid file stream.\n");
        lognest__unlock();
        return false;
    }

    lognest__file = stream;
    lognest__filename[0] = '\0';
    lognest__has_filename = false;
    lognest__owns_file = false;
    lognest__unlock();
    return true;
}

LOGNEST_API bool lognest_flush(void) {
    lognest__lock();
    if (lognest__file == nullptr) {
        lognest__unlock();
        return false;
    }
    bool ok = (fflush(lognest__file) == 0);
    lognest__unlock();
    return ok;
}

LOGNEST_API bool lognest_shutdown(void) {
    lognest__lock();

    if (lognest__file == nullptr) {
        lognest__unlock();
        return false;
    }

    bool ok = true;
    if (fflush(lognest__file) != 0) ok = false;
    if (lognest__owns_file) {
        if (fclose(lognest__file) != 0) ok = false;
    }

    lognest__reset_state();
    lognest__unlock();
    return ok;
}

LOGNEST_API bool lognest_set_level(LOGNEST_LOGTYPES min_level) {
    if (min_level < LN_TRACE || min_level > LN_NONE) {
        return false;
    }

    lognest__lock();
    lognest__min_level = min_level;
    lognest__unlock();
    return true;
}

LOGNEST_API bool lognest_set_max_size(uint64_t max_bytes) {
    lognest__lock();
    lognest__max_size = max_bytes;
    lognest__unlock();
    return true;
}

LOGNEST_API bool lognest_set_max_backups(uint32_t max_backups) {
    lognest__lock();
    lognest__max_backups = max_backups;
    lognest__unlock();
    return true;
}

static struct tm *lognest__localtime_safe(const time_t *now, struct tm *out_tm) {
    if (!now || !out_tm) return nullptr;
#if defined(_WIN32)
    return (localtime_s(out_tm, now) == 0) ? out_tm : nullptr;
#else
    return localtime_r(now, out_tm);
#endif
}

LOGNEST_MAYBE_UNUSED
static void lognest__get_timestamp(char *buffer, size_t len) {
    if (buffer == nullptr || len < 12) return;

    time_t now = time(nullptr);
    struct tm tm_buf;
    struct tm *t = lognest__localtime_safe(&now, &tm_buf);

    if (t) strftime(buffer, len, "[%H:%M:%S]", t);
}

LOGNEST_MAYBE_UNUSED
static void lognest__get_datestamp(char *buffer, size_t len) {
    if (buffer == nullptr || len < 12) return;

    time_t now = time(nullptr);
    struct tm tm_buf;
    struct tm *t = lognest__localtime_safe(&now, &tm_buf);

    if (t) strftime(buffer, len, "[%y/%m/%d]", t);
}

static bool lognest__format_backup_path(char *dst, size_t cap, const char *base, uint32_t index) {
    int written = snprintf(dst, cap, "%s.%u", base, index);
    return (written > 0 && (size_t)written < cap);
}

static void lognest__shift_backups(void) {
    char src_path[LOGNEST_MAX_PATH];
    char dst_path[LOGNEST_MAX_PATH];

    if (lognest__format_backup_path(dst_path, sizeof(dst_path), lognest__filename, lognest__max_backups)) {
        (void)remove(dst_path);
    }

    for (uint32_t i = lognest__max_backups; i > 1; --i) {
        if (!lognest__format_backup_path(src_path, sizeof(src_path), lognest__filename, i - 1) ||
            !lognest__format_backup_path(dst_path, sizeof(dst_path), lognest__filename, i)) {
            continue;
        }
        (void)remove(dst_path);
        (void)rename(src_path, dst_path);
    }

    if (lognest__format_backup_path(dst_path, sizeof(dst_path), lognest__filename, 1)) {
        (void)remove(dst_path);
        (void)rename(lognest__filename, dst_path);
    }
}

static bool lognest__rotate_if_needed(uint64_t incoming_bytes) {
    if (!lognest__owns_file || !lognest__file || !lognest__has_filename || lognest__max_size == 0) {
        return true;
    }

    if (fseek(lognest__file, 0, SEEK_END) != 0) return false;
    long cur_pos = ftell(lognest__file);
    if (cur_pos < 0) return false;

    uint64_t current_size = (uint64_t)cur_pos;
    if (current_size + incoming_bytes <= lognest__max_size) {
        return true;
    }

    (void)fflush(lognest__file);
    (void)fclose(lognest__file);
    lognest__file = nullptr;

    if (lognest__max_backups > 0) {
        lognest__shift_backups();
    }

    errno = 0;
    lognest__file = lognest__fopen_safe(lognest__filename, "w");
    if (lognest__file == nullptr) {
        lognest__file = lognest__fopen_safe(lognest__filename, "a");
        if (lognest__file == nullptr) {
            char err_buf[128];
            lognest__get_errno(errno, err_buf, sizeof(err_buf));
            fprintf(stderr, "[LogNest]: failed to rotate logfile (%s).\n", err_buf);
            lognest__owns_file = false;
            return false;
        }
    }

    return true;
}

static bool lognest__to_file(const char *level, const char *fmt, va_list args) {
    FILE *out = lognest__file ? lognest__file : stdout;

    char timestamp[32] = {0};
    char datestamp[32] = {0};

#ifndef LOGNEST_DISABLE_TIMESTAMP
    lognest__get_timestamp(timestamp, sizeof(timestamp));
#endif

#ifndef LOGNEST_DISABLE_DATESTAMP
    lognest__get_datestamp(datestamp, sizeof(datestamp));
#endif

    va_list args_copy;
    va_copy(args_copy, args);
    int msg_len = vsnprintf(nullptr, 0, fmt, args_copy);
    va_end(args_copy);

    if (msg_len < 0) return false;

    size_t ds_len = lognest__strnlen(datestamp, sizeof(datestamp));
    size_t ts_len = lognest__strnlen(timestamp, sizeof(timestamp));
    size_t lvl_len = lognest__strnlen(level, 64);

    uint64_t approx_bytes = (uint64_t)ds_len +
                            (uint64_t)ts_len +
                            (uint64_t)lvl_len +
                            3ULL +
                            (uint64_t)msg_len;

    if (!lognest__rotate_if_needed(approx_bytes)) {
        return false;
    }

    out = lognest__file ? lognest__file : stdout;

    if (fprintf(out, "%s%s%s: ", datestamp, timestamp, level) < 0) return false;
    if (vfprintf(out, fmt, args) < 0) return false;
    if (fprintf(out, "\n") < 0) return false;

#if LOGNEST_AUTO_FLUSH
    if (lognest__file && fflush(lognest__file) != 0) return false;
#endif
    return true;
}

static const char *lognest__level_to_cstr(LOGNEST_LOGTYPES level) {
    switch (level) {
        case LN_TRACE:
            return LOGNEST_TRACE_PREFIX;
        case LN_DEBUG:
            return LOGNEST_DEBUG_PREFIX;
        case LN_WARN:
            return LOGNEST_WARN_PREFIX;
        case LN_ERROR:
            return LOGNEST_ERROR_PREFIX;
        default:
            return LOGNEST_UNKNOWN_PREFIX;
    }
}

LOGNEST_API bool lognest(LOGNEST_LOGTYPES level, const char *fmt, ...) {
    if (fmt == nullptr) return false;

#ifdef LOGNEST_DISABLE_TRACE
    if (level == LN_TRACE) return false;
#endif

#ifdef LOGNEST_DISABLE_DEBUG
    if (level == LN_DEBUG) return false;
#endif

#ifdef LOGNEST_DISABLE_WARN
    if (level == LN_WARN) return false;
#endif

#ifdef LOGNEST_DISABLE_ERROR
    if (level == LN_ERROR) return false;
#endif

    lognest__lock();

    if (level < lognest__min_level || lognest__min_level == LN_NONE) {
        lognest__unlock();
        return false;
    }

    va_list args;
    va_start(args, fmt);
    bool written = lognest__to_file(lognest__level_to_cstr(level), fmt, args);
    va_end(args);

    lognest__unlock();
    return written;
}

#endif /* LOGNEST_IMPLEMENTATION */
