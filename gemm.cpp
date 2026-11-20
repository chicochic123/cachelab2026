/*
请注意，你的代码不能出现任何 int/short/char/float/double/auto 等局部变量/函数传参，我们仅允许使用 reg 定义的寄存器变量。
其中 reg 等价于一个 int。

你不能自己申请额外的内存，即不能使用 new/malloc，作为补偿我们传入了一段 buffer，大小为 BUFFER_SIZE = 64，你可以视情况使用。

我们的数组按照 A, B, C, buffer 的顺序在内存上连续紧密排列，且 &A = 0x30000000（这是模拟的设定，不是 A 的真实地址）

如果你需要以更自由的方式访问内存，你可以以相对 A 的方式访问，比如 A[100]，用 *(0x30000000) 是无法访问到的。

如果你有定义常量的需求（更严谨的说法是，你想定义的是汇编层面的立即数，不应该占用寄存器），请参考下面这种方式使用宏定义来完成。
*/

#include "cachelab.h"

#define m case0_m
#define n case0_n
#define p case0_p

// 我们用这个 2*2*2 的矩阵乘法来演示寄存器是怎么被分配的
void gemm_case0(ptr_reg A, ptr_reg B, ptr_reg C, ptr_reg buffer)
{
  for (reg i = 0; i < m; ++i)
  {
    for (reg j = 0; j < p; ++j)
    {
      reg tmpc = 0;
      for (reg k = 0; k < n; ++k)
      {
        reg tmpa = A[i * n + k];
        reg tmpb = B[k * p + j];
        tmpc += tmpa * tmpb;
      }
      C[i * p + j] = tmpc;
    }
  }
} 

#undef m
#undef n
#undef p

#define m case1_m
#define n case1_n
#define p case1_p

