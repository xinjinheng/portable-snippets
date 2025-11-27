/*
 * exception.h - Portable exception handling and runtime protection mechanisms
 *
 * This module provides a comprehensive exception handling framework for the
 * portable-snippets library, including:
 * - Null pointer protection
 * - Resource leak detection
 * - Network timeout handling
 * - Exception handling with try-catch semantics
 * - Debug logging and stack tracing
 *
 * Author: Portable Snippets contributors
 * License: MIT
 */

#ifndef PSNIP_EXCEPTION_H
#define PSNIP_EXCEPTION_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdarg.h>

/*
 * Configuration macros
 * These can be defined before including this header to override defaults
 */

#ifndef PSNIP_EXCEPTION_ENABLED
#define PSNIP_EXCEPTION_ENABLED 1  /* Enable exception handling by default */
#endif

#ifndef PSNIP_NULL_CHECK_ENABLED
#define PSNIP_NULL_CHECK_ENABLED PSNIP_EXCEPTION_ENABLED
#endif

#ifndef PSNIP_RESOURCE_TRACKING_ENABLED
#define PSNIP_RESOURCE_TRACKING_ENABLED PSNIP_EXCEPTION_ENABLED
#endif

#ifndef PSNIP_NET_TIMEOUT_ENABLED
#define PSNIP_NET_TIMEOUT_ENABLED PSNIP_EXCEPTION_ENABLED
#endif

#ifndef PSNIP_DEBUG_LOG_ENABLED
#define PSNIP_DEBUG_LOG_ENABLED PSNIP_EXCEPTION_ENABLED
#endif

#ifndef PSNIP_STACK_TRACE_ENABLED
#define PSNIP_STACK_TRACE_ENABLED PSNIP_EXCEPTION_ENABLED
#endif

/*
 * Error codes
 */
typedef enum {
    PSNIP_ERR_NONE = 0,
    PSNIP_ERR_NULL_POINTER,
    PSNIP_ERR_INVALID_ARGUMENT,
    PSNIP_ERR_OUT_OF_BOUNDS,
    PSNIP_ERR_MEMORY_ALLOCATION,
    PSNIP_ERR_RESOURCE_LEAK,
    PSNIP_ERR_NET_TIMEOUT,
    PSNIP_ERR_NET_CONNECTION,
    PSNIP_ERR_FILE_IO,
    PSNIP_ERR_ATOMIC_OPERATION,
    PSNIP_ERR_UNKNOWN
} psnip_error_code_t;

/*
 * Log levels
 */
typedef enum {
    PSNIP_LOG_DEBUG,
    PSNIP_LOG_INFO,
    PSNIP_LOG_WARN,
    PSNIP_LOG_ERROR,
    PSNIP_LOG_FATAL
} psnip_log_level_t;

/*
 * Exception structure
 */
typedef struct {
    psnip_error_code_t code;
    char message[512];      /* Error message buffer */
    const char *file;
    int line;
    const char *function;
    void *stack_trace[32];  /* Stack trace frames */
    int stack_depth;
} psnip_exception_t;

/*
 * Resource tracking structure
 */
typedef enum {
    PSNIP_RESOURCE_MEMORY,
    PSNIP_RESOURCE_FILE,
    PSNIP_RESOURCE_SOCKET,
    PSNIP_RESOURCE_OTHER
} psnip_resource_type_t;

typedef struct psnip_resource {
    psnip_resource_type_t type;
    void *ptr;
    const char *file;
    int line;
    const char *function;
    struct psnip_resource *next;
} psnip_resource_t;

/*
 * Network timeout structure
 */
typedef struct {
    uint64_t timeout_ms;     /* Timeout in milliseconds */
    uint64_t start_time_ms;  /* Start time of operation */
    bool enabled;            /* Whether timeout is enabled */
} psnip_net_timeout_t;

/*
 * Global exception context
 */
