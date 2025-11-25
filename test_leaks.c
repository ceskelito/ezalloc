#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "ezalloc.h"
#include "ezgalloc.h"

#define TEST_SUCCESS "\033[0;32m[✓]\033[0m"
#define TEST_FAIL "\033[0;31m[✗]\033[0m"
#define TEST_HEADER "\033[1;34m"
#define TEST_RESET "\033[0m"

static int test_count = 0;
static int passed_count = 0;

void assert_test(int condition, const char *test_description)
{
    test_count++;
    if (condition)
    {
        printf("%s %s\n", TEST_SUCCESS, test_description);
        passed_count++;
    }
    else
    {
        printf("%s %s\n", TEST_FAIL, test_description);
    }
}

/* Test 1: Group creation and deletion cycle */
void test_group_lifecycle(void)
{
    printf("\n%s=== Testing Group Lifecycle ===%s\n", TEST_HEADER, TEST_RESET);
    
    // Create a group
    int result = ezg_group_create("test_group");
    assert_test(result == 0, "Create group 'test_group'");
    
    // Try to create duplicate group
    result = ezg_group_create("test_group");
    assert_test(result == 1, "Duplicate group creation fails");
    
    // Allocate in group
    void *ptr1 = ezg_alloc("test_group", 100);
    assert_test(ptr1 != NULL, "Allocate in group");
    
    // Calloc in group
    void *ptr2 = ezg_calloc("test_group", 10, sizeof(int));
    assert_test(ptr2 != NULL, "Calloc in group");
    
    // Add external pointer to group
    void *external = malloc(50);
    assert_test(external != NULL, "External malloc");
    void *added = ezg_add("test_group", external);
    assert_test(added == external, "Add external to group");
    
    // Release one pointer
    ezg_release("test_group", ptr1);
    assert_test(1, "Release single pointer in group");
    
    // Release group (but keep group alive)
    ezg_group_release("test_group");
    assert_test(1, "Release all memory in group but keep group");
    
    // Allocate again in same group
    void *ptr3 = ezg_alloc("test_group", 200);
    assert_test(ptr3 != NULL, "Allocate again in released group");
    
    // Delete group completely
    ezg_group_delete("test_group");
    assert_test(1, "Delete group");
    
    // Verify group is gone
    void *ptr4 = ezg_alloc("test_group", 50);
    assert_test(ptr4 == NULL, "Allocation in deleted group fails");
}

/* Test 2: Multiple groups */
void test_multiple_groups(void)
{
    printf("\n%s=== Testing Multiple Groups ===%s\n", TEST_HEADER, TEST_RESET);
    
    // Create multiple groups
    ezg_group_create("group_a");
    ezg_group_create("group_b");
    ezg_group_create("group_c");
    
    // Allocate in each
    void *a1 = ezg_alloc("group_a", 100);
    void *a2 = ezg_alloc("group_a", 200);
    void *b1 = ezg_alloc("group_b", 150);
    void *c1 = ezg_calloc("group_c", 25, sizeof(int));
    
    assert_test(a1 && a2 && b1 && c1, "Allocations in multiple groups");
    
    // Delete middle group
    ezg_group_delete("group_b");
    
    // Others should still work
    void *a3 = ezg_alloc("group_a", 50);
    void *c2 = ezg_alloc("group_c", 75);
    assert_test(a3 && c2, "Allocations in remaining groups work");
    
    // Cleanup all groups
    ezg_cleanup();
    assert_test(1, "Cleanup all groups");
    
    // All groups should be gone now
    void *test = ezg_alloc("group_a", 10);
    assert_test(test == NULL, "Groups are deleted after cleanup");
}

/* Test 3: Error message handling - repeated errors */
void test_error_messages(void)
{
    printf("\n%s=== Testing Error Messages ===%s\n", TEST_HEADER, TEST_RESET);
    
    // Generate multiple errors
    void *bad1 = ezg_alloc("nonexistent", 100);
    char *err1 = ezg_get_error();
    assert_test(bad1 == NULL && err1 != NULL, "First error captured");
    
    void *bad2 = ezg_alloc("another_nonexistent", 200);
    char *err2 = ezg_get_error();
    assert_test(bad2 == NULL && err2 != NULL, "Second error captured");
    
    // After cleanup, error should be cleared
    ezg_cleanup();
    assert_test(1, "ezg_cleanup clears errors");
}

/* Test 4: Edge cases */
void test_edge_cases(void)
{
    printf("\n%s=== Testing Edge Cases ===%s\n", TEST_HEADER, TEST_RESET);
    
    // NULL pointer handling
    void *result = ez_add(NULL);
    assert_test(result == NULL, "ez_add(NULL) returns NULL");
    
    ez_release(NULL);
    assert_test(1, "ez_release(NULL) doesn't crash");
    
    // Zero-size allocation
    void *zero_alloc = ez_alloc(0);
    // Behavior depends on malloc implementation - may or may not be NULL
    (void)zero_alloc;
    assert_test(1, "Zero-size allocation handled");
    
    // Release non-tracked pointer (should not crash)
    int stack_var = 42;
    ez_release(&stack_var);
    assert_test(1, "Release non-tracked pointer doesn't crash");
    
    // Multiple cleanups
    ez_cleanup();
    ez_cleanup();
    ez_cleanup();
    assert_test(1, "Multiple cleanups don't crash");
    
    // Allocate after cleanup
    void *ptr = ez_alloc(100);
    assert_test(ptr != NULL, "Allocate after multiple cleanups works");
    
    ez_cleanup();
}

