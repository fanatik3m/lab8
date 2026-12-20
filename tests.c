#include <stdio.h>
#include <string.h>
#include "matrix.h"

#define SENTINEL (-7)

static int g_total = 0;
static int g_failed = 0;

static void check(int cond, const char *what, int r, int c)
{
    ++g_total;
    if (!cond) {
        ++g_failed;
        printf("FAIL: %s (r = %d, c = %d)\n", what, r, c);
    }
}

/* ---------- Independent reference (does not use matrix.c) ---------- */

static int ref_a(int i, int j)
{
    return (2 * i + j) % 5 + 1;
}

/* B[i][j] straight from the definition: sum of A[0..i][j] */
static int ref_b(int i, int j)
{
    int s = 0;
    for (int k = 0; k <= i; ++k)
        s += ref_a(k, j);
    return s;
}

/* First column with the largest final sum, final sum = ref_b(r-1, j) */
static int ref_answer(int r, int c, int *best_sum)
{
    int best_j = 0;
    *best_sum = ref_b(r - 1, 0);
    for (int j = 1; j < c; ++j) {
        if (ref_b(r - 1, j) > *best_sum) {
            *best_sum = ref_b(r - 1, j);
            best_j = j;
        }
    }
    return best_j;
}

/* The first (faulty) version of variant_result: sums the whole column of B
   instead of taking its last element. Kept only to prove the tests see it. */
static int old_variant_result(Matrix b, int r, int c, int *col_index)
{
    int best_j = 0;
    int best_s = 0;
    for (int i = 0; i < r; ++i)
        best_s += b[i][0];
    for (int j = 1; j < c; ++j) {
        int s = 0;
        for (int i = 0; i < r; ++i)
            s += b[i][j];
        if (s > best_s) {
            best_s = s;
            best_j = j;
        }
    }
    *col_index = best_j;
    return best_s;
}

static void fill_sentinel(Matrix m)
{
    for (int i = 0; i < CAP_ROWS; ++i)
        for (int j = 0; j < CAP_COLS; ++j)
            m[i][j] = SENTINEL;
}

static int outside_untouched(Matrix m, int r, int c)
{
    for (int i = 0; i < CAP_ROWS; ++i)
        for (int j = 0; j < CAP_COLS; ++j)
            if ((i >= r || j >= c) && m[i][j] != SENTINEL)
                return 0;
    return 1;
}

/* ---------- 1. Size validation ---------- */

static void test_validate_sizes(void)
{
    check(validate_sizes(1, 1) == OK,        "validate 1x1", 1, 1);
    check(validate_sizes(10, 10) == OK,      "validate 10x10", 10, 10);
    check(validate_sizes(0, 5) == ERR_RANGE, "validate r = 0", 0, 5);
    check(validate_sizes(5, 0) == ERR_RANGE, "validate c = 0", 5, 0);
    check(validate_sizes(11, 5) == ERR_RANGE, "validate r = 11", 11, 5);
    check(validate_sizes(5, 11) == ERR_RANGE, "validate c = 11", 5, 11);
    check(validate_sizes(-1, 3) == ERR_RANGE, "validate r = -1", -1, 3);
}

static void test_build_b_rejects_bad_sizes(void)
{
    Matrix a, b;
    fill_sentinel(a);
    fill_sentinel(b);
    check(build_b(a, 0, 5, b) == ERR_RANGE, "build_b rejects r = 0", 0, 5);
    check(build_b(a, 5, 11, b) == ERR_RANGE, "build_b rejects c = 11", 5, 11);
    check(outside_untouched(b, 0, 0), "B untouched after rejected build_b", 0, 0);
}

/* ---------- 2. Fixed hand-computed cases ---------- */

