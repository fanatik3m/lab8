#include <stdio.h>
#include "matrix.h"

int main(void)
{
    Matrix a, b;
    int r, c;

    if (read_size("Rows r (1..10): ", &r) != OK ||
        read_size("Cols c (1..10): ", &c) != OK) {
        fprintf(stderr, "Error: invalid numeric input\n");
        return 1;
    }
    if (validate_sizes(r, c) != OK) {
        fprintf(stderr, "Error: sizes must be in 1..10\n");
        return 1;
    }

    fill_a(a, r, c);

    int row_s[CAP_ROWS] = {0};
    int col_s[CAP_COLS] = {0};
    row_sums(a, r, c, row_s);
    col_sums(a, r, c, col_s);

    int max_val, max_i, max_j;
    find_max(a, r, c, &max_val, &max_i, &max_j);

    print_matrix("A", a, r, c);

    printf("Row sums:");
    for (int i = 0; i < r; ++i) printf(" %d", row_s[i]);
    printf("\n");

    printf("Col sums:");
    for (int j = 0; j < c; ++j) printf(" %d", col_s[j]);
    printf("\n");

    printf("Max: %d at (%d, %d)\n", max_val, max_i, max_j);

    if (r == c) {
        int sm, sa;
        diag_sums(a, r, &sm, &sa);
        printf("Main diagonal sum: %d\n", sm);
        printf("Anti diagonal sum: %d\n", sa);
    } else {
        printf("Matrix is not square; diagonals not computed\n");
    }

    if (build_b(a, r, c, b) != OK) {
        fprintf(stderr, "Error: cannot build B (size out of range)\n");
        return 1;
    }
    print_matrix("B", b, r, c);

    int best_j = 0;
    int best_sum = variant_result(b, r, c, &best_j);
    printf("Column with max final sum in B: %d (sum = %d)\n",
           best_j, best_sum);

    return 0;
}
