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
 * 每 SDFT_RESET_STEP 步由一个通道用当前 64 点直接重算一次，抑制浮点累积误差
 * （按通道轮转，避免单步内 6 个通道同时重算产生长尖峰）。
 * 输出实部/虚部/有效值均已乘通道系数 k。 */

#define SDFT_N            64U    /* 滑窗长度，与 MEAS_SAMPLE_NUM 一致 */
#define SDFT_BIN          1U     /* 基波频点：k = 1 */
#define SDFT_RESET_STEP   64U    /* 每 64 步（一个窗长）重算一次 */
#define SDFT_W_RE         (0.99518472667)   /* cos(2*pi*SDFT_BIN/SDFT_N) */
#define SDFT_W_IM         (0.09801714033)   /* sin(2*pi*SDFT_BIN/SDFT_N) */

typedef struct {
    float    x_re;      /* 基波 DFT 实部（码值递推态，内部用） */
    float    x_im;      /* 基波 DFT 虚部（码值递推态，内部用） */
    float    x_rms;     /* 基波有效值（码值，未乘系数） */
    float    re;        /* 基波实部输出 = x_re * k */
    float    im;        /* 基波虚部输出 = x_im * k */
    float    rms;       /* 基波有效值输出 = x_rms * k */
    uint16_t step;      /* 距上次重算的步数（到 SDFT_RESET_STEP 后不再累加） */
} meas_sdft_t;

/* 滑窗前进一步，k 为该通道系数：
 *   x_new 最新样本，x_old 被滑出的最旧样本。
 * 内部按码值递推，输出 re/im/rms 均乘 k。
 * 不负责重算；累积误差的修正由调用方按通道轮转调用 meas_sdft_reset 完成。 */
void  meas_sdft_update(meas_sdft_t *s, float x_new, float x_old, float k);
/* 用当前窗 64 点（x[0] 最旧、x[63] 最新）直接重算基波 DFT，并把 step 清零。
 * 由调用方按通道轮转调用（每次只重算一个通道），避免同步路径出现长尖峰。 */
void  meas_sdft_reset(meas_sdft_t *s, const uint16_t *x_win);
/* 由基波实部/虚部（码值）算有效值，供校准累计用 */
float sdft_rms_from_x(float x_re, float x_im);
/* 幅值平方（已乘系数） */
float meas_sdft_mag(const meas_sdft_t *s);

/* 校准：运行时保留最近 SDFT_CALI_POINTS 个窗口的码值有效值滑动和。
 * 每过一个整窗（step == 0）由 meas_cali_add 记录一次；校准随时可取当前滑动平均。 */
#define SDFT_CALI_POINTS  10U    /* 滑动平均的窗口点数（最近 10 窗） */

/* 记录一次窗口码值有效值（滑动和，满 10 个后自动覆盖最旧） */
void  meas_cali_add(const meas_sdft_t *s);
/* 取最近 10 窗的码值有效值平均 */
float meas_cali_avg(uint8_t ch);
/* 由标准值算系数：k = std / avg（avg 无效时返回 0） */
float meas_cali_k(float std, float avg);

#endif /* APPLICATIONS_MEAS_MEAS_SDFT_H_ */