/*
void gemm_case1(ptr_reg A, ptr_reg B, ptr_reg C, ptr_reg buffer)
{
  /*
  // kij: 把常数挪出内层循环，减少 miss_cache
  // │ case1 │   OK   │       2262 │    12544 │   46474 │  1.7285 
  for (reg k = 0; k < n; ++k)
  {
    for (reg i = 0; i < m; ++i)
    {        
      reg tmpa = A[i * n + k];                
      for (reg j = 0; j < p; ++j)
      {                          
        reg tmpb = B[k * p + j]; 
        reg tmpc = tmpa * tmpb;
        reg tmpd = C[i * p + j];
        tmpd = tmpd + tmpc;
        C[i * p + j] = tmpd;
      } 
    } 
  }
  */

  // 寄存器分块，攒几个再统一写入，提高 cache 的复用率（之前读 4 次，现在读 1 次）
  /*
  // ijk 寄存器分块为 1*4
  // │ case1 │   OK   │       1264 │     5376 │   24336 │  3.3008 
  for (reg i = 0; i < m; ++i) {
    for (reg j = 0; j < p; j+=4) {
      reg c0 = 0;
      reg c1 = 0;
      reg c2 = 0;
      reg c3 = 0;

      for (reg k = 0; k < n; ++k) {
        // A 只读取一次
        reg a = A[i * n + k];

        reg b0 = B[k * p + j];
        reg b1 = B[k * p + j + 1];
        reg b2 = B[k * p + j + 2];
        reg b3 = B[k * p + j + 3];

        c0 += a * b0;
        c1 += a * b1;
        c2 += a * b2;
        c3 += a * b3;
      }
      C[i * p + j] = c0;
      C[i * p + j + 1] = c1;
      C[i * p + j + 2] = c2;
      C[i * p + j + 3] = c3;

    }
  }
  */

  /*
  // ijk 寄存器分块为 1*8
  //  case1 │   OK   │       1240 │     4864 │   23464 │  3.4235 │
  for (reg i = 0; i < m; ++i) {
    for (reg j = 0; j < p; j+=8) {
      reg c0 = 0;
      reg c1 = 0;
      reg c2 = 0;
      reg c3 = 0;
      reg c4 = 0;
      reg c5 = 0;
      reg c6 = 0;
      reg c7 = 0;

      for (reg k = 0; k < n; ++k) {
        // A 只读取一次
        reg a = A[i * n + k];

        reg b0 = B[k * p + j];
        reg b1 = B[k * p + j + 1];
        reg b2 = B[k * p + j + 2];
        reg b3 = B[k * p + j + 3];
        reg b4 = B[k * p + j + 4];
        reg b5 = B[k * p + j + 5];
        reg b6 = B[k * p + j + 6];
        reg b7 = B[k * p + j + 7];

        c0 += a * b0;
        c1 += a * b1;
        c2 += a * b2;
        c3 += a * b3;
        c4 += a * b4;
        c5 += a * b5;
        c6 += a * b6;
        c7 += a * b7;

      }
      C[i * p + j] = c0;
      C[i * p + j + 1] = c1;
      C[i * p + j + 2] = c2;
      C[i * p + j + 3] = c3;
      C[i * p + j + 4] = c4;
      C[i * p + j + 5] = c5;
      C[i * p + j + 6] = c6;
      C[i * p + j + 7] = c7;

    }
  }
    */

    /*
  // ijk 寄存器分块为 2*4
  // case1 │   OK   │        752 │     3328 │   14608 │  5.4989 │
  for (reg i = 0; i < m; i+=2) {
    for (reg j = 0; j < p; j+=4) {
      reg c0 = 0;
      reg c1 = 0;
      reg c2 = 0;
      reg c3 = 0;
      reg c4 = 0;
      reg c5 = 0;
      reg c6 = 0;
      reg c7 = 0;


      for (reg k = 0; k < n; ++k) {
        // A[i][k] 和 A[i+1][k] 只读取一次
        reg a0 = A[i * n + k];
        reg a1 = A[(i + 1) * n + k];

        reg b0 = B[k * p + j];
        reg b1 = B[k * p + j + 1];
        reg b2 = B[k * p + j + 2];
        reg b3 = B[k * p + j + 3];

        c0 += a0 * b0;
        c1 += a0 * b1;
        c2 += a0 * b2;
        c3 += a0 * b3;
        c4 += a1 * b0;
        c5 += a1 * b1;
        c6 += a1 * b2;
        c7 += a1 * b3;
      }

      C[i * p + j] = c0;
      C[i * p + j + 1] = c1;
      C[i * p + j + 2] = c2;
      C[i * p + j + 3] = c3;
      C[(i + 1) * p + j] = c4;
      C[(i + 1) * p + j + 1] = c5;
      C[(i + 1) * p + j + 2] = c6;
      C[(i + 1) * p + j + 3] = c7;

    }
  }
    */
  

  /*
  // ijk 寄存器分块为 4*4
  //  case1 │   OK   │        496 │     2304 │    9744 │  8.2438 
  for (reg i = 0; i < m; i+=4) {
    for (reg j = 0; j < p; j+=4) {
      reg c0 = 0;
      reg c1 = 0;
      reg c2 = 0;
      reg c3 = 0;
      reg c4 = 0;
      reg c5 = 0;
      reg c6 = 0;
      reg c7 = 0;
      reg c8 = 0;
      reg c9 = 0;
      reg c10 = 0;
      reg c11 = 0;
      reg c12 = 0;
      reg c13 = 0;
      reg c14 = 0;
      reg c15 = 0;


      for (reg k = 0; k < n; ++k) {
        // A[i][k] 和 A[i+1][k] 只读取一次
        reg a0 = A[i * n + k];
        reg a1 = A[(i + 1) * n + k];
        reg a2 = A[(i + 2) * n + k];
        reg a3 = A[(i + 3) * n + k];

        reg b0 = B[k * p + j];
        reg b1 = B[k * p + j + 1];
        reg b2 = B[k * p + j + 2];
        reg b3 = B[k * p + j + 3];

        c0 += a0 * b0;
        c1 += a0 * b1;
        c2 += a0 * b2;
        c3 += a0 * b3;
        c4 += a1 * b0;
        c5 += a1 * b1;
        c6 += a1 * b2;
        c7 += a1 * b3;
        c8 += a2 * b0;
        c9 += a2 * b1;
        c10 += a2 * b2;
        c11 += a2 * b3;
        c12 += a3 * b0;
        c13 += a3 * b1;
        c14 += a3 * b2;
        c15 += a3 * b3;
      }

      C[i * p + j] = c0;
      C[i * p + j + 1] = c1;
      C[i * p + j + 2] = c2;
      C[i * p + j + 3] = c3;
      C[(i + 1) * p + j] = c4;
      C[(i + 1) * p + j + 1] = c5;
      C[(i + 1) * p + j + 2] = c6;
      C[(i + 1) * p + j + 3] = c7;
      C[(i + 2) * p + j] = c8;
      C[(i + 2) * p + j + 1] = c9;
      C[(i + 2) * p + j + 2] = c10;
      C[(i + 2) * p + j + 3] = c11;
      C[(i + 3) * p + j] = c12;
      C[(i + 3) * p + j + 1] = c13;
      C[(i + 3) * p + j + 2] = c14;
      C[(i + 3) * p + j + 3] = c15;

    }
  }
    

    /*
  // ijk 寄存器分块为 2*8
  //   case1 │   OK   │        728 │     2816 │   13736 │  5.8480 │
  for (reg i = 0; i < m; i+=2) {
    for (reg j = 0; j < p; j+=8) {
      reg c0 = 0;
      reg c1 = 0;
      reg c2 = 0;
      reg c3 = 0;
      reg c4 = 0;
      reg c5 = 0;
      reg c6 = 0;
      reg c7 = 0;
      reg c8 = 0;
      reg c9 = 0;
      reg c10 = 0;
      reg c11 = 0;
      reg c12 = 0;
      reg c13 = 0;
      reg c14 = 0;
      reg c15 = 0;


      for (reg k = 0; k < n; ++k) {
        // A[i][k] 和 A[i+1][k] 只读取一次
        reg a0 = A[i * n + k];
        reg a1 = A[(i + 1) * n + k];

        reg b0 = B[k * p + j];
        reg b1 = B[k * p + j + 1];
        reg b2 = B[k * p + j + 2];
        reg b3 = B[k * p + j + 3];
        reg b4 = B[k * p + j + 4];
        reg b5 = B[k * p + j + 5];
        reg b6 = B[k * p + j + 6];
        reg b7 = B[k * p + j + 7];

        c0 += a0 * b0;
        c1 += a0 * b1;
        c2 += a0 * b2;
        c3 += a0 * b3;
        c4 += a0 * b4;
        c5 += a0 * b5;
        c6 += a0 * b6;
        c7 += a0 * b7;
        c8 += a1 * b0;
        c9 += a1 * b1;
        c10 += a1 * b2;
        c11 += a1 * b3;
        c12 += a1 * b4;
        c13 += a1 * b5;
        c14 += a1 * b6;
        c15 += a1 * b7;
      }

      C[i * p + j] = c0;
      C[i * p + j + 1] = c1;
      C[i * p + j + 2] = c2;
      C[i * p + j + 3] = c3;
      C[i * p + j + 4] = c4;
      C[i * p + j + 5] = c5;
      C[i * p + j + 6] = c6;
      C[i * p + j + 7] = c7;
      C[(i + 1) * p + j] = c8;
      C[(i + 1) * p + j + 1] = c9;
      C[(i + 1) * p + j + 2] = c10;
      C[(i + 1) * p + j + 3] = c11;
      C[(i + 1) * p + j + 4] = c12;
      C[(i + 1) * p + j + 5] = c13;
      C[(i + 1) * p + j + 6] = c14;
      C[(i + 1) * p + j + 7] = c15;

    }
  }
    */
    /*
}
    */

