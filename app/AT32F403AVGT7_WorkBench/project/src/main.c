/* add user code begin Header */
/**
  **************************************************************************
  * @file     main.c
  * @brief    main program
  **************************************************************************
  *
  * Copyright (c) 2025, Artery Technology, All rights reserved.
  * SPDX-License-Identifier: BSD-3-Clause
  *
  **************************************************************************
  */
/* add user code end Header */

/* Includes ------------------------------------------------------------------*/
#include "at32f403a_407_wk_config.h"
#include "wk_adc.h"
#include "wk_debug.h"
#include "wk_tmr.h"
#include "wk_system.h"

/* private includes ----------------------------------------------------------*/
/* add user code begin private includes */

/* add user code end private includes */

/* private typedef -----------------------------------------------------------*/
/* add user code begin private typedef */

/* add user code end private typedef */

/* private define ------------------------------------------------------------*/
/* add user code begin private define */
#define ADC1_SAMPLE_NUM                  80U

/* add user code end private define */

/* private macro -------------------------------------------------------------*/
/* add user code begin private macro */

/* add user code end private macro */

/* private variables ---------------------------------------------------------*/
/* add user code begin private variables */
static volatile uint16_t adc1_sample_buf[ADC1_SAMPLE_NUM] = {0};
static volatile uint8_t adc1_sample_index = 0;

/* add user code end private variables */

/* private function prototypes --------------------------------------------*/
/* add user code begin function prototypes */

/* add user code end function prototypes */

/* private user code ---------------------------------------------------------*/
/* add user code begin 0 */

/* add user code end 0 */

/**
  * @brief main function.
  * @param  none
  * @retval none
  */
int main(void)
{
  /* add user code begin 1 */

  /* add user code end 1 */

  /* system clock config. */
  wk_system_clock_config();

  /* config periph clock. */
  wk_periph_clock_config();

  /* init debug function. */
  wk_debug_config();

  /* nvic config. */
  wk_nvic_config();

  /* timebase config for
     void wk_delay_us(uint32_t delay);
     void wk_delay_ms(uint32_t delay); */
  wk_timebase_init();

  /* init adc1 function. */
  wk_adc1_init();

  /* init tmr3 function. */
  wk_tmr3_init();

  /* add user code begin 2 */

  /* add user code end 2 */

  /* add user code begin 2_1 */

  /* add user code end 2_1 */

  while(1)
  {
    /* add user code begin 3 */

    /* wait for ordinary channel conversion end */
    while(adc_flag_get(ADC1, ADC_CCE_FLAG) == RESET)
    {
    }

    /* clear conversion end flag */
    adc_flag_clear(ADC1, ADC_CCE_FLAG);

    /* read 12-bit right-aligned conversion result (0 ~ 4095) into ring buffer */
    adc1_sample_buf[adc1_sample_index] = adc_ordinary_conversion_data_get(ADC1);

    /* advance ring buffer index, wrap around after ADC1_SAMPLE_NUM samples */
    adc1_sample_index++;
    if(adc1_sample_index >= ADC1_SAMPLE_NUM)
    {
      adc1_sample_index = 0;
    }

    /* add user code end 3 */
  }
}

  /* add user code begin 4 */

  /* add user code end 4 */
