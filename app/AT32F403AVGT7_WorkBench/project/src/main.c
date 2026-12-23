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
#include "wk_acc.h"
#include "wk_adc.h"
#include "wk_debug.h"
#include "wk_tmr.h"
#include "wk_usbfs.h"
#include "wk_dma.h"
#include "wk_system.h"

/* private includes ----------------------------------------------------------*/
/* add user code begin private includes */

/* add user code end private includes */

/* private typedef -----------------------------------------------------------*/
/* add user code begin private typedef */

/* add user code end private typedef */

/* private define ------------------------------------------------------------*/
/* add user code begin private define */
#define ADC1_ONEC_SAMPLE_NUM             2
#define ADC3_ONEC_SAMPLE_NUM             2

#define ADC_SAMPLE_CHANNAL               6
#define ADC1_SAMPLE_NUM                  64
/* add user code end private define */

/* private macro -------------------------------------------------------------*/
/* add user code begin private macro */

/* add user code end private macro */

/* private variables ---------------------------------------------------------*/
/* add user code begin private variables */
volatile uint16_t adc1_sample_buf[ADC_SAMPLE_CHANNAL][ADC1_SAMPLE_NUM] = {0};
volatile uint8_t adc1_sample_index = 0;

volatile uint32_t adc1_onec_sample_buf[ADC1_ONEC_SAMPLE_NUM] = {0};
volatile uint16_t adc3_onec_sample_buf[ADC3_ONEC_SAMPLE_NUM] = {0};
// 临时采样缓冲器，从DMA传输种获取后，存到adc_once_sample_buf中，6通道采完后再将数据存入adc1_sample_buf中
volatile uint16_t adc_once_sample_buf[2][ADC_SAMPLE_CHANNAL] = {0};
struct adc_once_temp_str
{
  uint16_t sample_bit_flg;
  uint16_t sample_buf[ADC_SAMPLE_CHANNAL];
};
volatile struct adc_once_temp_str adc_once_temp = {0, {0}};
/* add user code end private variables */

/* private function prototypes --------------------------------------------*/
/* add user code begin function prototypes */
void adc12_dma1_usr_cb(void)
{

  uint32_t word0 = adc1_onec_sample_buf[0];
  uint32_t word1 = adc1_onec_sample_buf[1];

  adc_once_temp.sample_buf[0] = (uint16_t)(word0 & 0xFFFFU);   /* ADC1_IN0 (PA0) */
  adc_once_temp.sample_buf[1] = (uint16_t)(word1 & 0xFFFFU);   /* ADC1_IN1 (PA1) */

  adc_once_temp.sample_buf[2] = (uint16_t)(word0 >> 16);       /* ADC2_IN4 (PA4) */
  adc_once_temp.sample_buf[3] = (uint16_t)(word1 >> 16);       /* ADC2_IN5 (PA5) */

  adc_once_temp.sample_bit_flg |= 1 << 0; /* ADC1_IN0 (PA0) */
  adc_once_temp.sample_bit_flg |= 1 << 1; /* ADC1_IN1 (PA1) */
  adc_once_temp.sample_bit_flg |= 1 << 2; /* ADC2_IN4 (PA4) */
  adc_once_temp.sample_bit_flg |= 1 << 3; /* ADC2_IN5 (PA5) */

  if(adc_once_temp.sample_bit_flg == 0x03F)
  {
    // 6通道采样完成，将数据存入adc1_sample_buf中
    adc1_sample_buf[0][adc1_sample_index] = adc_once_temp.sample_buf[0]; /* ADC1_IN0 (PA0) */
    adc1_sample_buf[1][adc1_sample_index] = adc_once_temp.sample_buf[1]; /* ADC1_IN1 (PA1) */
    adc1_sample_buf[2][adc1_sample_index] = adc_once_temp.sample_buf[2]; /* ADC2_IN4 (PA4) */
    adc1_sample_buf[3][adc1_sample_index] = adc_once_temp.sample_buf[3]; /* ADC2_IN5 (PA5) */
    adc1_sample_buf[4][adc1_sample_index] = adc_once_temp.sample_buf[4]; /* ADC3_IN10 (PC0) */
    adc1_sample_buf[5][adc1_sample_index] = adc_once_temp.sample_buf[5]; /* ADC3_IN11 (PC1) */

    adc1_sample_index++;
    if(adc1_sample_index >= ADC1_SAMPLE_NUM)
    {
      adc1_sample_index = 0;
    }
    adc_once_temp.sample_bit_flg = 0;
  }

  // /* ADC1: low 16 bits of each word */
  // adc1_sample_buf[0][adc1_sample_index] = (uint16_t)(word0 & 0xFFFFU);   /* ADC1_IN0 (PA0) */
  // adc1_sample_buf[1][adc1_sample_index] = (uint16_t)(word1 & 0xFFFFU);   /* ADC1_IN1 (PA1) */

  // /* ADC2: high 16 bits of each word */
  // adc1_sample_buf[2][adc1_sample_index] = (uint16_t)(word0 >> 16);       /* ADC2_IN4 (PA4) */
  // adc1_sample_buf[3][adc1_sample_index] = (uint16_t)(word1 >> 16);       /* ADC2_IN5 (PA5) */

  // adc1_sample_index++;
  // if(adc1_sample_index >= ADC1_SAMPLE_NUM)
  // {
  //   adc1_sample_index = 0;
  // }
}