void gemm_case1(ptr_reg A, ptr_reg B, ptr_reg C, ptr_reg buffer)
{
  // 前 12 行：6 x 4 分块
  for (reg i = 0; i < 12; i += 6) {
    for (reg j = 0; j < 16; j += 4) {
      reg c0 = 0, c1 = 0, c2 = 0, c3 = 0;
      reg c4 = 0, c5 = 0, c6 = 0, c7 = 0;
      reg c8 = 0, c9 = 0, c10 = 0, c11 = 0;
      reg c12 = 0, c13 = 0, c14 = 0, c15 = 0;
      reg c16 = 0, c17 = 0, c18 = 0, c19 = 0;
      reg c20 = 0, c21 = 0, c22 = 0, c23 = 0;

      for (reg k = 0; k < 16; ++k) {
        reg b0 = B[k * 16 + j];
        reg b1 = B[k * 16 + j + 1];
        reg b2 = B[k * 16 + j + 2];
        reg b3 = B[k * 16 + j + 3];

        {
          reg a = A[i * 16 + k];
          c0 += a * b0;
          c1 += a * b1;
          c2 += a * b2;
          c3 += a * b3;
        }

        {
          reg a = A[(i + 1) * 16 + k];
          c4 += a * b0;
          c5 += a * b1;
          c6 += a * b2;
          c7 += a * b3;
        }

        {
          reg a = A[(i + 2) * 16 + k];
          c8 += a * b0;
          c9 += a * b1;
          c10 += a * b2;
          c11 += a * b3;
        }

        {
          reg a = A[(i + 3) * 16 + k];
          c12 += a * b0;
          c13 += a * b1;
          c14 += a * b2;
          c15 += a * b3;
        }

        {
          reg a = A[(i + 4) * 16 + k];
          c16 += a * b0;
          c17 += a * b1;
          c18 += a * b2;
          c19 += a * b3;
        }

        {
          reg a = A[(i + 5) * 16 + k];
          c20 += a * b0;
          c21 += a * b1;
          c22 += a * b2;
          c23 += a * b3;
        }
      }

      C[i * 16 + j] = c0;
      C[i * 16 + j + 1] = c1;
      C[i * 16 + j + 2] = c2;
      C[i * 16 + j + 3] = c3;

      C[(i + 1) * 16 + j] = c4;
      C[(i + 1) * 16 + j + 1] = c5;
      C[(i + 1) * 16 + j + 2] = c6;
      C[(i + 1) * 16 + j + 3] = c7;

      C[(i + 2) * 16 + j] = c8;
      C[(i + 2) * 16 + j + 1] = c9;
      C[(i + 2) * 16 + j + 2] = c10;
      C[(i + 2) * 16 + j + 3] = c11;

      C[(i + 3) * 16 + j] = c12;
      C[(i + 3) * 16 + j + 1] = c13;
      C[(i + 3) * 16 + j + 2] = c14;
      C[(i + 3) * 16 + j + 3] = c15;

      C[(i + 4) * 16 + j] = c16;
      C[(i + 4) * 16 + j + 1] = c17;
      C[(i + 4) * 16 + j + 2] = c18;
      C[(i + 4) * 16 + j + 3] = c19;

      C[(i + 5) * 16 + j] = c20;
      C[(i + 5) * 16 + j + 1] = c21;
      C[(i + 5) * 16 + j + 2] = c22;
      C[(i + 5) * 16 + j + 3] = c23;
    }
  }

  // 最后 4 行：4 x 4 分块
  for (reg i = 12; i < 16; i += 4) {
    for (reg j = 0; j < 16; j += 4) {
      reg c0 = 0, c1 = 0, c2 = 0, c3 = 0;
      reg c4 = 0, c5 = 0, c6 = 0, c7 = 0;
      reg c8 = 0, c9 = 0, c10 = 0, c11 = 0;
      reg c12 = 0, c13 = 0, c14 = 0, c15 = 0;

      for (reg k = 0; k < 16; ++k) {
        reg b0 = B[k * 16 + j];
        reg b1 = B[k * 16 + j + 1];
        reg b2 = B[k * 16 + j + 2];
        reg b3 = B[k * 16 + j + 3];

        {
          reg a = A[i * 16 + k];
          c0 += a * b0;
          c1 += a * b1;
          c2 += a * b2;
          c3 += a * b3;
        }

        {
          reg a = A[(i + 1) * 16 + k];
          c4 += a * b0;
          c5 += a * b1;
          c6 += a * b2;
          c7 += a * b3;
        }

        {
          reg a = A[(i + 2) * 16 + k];
          c8 += a * b0;
          c9 += a * b1;
          c10 += a * b2;
          c11 += a * b3;
        }

        {
          reg a = A[(i + 3) * 16 + k];
          c12 += a * b0;
          c13 += a * b1;
          c14 += a * b2;
          c15 += a * b3;
        }
      }

      C[i * 16 + j] = c0;
      C[i * 16 + j + 1] = c1;
      C[i * 16 + j + 2] = c2;
      C[i * 16 + j + 3] = c3;

      C[(i + 1) * 16 + j] = c4;
      C[(i + 1) * 16 + j + 1] = c5;
      C[(i + 1) * 16 + j + 2] = c6;
      C[(i + 1) * 16 + j + 3] = c7;

      C[(i + 2) * 16 + j] = c8;
      C[(i + 2) * 16 + j + 1] = c9;
      C[(i + 2) * 16 + j + 2] = c10;
      C[(i + 2) * 16 + j + 3] = c11;

      C[(i + 3) * 16 + j] = c12;
      C[(i + 3) * 16 + j + 1] = c13;
      C[(i + 3) * 16 + j + 2] = c14;
      C[(i + 3) * 16 + j + 3] = c15;
    }
  }
}


#undef m
#undef n
#undef p

#define m case2_m
#define n case2_n
#define p case2_p

