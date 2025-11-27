# Exception Handling Test Suite

This directory contains test cases for the exception handling module in Portable Snippets.

## Prerequisites

To compile and run the tests, you need:
- A C compiler (gcc, clang, or MSVC)
- Make (optional, for using the Makefile)

## Compilation

### Using Make (Linux/macOS)

```bash
make
```

### Using GCC directly

```bash
gcc -Wall -Wextra -g -I.. exception.c ../exception/exception.c ../atomic/atomic.c ../random/random.c ../once/once.c ../debug-trap/debug-trap.c ../clock/clock.c -lpthread -o exception_test
```

### Using Clang directly

```bash
clang -Wall -Wextra -g -I.. exception.c ../exception/exception.c ../atomic/atomic.c ../random/random.c ../once/once.c ../debug-trap/debug-trap.c ../clock/clock.c -lpthread -o exception_test
```

### Using MSVC (Windows)

```cmd
cl /W4 /Zi /I.. exception.c ../exception/exception.c ../atomic/atomic.c ../random/random.c ../once/once.c ../debug-trap/debug-trap.c ../clock/clock.c /Feexception_test.exe
```

## Running Tests

```bash
./exception_test
```

On Windows:

```cmd
exception_test.exe
```

## Test Cases

The test suite includes the following test cases:

1. **Null pointer check**: Tests that null pointer exceptions are properly caught
2. **Array boundary check**: Tests that array boundary violations are properly caught
3. **Resource tracking**: Tests resource leak detection and reporting
4. **Atomic operations with null pointer**: Tests atomic operations with null pointers
5. **Random module with null pointer**: Tests random module with null pointers
6. **Once module with cleanup**: Tests once module with resource cleanup
7. **Clock timer for timeout**: Tests high-precision timer for network timeout
8. **Custom exception**: Tests custom exception creation and handling
9. **Assertion failure with resource leak report**: Tests assertion failure with resource leak reporting
10. **Exception with stack trace**: Tests exception with stack trace

## Expected Output

The test suite should output information about each test case and whether it passed or failed. A successful run will show "All tests completed!" at the end.

## Troubleshooting

If you encounter compilation errors:
- Make sure you have a C compiler installed
- Check that all required source files are present
- Verify the include paths are correct

If you encounter runtime errors:
- Check that you have the necessary permissions to run the program
- Verify that all dependencies are available
- Use a debugger to trace the error (e.g., gdb, lldb, or Visual Studio Debugger)
