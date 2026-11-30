#include "lib/math/utils.h"
#include "test_helpers/assert.h"

static void test_lerp_endpoints(void) {
    TEST_ASSERT(lerp(15, 1000, 0, 1023) == 15);
    TEST_ASSERT(lerp(15, 1000, 1023, 1023) == 1000);
}

static void test_lerp_between(void) {
    TEST_ASSERT(lerp(0, 100, 1, 2) == 50);
    TEST_ASSERT(lerp(0, 100, 1, 4) == 25);
    TEST_ASSERT(lerp(0, 10, 1, 3) == 3); // 3.33 rounds down
    TEST_ASSERT(lerp(0, 10, 2, 3) == 7); // 6.67 rounds up
}

static void test_lerp_downwards(void) {
    TEST_ASSERT(lerp(1000, 15, 0, 1023) == 1000);
    TEST_ASSERT(lerp(1000, 15, 1023, 1023) == 15);
    TEST_ASSERT(lerp(100, 0, 1, 4) == 75);
}

static void test_lerp_same_ends(void) {
    TEST_ASSERT(lerp(42, 42, 0, 10) == 42);
    TEST_ASSERT(lerp(42, 42, 7, 10) == 42);
}

int main(void) {
    test_lerp_endpoints();
    test_lerp_between();
    test_lerp_downwards();
    test_lerp_same_ends();
    return 0;
}
