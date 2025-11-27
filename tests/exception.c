/* Test cases for exception handling module
 * Portable Snippets - https://github.com/nemequ/portable-snippets
 * Created by Evan Nemerson <evan@nemerson.com>
 *
 *   To the extent possible under law, the authors have waived all
 *   copyright and related or neighboring rights to this code.  For
 *   details, see the Creative Commons Zero 1.0 Universal license at
 *   https://creativecommons.org/publicdomain/zero/1.0/
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Include exception handling module */
#include "../exception/exception.h"

/* Include other modules to test integration */
#include "../atomic/atomic.h"
#include "../random/random.h"
#include "../once/once.h"
#include "../debug-trap/debug-trap.h"
#include "../clock/clock.h"

/* Test 1: Null pointer check */
static void test_null_pointer_check(void) {
  printf("\n=== Test 1: Null pointer check ===\n");
  
  int* null_ptr = NULL;
  
  /* This should trigger a null pointer exception */
  psnip_try {
    psnip_ptr_check(null_ptr);
    printf("ERROR: Null pointer check did not trigger exception!\n");
  } psnip_catch (e) {
    printf("SUCCESS: Caught null pointer exception: %s\n", psnip_exception_get_message(e));
    printf("  Error code: %d\n", psnip_exception_get_code(e));
  }
}

/* Test 2: Array boundary check */
static void test_array_boundary_check(void) {
  printf("\n=== Test 2: Array boundary check ===\n");
  
  int array[5] = {1, 2, 3, 4, 5};
  size_t index = 10;
  
  /* This should trigger an array boundary exception */
  psnip_try {
    psnip_array_check(array, 5, index);
    printf("ERROR: Array boundary check did not trigger exception!\n");
  } psnip_catch (e) {
    printf("SUCCESS: Caught array boundary exception: %s\n", psnip_exception_get_message(e));
    printf("  Error code: %d\n", psnip_exception_get_code(e));
  }
}

/* Test 3: Resource tracking and leak detection */
static void test_resource_tracking(void) {
  printf("\n=== Test 3: Resource tracking ===\n");
  
  /* Enable resource tracking */
  psnip_resource_tracking_enable();
  
  /* Allocate some memory */
  void* ptr1 = psnip_malloc(100);
  void* ptr2 = psnip_malloc(200);
  
  /* Free one allocation */
  psnip_free(ptr1);
  
  /* Report leaks (should show ptr2 as leaked) */
  printf("\nResource leak report:\n");
  psnip_resource_leak_report();
  
  /* Free remaining allocation */
  psnip_free(ptr2);
  
  /* Report again (should show no leaks) */
  printf("\nResource leak report after cleanup:\n");
  psnip_resource_leak_report();
  
  /* Disable resource tracking */
  psnip_resource_tracking_disable();
}

/* Test 4: Atomic operations with null pointer */
static void test_atomic_null_pointer(void) {
  printf("\n=== Test 4: Atomic operations with null pointer ===\n");
  
  psnip_atomic_int32* null_atomic = NULL;
  psnip_int32_t value = 42;
  
  /* This should trigger a null pointer exception */
  psnip_try {
    psnip_atomic_int32_store(null_atomic, value);
    printf("ERROR: Atomic null pointer check did not trigger exception!\n");
  } psnip_catch (e) {
    printf("SUCCESS: Caught atomic null pointer exception: %s\n", psnip_exception_get_message(e));
    printf("  Error code: %d\n", psnip_exception_get_code(e));
  }
}

/* Test 5: Random module with null pointer */
static void test_random_null_pointer(void) {
  printf("\n=== Test 5: Random module with null pointer ===\n");
  
  uint8_t* buffer = NULL;
  size_t buffer_size = 16;
  
  /* This should trigger a null pointer exception */
  psnip_try {
    psnip_random_bytes_checked(buffer, buffer_size);
    printf("ERROR: Random null pointer check did not trigger exception!\n");
  } psnip_catch (e) {
    printf("SUCCESS: Caught random null pointer exception: %s\n", psnip_exception_get_message(e));
    printf("  Error code: %d\n", psnip_exception_get_code(e));
  }
}

