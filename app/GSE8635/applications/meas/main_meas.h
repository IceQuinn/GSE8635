/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-12-25     mutou       the first version
 */
#ifndef APPLICATIONS_MEAS_MAIN_MEAS_H_
#define APPLICATIONS_MEAS_MAIN_MEAS_H_



#define MEAS_FLG_CALC_ONCE (1 << 0)     // 计算一次64点
#define MEAS_FLG_CALI_STEP (1 << 1)     // 校准



void main_meas_entry(void *parameter);

#endif /* APPLICATIONS_MEAS_MAIN_MEAS_H_ */