static void test_fixed_cases(void)
{
    Matrix a, b;
    int j, v;

    /* 3 x 4, calculated by hand */
    const int b34[3][4] = { {1, 2, 3, 4}, {4, 6, 8, 5}, {9, 7, 10, 8} };
    fill_a(a, 3, 4);
    check(build_b(a, 3, 4, b) == OK, "build_b 3x4", 3, 4);
    check(memcmp(b34[0], b[0], 4 * sizeof(int)) == 0 &&
          memcmp(b34[1], b[1], 4 * sizeof(int)) == 0 &&
          memcmp(b34[2], b[2], 4 * sizeof(int)) == 0,
          "B equals hand-made B for 3x4", 3, 4);
    v = variant_result(b, 3, 4, &j);
    check(j == 2 && v == 10, "answer 3x4 is column 2, sum 10", 3, 4);

    {
        int rs[CAP_ROWS], cs[CAP_COLS], mv, mi, mj;
        row_sums(a, 3, 4, rs);
        col_sums(a, 3, 4, cs);
        find_max(a, 3, 4, &mv, &mi, &mj);
        check(rs[0] == 10 && rs[1] == 13 && rs[2] == 11, "row sums 3x4", 3, 4);
        check(cs[0] == 9 && cs[1] == 7 && cs[2] == 10 && cs[3] == 8,
              "col sums 3x4", 3, 4);
        check(mv == 5 && mi == 1 && mj == 2, "first max 5 at (1,2)", 3, 4);
    }

    /* 1 x 1 */
    fill_a(a, 1, 1);
    build_b(a, 1, 1, b);
    v = variant_result(b, 1, 1, &j);
    check(a[0][0] == 1 && b[0][0] == 1 && j == 0 && v == 1, "1x1", 1, 1);

    /* 1 x 5: one row, B equals A */
    fill_a(a, 1, 5);
    build_b(a, 1, 5, b);
    v = variant_result(b, 1, 5, &j);
    check(j == 4 && v == 5, "1x5 answer column 4, sum 5", 1, 5);

    /* 5 x 5: all final sums equal 15 -> first column */
    fill_a(a, 5, 5);
    build_b(a, 5, 5, b);
    v = variant_result(b, 5, 5, &j);
    check(j == 0 && v == 15, "5x5 tie -> column 0, sum 15", 5, 5);

    /* 2 x 7: rectangular, answer is not at the edge */
    fill_a(a, 2, 7);
    build_b(a, 2, 7, b);
    v = variant_result(b, 2, 7, &j);
    check(j == 2 && v == 8, "2x7 answer column 2, sum 8", 2, 7);

    /* 10 x 10: limit, all final sums equal 30 */
    fill_a(a, 10, 10);
    build_b(a, 10, 10, b);
    v = variant_result(b, 10, 10, &j);
    check(j == 0 && v == 30, "10x10 tie -> column 0, sum 30", 10, 10);
    check(b[0][0] == 1 && b[9][0] == 30 && b[9][9] == 30,
          "10x10 corner cells of B", 10, 10);
}

/* ---------- 3. Every admissible size: reference + properties ---------- */

