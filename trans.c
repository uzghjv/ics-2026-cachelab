/*
 * trans.c - Matrix transpose B = A^T
 *
 * Each transpose function must have a prototype of the form:
 * void trans(int M, int N, int A[N][M], int B[M][N]);
 *
 * A transpose function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_transpose(int M, int N, int A[N][M], int B[M][N]);

/*
 * T_COPY_ROW - copy one full row of an 8x8 tile from A into one column of B.
 * The eight values are held in registers so the A block is read only once.
 */
#define T_COPY_ROW(R) do { \
    a0 = A[i + (R)][j];         a1 = A[i + (R)][j + 1]; \
    a2 = A[i + (R)][j + 2];     a3 = A[i + (R)][j + 3]; \
    a4 = A[i + (R)][j + 4];     a5 = A[i + (R)][j + 5]; \
    a6 = A[i + (R)][j + 6];     a7 = A[i + (R)][j + 7]; \
    B[j][i + (R)] = a0;         B[j + 1][i + (R)] = a1; \
    B[j + 2][i + (R)] = a2;     B[j + 3][i + (R)] = a3; \
    B[j + 4][i + (R)] = a4;     B[j + 5][i + (R)] = a5; \
    B[j + 6][i + (R)] = a6;     B[j + 7][i + (R)] = a7; \
} while (0)

/* The three phases of the 64x64 4x4 quadrant scheme, fully unrolled. */
#define T64_P1(R) do { \
    a0 = A[i + (R)][j];         a1 = A[i + (R)][j + 1]; \
    a2 = A[i + (R)][j + 2];     a3 = A[i + (R)][j + 3]; \
    a4 = A[i + (R)][j + 4];     a5 = A[i + (R)][j + 5]; \
    a6 = A[i + (R)][j + 6];     a7 = A[i + (R)][j + 7]; \
    B[j][i + (R)] = a0;         B[j + 1][i + (R)] = a1; \
    B[j + 2][i + (R)] = a2;     B[j + 3][i + (R)] = a3; \
    B[j][i + (R) + 4] = a4;     B[j + 1][i + (R) + 4] = a5; \
    B[j + 2][i + (R) + 4] = a6; B[j + 3][i + (R) + 4] = a7; \
} while (0)

#define T64_P2(K) do { \
    a0 = A[i + 4][j + (K)];     a1 = A[i + 5][j + (K)]; \
    a2 = A[i + 6][j + (K)];     a3 = A[i + 7][j + (K)]; \
    a4 = B[j + (K)][i + 4];     a5 = B[j + (K)][i + 5]; \
    a6 = B[j + (K)][i + 6];     a7 = B[j + (K)][i + 7]; \
    B[j + (K)][i + 4] = a0;     B[j + (K)][i + 5] = a1; \
    B[j + (K)][i + 6] = a2;     B[j + (K)][i + 7] = a3; \
    B[j + (K) + 4][i] = a4;     B[j + (K) + 4][i + 1] = a5; \
    B[j + (K) + 4][i + 2] = a6; B[j + (K) + 4][i + 3] = a7; \
} while (0)

#define T64_P3(K) do { \
    a0 = A[i + 4 + (K)][j + 4]; a1 = A[i + 4 + (K)][j + 5]; \
    a2 = A[i + 4 + (K)][j + 6]; a3 = A[i + 4 + (K)][j + 7]; \
    B[j + 4][i + 4 + (K)] = a0; B[j + 5][i + 4 + (K)] = a1; \
    B[j + 6][i + 4 + (K)] = a2; B[j + 7][i + 4 + (K)] = a3; \
} while (0)

/*
 * transpose_submit - This is the solution transpose function that you
 *     will be graded on for Part B of the assignment. Do not change
 *     the description string "Transpose submission", as the driver
 *     searches for that string to identify the transpose function to
 *     be graded.
 */
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, k, t;
    int a0, a1, a2, a3, a4, a5, a6, a7;

    if (M == 32 && N == 32) {
        for (i = 0; i < N; i += 8) {
            for (j = 0; j < M; j += 8) {
                T_COPY_ROW(0);
                T_COPY_ROW(1);
                T_COPY_ROW(2);
                T_COPY_ROW(3);
                T_COPY_ROW(4);
                T_COPY_ROW(5);
                T_COPY_ROW(6);
                T_COPY_ROW(7);
            }
        }
    } else if (M == 64 && N == 64) {
        for (i = 0; i < N; i += 8) {
            for (j = 0; j < M; j += 8) {
                T64_P1(0);
                T64_P1(1);
                T64_P1(2);
                T64_P1(3);

                T64_P2(0);
                T64_P2(1);
                T64_P2(2);
                T64_P2(3);

                T64_P3(0);
                T64_P3(1);
                T64_P3(2);
                T64_P3(3);
            }
        }
    } else {
        for (i = 0; i < N; i += 8) {
            for (j = 0; j < M; j += 8) {
                if (i + 8 <= N && j + 8 <= M) {
                    T_COPY_ROW(0);
                    T_COPY_ROW(1);
                    T_COPY_ROW(2);
                    T_COPY_ROW(3);
                    T_COPY_ROW(4);
                    T_COPY_ROW(5);
                    T_COPY_ROW(6);
                    T_COPY_ROW(7);
                } else {
                    for (k = i; k < i + 8 && k < N; k++) {
                        t = M - j;
                        if (t > 8)
                            t = 8;
                        a0 = t > 0 ? A[k][j] : 0;
                        a1 = t > 1 ? A[k][j + 1] : 0;
                        a2 = t > 2 ? A[k][j + 2] : 0;
                        a3 = t > 3 ? A[k][j + 3] : 0;
                        a4 = t > 4 ? A[k][j + 4] : 0;
                        a5 = t > 5 ? A[k][j + 5] : 0;
                        a6 = t > 6 ? A[k][j + 6] : 0;
                        a7 = t > 7 ? A[k][j + 7] : 0;
                        if (t > 0) B[j][k] = a0;
                        if (t > 1) B[j + 1][k] = a1;
                        if (t > 2) B[j + 2][k] = a2;
                        if (t > 3) B[j + 3][k] = a3;
                        if (t > 4) B[j + 4][k] = a4;
                        if (t > 5) B[j + 5][k] = a5;
                        if (t > 6) B[j + 6][k] = a6;
                        if (t > 7) B[j + 7][k] = a7;
                    }
                }
            }
        }
    }
}

#undef T_COPY_ROW
#undef T64_P1
#undef T64_P2
#undef T64_P3

/*
 * You can define additional transpose functions below. We've defined
 * a simple one below to help you get started.
 */

/*
 * trans - A simple baseline transpose function, not optimized for the cache.
 */
char trans_desc[] = "Simple row-wise scan transpose";
void trans(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; j++) {
            tmp = A[i][j];
            B[j][i] = tmp;
        }
    }

}

/*
 * registerFunctions - This function registers your transpose
 *     functions with the driver.  At runtime, the driver will
 *     evaluate each of the registered functions and summarize their
 *     performance. This is a handy way to experiment with different
 *     transpose strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerTransFunction(transpose_submit, transpose_submit_desc);

}

/*
 * is_transpose - This helper function checks if B is the transpose of
 *     A. You can check the correctness of your transpose by calling
 *     it before returning from the transpose function.
 */
int is_transpose(int M, int N, int A[N][M], int B[M][N])
{
    int i, j;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; ++j) {
            if (A[i][j] != B[j][i]) {
                return 0;
            }
        }
    }
    return 1;
}
