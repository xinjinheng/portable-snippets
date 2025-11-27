/*
 * exception.c - Implementation of portable exception handling mechanisms
 *
 * This module provides the implementation for the exception handling framework
 * defined in exception.h.
 *
 * Author: Portable Snippets contributors
 * License: MIT
 */

#include "exception.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(_WIN32)
#include <windows.h>
#include <dbghelp.h>
#pragma comment(lib, "dbghelp.lib")
#else
#include <signal.h>
#include <execinfo.h>
#include <unistd.h>
#endif

/* Global exception context */
static psnip_exception_context_t g_exception_context = {
    .in_exception = false,
    .resource_list = NULL,
    .log_level = PSNIP_LOG_INFO,
    .log_callback = NULL,
    .exception_callback = NULL
};

/* Error code to string mapping */
static const char *psnip_error_code_strings[] = {
    "No error",
    "Null pointer",
    "Invalid argument",
    "Out of bounds",
    "Memory allocation failed",
    "Resource leak detected",
    "Network timeout",
    "Network connection failed",
    "File I/O error",
    "Atomic operation failed",
    "Unknown error"
};

/* Log level to string mapping */
static const char *psnip_log_level_strings[] = {
    "DEBUG",
    "INFO",
    "WARN",
    "ERROR",
    "FATAL"
};

/* Resource type to string mapping */
static const char *psnip_resource_type_strings[] = {
    "Memory",
    "File",
    "Socket",
    "Other"
};

/*
 * Initialize exception handling framework
 */
int psnip_exception_init(void)
{
    memset(&g_exception_context, 0, sizeof(g_exception_context));
    g_exception_context.log_level = PSNIP_LOG_INFO;
    
    /* Register signal handlers for crash reporting */
#if !defined(_WIN32)
    signal(SIGSEGV, psnip_signal_handler);
    signal(SIGABRT, psnip_signal_handler);
    signal(SIGILL, psnip_signal_handler);
    signal(SIGFPE, psnip_signal_handler);
#endif
    
    return 0;
}

/*
 * Cleanup exception handling framework
 */
void psnip_exception_cleanup(void)
{
    /* Dump unfreed resources */
    psnip_dump_unfreed_resources();
    
    /* Free all tracked resources (emergency cleanup) */
    psnip_resource_t *current = g_exception_context.resource_list;
    while (current != NULL) {
        psnip_resource_t *next = current->next;
        free(current);
        current = next;
    }
    g_exception_context.resource_list = NULL;
}

/*
 * Get global exception context
 */
psnip_exception_context_t *psnip_get_exception_context(void)
{
    return &g_exception_context;
}

/*
 * Throw an exception
 */
void psnip_throw_impl(psnip_error_code_t code, const char *format, const char *file, int line, const char *function, ...)
{
    psnip_exception_context_t *ctx = &g_exception_context;
    psnip_exception_t *ex = &ctx->current_exception;
    va_list ap;
    
    /* Clear previous exception */
    memset(ex, 0, sizeof(*ex));
    
    /* Set exception information */
    ex->code = code;
    ex->file = file;
    ex->line = line;
    ex->function = function;
    
    /* Format error message */
    va_start(ap, function);
    vsnprintf(ex->message, sizeof(ex->message), format, ap);
    va_end(ap);
    
    /* Capture stack trace */
#if PSNIP_STACK_TRACE_ENABLED
    ex->stack_depth = psnip_capture_stack_trace(ex->stack_trace, 
                                               sizeof(ex->stack_trace)/sizeof(ex->stack_trace[0]));
#endif
    
    /* Log the exception */
    psnip_log_impl(PSNIP_LOG_ERROR, ex->file, ex->line, ex->function, 
                   "Exception thrown: %s (%d): %s", 
                   psnip_error_code_strings[code], code, ex->message);
    
    /* Call exception callback if set */
    if (ctx->exception_callback != NULL) {
        ctx->exception_callback(ex);
    }
    
    /* Set in_exception flag */
    ctx->in_exception = true;
    
    /* Longjmp or abort if no try block */
    if (!ctx->in_try_block) {
        psnip_log_fatal("Unhandled exception, aborting...");
        psnip_print_exception(ex);
        abort();
    }
    
    longjmp(ctx->try_env, 1);
}

/*
 * Begin a try block
 */
bool psnip_try_block_begin(void)
{
    psnip_exception_context_t *ctx = &g_exception_context;
    
    /* Save current exception state */
    ctx->saved_in_exception = ctx->in_exception;
    ctx->in_exception = false;
    
    /* Set up longjmp environment */
    if (setjmp(ctx->try_env) != 0) {
        /* Exception occurred */
        return false;
    }
    
    ctx->in_try_block = true;
    return true;
}

