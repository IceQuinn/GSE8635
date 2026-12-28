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


#include <stdint.h>

#include "main_wk_init.h"
#include "sys.h"
#include "main_meas.h"



/* 应用线程创建参数表。 */
typedef struct User_Thread_Table {
    char        *name;                                  /**< the name of thread */
    void        (*entry)(void *parameter);              /**entry the entry function of thread*/
    void        *parameter;                             /**parameter the parameter of thread enter function*/
    uint32_t stack_size;                                /**stack_size the size of thread stack*/
    uint8_t priority;                                   /**priority the priority of thread*/
    uint32_t tick;                                      /**tick the time slice if there are same priority thread*/
} user_thread_table_typedef;

const user_thread_table_typedef user_thread_table[] = {
     {"main_meas",     main_meas_entry,      RT_NULL,    1024,   17, 15},    /* 采集计算 */

};

/* 按线程参数表依次创建并启动全部应用线程。 */
void user_thread_init(void)
{
    rt_thread_t tid1 = RT_NULL;
    uint16_t index;

    /* 遍历线程表，每次创建并启动一个应用线程。 */
    for(index = 0U; index < countof(user_thread_table); ++index) {
        tid1 = rt_thread_create(user_thread_table[index].name,
                                user_thread_table[index].entry,
                                user_thread_table[index].parameter,
                                user_thread_table[index].stack_size,
                                user_thread_table[index].priority,
                                user_thread_table[index].tick);

        /* 线程对象创建成功时立即启动线程。 */
        if(tid1 != RT_NULL) {
            rt_thread_startup(tid1);
        }
        /* 线程对象创建失败时记录线程名称，后续线程仍继续创建。 */
        else {
            LOG_E("%s thread create fail", user_thread_table[index].name);
        }
    }
}


int main(void)
{
    main_wk_init();


    user_thread_init();           /* 基础资源就绪后创建应用线程。 */

    LOG_D("Hello RT-Thread!");

    return RT_EOK;
}