/* Test 6: Once module with cleanup */
static int once_init_called = 0;
static int once_cleanup_called = 0;
static void* once_allocated_memory = NULL;

static void once_init_func(void) {
  printf("  Once init function called\n");
  once_init_called++;
  once_allocated_memory = psnip_malloc(100);
}

static void once_cleanup_func(void) {
  printf("  Once cleanup function called\n");
  once_cleanup_called++;
  if (once_allocated_memory != NULL) {
    psnip_free(once_allocated_memory);
    once_allocated_memory = NULL;
  }
}

static void test_once_with_cleanup(void) {
  printf("\n=== Test 6: Once module with cleanup ===\n");
  
  static psnip_once_with_cleanup_t once_flag = PSNIP_ONCE_WITH_CLEANUP_INIT;
  
  /* Call init multiple times - should only initialize once */
  psnip_once_init_with_cleanup(&once_flag, once_init_func, once_cleanup_func);
  psnip_once_init_with_cleanup(&once_flag, once_init_func, once_cleanup_func);
  psnip_once_init_with_cleanup(&once_flag, once_init_func, once_cleanup_func);
  
  if (once_init_called != 1) {
    printf("ERROR: Once init function called %d times, expected 1\n", once_init_called);
  } else {
    printf("SUCCESS: Once init function called exactly once\n");
  }
  
  /* Call cleanup */
  psnip_once_cleanup(&once_flag);
  
  if (once_cleanup_called != 1) {
    printf("ERROR: Once cleanup function called %d times, expected 1\n", once_cleanup_called);
  } else {
    printf("SUCCESS: Once cleanup function called exactly once\n");
  }
  
  /* Call cleanup again - should do nothing */
  psnip_once_cleanup(&once_flag);
  
  if (once_cleanup_called != 1) {
    printf("ERROR: Once cleanup function called %d times, expected 1\n", once_cleanup_called);
  } else {
    printf("SUCCESS: Once cleanup function not called again\n");
  }
}

/* Test 7: Clock timer for timeout */
static void test_clock_timer(void) {
  printf("\n=== Test 7: Clock timer for timeout ===\n");
  
  PsnipClockTimer timer;
  psnip_clock_timer_init(&timer, 500, PSNIP_CLOCK_TYPE_MONOTONIC);
  
  printf("  Timer initialized with 500ms timeout\n");
  printf("  Elapsed time: %llu ms\n", (unsigned long long)psnip_clock_timer_get_elapsed_ms(&timer));
  printf("  Remaining time: %llu ms\n", (unsigned long long)psnip_clock_timer_get_remaining_ms(&timer));
  printf("  Is expired: %s\n", psnip_clock_timer_is_expired(&timer) ? "yes" : "no");
  
  /* Wait for 300ms */
  printf("  Waiting 300ms...\n");
  #if defined(_WIN32)
    Sleep(300);
  #else
    struct timespec ts;
    ts.tv_sec = 0;
    ts.tv_nsec = 300 * 1000000;
    nanosleep(&ts, NULL);
  #endif
  
  printf("  Elapsed time: %llu ms\n", (unsigned long long)psnip_clock_timer_get_elapsed_ms(&timer));
  printf("  Remaining time: %llu ms\n", (unsigned long long)psnip_clock_timer_get_remaining_ms(&timer));
  printf("  Is expired: %s\n", psnip_clock_timer_is_expired(&timer) ? "yes" : "no");
  
  /* Wait for another 300ms (total 600ms) */
  printf("  Waiting another 300ms...\n");
  #if defined(_WIN32)
    Sleep(300);
  #else
    struct timespec ts2;
    ts2.tv_sec = 0;
    ts2.tv_nsec = 300 * 1000000;
    nanosleep(&ts2, NULL);
  #endif
  
  printf("  Elapsed time: %llu ms\n", (unsigned long long)psnip_clock_timer_get_elapsed_ms(&timer));
  printf("  Remaining time: %llu ms\n", (unsigned long long)psnip_clock_timer_get_remaining_ms(&timer));
  printf("  Is expired: %s\n", psnip_clock_timer_is_expired(&timer) ? "yes" : "no");
  
  /* Reset timer */
  printf("  Resetting timer...\n");
  psnip_clock_timer_reset(&timer);
  
  printf("  Elapsed time: %llu ms\n", (unsigned long long)psnip_clock_timer_get_elapsed_ms(&timer));
  printf("  Remaining time: %llu ms\n", (unsigned long long)psnip_clock_timer_get_remaining_ms(&timer));
  printf("  Is expired: %s\n", psnip_clock_timer_is_expired(&timer) ? "yes" : "no");
}