/*
 * End a try block
 */
void psnip_try_block_end(void)
{
    psnip_exception_context_t *ctx = &g_exception_context;
    ctx->in_try_block = false;
    ctx->in_exception = ctx->saved_in_exception;
}

/*
 * Get current exception
 */
const psnip_exception_t *psnip_get_current_exception(void)
{
    psnip_exception_context_t *ctx = &g_exception_context;
    return ctx->in_exception ? &ctx->current_exception : NULL;
}

/*
 * Clear current exception
 */
void psnip_clear_exception(void)
{
    psnip_exception_context_t *ctx = &g_exception_context;
    memset(&ctx->current_exception, 0, sizeof(ctx->current_exception));
    ctx->in_exception = false;
}

/*
 * Track a resource
 */
int psnip_track_resource_impl(psnip_resource_type_t type, void *ptr, const char *file, int line, const char *function)
{
#if PSNIP_RESOURCE_TRACKING_ENABLED
    if (ptr == NULL) {
        return -1;
    }
    
    psnip_exception_context_t *ctx = &g_exception_context;
    
    /* Allocate resource tracking structure */
    psnip_resource_t *resource = (psnip_resource_t *)malloc(sizeof(psnip_resource_t));
    if (resource == NULL) {
        return -1;
    }
    
    /* Initialize resource tracking structure */
    resource->type = type;
    resource->ptr = ptr;
    resource->file = file;
    resource->line = line;
    resource->function = function;
    
    /* Add to linked list (thread-unsafe, but portable-snippets is single-threaded) */
    resource->next = ctx->resource_list;
    ctx->resource_list = resource;
    
    psnip_log_debug("Resource tracked: %s at %p (allocated at %s:%d in %s)", 
                   psnip_resource_type_strings[type], ptr, file, line, function);
    
    return 0;
#else
    (void)type; (void)ptr; (void)file; (void)line; (void)function;
    return 0;
#endif
}

/*
 * Untrack a resource
 */
int psnip_untrack_resource_impl(void *ptr)
{
#if PSNIP_RESOURCE_TRACKING_ENABLED
    if (ptr == NULL) {
        return -1;
    }
    
    psnip_exception_context_t *ctx = &g_exception_context;
    psnip_resource_t *current = ctx->resource_list;
    psnip_resource_t *prev = NULL;
    
    /* Find resource in linked list */
    while (current != NULL) {
        if (current->ptr == ptr) {
            /* Remove from linked list */
            if (prev == NULL) {
                ctx->resource_list = current->next;
            } else {
                prev->next = current->next;
            }
            
            psnip_log_debug("Resource untracked: %s at %p (allocated at %s:%d in %s)", 
                           psnip_resource_type_strings[current->type], ptr, 
                           current->file, current->line, current->function);
            
            /* Free resource tracking structure */
            free(current);
            return 0;
        }
        
        prev = current;
        current = current->next;
    }
    
    /* Resource not found */
    psnip_log_warn("Attempt to untrack unknown resource at %p", ptr);
    return -1;
#else
    (void)ptr;
    return 0;
#endif
}

/*
 * Dump unfreed resources
 */
void psnip_dump_unfreed_resources(void)
{
#if PSNIP_RESOURCE_TRACKING_ENABLED
    psnip_exception_context_t *ctx = &g_exception_context;
    psnip_resource_t *current = ctx->resource_list;
    int count = 0;
    
    if (current == NULL) {
        psnip_log_info("No unfreed resources detected");
        return;
    }
    
    psnip_log_warn("=== UNFREED RESOURCES DETECTED ===");
    
    while (current != NULL) {
        count++;
        psnip_log_warn("%d. %s at %p (allocated at %s:%d in %s)", 
                      count, psnip_resource_type_strings[current->type], 
                      current->ptr, current->file, current->line, current->function);
        current = current->next;
    }
    
    psnip_log_warn("Total: %d unfreed resource(s)", count);
    psnip_log_warn("===================================");
#endif
}

/*
 * Initialize timeout structure
 */
int psnip_timeout_init_impl(psnip_net_timeout_t *timeout, uint64_t ms)
{
#if PSNIP_NET_TIMEOUT_ENABLED
    if (timeout == NULL) {
        return -1;
    }
    
    timeout->timeout_ms = ms;
    timeout->enabled = (ms > 0);
    timeout->start_time_ms = 0;
    
    return 0;
#else
    (void)timeout; (void)ms;
    return 0;
#endif
}