void gemm_case2(ptr_reg A, ptr_reg B, ptr_reg C, ptr_reg buffer)
{
  for (reg i = 0; i < m; i+=4) {
    for (reg j = 0; j < p; j+=4) {
      reg c0 = 0;
      reg c1 = 0;
      reg c2 = 0;
      reg c3 = 0;
      reg c4 = 0;
      reg c5 = 0;
      reg c6 = 0;
      reg c7 = 0;
      reg c8 = 0;
      reg c9 = 0;
      reg c10 = 0;
      reg c11 = 0;
      reg c12 = 0;
      reg c13 = 0;
      reg c14 = 0;
      reg c15 = 0;


      for (reg k = 0; k < n; ++k) {
        // A[i][k] 和 A[i+1][k] 只读取一次
        reg a0 = A[i * n + k];
        reg a1 = A[(i + 1) * n + k];
        reg a2 = A[(i + 2) * n + k];
        reg a3 = A[(i + 3) * n + k];

        reg b0 = B[k * p + j];
        reg b1 = B[k * p + j + 1];
        reg b2 = B[k * p + j + 2];
        reg b3 = B[k * p + j + 3];

        c0 += a0 * b0;
        c1 += a0 * b1;
        c2 += a0 * b2;
        c3 += a0 * b3;
        c4 += a1 * b0;
        c5 += a1 * b1;
        c6 += a1 * b2;
        c7 += a1 * b3;
        c8 += a2 * b0;
        c9 += a2 * b1;
        c10 += a2 * b2;
        c11 += a2 * b3;
        c12 += a3 * b0;
        c13 += a3 * b1;
        c14 += a3 * b2;
        c15 += a3 * b3;
      }

      C[i * p + j] = c0;
      C[i * p + j + 1] = c1;
      C[i * p + j + 2] = c2;
      C[i * p + j + 3] = c3;
      C[(i + 1) * p + j] = c4;
      C[(i + 1) * p + j + 1] = c5;
      C[(i + 1) * p + j + 2] = c6;
      C[(i + 1) * p + j + 3] = c7;
      C[(i + 2) * p + j] = c8;
      C[(i + 2) * p + j + 1] = c9;
      C[(i + 2) * p + j + 2] = c10;
      C[(i + 2) * p + j + 3] = c11;
      C[(i + 3) * p + j] = c12;
      C[(i + 3) * p + j + 1] = c13;
      C[(i + 3) * p + j + 2] = c14;
      C[(i + 3) * p + j + 3] = c15;

    }
  }


}

#undef m
#undef n
#undef p

#define m case3_m
#define n case3_n
#define p case3_p

