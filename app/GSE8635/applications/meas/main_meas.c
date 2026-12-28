/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-12-25     mutou       the first version
 */
#include "main_meas.h"
#include <rtthread.h>

#include "drv_tick.h"
#include "sys.h"

#include "wk_tmr.h"
#include "meas_calc.h"


uint32_t Tick_Meas_Read_Buf[1000];
struct HW_Tick_Str HW_Tick_Meas_Read = {
        .tick_mode = HW_TICK_CYCLE,
        .tick_buf = Tick_Meas_Read_Buf,
        .tick_max = countof(Tick_Meas_Read_Buf),
};


uint16_t sample_temp_buf[6] = {0};
void meas_calc(void)
{
    hardware_tick_detal_cal(&HW_Tick_Meas_Read);
    meas_calc_once(sample_temp_buf);        /* 6 点写入 64 点滚动缓存 */
}

/* 事件控制块 */
static struct rt_event meas_event;
rt_uint32_t meas_e_flg;



void meas_send_calc_once(uint16_t * p_buf)
{
    rt_memcpy(sample_temp_buf, p_buf, sizeof(sample_temp_buf));
    rt_event_send(&meas_event, MEAS_FLG_CALC_ONCE);
}



void main_meas_entry(void *parameter)
{
    rt_event_init(&meas_event, "event", RT_IPC_FLAG_PRIO);

    wk_tmr1_init();

    while(1)
    {
        rt_event_recv(&meas_event, (MEAS_FLG_CALC_ONCE), RT_EVENT_FLAG_OR | RT_EVENT_FLAG_CLEAR, RT_WAITING_FOREVER, &meas_e_flg);

        if(meas_e_flg & MEAS_FLG_CALC_ONCE){
            meas_calc();
        }
    }

}



