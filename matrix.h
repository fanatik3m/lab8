#ifndef MATRIX_H
#define MATRIX_H

#define CAP_ROWS 10
#define CAP_COLS 10

#define OK         0
#define ERR_RANGE -1
#define ERR_INPUT -2

typedef int Matrix[CAP_ROWS][CAP_COLS];

int  validate_sizes(int r, int c);
int  read_size(const char *prompt, int *out);

void fill_a(Matrix a, int r, int c);
void row_sums(const Matrix a, int r, int c, int sums[]);
void col_sums(const Matrix a, int r, int c, int sums[]);
void find_max(const Matrix a, int r, int c,
              int *val, int *ri, int *cj);
void diag_sums(const Matrix a, int n, int *main_s, int *anti_s);

int  build_b(const Matrix a, int r, int c, Matrix b);
int  variant_result(const Matrix b, int r, int c, int *col_index);

void print_matrix(const char *name, const Matrix m, int rows, int cols);

#endif