# Exception Handling Module

A comprehensive exception handling and runtime protection framework for the portable-snippets library.

## Features

### Null Pointer Protection
- `psnip_ptr_check(ptr)` - Check if pointer is null
- `psnip_ptr_check_readonly(ptr)` - Check if readonly pointer is null
- `psnip_ptr_check_writable(ptr)` - Check if writable pointer is null
- `psnip_array_check(ptr, size)` - Check if array pointer is null and size is valid
- `psnip_array_check_bounds(ptr, index, size)` - Check array bounds

### Exception Handling
- `psnip_try` / `psnip_catch` / `psnip_finally` - Try-catch-finally semantics
- `psnip_throw(code, format, ...)` - Throw an exception
- `psnip_get_current_exception()` - Get current exception details
- `psnip_clear_exception()` - Clear current exception

### Resource Tracking
- `psnip_track_resource(type, ptr)` - Track a resource (memory, file, socket, etc.)
- `psnip_untrack_resource(ptr)` - Untrack a resource
- `psnip_malloc(size)` - Allocate and track memory
- `psnip_free(ptr)` - Free and untrack memory
- `psnip_dump_unfreed_resources()` - Dump list of unfreed resources

### Network Timeout
- `psnip_timeout_init(timeout, ms)` - Initialize timeout structure
- `psnip_timeout_start(timeout)` - Start timeout tracking
- `psnip_timeout_check(timeout)` - Check if timeout has occurred
- `psnip_timeout_enabled(timeout)` - Check if timeout is enabled

### Logging
- `psnip_log_debug(format, ...)` - Debug level logging
- `psnip_log_info(format, ...)` - Info level logging
- `psnip_log_warn(format, ...)` - Warning level logging
- `psnip_log_error(format, ...)` - Error level logging
- `psnip_log_fatal(format, ...)` - Fatal level logging
- `psnip_set_log_level(level)` - Set log level
- `psnip_set_log_callback(callback)` - Set custom log callback

### Enhanced Assertions
- `psnip_assert(condition, format, ...)` - Enhanced assertion with logging

### Stack Tracing
- `psnip_capture_stack_trace(frames, max_frames)` - Capture stack trace
- `psnip_print_stack_trace(frames, depth)` - Print stack trace

## Configuration

The exception handling framework can be configured using the following macros:

- `PSNIP_EXCEPTION_ENABLED` - Enable/disable all exception handling (default: 1)
- `PSNIP_NULL_CHECK_ENABLED` - Enable/disable null pointer checks (default: PSNIP_EXCEPTION_ENABLED)
- `PSNIP_RESOURCE_TRACKING_ENABLED` - Enable/disable resource tracking (default: PSNIP_EXCEPTION_ENABLED)
- `PSNIP_NET_TIMEOUT_ENABLED` - Enable/disable network timeout (default: PSNIP_EXCEPTION_ENABLED)
- `PSNIP_DEBUG_LOG_ENABLED` - Enable/disable debug logging (default: PSNIP_EXCEPTION_ENABLED)
- `PSNIP_STACK_TRACE_ENABLED` - Enable/disable stack tracing (default: PSNIP_EXCEPTION_ENABLED)

These macros can be defined before including `exception.h` to override the defaults.

## Usage Examples

### Null Pointer Check

```c
#include "exception.h"

void foo(int *ptr) {
    psnip_ptr_check(ptr); // Will throw if ptr is null
    *ptr = 42;
}
```

### Try-Catch Exception Handling

```c
#include "exception.h"

void bar() {
    psnip_try {
        // Code that might throw exceptions
        int *ptr = NULL;
        psnip_ptr_check(ptr);
    } psnip_catch {
        // Handle exception
        const psnip_exception_t *ex = psnip_get_current_exception();
        psnip_log_error("Caught exception: %s", ex->message);
        psnip_clear_exception();
    }
}
```

### Resource Tracking

```c
#include "exception.h"

void baz() {
    // Allocate and track memory
    int *arr = (int *)psnip_malloc(10 * sizeof(int));
    
    // Use the array
    for (int i = 0; i < 10; i++) {
        arr[i] = i;
    }
    
    // Free and untrack memory
    psnip_free(arr);
}
```

### Network Timeout

```c
#include "exception.h"

void network_operation() {
    psnip_net_timeout_t timeout;
    psnip_timeout_init(&timeout, 5000); // 5 second timeout
    psnip_timeout_start(&timeout);
    
    while (/* operation in progress */) {
        if (psnip_timeout_check(&timeout)) {
            psnip_throw(PSNIP_ERR_NET_TIMEOUT, "Network operation timed out");
        }
        
        // Continue operation
    }
}
```

### Logging

```c
#include "exception.h"

void qux() {
    psnip_set_log_level(PSNIP_LOG_DEBUG);
    
    psnip_log_debug("Debug message");
    psnip_log_info("Info message");
    psnip_log_warn("Warning message");
    psnip_log_error("Error message");
    psnip_log_fatal("Fatal message");
}
```

## Initialization

It's recommended to initialize the exception handling framework at the start of your program:

```c
#include "exception.h"

int main() {
    psnip_exception_init();
    
    // Your program code here
    
    psnip_exception_cleanup();
    return 0;
}
```

## Error Codes

The following error codes are defined:

- `PSNIP_ERR_NONE` - No error
- `PSNIP_ERR_NULL_POINTER` - Null pointer encountered
- `PSNIP_ERR_INVALID_ARGUMENT` - Invalid argument
- `PSNIP_ERR_OUT_OF_BOUNDS` - Out of bounds access
- `PSNIP_ERR_MEMORY_ALLOCATION` - Memory allocation failed
- `PSNIP_ERR_RESOURCE_LEAK` - Resource leak detected
- `PSNIP_ERR_NET_TIMEOUT` - Network timeout
- `PSNIP_ERR_NET_CONNECTION` - Network connection failed
- `PSNIP_ERR_FILE_IO` - File I/O error
- `PSNIP_ERR_ATOMIC_OPERATION` - Atomic operation failed
- `PSNIP_ERR_UNKNOWN` - Unknown error

## Log Levels

The following log levels are defined (in increasing order of severity):

- `PSNIP_LOG_DEBUG` - Debug messages
- `PSNIP_LOG_INFO` - Informational messages
- `PSNIP_LOG_WARN` - Warning messages
- `PSNIP_LOG_ERROR` - Error messages
- `PSNIP_LOG_FATAL` - Fatal messages

## Resource Types

The following resource types are defined:

- `PSNIP_RESOURCE_MEMORY` - Memory resource
- `PSNIP_RESOURCE_FILE` - File resource
- `PSNIP_RESOURCE_SOCKET` - Socket resource
- `PSNIP_RESOURCE_OTHER` - Other resource type

## Platform Compatibility

The exception handling framework is compatible with:
- GCC
- Clang
- MSVC
- Windows
- Linux
- macOS

## License

MIT