typedef struct {
    psnip_exception_t current_exception;
    bool in_exception;       /* Whether we're currently handling an exception */
    psnip_resource_t *resource_list;  /* Linked list of tracked resources */
    psnip_log_level_t log_level;      /* Current log level */
    void (*log_callback)(psnip_log_level_t level, const char *msg, va_list args);
    void (*exception_callback)(const psnip_exception_t *ex);
} psnip_exception_context_t;

/*
 * Initialization and cleanup functions
 */
int psnip_exception_init(void);
void psnip_exception_cleanup(void);

/*
 * Null pointer checking macros
 */
#if PSNIP_NULL_CHECK_ENABLED

#define psnip_ptr_check(ptr) \
    do { \
        if ((ptr) == NULL) { \
            psnip_throw(PSNIP_ERR_NULL_POINTER, "Null pointer check failed: %s", #ptr); \
        } \
    } while (0)

#define psnip_ptr_check_readonly(ptr) psnip_ptr_check(ptr)

#define psnip_ptr_check_writable(ptr) psnip_ptr_check(ptr)

#define psnip_array_check(ptr, size) \
    do { \
        psnip_ptr_check(ptr); \
        if ((size) == 0) { \
            psnip_throw(PSNIP_ERR_INVALID_ARGUMENT, "Array size cannot be zero: %s", #size); \
        } \
    } while (0)

#define psnip_array_check_bounds(ptr, index, size) \
    do { \
        psnip_array_check(ptr, size); \
        if ((index) >= (size)) { \
            psnip_throw(PSNIP_ERR_OUT_OF_BOUNDS, "Array index out of bounds: %s[%d] (size: %d)", #ptr, index, size); \
        } \
    } while (0)

#else

#define psnip_ptr_check(ptr) ((void)0)
#define psnip_ptr_check_readonly(ptr) ((void)0)
#define psnip_ptr_check_writable(ptr) ((void)0)
#define psnip_array_check(ptr, size) ((void)0)
#define psnip_array_check_bounds(ptr, index, size) ((void)0)

#endif

/*
 * Exception throwing and handling macros
 */
#if PSNIP_EXCEPTION_ENABLED

#define psnip_throw(code, format, ...) \
    psnip_throw_impl(code, format, __FILE__, __LINE__, __func__, ##__VA_ARGS__)

#define psnip_try \
    do { \
        psnip_exception_context_t *ctx = psnip_get_exception_context(); \
        bool _old_in_exception = ctx->in_exception; \
        ctx->in_exception = false; \
        if (!psnip_try_block_begin()) { \
            goto _catch_block; \
        }

#define psnip_catch \
        psnip_try_block_end(); \
        continue; \
        _catch_block: \
        ctx->in_exception = _old_in_exception;

#define psnip_finally \
        psnip_try_block_end();

#else

#define psnip_throw(code, format, ...) ((void)0)
#define psnip_try if (1)
#define psnip_catch else if (0)
#define psnip_finally ((void)0)

#endif

/*
 * Resource tracking macros
 */
#if PSNIP_RESOURCE_TRACKING_ENABLED

#define psnip_track_resource(type, ptr) \
    psnip_track_resource_impl(type, ptr, __FILE__, __LINE__, __func__)

#define psnip_untrack_resource(ptr) \
    psnip_untrack_resource_impl(ptr)

#define psnip_malloc(size) \
    ({ \
        void *_ptr = malloc(size); \
        if (_ptr != NULL) { \
            psnip_track_resource(PSNIP_RESOURCE_MEMORY, _ptr); \
        } else { \
            psnip_throw(PSNIP_ERR_MEMORY_ALLOCATION, "malloc failed for size %zu", size); \
        } \
        _ptr; \
    })

#define psnip_free(ptr) \
    do { \
        if (ptr != NULL) { \
            psnip_untrack_resource(ptr); \
            free(ptr); \
            ptr = NULL; \
        } \
    } while (0)

#else

#define psnip_track_resource(type, ptr) ((void)0)
#define psnip_untrack_resource(ptr) ((void)0)
#define psnip_malloc(size) malloc(size)
#define psnip_free(ptr) free(ptr)

#endif

/*
 * Network timeout macros
 */
#if PSNIP_NET_TIMEOUT_ENABLED

#define psnip_timeout_init(timeout, ms) \
    psnip_timeout_init_impl(timeout, ms)

#define psnip_timeout_start(timeout) \
    psnip_timeout_start_impl(timeout)

#define psnip_timeout_check(timeout) \
    psnip_timeout_check_impl(timeout)

#define psnip_timeout_enabled(timeout) \
    ((timeout) != NULL && (timeout)->enabled)

#else

#define psnip_timeout_init(timeout, ms) ((void)0)
#define psnip_timeout_start(timeout) ((void)0)
#define psnip_timeout_check(timeout) (false)
#define psnip_timeout_enabled(timeout) (false)

#endif

/*
 * Logging macros
 */
#if PSNIP_DEBUG_LOG_ENABLED

#define psnip_log_debug(format, ...) \
    psnip_log_impl(PSNIP_LOG_DEBUG, __FILE__, __LINE__, __func__, format, ##__VA_ARGS__)

#define psnip_log_info(format, ...) \
    psnip_log_impl(PSNIP_LOG_INFO, __FILE__, __LINE__, __func__, format, ##__VA_ARGS__)

#define psnip_log_warn(format, ...) \
    psnip_log_impl(PSNIP_LOG_WARN, __FILE__, __LINE__, __func__, format, ##__VA_ARGS__)

#define psnip_log_error(format, ...) \
    psnip_log_impl(PSNIP_LOG_ERROR, __FILE__, __LINE__, __func__, format, ##__VA_ARGS__)

#define psnip_log_fatal(format, ...) \
    psnip_log_impl(PSNIP_LOG_FATAL, __FILE__, __LINE__, __func__, format, ##__VA_ARGS__)

#else

#define psnip_log_debug(format, ...) ((void)0)
#define psnip_log_info(format, ...) ((void)0)
#define psnip_log_warn(format, ...) ((void)0)
#define psnip_log_error(format, ...) ((void)0)
#define psnip_log_fatal(format, ...) ((void)0)

#endif

/*
 * Assertion macros (enhanced)
 */
#if defined(NDEBUG)
#define psnip_assert(condition, format, ...) ((void)0)
#else
#define psnip_assert(condition, format, ...) \
    do { \
        if (!(condition)) { \
            psnip_log_fatal("Assertion failed: %s, " format, #condition, ##__VA_ARGS__); \
            psnip_throw(PSNIP_ERR_INVALID_ARGUMENT, "Assertion failed: %s", #condition); \
        } \
    } while (0)
#endif

/*
 * Public API functions
 */

/* Exception handling */
void psnip_throw_impl(psnip_error_code_t code, const char *format, const char *file, int line, const char *function, ...);
psnip_exception_context_t *psnip_get_exception_context(void);
bool psnip_try_block_begin(void);
void psnip_try_block_end(void);
const psnip_exception_t *psnip_get_current_exception(void);
void psnip_clear_exception(void);

/* Resource tracking */
int psnip_track_resource_impl(psnip_resource_type_t type, void *ptr, const char *file, int line, const char *function);
int psnip_untrack_resource_impl(void *ptr);
void psnip_dump_unfreed_resources(void);

/* Network timeout */
int psnip_timeout_init_impl(psnip_net_timeout_t *timeout, uint64_t ms);
int psnip_timeout_start_impl(psnip_net_timeout_t *timeout);
bool psnip_timeout_check_impl(psnip_net_timeout_t *timeout);

/* Logging */
void psnip_log_impl(psnip_log_level_t level, const char *file, int line, const char *function, const char *format, ...);
void psnip_set_log_level(psnip_log_level_t level);
void psnip_set_log_callback(void (*callback)(psnip_log_level_t level, const char *msg, va_list args));
void psnip_set_exception_callback(void (*callback)(const psnip_exception_t *ex));

/* Stack tracing */
int psnip_capture_stack_trace(void **frames, int max_frames);
void psnip_print_stack_trace(const void **frames, int depth);

#endif /* PSNIP_EXCEPTION_H */