/*
void gemm_case3(ptr_reg A, ptr_reg B, ptr_reg C, ptr_reg buffer)
{
*/
  // m = 27, n = 41, p = 27
  // 不能被 4 整除，不能直接复用之前的 4 * 4 分块

  /*
  // 对 24 * 24 采用 4 * 4，边界元素采用 3 * 3 分块
  //  case3 │   OK   │       6335 │    16719 │  111744 │  5.4906

  for (reg i = 0; i + 3 < m; i+=4) {
    for (reg j = 0; j + 3 < p; j+=4) {
      reg c0 = 0;
      reg c1 = 0;
      reg c2 = 0;
      reg c3 = 0;
      reg c4 = 0;
      reg c5 = 0;
      reg c6 = 0;
      reg c7 = 0;
      reg c8 = 0;
      reg c9 = 0;
      reg c10 = 0;
      reg c11 = 0;
      reg c12 = 0;
      reg c13 = 0;
      reg c14 = 0;
      reg c15 = 0;


      for (reg k = 0; k < n; ++k) {
        // A[i][k] 和 A[i+1][k] 只读取一次
        reg a0 = A[i * n + k];
        reg a1 = A[(i + 1) * n + k];
        reg a2 = A[(i + 2) * n + k];
        reg a3 = A[(i + 3) * n + k];

        reg b0 = B[k * p + j];
        reg b1 = B[k * p + j + 1];
        reg b2 = B[k * p + j + 2];
        reg b3 = B[k * p + j + 3];

        c0 += a0 * b0;
        c1 += a0 * b1;
        c2 += a0 * b2;
        c3 += a0 * b3;
        c4 += a1 * b0;
        c5 += a1 * b1;
        c6 += a1 * b2;
        c7 += a1 * b3;
        c8 += a2 * b0;
        c9 += a2 * b1;
        c10 += a2 * b2;
        c11 += a2 * b3;
        c12 += a3 * b0;
        c13 += a3 * b1;
        c14 += a3 * b2;
        c15 += a3 * b3;
      }

      C[i * p + j] = c0;
      C[i * p + j + 1] = c1;
      C[i * p + j + 2] = c2;
      C[i * p + j + 3] = c3;
      C[(i + 1) * p + j] = c4;
      C[(i + 1) * p + j + 1] = c5;
      C[(i + 1) * p + j + 2] = c6;
      C[(i + 1) * p + j + 3] = c7;
      C[(i + 2) * p + j] = c8;
      C[(i + 2) * p + j + 1] = c9;
      C[(i + 2) * p + j + 2] = c10;
      C[(i + 2) * p + j + 3] = c11;
      C[(i + 3) * p + j] = c12;
      C[(i + 3) * p + j + 1] = c13;
      C[(i + 3) * p + j + 2] = c14;
      C[(i + 3) * p + j + 3] = c15;

    }
  }

  // 右侧 24*3
  for (reg i = 0; i < m - 3; i+=3) {
    for (reg j = p - 3; j < p; j+=3) {
      reg c0 = 0;
      reg c1 = 0;
      reg c2 = 0;
      reg c3 = 0;
      reg c4 = 0;
      reg c5 = 0;
      reg c6 = 0;
      reg c7 = 0;
      reg c8 = 0;
      reg c9 = 0;

      for (reg k = 0; k < n; ++k) {

        reg a0 = A[i * n + k];
        reg a1 = A[(i + 1) * n + k];
        reg a2 = A[(i + 2) * n + k];

        reg b0 = B[k * p + j];
        reg b1 = B[k * p + j + 1];
        reg b2 = B[k * p + j + 2];

        c0 += a0 * b0;
        c1 += a0 * b1;
        c2 += a0 * b2;
        c3 += a1 * b0;
        c4 += a1 * b1;
        c5 += a1 * b2;
        c6 += a2 * b0;
        c7 += a2 * b1;
        c8 += a2 * b2;
        
      }

      C[i * p + j] = c0;
      C[i * p + j + 1] = c1;
      C[i * p + j + 2] = c2;
      C[(i + 1) * p + j] = c3;
      C[(i + 1) * p + j + 1] = c4;
      C[(i + 1) * p + j + 2] = c5;
      C[(i + 2) * p + j] = c6;
      C[(i + 2) * p + j + 1] = c7;
      C[(i + 2) * p + j + 2] = c8;
      
    }
  }

  // 右侧 3*27
  for (reg i = m - 3; i < m; i+=3) {
    for (reg j = 0; j < p; j+=3) {
      reg c0 = 0;
      reg c1 = 0;
      reg c2 = 0;
      reg c3 = 0;
      reg c4 = 0;
      reg c5 = 0;
      reg c6 = 0;
      reg c7 = 0;
      reg c8 = 0;
      reg c9 = 0;

      for (reg k = 0; k < n; ++k) {

        reg a0 = A[i * n + k];
        reg a1 = A[(i + 1) * n + k];
        reg a2 = A[(i + 2) * n + k];

        reg b0 = B[k * p + j];
        reg b1 = B[k * p + j + 1];
        reg b2 = B[k * p + j + 2];

        c0 += a0 * b0;
        c1 += a0 * b1;
        c2 += a0 * b2;
        c3 += a1 * b0;
        c4 += a1 * b1;
        c5 += a1 * b2;
        c6 += a2 * b0;
        c7 += a2 * b1;
        c8 += a2 * b2;
        
      }

      C[i * p + j] = c0;
      C[i * p + j + 1] = c1;
      C[i * p + j + 2] = c2;
      C[(i + 1) * p + j] = c3;
      C[(i + 1) * p + j + 1] = c4;
      C[(i + 1) * p + j + 2] = c5;
      C[(i + 2) * p + j] = c6;
      C[(i + 2) * p + j + 1] = c7;
      C[(i + 2) * p + j + 2] = c8;
      
    }
  }
    */
  /*
  // 27 * 24 3*6 最后 3 列 3 * 3
  // │ case3 │   OK   │       5877 │    16227 │  104382 │  5.8779

  // 27 * 24
  for (reg i = 0; i < 27; i+=3) {
    for (reg j = 0; j < 24; j+=6) {
      reg c0 = 0;
      reg c1 = 0;
      reg c2 = 0;
      reg c3 = 0;
      reg c4 = 0;
      reg c5 = 0;
      reg c6 = 0;
      reg c7 = 0;
      reg c8 = 0;
      reg c9 = 0;
      reg c10 = 0;
      reg c11 = 0;
      reg c12 = 0;
      reg c13 = 0;
      reg c14 = 0;
      reg c15 = 0;
      reg c16 = 0;
      reg c17 = 0;


      for (reg k = 0; k < n; ++k) {

        reg a0 = A[i * n + k];
        reg a1 = A[(i + 1) * n + k];
        reg a2 = A[(i + 2) * n + k];

        reg b0 = B[k * p + j];
        reg b1 = B[k * p + j + 1];
        reg b2 = B[k * p + j + 2];
        reg b3 = B[k * p + j + 3];
        reg b4 = B[k * p + j + 4];
        reg b5 = B[k * p + j + 5];

        c0 += a0 * b0;
        c1 += a0 * b1;
        c2 += a0 * b2;
        c3 += a0 * b3;
        c4 += a0 * b4;
        c5 += a0 * b5;
        c6 += a1 * b0;
        c7 += a1 * b1;
        c8 += a1 * b2;
        c9 += a1 * b3;
        c10 += a1 * b4;
        c11 += a1 * b5;
        c12 += a2 * b0;
        c13 += a2 * b1;
        c14 += a2 * b2;
        c15 += a2 * b3;
        c16 += a2 * b4;
        c17 += a2 * b5;

      }

      C[i * p + j] = c0;
      C[i * p + j + 1] = c1;
      C[i * p + j + 2] = c2;
      C[i * p + j + 3] = c3;
      C[i * p + j + 4] = c4;
      C[i * p + j + 5] = c5;
      C[(i + 1) * p + j] = c6;
      C[(i + 1) * p + j + 1] = c7;
      C[(i + 1) * p + j + 2] = c8;
      C[(i + 1) * p + j + 3] = c9;
      C[(i + 1) * p + j + 4] = c10;
      C[(i + 1) * p + j + 5] = c11;
      C[(i + 2) * p + j] = c12;
      C[(i + 2) * p + j + 1] = c13;
      C[(i + 2) * p + j + 2] = c14;
      C[(i + 2) * p + j + 3] = c15;
      C[(i + 2) * p + j + 4] = c16;
      C[(i + 2) * p + j + 5] = c17;

    }
  }

  // 最后三列
  for (reg i = 0; i < 27; i+=3) {
    for (reg j = 24; j < 27; j+=3) {
      reg c0 = 0;
      reg c1 = 0;
      reg c2 = 0;
      reg c3 = 0;
      reg c4 = 0;
      reg c5 = 0;
      reg c6 = 0;
      reg c7 = 0;
      reg c8 = 0;
      reg c9 = 0;

      for (reg k = 0; k < n; ++k) {

        reg a0 = A[i * n + k];
        reg a1 = A[(i + 1) * n + k];
        reg a2 = A[(i + 2) * n + k];

        reg b0 = B[k * p + j];
        reg b1 = B[k * p + j + 1];
        reg b2 = B[k * p + j + 2];

        c0 += a0 * b0;
        c1 += a0 * b1;
        c2 += a0 * b2;
        c3 += a1 * b0;
        c4 += a1 * b1;
        c5 += a1 * b2;
        c6 += a2 * b0;
        c7 += a2 * b1;
        c8 += a2 * b2;
        
      }

      C[i * p + j] = c0;
      C[i * p + j + 1] = c1;
      C[i * p + j + 2] = c2;
      C[(i + 1) * p + j] = c3;
      C[(i + 1) * p + j + 1] = c4;
      C[(i + 1) * p + j + 2] = c5;
      C[(i + 2) * p + j] = c6;
      C[(i + 2) * p + j + 1] = c7;
      C[(i + 2) * p + j + 2] = c8;
      
    }
  }
    */

  // 引入 buffer：27 * 4 不是 16 的整数倍
  // b的不同行的起始地址会相对于 cache block 边界不断错位
  // 但是增加padding也有开销

  /*
  // 先实现 B 的 packing, 把 B 搬运到 buffer 里，再从 buffer 里计算
  // │ case3 │   OK   │       8784 │    33939 │  165699 │  3.7028
  // 27 * 24
  for (reg i = 0; i < 27; i+=3) {
    for (reg j = 0; j < 24; j+=6) {
      reg c0 = 0;
      reg c1 = 0;
      reg c2 = 0;
      reg c3 = 0;
      reg c4 = 0;
      reg c5 = 0;
      reg c6 = 0;
      reg c7 = 0;
      reg c8 = 0;
      reg c9 = 0;
      reg c10 = 0;
      reg c11 = 0;
      reg c12 = 0;
      reg c13 = 0;
      reg c14 = 0;
      reg c15 = 0;
      reg c16 = 0;
      reg c17 = 0;


      for (reg k0 = 0; k0 < n; k0 += 7) {

        // 第一步：把 B 的 7*6 子块打包到 buffer
        // 每行占 8 个位置，从 buffer[1] 开始

        for (reg t = 0; t < 7 && k0 + t < n; ++t) {
          for (reg q = 0; q < 6; ++q) {
            reg value = B[(k0 + t) * p + j + q];
            buffer[1 + t * 8 + q] = value;
          }
        }

        // 第二步：从 buffer 读取 B，完成乘加
        for (reg t = 0; t < 7 && k0 + t < n; ++t) {
          reg a0 = A[i * n + k0 + t];
          reg a1 = A[(i + 1) * n + k0 + t];
          reg a2 = A[(i + 2) * n + k0 + t];

          reg b0 = buffer[1 + t * 8];
          reg b1 = buffer[1 + t * 8 + 1];
          reg b2 = buffer[1 + t * 8 + 2];
          reg b3 = buffer[1 + t * 8 + 3];
          reg b4 = buffer[1 + t * 8 + 4];
          reg b5 = buffer[1 + t * 8 + 5];

          c0 += a0 * b0;
          c1 += a0 * b1;
          c2 += a0 * b2;
          c3 += a0 * b3;
          c4 += a0 * b4;
          c5 += a0 * b5;

          c6 += a1 * b0;
          c7 += a1 * b1;
          c8 += a1 * b2;
          c9 += a1 * b3;
          c10 += a1 * b4;
          c11 += a1 * b5;

          c12 += a2 * b0;
          c13 += a2 * b1;
          c14 += a2 * b2;
          c15 += a2 * b3;
          c16 += a2 * b4;
          c17 += a2 * b5;
        }
      }
    C[i * p + j] = c0;
    C[i * p + j + 1] = c1;
    C[i * p + j + 2] = c2;
    C[i * p + j + 3] = c3;
    C[i * p + j + 4] = c4;
    C[i * p + j + 5] = c5;
    C[(i + 1) * p + j] = c6;
    C[(i + 1) * p + j + 1] = c7;
    C[(i + 1) * p + j + 2] = c8;
    C[(i + 1) * p + j + 3] = c9;
    C[(i + 1) * p + j + 4] = c10;
    C[(i + 1) * p + j + 5] = c11;
    C[(i + 2) * p + j] = c12;
    C[(i + 2) * p + j + 1] = c13;
    C[(i + 2) * p + j + 2] = c14;
    C[(i + 2) * p + j + 3] = c15;
    C[(i + 2) * p + j + 4] = c16;
    C[(i + 2) * p + j + 5] = c17;
    }
  }
  

  // 最后三列
  for (reg i = 0; i < 27; i+=3) {
    for (reg j = 24; j < 27; j+=3) {
      reg c0 = 0;
      reg c1 = 0;
      reg c2 = 0;
      reg c3 = 0;
      reg c4 = 0;
      reg c5 = 0;
      reg c6 = 0;
      reg c7 = 0;
      reg c8 = 0;
      reg c9 = 0;

      for (reg k = 0; k < n; ++k) {

        reg a0 = A[i * n + k];
        reg a1 = A[(i + 1) * n + k];
        reg a2 = A[(i + 2) * n + k];

        reg b0 = B[k * p + j];
        reg b1 = B[k * p + j + 1];
        reg b2 = B[k * p + j + 2];

        c0 += a0 * b0;
        c1 += a0 * b1;
        c2 += a0 * b2;
        c3 += a1 * b0;
        c4 += a1 * b1;
        c5 += a1 * b2;
        c6 += a2 * b0;
        c7 += a2 * b1;
        c8 += a2 * b2;
        
      }

      C[i * p + j] = c0;
      C[i * p + j + 1] = c1;
      C[i * p + j + 2] = c2;
      C[(i + 1) * p + j] = c3;
      C[(i + 1) * p + j + 1] = c4;
      C[(i + 1) * p + j + 2] = c5;
      C[(i + 2) * p + j] = c6;
      C[(i + 2) * p + j + 1] = c7;
      C[(i + 2) * p + j + 2] = c8;
      
    }
  }
}
  */

