/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2027-12-28     mutou       the first version
 */
#ifndef APPLICATIONS_MEAS_MEAS_SDFT_H_
#define APPLICATIONS_MEAS_MEAS_SDFT_H_

#include <stdint.h>

/* 滑窗 DFT：仅计算基波（k = 1）频点。
 * 窗长 N = 64，采样率 3.2 kHz 时基波为 50 Hz。
 * 每来 1 个新样本执行一次 O(1) 递推更新；
 * 每 SDFT_RESET_STEP 步用当前 64 点直接重算一次，抑制浮点累积误差。 */

#define SDFT_N            64U    /* 滑窗长度，与 MEAS_SAMPLE_NUM 一致 */
#define SDFT_BIN          1U     /* 基波频点：k = 1 */
#define SDFT_RESET_STEP   64U    /* 每 64 步（一个窗长）重算一次 */
#define SDFT_W_RE         (0.99518472667f)   /* cos(2*pi*SDFT_BIN/SDFT_N) */
#define SDFT_W_IM         (0.09801714033f)   /* sin(2*pi*SDFT_BIN/SDFT_N) */

typedef struct {
    float    re;        /* 基波 DFT 实部 */
    float    im;        /* 基波 DFT 虚部 */
    float    rms;       /* 基波有效值 = sqrt(re^2+im^2)/(N/sqrt2) */
    uint16_t step;      /* 距上次重算的步数 */
} meas_sdft_t;

void  meas_sdft_init(meas_sdft_t *s);
/* 滑窗前进一步：
 *   x_new 最新样本，x_old 被滑出的最旧样本；
 *   x_win 当前窗 64 点（x_win[0] 最旧、x_win[63] 最新）；
 *   当 step 达到 SDFT_RESET_STEP 时用 x_win 重算一次。 */
void  meas_sdft_update(meas_sdft_t *s, float x_new, float x_old, const uint16_t *x_win);
float meas_sdft_mag(const meas_sdft_t *s);

#endif /* APPLICATIONS_MEAS_MEAS_SDFT_H_ */