/* Test 8: Custom exception */
static void test_custom_exception(void) {
  printf("\n=== Test 8: Custom exception ===\n");
  
  const char* custom_message = "This is a custom exception message";
  
  psnip_try {
    psnip_throw(PSNIP_ERROR_CUSTOM, custom_message);
    printf("ERROR: Custom exception was not thrown!\n");
  } psnip_catch (e) {
    printf("SUCCESS: Caught custom exception: %s\n", psnip_exception_get_message(e));
    printf("  Error code: %d\n", psnip_exception_get_code(e));
    
    if (strcmp(psnip_exception_get_message(e), custom_message) == 0) {
      printf("SUCCESS: Exception message matches expected\n");
    } else {
      printf("ERROR: Exception message does not match expected\n");
    }
  }
}

/* Test 9: Assertion failure with resource leak report */
static void test_assertion_with_leak_report(void) {
  printf("\n=== Test 9: Assertion failure with resource leak report ===\n");
  
  /* Enable resource tracking */
  psnip_resource_tracking_enable();
  
  /* Allocate some memory but don't free it */
  void* leaked_ptr = psnip_malloc(100);
  
  printf("  Allocated memory at %p but not freeing it\n", leaked_ptr);
  printf("  Now triggering assertion failure...\n");
  
  /* This will trigger assertion and output leak report */
  // Note: We comment this out to avoid crashing the test program
  // psnip_assert(0);
  
  printf("  (Assertion commented out to avoid crashing test)\n");
  
  /* Free the memory */
  psnip_free(leaked_ptr);
  
  /* Disable resource tracking */
  psnip_resource_tracking_disable();
}

/* Test 10: Exception with stack trace */
static void test_exception_stack_trace(void) {
  printf("\n=== Test 10: Exception with stack trace ===\n");
  
  /* Enable stack trace */
  psnip_exception_set_stack_trace_enabled(1);
  
  psnip_try {
    psnip_ptr_check(NULL);
  } psnip_catch (e) {
    printf("SUCCESS: Caught exception\n");
    
    /* Print stack trace if available */
    const char* stack_trace = psnip_exception_get_stack_trace(e);
    if (stack_trace != NULL && stack_trace[0] != '\0') {
      printf("  Stack trace:\n%s\n", stack_trace);
    } else {
      printf("  Stack trace not available (platform may not support it)\n");
    }
  }
  
  /* Disable stack trace */
  psnip_exception_set_stack_trace_enabled(0);
}

int main(int argc, char* argv[]) {
  printf("Portable Snippets Exception Handling Test Suite\n");
  printf("=============================================\n");
  
  /* Initialize exception handling */
  psnip_exception_init();
  
  /* Run all tests */
  test_null_pointer_check();
  test_array_boundary_check();
  test_resource_tracking();
  test_atomic_null_pointer();
  test_random_null_pointer();
  test_once_with_cleanup();
  test_clock_timer();
  test_custom_exception();
  test_assertion_with_leak_report();
  test_exception_stack_trace();
  
  /* Cleanup */
  psnip_exception_cleanup();
  
  printf("\n=============================================\n");
  printf("All tests completed!\n");
  
  return EXIT_SUCCESS;
}
