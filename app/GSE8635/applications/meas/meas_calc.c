/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2027-12-28     mutou       the first version
 */
#include "meas_calc.h"
#include <rtthread.h>

/* 镜像双缓冲：buf[ch][i] 与 buf[ch][i+MEAS_SAMPLE_NUM] 恒等。
 * 每组 6 通道采样同时写入主副本与镜像副本，读取时从最旧点下标起
 * 连续取 MEAS_SAMPLE_NUM 个点即为最旧->最新顺序。 */
static uint16_t meas_sample_buf[MEAS_CH_NUM][MEAS_BUF_LEN];
static uint8_t  meas_sample_index;   /* 0..63，下一写入位置 = 当前最旧点下标 */

void meas_calc_once(uint16_t *p_buf)
{
    uint16_t ch;

    if (p_buf == RT_NULL) return;
    if (meas_sample_index >= MEAS_SAMPLE_NUM) meas_sample_index = 0;

    for (ch = 0; ch < MEAS_CH_NUM; ch++) {
        meas_sample_buf[ch][meas_sample_index]                    = p_buf[ch];
        meas_sample_buf[ch][meas_sample_index + MEAS_SAMPLE_NUM]  = p_buf[ch];
    }

    meas_sample_index++;
    if (meas_sample_index >= MEAS_SAMPLE_NUM)
        meas_sample_index = 0;
}

uint16_t meas_get_sample(uint8_t ch, uint8_t i)
{
    if (ch >= MEAS_CH_NUM || i >= MEAS_SAMPLE_NUM) return 0;
    return meas_sample_buf[ch][meas_sample_index + i];
}

uint8_t meas_get_sample_oldest(void)
{
    return meas_sample_index;
}

void meas_get_window(uint8_t ch, uint16_t *out)
{
    uint16_t i;

    if (ch >= MEAS_CH_NUM || out == RT_NULL) return;
    for (i = 0; i < MEAS_SAMPLE_NUM; i++) {
        out[i] = meas_sample_buf[ch][meas_sample_index + i];
    }
}