/*
void gemm_case3(ptr_reg A, ptr_reg B, ptr_reg C, ptr_reg buffer)
{
  // 第一部分：前 24 列，3×6 寄存器分块
  for (reg j = 0; j < 24; j += 6) {
    for (reg k0 = 0; k0 < n; k0 += 7) {

      // 第一步：打包一次 B 的 7×6 子块
      // buffer[1] 开始，每行跨度为 8
      for (reg t = 0; t < 7 && k0 + t < n; ++t) {
        for (reg q = 0; q < 6; ++q) {
          reg value = B[(k0 + t) * p + j + q];
          buffer[1 + t * 8 + q] = value;
        }
      }

      // 第二步：让这份 B 数据服务于所有 i 行块
      for (reg i = 0; i < 27; i += 3) {

        reg c0 = 0, c1 = 0, c2 = 0;
        reg c3 = 0, c4 = 0, c5 = 0;
        reg c6 = 0, c7 = 0, c8 = 0;
        reg c9 = 0, c10 = 0, c11 = 0;
        reg c12 = 0, c13 = 0, c14 = 0;
        reg c15 = 0, c16 = 0, c17 = 0;

        // 如果不是第一个 k 分块，需要读取之前的部分和
        if (k0 != 0) {
          c0 = C[i * p + j];
          c1 = C[i * p + j + 1];
          c2 = C[i * p + j + 2];
          c3 = C[i * p + j + 3];
          c4 = C[i * p + j + 4];
          c5 = C[i * p + j + 5];

          c6 = C[(i + 1) * p + j];
          c7 = C[(i + 1) * p + j + 1];
          c8 = C[(i + 1) * p + j + 2];
          c9 = C[(i + 1) * p + j + 3];
          c10 = C[(i + 1) * p + j + 4];
          c11 = C[(i + 1) * p + j + 5];

          c12 = C[(i + 2) * p + j];
          c13 = C[(i + 2) * p + j + 1];
          c14 = C[(i + 2) * p + j + 2];
          c15 = C[(i + 2) * p + j + 3];
          c16 = C[(i + 2) * p + j + 4];
          c17 = C[(i + 2) * p + j + 5];
        }

        // 第三步：读取 buffer，完成这段 k 的计算
        for (reg t = 0; t < 7 && k0 + t < n; ++t) {

          reg b0 = buffer[1 + t * 8];
          reg b1 = buffer[1 + t * 8 + 1];
          reg b2 = buffer[1 + t * 8 + 2];
          reg b3 = buffer[1 + t * 8 + 3];
          reg b4 = buffer[1 + t * 8 + 4];
          reg b5 = buffer[1 + t * 8 + 5];

          // 分开读取 A，控制寄存器数量
          {
            reg a = A[i * n + k0 + t];

            c0 += a * b0;
            c1 += a * b1;
            c2 += a * b2;
            c3 += a * b3;
            c4 += a * b4;
            c5 += a * b5;
          }

          {
            reg a = A[(i + 1) * n + k0 + t];

            c6 += a * b0;
            c7 += a * b1;
            c8 += a * b2;
            c9 += a * b3;
            c10 += a * b4;
            c11 += a * b5;
          }

          {
            reg a = A[(i + 2) * n + k0 + t];

            c12 += a * b0;
            c13 += a * b1;
            c14 += a * b2;
            c15 += a * b3;
            c16 += a * b4;
            c17 += a * b5;
          }
        }

        // 第四步：保存当前 k 分块的部分和
        C[i * p + j] = c0;
        C[i * p + j + 1] = c1;
        C[i * p + j + 2] = c2;
        C[i * p + j + 3] = c3;
        C[i * p + j + 4] = c4;
        C[i * p + j + 5] = c5;

        C[(i + 1) * p + j] = c6;
        C[(i + 1) * p + j + 1] = c7;
        C[(i + 1) * p + j + 2] = c8;
        C[(i + 1) * p + j + 3] = c9;
        C[(i + 1) * p + j + 4] = c10;
        C[(i + 1) * p + j + 5] = c11;

        C[(i + 2) * p + j] = c12;
        C[(i + 2) * p + j + 1] = c13;
        C[(i + 2) * p + j + 2] = c14;
        C[(i + 2) * p + j + 3] = c15;
        C[(i + 2) * p + j + 4] = c16;
        C[(i + 2) * p + j + 5] = c17;
      }
    }
  }

  // 第二部分：最后三列，沿用原来的 3×3 分块
  for (reg i = 0; i < 27; i += 3) {
    for (reg j = 24; j < 27; j += 3) {

      reg c0 = 0, c1 = 0, c2 = 0;
      reg c3 = 0, c4 = 0, c5 = 0;
      reg c6 = 0, c7 = 0, c8 = 0;

      for (reg k = 0; k < n; ++k) {
        reg a0 = A[i * n + k];
        reg a1 = A[(i + 1) * n + k];
        reg a2 = A[(i + 2) * n + k];

        reg b0 = B[k * p + j];
        reg b1 = B[k * p + j + 1];
        reg b2 = B[k * p + j + 2];

        c0 += a0 * b0;
        c1 += a0 * b1;
        c2 += a0 * b2;

        c3 += a1 * b0;
        c4 += a1 * b1;
        c5 += a1 * b2;

        c6 += a2 * b0;
        c7 += a2 * b1;
        c8 += a2 * b2;
      }

      C[i * p + j] = c0;
      C[i * p + j + 1] = c1;
      C[i * p + j + 2] = c2;

      C[(i + 1) * p + j] = c3;
      C[(i + 1) * p + j + 1] = c4;
      C[(i + 1) * p + j + 2] = c5;

      C[(i + 2) * p + j] = c6;
      C[(i + 2) * p + j + 1] = c7;
      C[(i + 2) * p + j + 2] = c8;
    }
  }
}
*/

