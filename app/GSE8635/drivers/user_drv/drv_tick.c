/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-09-26     mutou       the first version
 */
#include "drv_tick.h"

#define TICK_SYSTEM_FREQ_MHZ    240

/*
 * 高精度计数器，get_stm32_hwclock()获得的tick值除以系统时钟频率(STM32F1是72MHz，STM32F4是100MHz,AT32F435是288MHz)
 */
#define DWT_CR *(uint32_t *)0xE0001000
#define DWT_CYCCNT *(uint32_t *)0xE0001004
#define DEM_CR *(uint32_t *)0xE000EDFC
#define DEM_CR_TRCENA (1 << 24)
#define DWT_CR_CYCCNTENA (1 << 0)

/* 初始化时间戳 */
int CPU_TS_TmrInit(void)
{
    /* 使能DWT外设 */
    DEM_CR |= (uint32_t)DEM_CR_TRCENA;

    /* DWT CYCCNT寄存器计数清0 */
    DWT_CYCCNT = (uint32_t)0u;

    /* 使能Cortex-M3 DWT CYCCNT寄存器 */
    DWT_CR |= (uint32_t)DWT_CR_CYCCNTENA;

    return 0;
}
INIT_BOARD_EXPORT(CPU_TS_TmrInit);

uint32_t get_mcu_hwclock(void)
{
    return DWT_CYCCNT;
}

// 函数调用时间差计算
int32_t hardware_tick_detal_cal(struct HW_Tick_Str *p_HW_Tick)
{
    uint32_t tick_temp = get_mcu_hwclock();
    if(0 == p_HW_Tick->start_flg)
    {
        p_HW_Tick->last_tick = tick_temp;
        p_HW_Tick->tick_cnt = 0;
        p_HW_Tick->start_flg = 1;
    }
    else {

        if((HW_TICK_ONCE == p_HW_Tick->tick_mode) && (p_HW_Tick->tick_cnt < p_HW_Tick->tick_max)){  // 单次模式
            p_HW_Tick->tick_buf[p_HW_Tick->tick_cnt] = (tick_temp - p_HW_Tick->last_tick)/TICK_SYSTEM_FREQ_MHZ;
            p_HW_Tick->tick_cnt++;
            p_HW_Tick->last_tick = tick_temp;
        }
        else if ((HW_TICK_CYCLE == p_HW_Tick->tick_mode)) {     // 循环模式
            p_HW_Tick->tick_buf[p_HW_Tick->tick_cnt] = (tick_temp - p_HW_Tick->last_tick)/TICK_SYSTEM_FREQ_MHZ;
            p_HW_Tick->tick_cnt = (p_HW_Tick->tick_cnt + 1)%p_HW_Tick->tick_max;
            p_HW_Tick->last_tick = tick_temp;
        }
    }
    return RT_EOK;
}

// 函数调用起始时间，与hardware_tick_stop配合使用
int32_t hardware_tick_start(struct HW_Tick_Str *p_HW_Tick)
{
    uint32_t tick_temp = get_mcu_hwclock();
    if(0 == p_HW_Tick->start_flg)
    {
        p_HW_Tick->last_tick = tick_temp;
        p_HW_Tick->tick_cnt = 0;
        p_HW_Tick->start_flg = 1;
    }
    else {
        if((HW_TICK_ONCE == p_HW_Tick->tick_mode) && (p_HW_Tick->tick_cnt < p_HW_Tick->tick_max)){
            p_HW_Tick->last_tick = tick_temp;
        }
        else if ((HW_TICK_CYCLE == p_HW_Tick->tick_mode)) {     // 循环模式
            p_HW_Tick->last_tick = tick_temp;
        }
    }
    return RT_EOK;
}

// 函数调用结束时间，与hardware_tick_start配合使用
int32_t hardware_tick_stop(struct HW_Tick_Str *p_HW_Tick)
{
    uint32_t tick_temp = get_mcu_hwclock();
    if(0 == p_HW_Tick->start_flg)
    {
        p_HW_Tick->tick_cnt = 0;
        p_HW_Tick->start_flg = 0;
    }
    else {
        if((HW_TICK_ONCE == p_HW_Tick->tick_mode) && (p_HW_Tick->tick_cnt < p_HW_Tick->tick_max)){
            p_HW_Tick->tick_buf[p_HW_Tick->tick_cnt] = (tick_temp - p_HW_Tick->last_tick)/TICK_SYSTEM_FREQ_MHZ;
            p_HW_Tick->tick_cnt++;
        }
        else if ((HW_TICK_CYCLE == p_HW_Tick->tick_mode)) {     // 循环模式
            p_HW_Tick->tick_buf[p_HW_Tick->tick_cnt] = (tick_temp - p_HW_Tick->last_tick)/TICK_SYSTEM_FREQ_MHZ;
            p_HW_Tick->tick_cnt = (p_HW_Tick->tick_cnt + 1)%p_HW_Tick->tick_max;
        }
    }
    return RT_EOK;
}

