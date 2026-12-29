/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2027-12-28     mutou       the first version
 */
#include <math.h>
#include "meas_sdft.h"
#include "meas_calc.h"

/* 单频点滑窗 DFT（k = SDFT_BIN）：
 *   X[n] = (X[n-1] - x[n-N] + x[n]) * e^{j*2*pi*k/N}
 * 只维护 1 个频点，每样本 4 次实数乘加。
 * 每 SDFT_RESET_STEP 步用当前窗的 64 点直接重算一次，抑制浮点累积误差。
 * 递推态 x_re/x_im 始终为码值；输出 re/im/rms 再乘通道系数 k。 */

/* 基波旋转因子表：W^i = cos(2*pi*i/SDFT_N) + j*sin(2*pi*i/SDFT_N)。
 * 与 SDFT_N = 64、SDFT_BIN = 1 对应；若修改这两个参数需重新生成。
 * 提前算好，重算时直接查表，循环内不再做旋转因子复乘递推。 */
static const float sdft_tw_re[SDFT_N] = {
     1.000000000,  0.995184727,  0.980785280,  0.956940336,
     0.923879533,  0.881921264,  0.831469612,  0.773010453,
     0.707106781,  0.634393284,  0.555570233,  0.471396737,
     0.382683432,  0.290284677,  0.195090322,  0.098017140,
     0.000000000, -0.098017140, -0.195090322, -0.290284677,
    -0.382683432, -0.471396737, -0.555570233, -0.634393284,
    -0.707106781, -0.773010453, -0.831469612, -0.881921264,
    -0.923879533, -0.956940336, -0.980785280, -0.995184727,
    -1.000000000, -0.995184727, -0.980785280, -0.956940336,
    -0.923879533, -0.881921264, -0.831469612, -0.773010453,
    -0.707106781, -0.634393284, -0.555570233, -0.471396737,
    -0.382683432, -0.290284677, -0.195090322, -0.098017140,
    -0.000000000,  0.098017140,  0.195090322,  0.290284677,
     0.382683432,  0.471396737,  0.555570233,  0.634393284,
     0.707106781,  0.773010453,  0.831469612,  0.881921264,
     0.923879533,  0.956940336,  0.980785280,  0.995184727,
};
static const float sdft_tw_im[SDFT_N] = {
     0.000000000,  0.098017140,  0.195090322,  0.290284677,
     0.382683432,  0.471396737,  0.555570233,  0.634393284,
     0.707106781,  0.773010453,  0.831469612,  0.881921264,
     0.923879533,  0.956940336,  0.980785280,  0.995184727,
     1.000000000,  0.995184727,  0.980785280,  0.956940336,
     0.923879533,  0.881921264,  0.831469612,  0.773010453,
     0.707106781,  0.634393284,  0.555570233,  0.471396737,
     0.382683432,  0.290284677,  0.195090322,  0.098017140,
     0.000000000, -0.098017140, -0.195090322, -0.290284677,
    -0.382683432, -0.471396737, -0.555570233, -0.634393284,
    -0.707106781, -0.773010453, -0.831469612, -0.881921264,
    -0.923879533, -0.956940336, -0.980785280, -0.995184727,
    -1.000000000, -0.995184727, -0.980785280, -0.956940336,
    -0.923879533, -0.881921264, -0.831469612, -0.773010453,
    -0.707106781, -0.634393284, -0.555570233, -0.471396737,
    -0.382683432, -0.290284677, -0.195090322, -0.098017140,
};

/* 用当前 64 点样本直接重算基波 DFT（x[0] 最旧，x[63] 最新）。
 * 旋转因子查表，循环内只做 2 次乘加。
 * 由调用方按通道轮转调用（每次只重算一个通道），避免同步路径出现长尖峰。 */
void meas_sdft_reset(meas_sdft_t *s, const uint16_t *x)
{
    float re = 0.0;
    float im = 0.0;

    if (s == 0 || x == 0) return;

    for (uint32_t i = 0; i < SDFT_N; i++) {
        float xr = (float)x[i];
        re += xr * sdft_tw_re[i];
        im += xr * sdft_tw_im[i];
    }
    s->x_re = re;
    s->x_im = im;
    s->step = 0;
}

/* 由基波实部/虚部（码值）算有效值：|X| = sqrt(re^2+im^2)，有效值 = |X|/(N/sqrt2) */
float sdft_rms_from_x(float x_re, float x_im)
{
    return sqrtf(x_re * x_re + x_im * x_im) / ((float)SDFT_N * 0.70710678);
}

void meas_sdft_update(meas_sdft_t *s, float x_new, float x_old, float k)
{
    float dr, di, tr, ti;

    if (s == 0) return;

    /* 递推（码值态）：(X - x_old + x_new) * W */
    dr = s->x_re + (x_new - x_old);
    di = s->x_im;
    tr = dr * SDFT_W_RE - di * SDFT_W_IM;
    ti = dr * SDFT_W_IM + di * SDFT_W_RE;
    s->x_re = tr;
    s->x_im = ti;

    /* 步数累加；重算由调用方按通道轮转调用 meas_sdft_reset 完成 */
    if (s->step < SDFT_RESET_STEP) {
        s->step++;
    }

    /* 码值有效值（未乘系数）记录下来，供校准用 */
    s->x_rms = sdft_rms_from_x(s->x_re, s->x_im);

    /* 输出值全部乘通道系数 k */
    s->re  = s->x_re * k;
    s->im  = s->x_im * k;
    s->rms = s->x_rms * k;
}


float meas_sdft_mag(const meas_sdft_t *s)
{
    if (s == 0) return 0.0;
    return s->re * s->re + s->im * s->im;   /* 幅值平方（已乘系数），开方由调用方决定 */
}


/* 校准：各通道最近 SDFT_CALI_POINTS 个窗口的码值有效值滑动和。
 * 每 64 步（step==0）由 meas_cali_add 记录一次，自动滑出最旧值、加入最新值。
 * 静态变量默认零初始化，无需单独的 reset 接口。 */
static float    cali_hist[MEAS_CH_NUM][SDFT_CALI_POINTS];
static float    cali_sum[MEAS_CH_NUM];
static uint16_t cali_pos;                       /* 环形写位置，0..SDFT_CALI_POINTS-1 */
static uint16_t cali_fill;                      /* 已填窗口数（<= SDFT_CALI_POINTS） */

void meas_cali_add(const meas_sdft_t *s)
{
    if (s == 0) return;

    for (uint8_t ch = 0; ch < MEAS_CH_NUM; ch++) {
        cali_sum[ch] -= cali_hist[ch][cali_pos];    /* 滑出最旧值 */
        cali_hist[ch][cali_pos] = s[ch].x_rms;      /* 写入最新值 */
        cali_sum[ch] += s[ch].x_rms;
    }

    cali_pos = (cali_pos + 1) % SDFT_CALI_POINTS;   /* 环形写位置 */
    
    if (cali_fill < SDFT_CALI_POINTS) {
        cali_fill++;
    }
}

float meas_cali_avg(uint8_t ch)
{
    if (ch >= MEAS_CH_NUM) return 0.0;
    if (cali_fill == 0) return 0.0;
    return cali_sum[ch] / (float)cali_fill;
}

float meas_cali_k(float std, float avg)
{
    if (avg <= 0.0) return 0.0;
    return std / avg;
}
