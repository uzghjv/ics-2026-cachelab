/*
 * mul.c - Matrix multiply C = A * B
 *
 * Each multiply function must have a prototype of the form:
 * void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);
 *
 * A multiply function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);

/*
 * mul_submit - This is the solution multiply function that you will be
 *     graded on for Part C of the assignment. Do not change the
 *     description string "Multiply submission", as the driver searches
 *     for that string to identify the multiply function to be graded.
 *     C starts out holding garbage, so every element of C must be written.
 */
char mul_submit_desc[] = "Multiply submission";
void mul_submit(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, ii, kk;
    int av;
    int a0, a1, a2, a3, a4, a5, a6, a7;

    /*
     * Three-dimensional 8x8 tiling.  A row of the current C tile is
     * accumulated in eight registers over one k tile and then written
     * back.  The k tile keeps every B tile inside one group of sets, so
     * the rows of B do not evict each other on a direct-mapped cache.
     */
    for (i = 0; i < N; i += 8) {
        for (k = 0; k < M; k += 8) {
            for (j = 0; j < N; j += 8) {
                for (ii = i; ii < i + 8 && ii < N; ii++) {
                    a0 = a1 = a2 = a3 = a4 = a5 = a6 = a7 = 0;
                    for (kk = k; kk < k + 8 && kk < M; kk++) {
                        av = A[ii][kk];
                        a0 += av * B[kk][j];
                        if (j + 1 < N) a1 += av * B[kk][j + 1];
                        if (j + 2 < N) a2 += av * B[kk][j + 2];
                        if (j + 3 < N) a3 += av * B[kk][j + 3];
                        if (j + 4 < N) a4 += av * B[kk][j + 4];
                        if (j + 5 < N) a5 += av * B[kk][j + 5];
                        if (j + 6 < N) a6 += av * B[kk][j + 6];
                        if (j + 7 < N) a7 += av * B[kk][j + 7];
                    }
                    if (k == 0) {
                        C[ii][j] = a0;
                        if (j + 1 < N) C[ii][j + 1] = a1;
                        if (j + 2 < N) C[ii][j + 2] = a2;
                        if (j + 3 < N) C[ii][j + 3] = a3;
                        if (j + 4 < N) C[ii][j + 4] = a4;
                        if (j + 5 < N) C[ii][j + 5] = a5;
                        if (j + 6 < N) C[ii][j + 6] = a6;
                        if (j + 7 < N) C[ii][j + 7] = a7;
                    } else {
                        C[ii][j] += a0;
                        if (j + 1 < N) C[ii][j + 1] += a1;
                        if (j + 2 < N) C[ii][j + 2] += a2;
                        if (j + 3 < N) C[ii][j + 3] += a3;
                        if (j + 4 < N) C[ii][j + 4] += a4;
                        if (j + 5 < N) C[ii][j + 5] += a5;
                        if (j + 6 < N) C[ii][j + 6] += a6;
                        if (j + 7 < N) C[ii][j + 7] += a7;
                    }
                }
            }
        }
    }
}

/*
 * mul - A simple baseline multiply function, not optimized for the cache.
 */
char mul_desc[] = "Simple i-j-k multiply";
void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            tmp = 0;
            for (k = 0; k < M; k++)
                tmp += A[i][k] * B[k][j];
            C[i][j] = tmp;
        }
    }
}

/*
 * registerFunctions - This function registers your multiply functions
 *     with the driver. At runtime, the driver will evaluate each of the
 *     registered functions and summarize their performance. This is a
 *     handy way to experiment with different multiply strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerMulFunction(mul_submit, mul_submit_desc);
}

/*
 * is_mul - This helper function checks if C is the product of A and B.
 *     You can check the correctness of your multiply by calling it
 *     before returning from the multiply function.
 */
int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, num;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            num = 0;
            for (k = 0; k < M; k++)
                num += A[i][k] * B[k][j];
            if (num != C[i][j])
                return 0;
        }
    }
    return 1;
}
