#include <stdio.h>
#include "matrix.h"

/* What is counted:
   adds    - executed additions while building B;
   readsA  - reads of elements of A while building B;
   readsB  - reads of elements of B while looking for the answer column.   */

typedef struct {
    long adds;
    long readsA;
} build_ops_t;

/* Variant 1: the module's algorithm (build_b): column by column, running sum. */
static build_ops_t build_by_columns(Matrix a, int r, int c, Matrix b)
{
    build_ops_t ops = {0, 0};
    for (int j = 0; j < c; ++j) {
        int acc = 0;
        for (int i = 0; i < r; ++i) {
            acc += a[i][j];
            ++ops.adds;
            ++ops.readsA;
            b[i][j] = acc;
        }
    }
    return ops;
}

/* Variant 2: row by row, B[i][j] = B[i-1][j] + A[i][j] (row 0 is copied). */
static build_ops_t build_by_rows(Matrix a, int r, int c, Matrix b)
{
    build_ops_t ops = {0, 0};
    for (int i = 0; i < r; ++i) {
        for (int j = 0; j < c; ++j) {
            ++ops.readsA;
            if (i == 0) {
                b[i][j] = a[i][j];
            } else {
                b[i][j] = b[i - 1][j] + a[i][j];
                ++ops.adds;
            }
        }
    }
    return ops;
}

/* Variant 3 (unfavourable): every cell sums A[0..i][j] from scratch. */
static build_ops_t build_naive(Matrix a, int r, int c, Matrix b)
{
    build_ops_t ops = {0, 0};
    for (int i = 0; i < r; ++i) {
        for (int j = 0; j < c; ++j) {
            int s = 0;
            for (int k = 0; k <= i; ++k) {
                s += a[k][j];
                ++ops.adds;
                ++ops.readsA;
            }
            b[i][j] = s;
        }
    }
    return ops;
}

/* Answer column: whole column (first version) or only its last cell (current). */
static long find_by_whole_column(Matrix b, int r, int c, int *col)
{
    long reads = 0;
    int best_j = 0, best_s = 0;
    for (int j = 0; j < c; ++j) {
        int s = 0;
        for (int i = 0; i < r; ++i) {
            s += b[i][j];
            ++reads;
        }
        if (j == 0 || s > best_s) {
            best_s = s;
            best_j = j;
        }
    }
    *col = best_j;
    return reads;
}

static long find_by_last_row(Matrix b, int r, int c, int *col)
{
    long reads = 0;
    int best_j = 0, best_s = b[r - 1][0];
    ++reads;
    for (int j = 1; j < c; ++j) {
        ++reads;
        if (b[r - 1][j] > best_s) {
            best_s = b[r - 1][j];
            best_j = j;
        }
    }
    *col = best_j;
    return reads;
}

static int same_b(Matrix x, Matrix y, int r, int c)
{
    for (int i = 0; i < r; ++i)
        for (int j = 0; j < c; ++j)
            if (x[i][j] != y[i][j])
                return 0;
    return 1;
}

int main(void)
{
    const int sizes[3][2] = { {3, 4}, {5, 5}, {10, 10} };

    printf("Building B: operations\n");
    printf("%-7s | %-23s | %-23s | %-23s | %s\n",
           "size", "by columns (module)", "by rows", "naive per cell", "B equal");
    printf("%-7s | %-11s %-11s | %-11s %-11s | %-11s %-11s |\n",
           "", "adds", "readsA", "adds", "readsA", "adds", "readsA");

    for (int k = 0; k < 3; ++k) {
        int r = sizes[k][0], c = sizes[k][1];
        Matrix a, b0, b1, b2, b3;
        char label[16];

        fill_a(a, r, c);
        build_b(a, r, c, b0);                      /* module, for cross-check */
        build_ops_t o1 = build_by_columns(a, r, c, b1);
        build_ops_t o2 = build_by_rows(a, r, c, b2);
        build_ops_t o3 = build_naive(a, r, c, b3);

        snprintf(label, sizeof label, "%dx%d", r, c);
        printf("%-7s | %-11ld %-11ld | %-11ld %-11ld | %-11ld %-11ld | %s\n",
               label, o1.adds, o1.readsA, o2.adds, o2.readsA,
               o3.adds, o3.readsA,
               (same_b(b0, b1, r, c) && same_b(b0, b2, r, c) &&
                same_b(b0, b3, r, c)) ? "yes" : "NO");

        /* Counts must match the formulas r*c, (r-1)*c and c*r*(r+1)/2 */
        if (o1.adds != (long)r * c || o2.adds != (long)(r - 1) * c ||
            o3.adds != (long)c * r * (r + 1) / 2) {
            printf("Formula mismatch for %s\n", label);
            return 1;
        }
    }

    printf("\nSearching for the answer column: reads of B\n");
    printf("%-7s | %-24s | %-22s | %s\n",
           "size", "whole column (first)", "last row (current)", "same column");
    for (int k = 0; k < 3; ++k) {
        int r = sizes[k][0], c = sizes[k][1];
        Matrix a, b;
        int j_old, j_new;
        char label[16];

        fill_a(a, r, c);
        build_b(a, r, c, b);
        long reads_old = find_by_whole_column(b, r, c, &j_old);
        long reads_new = find_by_last_row(b, r, c, &j_new);

        snprintf(label, sizeof label, "%dx%d", r, c);
        printf("%-7s | %-24ld | %-22ld | old %d, new %d\n",
               label, reads_old, reads_new, j_old, j_new);
    }
    return 0;
}