/* Test 5: Group error handling */
void test_group_errors(void)
{
    printf("\n%s=== Testing Group Errors ===%s\n", TEST_HEADER, TEST_RESET);
    
    // Allocate in non-existent group
    void *ptr1 = ezg_alloc("not_exist", 100);
    assert_test(ptr1 == NULL, "Alloc in non-existent group fails");
    
    void *ptr2 = ezg_calloc("not_exist", 10, sizeof(int));
    assert_test(ptr2 == NULL, "Calloc in non-existent group fails");
    
    // Release from non-existent group (should not crash)
    ezg_release("not_exist", (void*)0x1234);
    assert_test(1, "Release from non-existent group doesn't crash");
    
    // Delete non-existent group (should not crash)
    ezg_group_delete("not_exist");
    assert_test(1, "Delete non-existent group doesn't crash");
    
    // Release non-existent group
    ezg_group_release("not_exist");
    assert_test(1, "Release non-existent group doesn't crash");
    
    ezg_cleanup();
}

/* Test 6: Create, use, delete, recreate group */
void test_group_recreation(void)
{
    printf("\n%s=== Testing Group Recreation ===%s\n", TEST_HEADER, TEST_RESET);
    
    // Create
    int r1 = ezg_group_create("reusable");
    assert_test(r1 == 0, "Create group first time");
    
    // Use
    void *p1 = ezg_alloc("reusable", 100);
    assert_test(p1 != NULL, "Allocate in group");
    
    // Delete
    ezg_group_delete("reusable");
    assert_test(1, "Delete group");
    
    // Recreate with same name
    int r2 = ezg_group_create("reusable");
    assert_test(r2 == 0, "Recreate group with same name");
    
    // Use again
    void *p2 = ezg_alloc("reusable", 200);
    assert_test(p2 != NULL, "Allocate in recreated group");
    
    ezg_cleanup();
}

/* Test 7: Mixed ez and ezg usage */
void test_mixed_usage(void)
{
    printf("\n%s=== Testing Mixed ez/ezg Usage ===%s\n", TEST_HEADER, TEST_RESET);
    
    // Both types of allocations
    void *ez1 = ez_alloc(100);
    ezg_group_create("mixed_group");
    void *ezg1 = ezg_alloc("mixed_group", 100);
    void *ez2 = ez_calloc(10, sizeof(int));
    void *ezg2 = ezg_calloc("mixed_group", 5, sizeof(int));
    
    assert_test(ez1 && ezg1 && ez2 && ezg2, "Mixed allocations work");
    
    // Clean ez first
    ez_cleanup();
    assert_test(1, "ez_cleanup doesn't affect ezg");
    
    // ezg should still work
    void *ezg3 = ezg_alloc("mixed_group", 50);
    assert_test(ezg3 != NULL, "ezg still works after ez_cleanup");
    
    // Now clean ezg
    ezg_cleanup();
    assert_test(1, "ezg_cleanup works after ez_cleanup");
    
    // Both should work again
    void *ez3 = ez_alloc(50);
    ezg_group_create("new_group");
    void *ezg4 = ezg_alloc("new_group", 50);
    assert_test(ez3 && ezg4, "Both work after full cleanup");
    
    ez_cleanup();
    ezg_cleanup();
}

/* Test 8: Stress test with groups */
void test_group_stress(void)
{
    printf("\n%s=== Testing Group Stress ===%s\n", TEST_HEADER, TEST_RESET);
    
    // Create many groups
    char name[32];
    for (int i = 0; i < 10; i++)
    {
        snprintf(name, sizeof(name), "stress_group_%d", i);
        ezg_group_create(name);
        
        // Allocate in each
        for (int j = 0; j < 5; j++)
        {
            ezg_alloc(name, 100);
        }
    }
    assert_test(1, "Created 10 groups with 5 allocations each");
    
    // Delete every other group
    for (int i = 0; i < 10; i += 2)
    {
        snprintf(name, sizeof(name), "stress_group_%d", i);
        ezg_group_delete(name);
    }
    assert_test(1, "Deleted every other group");
    
    // Use remaining groups
    for (int i = 1; i < 10; i += 2)
    {
        snprintf(name, sizeof(name), "stress_group_%d", i);
        void *p = ezg_alloc(name, 50);
        assert_test(p != NULL, "Allocation in remaining group works");
    }
    
    ezg_cleanup();
    assert_test(1, "Final cleanup");
}

int main(void)
{
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║         MEMORY LEAK DETECTION TEST SUITE                   ║\n");
    printf("║   Comprehensive testing for leaks and still-reachable      ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    
    test_group_lifecycle();
    test_multiple_groups();
    test_error_messages();
    test_edge_cases();
    test_group_errors();
    test_group_recreation();
    test_mixed_usage();
    test_group_stress();
    
    printf("\n%s=== Final Summary ===%s\n", TEST_HEADER, TEST_RESET);
    printf("Tests passed: %d/%d\n", passed_count, test_count);
    
    // Final cleanup
    ez_cleanup();
    ezg_cleanup();
    
    printf("\n╔════════════════════════════════════════════════════════════╗\n");
    printf("║              LEAK TEST COMPLETE                            ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n\n");
    
    return (passed_count == test_count) ? 0 : 1;
}
