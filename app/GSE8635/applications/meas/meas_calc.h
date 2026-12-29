/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2027-12-28     mutou       the first version
 */
#ifndef APPLICATIONS_MEAS_MEAS_CALC_H_
#define APPLICATIONS_MEAS_MEAS_CALC_H_

#include <stdint.h>

#define MEAS_CH_NUM        6
#define MEAS_SAMPLE_NUM    64
#define MEAS_BUF_LEN       (MEAS_SAMPLE_NUM * 2)   /* 镜像双倍 */

void     meas_calc_once(uint16_t *p_buf);
uint16_t meas_get_sample(uint8_t ch, uint8_t i);   /* i=0 最旧, 63 最新 */
uint8_t  meas_get_sample_oldest(void);             /* 当前最旧点下标 */
/* 复制指定通道当前窗（64 点，x_win[0] 最旧、x_win[63] 最新）到 out */
void     meas_get_window(uint8_t ch, uint16_t *out);

#endif /* APPLICATIONS_MEAS_MEAS_CALC_H_ */
