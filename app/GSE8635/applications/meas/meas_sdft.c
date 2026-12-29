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
 * 每 SDFT_RESET_STEP 步用当前窗的 64 点直接重算一次，抑制浮点累积误差。 */

void meas_sdft_init(meas_sdft_t *s)
{
    if (s == 0) return;
    s->re   = 0.0f;
    s->im   = 0.0f;
    s->rms  = 0.0f;
    s->step = 0;
}

/* 用当前 64 点样本直接重算基波 DFT（x[0] 最旧，x[63] 最新）。
 * 用 W^i 逐次复乘得到旋转因子，避免循环内调用 sin/cos。 */
static void meas_sdft_reset(meas_sdft_t *s, const uint16_t *x)
{
    uint32_t i;
    float    re = 0.0f;
    float    im = 0.0f;
    float    wr = 1.0f;     /* W^i 实部，初值 W^0 = 1 */
    float    wi = 0.0f;     /* W^i 虚部，初值 W^0 = 0 */
    float    xr, tr, ti;

    if (x == 0) return;

    for (i = 0; i < SDFT_N; i++) {
        xr = (float)x[i];
        re += xr * wr;
        im += xr * wi;

        tr = wr * SDFT_W_RE - wi * SDFT_W_IM;
        ti = wr * SDFT_W_IM + wi * SDFT_W_RE;
        wr = tr;
        wi = ti;
    }
    s->re   = re;
    s->im   = im;
    s->step = 0;
}

void meas_sdft_update(meas_sdft_t *s, float x_new, float x_old, const uint16_t *x_win)
{
    float dr, di, tr, ti;

    if (s == 0) return;

    /* 递推：(X - x_old + x_new) * W */
    dr = s->re + (x_new - x_old);
    di = s->im;
    tr = dr * SDFT_W_RE - di * SDFT_W_IM;
    ti = dr * SDFT_W_IM + di * SDFT_W_RE;
    s->re = tr;
    s->im = ti;

    s->step++;
    if (s->step >= SDFT_RESET_STEP) {
        meas_sdft_reset(s, x_win);
    }

    /* 由最新基波实部/虚部换算有效值：幅值 |X| = sqrt(re^2+im^2)，
     * 单边幅值 = |X|*2/N，有效值 = 幅值/sqrt2 = |X|/(N/sqrt2) */
    s->rms = sqrtf(s->re * s->re + s->im * s->im) / ((float)SDFT_N * 0.70710678f);
}

float meas_sdft_mag(const meas_sdft_t *s)
{
    if (s == 0) return 0.0f;
    return s->re * s->re + s->im * s->im;   /* 幅值平方，开方由调用方决定 */
}
