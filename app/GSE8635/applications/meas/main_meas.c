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

uint32_t Tick_Meas_Delta_Buf[1000];
struct HW_Tick_Str HW_Tick_Delta_Read = {
        .tick_mode = HW_TICK_CYCLE,
        .tick_buf = Tick_Meas_Delta_Buf,
        .tick_max = countof(Tick_Meas_Delta_Buf),
};


uint16_t sample_temp_buf[6] = {0};
static meas_sdft_t sdft_state[MEAS_CH_NUM] = {0};
static float       sdft_old[MEAS_CH_NUM];
static uint8_t     sdft_reset_ch;                       /* 下一个待重算通道，0..MEAS_CH_NUM-1 轮转 */

/* 各通道校准系数：真实值 = 码值有效值 × k。ch0..2 电压(0.1V), ch3..5 电流(0.001A) */
static float       meas_k[MEAS_CH_NUM] = {1.0, 1.0, 1.0, 1.0, 1.0, 1.0};

/* 校准：各通道标准值（电压 0.1V 单位 2200，电流 0.001A 单位 1000） */
static const float meas_cali_std[MEAS_CH_NUM] = {2200.0, 2200.0, 2200.0, 1000.0, 1000.0, 1000.0};

/* 执行一次校准：取最近 SDFT_CALI_POINTS 窗滑动平均，按各通道标准值算系数并更新 meas_k。
 * 由测量线程在收到 MEAS_FLG_CALI_STEP 事件后调用。 */
void meas_cali_do(void)
{
    for (uint8_t ch = 0; ch < MEAS_CH_NUM; ch++) {
        float avg = meas_cali_avg(ch);
        float k   = meas_cali_k(meas_cali_std[ch], avg);
        if (k > 0.0) {
            meas_k[ch] = k;
        }
    }
}

// 执行这个接口大致需要120us
void meas_calc(void)
{
    hardware_tick_detal_cal(&HW_Tick_Meas_Read);
    hardware_tick_start(&HW_Tick_Delta_Read);

    /* 写入前取各通道最旧点（将被滑出），写入后取本步最新点，供滑窗 DFT 递推 */
    for (uint8_t ch = 0; ch < MEAS_CH_NUM; ch++) {
        sdft_old[ch] = (float)meas_get_sample(ch, 0);
    }
    meas_calc_once(sample_temp_buf);        /* 6 点写入 64 点滚动缓存 */

    for (uint8_t ch = 0; ch < MEAS_CH_NUM; ch++) {
        meas_sdft_update(&sdft_state[ch], (float)sample_temp_buf[ch], sdft_old[ch], meas_k[ch]);
    }

    /* 重算分摊：每步只重算当前轮到的通道（step 已满 SDFT_RESET_STEP），
     * 6 步内 6 个通道各重算一次，避免单步内同时重算 6 通道的长尖峰 */
    if (sdft_state[sdft_reset_ch].step >= SDFT_RESET_STEP) {
        /* 当前窗（x_win[0] 最旧、x_win[63] 最新） */
        meas_sdft_reset(&sdft_state[sdft_reset_ch], meas_get_window(sdft_reset_ch));
        sdft_reset_ch++;
        if (sdft_reset_ch >= MEAS_CH_NUM) {
            sdft_reset_ch = 0;
        }
    }

//    /* 每过一个整窗（step==0，即每 64 点）记录一次码值有效值，维护最近 10 窗滑动和 */
//    if (sdft_state[0].step == 0) {
//        meas_cali_add(sdft_state);
//    }

    hardware_tick_stop(&HW_Tick_Delta_Read);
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

    // 定时器启动后，采样立即开始，只能放在初始化最后，采样计算最前
    wk_tmr1_init();

    while(1)
    {
        rt_event_recv(&meas_event, (MEAS_FLG_CALC_ONCE | MEAS_FLG_CALI_STEP), RT_EVENT_FLAG_OR | RT_EVENT_FLAG_CLEAR, RT_WAITING_FOREVER, &meas_e_flg);

        if(meas_e_flg & MEAS_FLG_CALC_ONCE){
            meas_calc();
        }
        if(meas_e_flg & MEAS_FLG_CALI_STEP){
            meas_cali_do();
        }
    }

}




/* 命令行查看：msh 里输入 sdft_ctx
 * 打印各通道基波 DFT 实部、虚部、有效值（rms = sqrt(re^2+im^2) / (N/sqrt(2))） */
static int sdft_ctx(int argc, char *argv[])
{
    char     text[64];

    snprintf(text, sizeof(text), "ch  re                 im                 rms\r\n");
    rt_kprintf("%s", text);
    for (uint8_t ch = 0; ch < MEAS_CH_NUM; ch++) {
        snprintf(text, sizeof(text), "%u   %14.4f   %14.4f   %14.4f\r\n",
                 (unsigned)ch, sdft_state[ch].re, sdft_state[ch].im, sdft_state[ch].rms);
        rt_kprintf("%s", text);
    }
    return 0;
}
MSH_CMD_EXPORT(sdft_ctx, sdft_ctx print fundamental re/im/rms);


/* 命令行校准：msh 里输入 sdft_cali
 * 只向测量线程发送 MEAS_FLG_CALI_STEP 事件，由测量线程调用 meas_cali_do() 完成校准。
 * 直接执行，不确认。 */
static int sdft_cali(int argc, char *argv[])
{
    rt_event_send(&meas_event, MEAS_FLG_CALI_STEP);
    return 0;
}
MSH_CMD_EXPORT(sdft_cali, sdft_cali request calibrate each channel gain);