void gemm_case3(ptr_reg A, ptr_reg B, ptr_reg C, ptr_reg buffer)
{
  // 主区域：24 x 24，按 6 x 4 分块
  for (reg i = 0; i < 24; i += 6) {
    for (reg j = 0; j < 24; j += 4) {
      reg c0 = 0, c1 = 0, c2 = 0, c3 = 0;
      reg c4 = 0, c5 = 0, c6 = 0, c7 = 0;
      reg c8 = 0, c9 = 0, c10 = 0, c11 = 0;
      reg c12 = 0, c13 = 0, c14 = 0, c15 = 0;
      reg c16 = 0, c17 = 0, c18 = 0, c19 = 0;
      reg c20 = 0, c21 = 0, c22 = 0, c23 = 0;

      for (reg k = 0; k < n; ++k) {
        reg b0 = B[k * p + j];
        reg b1 = B[k * p + j + 1];
        reg b2 = B[k * p + j + 2];
        reg b3 = B[k * p + j + 3];

        {
          reg a = A[i * n + k];
          c0 += a * b0;
          c1 += a * b1;
          c2 += a * b2;
          c3 += a * b3;
        }

        {
          reg a = A[(i + 1) * n + k];
          c4 += a * b0;
          c5 += a * b1;
          c6 += a * b2;
          c7 += a * b3;
        }

        {
          reg a = A[(i + 2) * n + k];
          c8 += a * b0;
          c9 += a * b1;
          c10 += a * b2;
          c11 += a * b3;
        }

        {
          reg a = A[(i + 3) * n + k];
          c12 += a * b0;
          c13 += a * b1;
          c14 += a * b2;
          c15 += a * b3;
        }

        {
          reg a = A[(i + 4) * n + k];
          c16 += a * b0;
          c17 += a * b1;
          c18 += a * b2;
          c19 += a * b3;
        }

        {
          reg a = A[(i + 5) * n + k];
          c20 += a * b0;
          c21 += a * b1;
          c22 += a * b2;
          c23 += a * b3;
        }
      }

      C[i * p + j] = c0;
      C[i * p + j + 1] = c1;
      C[i * p + j + 2] = c2;
      C[i * p + j + 3] = c3;

      C[(i + 1) * p + j] = c4;
      C[(i + 1) * p + j + 1] = c5;
      C[(i + 1) * p + j + 2] = c6;
      C[(i + 1) * p + j + 3] = c7;

      C[(i + 2) * p + j] = c8;
      C[(i + 2) * p + j + 1] = c9;
      C[(i + 2) * p + j + 2] = c10;
      C[(i + 2) * p + j + 3] = c11;

      C[(i + 3) * p + j] = c12;
      C[(i + 3) * p + j + 1] = c13;
      C[(i + 3) * p + j + 2] = c14;
      C[(i + 3) * p + j + 3] = c15;

      C[(i + 4) * p + j] = c16;
      C[(i + 4) * p + j + 1] = c17;
      C[(i + 4) * p + j + 2] = c18;
      C[(i + 4) * p + j + 3] = c19;

      C[(i + 5) * p + j] = c20;
      C[(i + 5) * p + j + 1] = c21;
      C[(i + 5) * p + j + 2] = c22;
      C[(i + 5) * p + j + 3] = c23;
    }

    // 右侧边界：24 x 3，按 6 x 3 分块
    for (reg j = 24; j < 27; j += 3) {
      reg c0 = 0, c1 = 0, c2 = 0, c3 = 0, c4 = 0, c5 = 0;
      reg c6 = 0, c7 = 0, c8 = 0, c9 = 0, c10 = 0, c11 = 0;
      reg c12 = 0, c13 = 0, c14 = 0, c15 = 0, c16 = 0, c17 = 0;

      for (reg k = 0; k < n; ++k) {
        reg b0 = B[k * p + j];
        reg b1 = B[k * p + j + 1];
        reg b2 = B[k * p + j + 2];

        {
          reg a = A[i * n + k];
          c0 += a * b0;
          c1 += a * b1;
          c2 += a * b2;
        }

        {
          reg a = A[(i + 1) * n + k];
          c3 += a * b0;
          c4 += a * b1;
          c5 += a * b2;
        }

        {
          reg a = A[(i + 2) * n + k];
          c6 += a * b0;
          c7 += a * b1;
          c8 += a * b2;
        }

        {
          reg a = A[(i + 3) * n + k];
          c9 += a * b0;
          c10 += a * b1;
          c11 += a * b2;
        }

        {
          reg a = A[(i + 4) * n + k];
          c12 += a * b0;
          c13 += a * b1;
          c14 += a * b2;
        }

        {
          reg a = A[(i + 5) * n + k];
          c15 += a * b0;
          c16 += a * b1;
          c17 += a * b2;
        }
      }

      C[i * p + j] = c0;
      C[i * p + j + 1] = c1;
      C[i * p + j + 2] = c2;

      C[(i + 1) * p + j] = c3;
      C[(i + 1) * p + j + 1] = c4;
      C[(i + 1) * p + j + 2] = c5;

      C[(i + 2) * p + j] = c6;
      C[(i + 2) * p + j + 1] = c7;
      C[(i + 2) * p + j + 2] = c8;

      C[(i + 3) * p + j] = c9;
      C[(i + 3) * p + j + 1] = c10;
      C[(i + 3) * p + j + 2] = c11;

      C[(i + 4) * p + j] = c12;
      C[(i + 4) * p + j + 1] = c13;
      C[(i + 4) * p + j + 2] = c14;

      C[(i + 5) * p + j] = c15;
      C[(i + 5) * p + j + 1] = c16;
      C[(i + 5) * p + j + 2] = c17;
    }
  }

  // 下方边界：3 x 27
  for (reg i = 24; i < 27; i += 3) {
    // 下方左侧：3 x 24
    for (reg j = 0; j < 24; j += 4) {
      reg c0 = 0, c1 = 0, c2 = 0, c3 = 0;
      reg c4 = 0, c5 = 0, c6 = 0, c7 = 0;
      reg c8 = 0, c9 = 0, c10 = 0, c11 = 0;

      for (reg k = 0; k < n; ++k) {
        reg b0 = B[k * p + j];
        reg b1 = B[k * p + j + 1];
        reg b2 = B[k * p + j + 2];
        reg b3 = B[k * p + j + 3];

        {
          reg a = A[i * n + k];
          c0 += a * b0;
          c1 += a * b1;
          c2 += a * b2;
          c3 += a * b3;
        }

        {
          reg a = A[(i + 1) * n + k];
          c4 += a * b0;
          c5 += a * b1;
          c6 += a * b2;
          c7 += a * b3;
        }

        {
          reg a = A[(i + 2) * n + k];
          c8 += a * b0;
          c9 += a * b1;
          c10 += a * b2;
          c11 += a * b3;
        }
      }

      C[i * p + j] = c0;
      C[i * p + j + 1] = c1;
      C[i * p + j + 2] = c2;
      C[i * p + j + 3] = c3;

      C[(i + 1) * p + j] = c4;
      C[(i + 1) * p + j + 1] = c5;
      C[(i + 1) * p + j + 2] = c6;
      C[(i + 1) * p + j + 3] = c7;

      C[(i + 2) * p + j] = c8;
      C[(i + 2) * p + j + 1] = c9;
      C[(i + 2) * p + j + 2] = c10;
      C[(i + 2) * p + j + 3] = c11;
    }

    // 右下角：3 x 3
    for (reg j = 24; j < 27; j += 3) {
      reg c0 = 0, c1 = 0, c2 = 0;
      reg c3 = 0, c4 = 0, c5 = 0;
      reg c6 = 0, c7 = 0, c8 = 0;

      for (reg k = 0; k < n; ++k) {
        reg a0 = A[i * n + k];
        reg a1 = A[(i + 1) * n + k];
        reg a2 = A[(i + 2) * n + k];

        reg b0 = B[k * p + j];
        reg b1 = B[k * p + j + 1];
        reg b2 = B[k * p + j + 2];

        c0 += a0 * b0;
        c1 += a0 * b1;
        c2 += a0 * b2;

        c3 += a1 * b0;
        c4 += a1 * b1;
        c5 += a1 * b2;

        c6 += a2 * b0;
        c7 += a2 * b1;
        c8 += a2 * b2;
      }

      C[i * p + j] = c0;
      C[i * p + j + 1] = c1;
      C[i * p + j + 2] = c2;

      C[(i + 1) * p + j] = c3;
      C[(i + 1) * p + j + 1] = c4;
      C[(i + 1) * p + j + 2] = c5;

      C[(i + 2) * p + j] = c6;
      C[(i + 2) * p + j + 1] = c7;
      C[(i + 2) * p + j + 2] = c8;
    }
  }
}




#undef m
#undef n
#undef p