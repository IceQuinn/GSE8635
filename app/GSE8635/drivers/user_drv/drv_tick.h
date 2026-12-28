/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-09-26     mutou       the first version
 */
#ifndef DRIVERS_USER_DRV_DRV_TICK_H_
#define DRIVERS_USER_DRV_DRV_TICK_H_

#include "drv_common.h"

enum TICK_MODE{
    HW_TICK_ONCE,       // 单次模式
    HW_TICK_CYCLE,      // 循环模式
};

#pragma pack(1) //一字节对齐
struct HW_Tick_Str
{
    uint8_t  start_flg;     // 启动计数标志位
    uint8_t  tick_mode;     // 计数模式，单次模式，循环模式
    uint32_t tick_cnt;      // 计数值
    uint32_t last_tick;     // 上次计数值
    uint32_t *tick_buf;     // 计数缓冲区指针
    uint32_t tick_max;      // 最大计数
};
#pragma pack() //一字节对齐

uint32_t get_mcu_hwclock(void);
// 函数调用时间差计算
int32_t hardware_tick_detal_cal(struct HW_Tick_Str *p_HW_Tick);

// 函数调用起始时间，与hardware_tick_stop配合使用
int32_t hardware_tick_start(struct HW_Tick_Str *p_HW_Tick);
// 函数调用结束时间，与hardware_tick_start配合使用
int32_t hardware_tick_stop(struct HW_Tick_Str *p_HW_Tick);

#endif /* DRIVERS_USER_DRV_DRV_TICK_H_ */