static void test_all_sizes(void)
{
    for (int r = 1; r <= CAP_ROWS; ++r) {
        for (int c = 1; c <= CAP_COLS; ++c) {
            Matrix a, b, copy;
            int ok_a = 1, ok_b = 1, ok_prop_a = 1, ok_prop_b = 1;

            fill_sentinel(a);
            fill_sentinel(b);
            fill_a(a, r, c);
            check(outside_untouched(a, r, c), "fill_a stays in active area", r, c);

            memcpy(copy, a, sizeof a);
            check(build_b(a, r, c, b) == OK, "build_b returns OK", r, c);
            check(memcmp(copy, a, sizeof a) == 0, "A preserved after build_b", r, c);
            check(outside_untouched(b, r, c), "build_b stays in active area", r, c);

            for (int i = 0; i < r; ++i) {
                for (int j = 0; j < c; ++j) {
                    if (a[i][j] != ref_a(i, j)) ok_a = 0;
                    if (b[i][j] != ref_b(i, j)) ok_b = 0;
                }
            }
            check(ok_a, "A equals formula", r, c);
            check(ok_b, "B equals reference", r, c);

            /* Property for A: values in 1..5, five consecutive cells of a row
               contain every value once, so their sum is 15. */
            for (int i = 0; i < r; ++i) {
                for (int j = 0; j < c; ++j)
                    if (a[i][j] < 1 || a[i][j] > 5) ok_prop_a = 0;
                for (int j = 0; j + 4 < c; ++j) {
                    int s = 0;
                    for (int k = 0; k < 5; ++k) s += a[i][j + k];
                    if (s != 15) ok_prop_a = 0;
                }
            }
            check(ok_prop_a, "property A: range 1..5, window of 5 sums to 15", r, c);

            /* Property for B: B[0][j] = A[0][j]; B[i][j] - B[i-1][j] = A[i][j] > 0 */
            for (int j = 0; j < c; ++j) {
                if (b[0][j] != a[0][j]) ok_prop_b = 0;
                for (int i = 1; i < r; ++i)
                    if (b[i][j] - b[i - 1][j] != a[i][j]) ok_prop_b = 0;
            }
            check(ok_prop_b, "property B: increments equal A, B grows by rows", r, c);

            {
                int j, want_j, want_s;
                int got = variant_result(b, r, c, &j);
                want_j = ref_answer(r, c, &want_s);
                check(j == want_j && got == want_s,
                      "variant_result equals reference", r, c);
            }

            {
                int rs[CAP_ROWS], cs[CAP_COLS], ok_s = 1;
                row_sums(a, r, c, rs);
                col_sums(a, r, c, cs);
                for (int i = 0; i < r; ++i) {
                    int s = 0;
                    for (int j = 0; j < c; ++j) s += ref_a(i, j);
                    if (rs[i] != s) ok_s = 0;
                }
                for (int j = 0; j < c; ++j)
                    if (cs[j] != ref_b(r - 1, j)) ok_s = 0;
                check(ok_s, "row and column sums equal reference", r, c);
            }

            {
                int mv, mi, mj, rv = ref_a(0, 0), ri = 0, rj = 0;
                for (int i = 0; i < r; ++i)
                    for (int j = 0; j < c; ++j)
                        if (ref_a(i, j) > rv) { rv = ref_a(i, j); ri = i; rj = j; }
                find_max(a, r, c, &mv, &mi, &mj);
                check(mv == rv && mi == ri && mj == rj,
                      "find_max returns first maximum", r, c);
            }

            if (r == c) {
                int sm, sa, rm = 0, ra = 0;
                for (int i = 0; i < r; ++i) {
                    rm += ref_a(i, i);
                    ra += ref_a(i, r - 1 - i);
                }
                diag_sums(a, r, &sm, &sa);
                check(sm == rm && sa == ra, "diagonal sums equal reference", r, c);
            }
        }
    }
}

/* ---------- 4. Mutation check: the old faulty version must be caught ---------- */

static void test_old_bug_is_detected(void)
{
    Matrix a, b;
    int j_old, j_new, want_s;

    fill_a(a, 5, 5);
    build_b(a, 5, 5, b);
    old_variant_result(b, 5, 5, &j_old);
    variant_result(b, 5, 5, &j_new);
    check(j_old != ref_answer(5, 5, &want_s),
          "old variant_result is wrong on 5x5 (test can see the bug)", 5, 5);
    check(j_new == ref_answer(5, 5, &want_s),
          "current variant_result is right on 5x5", 5, 5);
}

int main(void)
{
    test_validate_sizes();
    test_build_b_rejects_bad_sizes();
    test_fixed_cases();
    test_all_sizes();
    test_old_bug_is_detected();

    printf("Checks: %d, failed: %d\n", g_total, g_failed);
    printf(g_failed == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
    return g_failed == 0 ? 0 : 1;
}