/*
 * Start timeout tracking
 */
int psnip_timeout_start_impl(psnip_net_timeout_t *timeout)
{
#if PSNIP_NET_TIMEOUT_ENABLED
    if (timeout == NULL || !timeout->enabled) {
        return -1;
    }
    
#if defined(_WIN32)
    timeout->start_time_ms = GetTickCount64();
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    timeout->start_time_ms = ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
#endif
    
    return 0;
#else
    (void)timeout;
    return 0;
#endif
}

/*
 * Check if timeout has occurred
 */
bool psnip_timeout_check_impl(psnip_net_timeout_t *timeout)
{
#if PSNIP_NET_TIMEOUT_ENABLED
    if (timeout == NULL || !timeout->enabled) {
        return false;
    }
    
    uint64_t current_time_ms;
#if defined(_WIN32)
    current_time_ms = GetTickCount64();
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    current_time_ms = ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
#endif
    
    /* Handle possible overflow */
    if (current_time_ms < timeout->start_time_ms) {
        return true; /* Assume timeout if clock wrapped around */
    }
    
    return (current_time_ms - timeout->start_time_ms) >= timeout->timeout_ms;
#else
    (void)timeout;
    return false;
#endif
}

/*
 * Log a message
 */
void psnip_log_impl(psnip_log_level_t level, const char *file, int line, const char *function, const char *format, ...)
{
#if PSNIP_DEBUG_LOG_ENABLED
    psnip_exception_context_t *ctx = &g_exception_context;
    
    /* Check if log level is enabled */
    if (level < ctx->log_level) {
        return;
    }
    
    /* Format log message */
    char msg[1024];
    va_list ap;
    va_start(ap, format);
    vsnprintf(msg, sizeof(msg), format, ap);
    va_end(ap);
    
    /* Call custom log callback if set */
    if (ctx->log_callback != NULL) {
        va_list ap2;
        va_start(ap2, format);
        ctx->log_callback(level, msg, ap2);
        va_end(ap2);
        return;
    }
    
    /* Default log output to stderr */
    fprintf(stderr, "[%s] %s:%d %s: %s\n", 
            psnip_log_level_strings[level], file, line, function, msg);
#endif
}

/*
 * Set log level
 */
void psnip_set_log_level(psnip_log_level_t level)
{
    psnip_exception_context_t *ctx = &g_exception_context;
    ctx->log_level = level;
}

/*
 * Set log callback
 */
void psnip_set_log_callback(void (*callback)(psnip_log_level_t level, const char *msg, va_list args))
{
    psnip_exception_context_t *ctx = &g_exception_context;
    ctx->log_callback = callback;
}

/*
 * Set exception callback
 */
void psnip_set_exception_callback(void (*callback)(const psnip_exception_t *ex))
{
    psnip_exception_context_t *ctx = &g_exception_context;
    ctx->exception_callback = callback;
}

/*
 * Capture stack trace
 */
int psnip_capture_stack_trace(void **frames, int max_frames)
{
#if PSNIP_STACK_TRACE_ENABLED && !defined(_WIN32)
    return backtrace(frames, max_frames);
#elif PSNIP_STACK_TRACE_ENABLED && defined(_WIN32)
    HANDLE process = GetCurrentProcess();
    HANDLE thread = GetCurrentThread();
    CONTEXT context;
    
    memset(&context, 0, sizeof(context));
    context.ContextFlags = CONTEXT_FULL;
    RtlCaptureContext(&context);
    
    STACKFRAME64 stack_frame;
    memset(&stack_frame, 0, sizeof(stack_frame));
    
#if defined(_M_IX86)
    stack_frame.AddrPC.Offset = context.Eip;
    stack_frame.AddrPC.Mode = AddrModeFlat;
    stack_frame.AddrStack.Offset = context.Esp;
    stack_frame.AddrStack.Mode = AddrModeFlat;
    stack_frame.AddrFrame.Offset = context.Ebp;
    stack_frame.AddrFrame.Mode = AddrModeFlat;
#elif defined(_M_X64)
    stack_frame.AddrPC.Offset = context.Rip;
    stack_frame.AddrPC.Mode = AddrModeFlat;
    stack_frame.AddrStack.Offset = context.Rsp;
    stack_frame.AddrStack.Mode = AddrModeFlat;
    stack_frame.AddrFrame.Offset = context.Rbp;
    stack_frame.AddrFrame.Mode = AddrModeFlat;
#elif defined(_M_ARM64)
    stack_frame.AddrPC.Offset = context.Pc;
    stack_frame.AddrPC.Mode = AddrModeFlat;
    stack_frame.AddrStack.Offset = context.Sp;
    stack_frame.AddrStack.Mode = AddrModeFlat;
    stack_frame.AddrFrame.Offset = context.Fp;
    stack_frame.AddrFrame.Mode = AddrModeFlat;
#endif
    
    SymInitialize(process, NULL, TRUE);
    
    int frame_count = 0;
    while (frame_count < max_frames) {
        if (!StackWalk64(
            IMAGE_FILE_MACHINE_AMD64, /* Assume AMD64 for simplicity */
            process,
            thread,
            &stack_frame,
            &context,
            NULL,
            SymFunctionTableAccess64,
            SymGetModuleBase64,
            NULL)) {
            break;
        }
        
        if (stack_frame.AddrPC.Offset == 0) {
            break;
        }
        
        frames[frame_count++] = (void *)stack_frame.AddrPC.Offset;
    }
    
    SymCleanup(process);
    return frame_count;
#else
    (void)frames; (void)max_frames;
    return 0;
#endif
}

