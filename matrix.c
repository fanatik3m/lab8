#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include "matrix.h"

int validate_sizes(int r, int c)
{
    if (r < 1 || r > CAP_ROWS) return ERR_RANGE;
    if (c < 1 || c > CAP_COLS) return ERR_RANGE;
    return OK;
}

int read_size(const char *prompt, int *out)
{
    char  buf[64];
    char *end;
    long  v;

    printf("%s", prompt);
    fflush(stdout);
    if (fgets(buf, sizeof buf, stdin) == NULL)
        return ERR_INPUT;

    v = strtol(buf, &end, 10);
    if (end == buf)
        return ERR_INPUT;
    while (*end == ' ' || *end == '\t' || *end == '\r')
        ++end;
    if (*end != '\n' && *end != '\0')
        return ERR_INPUT;
    if (v < INT_MIN || v > INT_MAX)
        return ERR_INPUT;

    *out = (int)v;
    return OK;
}

void fill_a(Matrix a, int r, int c)
{
    /* Variant 11 formula */
    for (int i = 0; i < r; ++i)
        for (int j = 0; j < c; ++j)
            a[i][j] = (2 * i + j) % 5 + 1;
}

void row_sums(const Matrix a, int r, int c, int sums[])
{
    for (int i = 0; i < r; ++i) {
        int s = 0;
        for (int j = 0; j < c; ++j)
            s += a[i][j];
        sums[i] = s;
    }
}

void col_sums(const Matrix a, int r, int c, int sums[])
{
    for (int j = 0; j < c; ++j) {
        int s = 0;
        for (int i = 0; i < r; ++i)
            s += a[i][j];
        sums[j] = s;
    }
}

void find_max(const Matrix a, int r, int c, int *val, int *ri, int *cj)
{
    /* Strict '>' keeps the first occurrence on ties
       (left-to-right, top-to-bottom order). */
    *val = a[0][0];
    *ri  = 0;
    *cj  = 0;
    for (int i = 0; i < r; ++i)
        for (int j = 0; j < c; ++j)
            if (a[i][j] > *val) {
                *val = a[i][j];
                *ri  = i;
                *cj  = j;
            }
}

void diag_sums(const Matrix a, int n, int *main_s, int *anti_s)
{
    /* For odd n the centre cell belongs to both sums, by design. */
    *main_s = 0;
    *anti_s = 0;
    for (int i = 0; i < n; ++i) {
        *main_s += a[i][i];
        *anti_s += a[i][n - 1 - i];
    }
}

int build_b(const Matrix a, int r, int c, Matrix b)
{
    /* Variant 11: B[i][j] is the accumulated sum of column j
       from the top down to row i, inclusive:
           B[i][j] = B[i-1][j] + A[i][j],  B[0][j] = A[0][j].
       B has the same size as A. A is read-only here. */
    if (validate_sizes(r, c) != OK)
        return ERR_RANGE;

    for (int j = 0; j < c; ++j) {
        int acc = 0;
        for (int i = 0; i < r; ++i) {
            acc += a[i][j];
            b[i][j] = acc;
        }
    }
    return OK;
}

int variant_result(const Matrix b, int r, int c, int *col_index)
{
    /* Variant 11: the final accumulated sum of column j is the
       bottom cell b[r-1][j]. Find the first column with the
       maximal final sum. Strict '>' keeps the first on ties
       (smaller index, per the lab tie rule). */
    int best_j = 0;
    int best_s = b[r - 1][0];

    for (int j = 1; j < c; ++j) {
        if (b[r - 1][j] > best_s) {
            best_s = b[r - 1][j];
            best_j = j;
        }
    }

    *col_index = best_j;
    return best_s;
}

void print_matrix(const char *name, const Matrix m, int rows, int cols)
{
    printf("Matrix %s (%dx%d):\n", name, rows, cols);
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < cols; ++j)
            printf("%4d", m[i][j]);
        printf("\n");
    }
}