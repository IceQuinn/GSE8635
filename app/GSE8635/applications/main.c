/*
 * Copyright (c) 2006-2026, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-12-18     RT-Thread    first version
 */

#include <rtthread.h>

#define DBG_TAG "main"
#define DBG_LVL DBG_LOG
#include <rtdbg.h>

#include <finsh.h>

int main(void)
{

    rt_thread_mdelay(2000);

//    rt_device_t dev = rt_device_find("vcom");
//    rt_device_open(dev, RT_DEVICE_OFLAG_RDWR | RT_DEVICE_FLAG_INT_RX);
//    while (1) {
//        rt_device_write(dev, 0, "vcom test\r\n", 11);
//        rt_thread_mdelay(1000);
//    }

    rt_console_set_device("vcom");

    finsh_set_device("vcom");


    rt_thread_mdelay(1000);
    int count = 1;

    while (count++)
    {
        LOG_D("Hello RT-Thread!");
        rt_thread_mdelay(1000);
    }

    return RT_EOK;
}