/*
 * Print stack trace
 */
void psnip_print_stack_trace(const void **frames, int depth)
{
#if PSNIP_STACK_TRACE_ENABLED && !defined(_WIN32)
    if (frames == NULL || depth == 0) {
        return;
    }
    
    char **symbols = backtrace_symbols((void **)frames, depth);
    if (symbols == NULL) {
        return;
    }
    
    psnip_log_error("Stack trace:");
    for (int i = 0; i < depth; i++) {
        psnip_log_error("  %d: %s", i, symbols[i]);
    }
    
    free(symbols);
#elif PSNIP_STACK_TRACE_ENABLED && defined(_WIN32)
    if (frames == NULL || depth == 0) {
        return;
    }
    
    HANDLE process = GetCurrentProcess();
    SymInitialize(process, NULL, TRUE);
    
    psnip_log_error("Stack trace:");
    for (int i = 0; i < depth; i++) {
        DWORD64 address = (DWORD64)frames[i];
        
        char symbol_buffer[sizeof(SYMBOL_INFO) + MAX_SYM_NAME * sizeof(TCHAR)];
        PSYMBOL_INFO symbol = (PSYMBOL_INFO)symbol_buffer;
        symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
        symbol->MaxNameLen = MAX_SYM_NAME;
        
        if (SymFromAddr(process, address, NULL, symbol)) {
            psnip_log_error("  %d: %s + 0x%llX", i, symbol->Name, address - symbol->Address);
        } else {
            psnip_log_error("  %d: 0x%llX", i, address);
        }
    }
    
    SymCleanup(process);
#else
    (void)frames; (void)depth;
#endif
}

/*
 * Print exception details
 */
void psnip_print_exception(const psnip_exception_t *ex)
{
    if (ex == NULL) {
        return;
    }
    
    psnip_log_fatal("Exception details:");
    psnip_log_fatal("  Code: %d (%s)", ex->code, psnip_error_code_strings[ex->code]);
    psnip_log_fatal("  Message: %s", ex->message);
    psnip_log_fatal("  Location: %s:%d in %s", ex->file, ex->line, ex->function);
    
    if (ex->stack_depth > 0) {
        psnip_print_stack_trace((const void **)ex->stack_trace, ex->stack_depth);
    }
}

/*
 * Signal handler for crash reporting
 */
#if !defined(_WIN32)
void psnip_signal_handler(int signum)
{
    const char *signal_name = "Unknown signal";
    
    switch (signum) {
        case SIGSEGV: signal_name = "SIGSEGV"; break;
        case SIGABRT: signal_name = "SIGABRT"; break;
        case SIGILL: signal_name = "SIGILL"; break;
        case SIGFPE: signal_name = "SIGFPE"; break;
        default: signal_name = "Unknown signal"; break;
    }
    
    psnip_log_fatal("Received signal %d (%s), aborting...", signum, signal_name);
    
    /* Dump unfreed resources */
    psnip_dump_unfreed_resources();
    
    /* Print stack trace */
    void *frames[32];
    int depth = backtrace(frames, sizeof(frames)/sizeof(frames[0]));
    psnip_print_stack_trace((const void **)frames, depth);
    
    /* Re-raise signal to get default behavior */
    signal(signum, SIG_DFL);
    raise(signum);
}
#endif