void adc3_dma1_usr_cb(void)
{
  uint16_t word0 = adc3_onec_sample_buf[0];
  uint16_t word1 = adc3_onec_sample_buf[1];

  adc_once_temp.sample_buf[4] = word0;
  adc_once_temp.sample_buf[5] = word1;
  adc_once_temp.sample_bit_flg |= 1 << 4; /* ADC3_IN10 (PC0) */
  adc_once_temp.sample_bit_flg |= 1 << 5; /* ADC3_IN11 (PC1) */

  if(adc_once_temp.sample_bit_flg == 0x03F)
  {
    // 6通道采样完成，将数据存入adc1_sample_buf中
    adc1_sample_buf[0][adc1_sample_index] = adc_once_temp.sample_buf[0]; /* ADC1_IN0 (PA0) */
    adc1_sample_buf[1][adc1_sample_index] = adc_once_temp.sample_buf[1]; /* ADC1_IN1 (PA1) */
    adc1_sample_buf[2][adc1_sample_index] = adc_once_temp.sample_buf[2]; /* ADC2_IN4 (PA4) */
    adc1_sample_buf[3][adc1_sample_index] = adc_once_temp.sample_buf[3]; /* ADC2_IN5 (PA5) */
    adc1_sample_buf[4][adc1_sample_index] = adc_once_temp.sample_buf[4]; /* ADC3_IN10 (PC0) */
    adc1_sample_buf[5][adc1_sample_index] = adc_once_temp.sample_buf[5]; /* ADC3_IN11 (PC1) */

    adc1_sample_index++;
    if(adc1_sample_index >= ADC1_SAMPLE_NUM)
    {
      adc1_sample_index = 0;
    }
    adc_once_temp.sample_bit_flg = 0;
  }

  // adc1_sample_index++;
  // if(adc1_sample_index >= ADC1_SAMPLE_NUM)
  // {
  //   adc1_sample_index = 0;
  // }
}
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

  /* init adc2 function. */
  wk_adc2_init();

  /* init adc3 function. */
  wk_adc3_init();

  /* init dma1 channel1 */
  wk_dma1_channel1_init();
  /* config dma channel transfer parameter */
  /* user need to modify define values DMAx_CHANNELy_XXX_BASE_ADDR 
     and DMAx_CHANNELy_BUFFER_SIZE in at32xxx_wk_config.h */
  wk_dma_channel_config(DMA1_CHANNEL1, 
                        (uint32_t)&ADC1->odt, 
                        DMA1_CHANNEL1_MEMORY_BASE_ADDR, 
                        DMA1_CHANNEL1_BUFFER_SIZE);
  dma_channel_enable(DMA1_CHANNEL1, TRUE);

  /* init dma1 channel2 */
  wk_dma1_channel2_init();
  /* config dma channel transfer parameter */
  /* user need to modify define values DMAx_CHANNELy_XXX_BASE_ADDR 
     and DMAx_CHANNELy_BUFFER_SIZE in at32xxx_wk_config.h */
  wk_dma_channel_config(DMA1_CHANNEL2, 
                        (uint32_t)&ADC3->odt, 
                        DMA1_CHANNEL2_MEMORY_BASE_ADDR, 
                        DMA1_CHANNEL2_BUFFER_SIZE);
  dma_channel_enable(DMA1_CHANNEL2, TRUE);

  /* init tmr1 function. */
  wk_tmr1_init();

  /* init acc function. */
  wk_acc_init();

  /* init usbfs function. */
  wk_usbfs_init();

  /* add user code begin 2 */

  /* add user code end 2 */

  /* add user code begin 2_1 */

  /* add user code end 2_1 */

  while(1)
  {
    /* add user code begin 3 */

    /* wait for ordinary channel conversion end */
//    while(adc_flag_get(ADC1, ADC_CCE_FLAG) == RESET)
//    {
//    }

//    /* clear conversion end flag */
//    adc_flag_clear(ADC1, ADC_CCE_FLAG);

//    /* read 12-bit right-aligned conversion result (0 ~ 4095) into ring buffer */
//    adc1_sample_buf[adc1_sample_index] = adc_ordinary_conversion_data_get(ADC1);

//    /* advance ring buffer index, wrap around after ADC1_SAMPLE_NUM samples */
//    adc1_sample_index++;
//    if(adc1_sample_index >= ADC1_SAMPLE_NUM)
//    {
//      adc1_sample_index = 0;
//    }

    /* add user code end 3 */
  }
}

  /* add user code begin 4 */

  /* add user code end 4 */
