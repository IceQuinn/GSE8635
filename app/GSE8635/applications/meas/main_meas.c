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
#include <stdio.h>
#include <finsh.h>

#include "drv_tick.h"
#include "sys.h"

#include "wk_tmr.h"
#include "meas_calc.h"
#include "meas_sdft.h"


uint32_t Tick_Meas_Read_Buf[1000];
struct HW_Tick_Str HW_Tick_Meas_Read = {
        .tick_mode = HW_TICK_CYCLE,
        .tick_buf = Tick_Meas_Read_Buf,
        .tick_max = countof(Tick_Meas_Read_Buf),
};


uint16_t sample_temp_buf[6] = {0};
static meas_sdft_t sdft_state[MEAS_CH_NUM];
static uint16_t    sdft_win[MEAS_SAMPLE_NUM];
static float       sdft_old[MEAS_CH_NUM];

void meas_calc(void)
{
    uint8_t ch;

    hardware_tick_detal_cal(&HW_Tick_Meas_Read);

    /* 写入前取各通道最旧点（将被滑出），写入后取本步最新点，供滑窗 DFT 递推 */
    for (ch = 0; ch < MEAS_CH_NUM; ch++) {
        sdft_old[ch] = (float)meas_get_sample(ch, 0);
    }
    meas_calc_once(sample_temp_buf);        /* 6 点写入 64 点滚动缓存 */

    for (ch = 0; ch < MEAS_CH_NUM; ch++) {
        /* 当前窗（x_win[0] 最旧、x_win[63] 最新）；step 到达 64 时 meas_sdft_update 会
         * 用这 64 点重算一次，抑制浮点累积误差 */
        meas_get_window(ch, sdft_win);
        meas_sdft_update(&sdft_state[ch], (float)sample_temp_buf[ch], sdft_old[ch], sdft_win);
    }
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
    uint8_t ch;

    for (ch = 0; ch < MEAS_CH_NUM; ch++) {
        meas_sdft_init(&sdft_state[ch]);
    }

    rt_event_init(&meas_event, "event", RT_IPC_FLAG_PRIO);

    // 定时器启动后，采样立即开始，只能放在初始化最后，采样计算最前
    wk_tmr1_init();

    while(1)
    {
        rt_event_recv(&meas_event, (MEAS_FLG_CALC_ONCE), RT_EVENT_FLAG_OR | RT_EVENT_FLAG_CLEAR, RT_WAITING_FOREVER, &meas_e_flg);

        if(meas_e_flg & MEAS_FLG_CALC_ONCE){
            meas_calc();
        }
    }

}




/* 命令行查看：msh 里输入 sdft_ctx
 * 打印各通道基波 DFT 实部、虚部、有效值（rms = sqrt(re^2+im^2) / (N/sqrt(2))） */
static int sdft_ctx(int argc, char *argv[])
{
    uint8_t  ch;
    char     text[64];

    snprintf(text, sizeof(text), "ch  re                 im                 rms\r\n");
    rt_kprintf("%s", text);
    for (ch = 0; ch < MEAS_CH_NUM; ch++) {
        snprintf(text, sizeof(text), "%u   %14.4f   %14.4f   %14.4f\r\n",
                 (unsigned)ch, sdft_state[ch].re, sdft_state[ch].im, sdft_state[ch].rms);
        rt_kprintf("%s", text);
    }
    return 0;
}
MSH_CMD_EXPORT(sdft_ctx, sdft_ctx print fundamental re/im/rms);

