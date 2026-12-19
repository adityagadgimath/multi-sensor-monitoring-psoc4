/******************************************************************************
 * File Name:   main.c
 *
 * Description: This is the source code for the Empty PSOC4  Application
 *              for ModusToolbox.
 *
 * Related Document: See README.md
 *
 *
 ******************************************************************************
 * (c) 2020-2026, Infineon Technologies AG, or an affiliate of Infineon
 * Technologies AG. All rights reserved.
 * This software, associated documentation and materials ("Software") is
 * owned by Infineon Technologies AG or one of its affiliates ("Infineon")
 * and is protected by and subject to worldwide patent protection, worldwide
 * copyright laws, and international treaty provisions. Therefore, you may use
 * this Software only as provided in the license agreement accompanying the
 * software package from which you obtained this Software. If no license
 * agreement applies, then any use, reproduction, modification, translation, or
 * compilation of this Software is prohibited without the express written
 * permission of Infineon.
 *
 * Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE
 * IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
 * INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF
 * THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A
 * SPECIFIC USE/PURPOSE OR MERCHANTABILITY.
 * Infineon reserves the right to make changes to the Software without notice.
 * You are responsible for properly designing, programming, and testing the
 * functionality and safety of your intended application of the Software, as
 * well as complying with any legal requirements related to its use. Infineon
 * does not guarantee that the Software will be free from intrusion, data theft
 * or loss, or other breaches ("Security Breaches"), and Infineon shall have
 * no liability arising out of any Security Breaches. Unless otherwise
 * explicitly approved by Infineon, the Software may not be used in any
 * application where a failure of the Product or any consequences of the use
 * thereof can reasonably be expected to result in personal injury.
 *****************************************************************************/

#include <stdint.h>

/* =========================================
   PERIPHERAL CLOCK REGISTERS
   ========================================= */

#define PERI_DIV_CMD             (*(volatile uint32_t *)0x40010000UL)

#define PERI_PCLK_CTL3           (*(volatile uint32_t *)0x4001010CUL)
#define PERI_PCLK_CTL6           (*(volatile uint32_t *)0x40010118UL)
#define PERI_PCLK_CTL8           (*(volatile uint32_t *)0x40010120UL)
#define PERI_PCLK_CTL18          (*(volatile uint32_t *)0x40010148UL)

#define PERI_DIV_16_CTL1         (*(volatile uint32_t *)0x40010304UL)
#define PERI_DIV_16_CTL2         (*(volatile uint32_t *)0x40010308UL)
#define PERI_DIV_16_CTL3         (*(volatile uint32_t *)0x4001030CUL)
#define PERI_DIV_16_CTL4         (*(volatile uint32_t *)0x40010310UL)


/* =========================================
   GPIO REGISTERS
   ========================================= */

#define HSIOM_PRT7_PORT_SEL      (*(volatile uint32_t *)0x40020700UL)
#define GPIO_PRT7_PC             (*(volatile uint32_t *)0x40040708UL)

#define GPIO_PRT2_PC             (*(volatile uint32_t *)0x40040208UL)

#define HSIOM_PORT_SEL3          (*(volatile uint32_t *)0x40020300UL)
#define GPIO_PRT3_PC             (*(volatile uint32_t *)0x40040308UL)

#define GPIO_PRT5_DR             (*(volatile uint32_t *)0x40040500UL)
#define GPIO_PRT5_PC             (*(volatile uint32_t *)0x40040508UL)


/* =========================================
   TCPWM REGISTERS
   ========================================= */

#define TCPWM_CTRL               (*(volatile uint32_t *)0x40200000UL)
#define TCPWM_CMD                (*(volatile uint32_t *)0x40200008UL)

#define TCPWM_CNT0_CTRL          (*(volatile uint32_t *)0x40200100UL)
#define TCPWM_CNT0_COUNTER       (*(volatile uint32_t *)0x40200108UL)
#define TCPWM_CNT0_PERIOD        (*(volatile uint32_t *)0x40200114UL)

#define TCPWM_CNT0_INTR          (*(volatile uint32_t *)0x40200130UL)
#define TCPWM_CNT0_INTR_MASK     (*(volatile uint32_t *)0x40200138UL)

/* Counter 2 : breathing PWM on the user LED pin P3.4 */
#define TCPWM_CNT2_CTRL          (*(volatile uint32_t *)0x40200180UL)
#define TCPWM_CNT2_COUNTER       (*(volatile uint32_t *)0x40200188UL)
#define TCPWM_CNT2_CC            (*(volatile uint32_t *)0x4020018CUL)
#define TCPWM_CNT2_CC_BUFF       (*(volatile uint32_t *)0x40200190UL)
#define TCPWM_CNT2_PERIOD        (*(volatile uint32_t *)0x40200194UL)
#define TCPWM_CNT2_TR_CTRL2      (*(volatile uint32_t *)0x402001A8UL)
#define TCPWM_CNT2_INTR          (*(volatile uint32_t *)0x402001B0UL)
#define TCPWM_CNT2_INTR_MASK     (*(volatile uint32_t *)0x402001B8UL)


/* =========================================
   SCB3 (UART) REGISTERS
   ========================================= */

#define SCB3_CTRL                (*(volatile uint32_t *)0x40270000UL)
#define SCB3_UART_CTRL           (*(volatile uint32_t *)0x40270040UL)
#define SCB3_UART_TX_CTRL        (*(volatile uint32_t *)0x40270044UL)
#define SCB3_TX_CTRL             (*(volatile uint32_t *)0x40270200UL)
#define SCB3_TX_FIFO_CTRL        (*(volatile uint32_t *)0x40270204UL)
#define SCB3_TX_FIFO_STATUS      (*(volatile uint32_t *)0x40270208UL)
#define SCB3_TX_FIFO_WR          (*(volatile uint32_t *)0x40270240UL)


/* =========================================
   SAR ADC REGISTERS
   ========================================= */

#define SAR_CTRL                 (*(volatile uint32_t *)0x403A0000UL)
#define SAR_SAMPLE_CTRL          (*(volatile uint32_t *)0x403A0004UL)
#define SAR_SAMPLE_TIME01        (*(volatile uint32_t *)0x403A0010UL)

#define SAR_CHAN_EN              (*(volatile uint32_t *)0x403A0020UL)
#define SAR_START_CTRL           (*(volatile uint32_t *)0x403A0024UL)

#define SAR_CHAN0_CONFIG         (*(volatile uint32_t *)0x403A0080UL)
#define SAR_CHAN1_CONFIG         (*(volatile uint32_t *)0x403A0084UL)
#define SAR_CHAN2_CONFIG         (*(volatile uint32_t *)0x403A0088UL)

#define SAR_CHAN0_RESULT         (*(volatile uint32_t *)0x403A0180UL)
#define SAR_CHAN1_RESULT         (*(volatile uint32_t *)0x403A0184UL)
#define SAR_CHAN2_RESULT         (*(volatile uint32_t *)0x403A0188UL)

#define SAR_INTR                 (*(volatile uint32_t *)0x403A0210UL)
#define SAR_INTR_MASK            (*(volatile uint32_t *)0x403A0218UL)

#define SAR_MUX_SWITCH0          (*(volatile uint32_t *)0x403A0300UL)
#define SAR_MUX_SWITCH_HW_CTRL   (*(volatile uint32_t *)0x403A0340UL)


/* =========================================
   NVIC REGISTERS
   ========================================= */

#define CM0P_ISER                (*(volatile uint32_t *)0xE000E100UL)
#define CM0P_ICPR                (*(volatile uint32_t *)0xE000E280UL)

#define CM0P_IPR4                (*(volatile uint32_t *)0xE000E410UL)
#define CM0P_IPR6                (*(volatile uint32_t *)0xE000E418UL)


volatile uint8_t  send_flag = 0;
volatile uint8_t  adc_flag  = 0;

volatile uint16_t pot_raw  = 0;
volatile uint16_t vin_raw  = 0;
volatile uint16_t temp_raw = 0;

uint32_t pot_mv   = 0;
uint32_t vin_mv   = 0;
uint32_t temp_x10 = 0;

uint8_t scan_count = 0;

volatile uint16_t pwm_cc = 0;
volatile uint8_t fade_direction = 1;
volatile uint8_t breath_tick = 0;      /* counts 1 ms PWM periods up to 10 ms */


/* =========================================
   CLOCKS (24 MHz main clock)
   ========================================= */

static void SARADC_Clock_Init(void)
{
    /* Disable divider 3: integer divider, index 3 */
    PERI_DIV_CMD = (1UL << 30) |
                   (1UL << 6)  |
                   3UL;

    PERI_DIV_16_CTL3 = (2UL << 8);               /* 24 MHz / 3 = 8 MHz */

    /* Enable divider 3, synchronized to HFCLK */
    PERI_DIV_CMD = (1UL << 31) |
                   (3UL << 14) |
                   (63UL << 8) |
                   (1UL << 6) |
                   3UL;

    PERI_PCLK_CTL18 = (1UL << 6) | 3UL;
}

static void Clock_Init(void)
{
    PERI_DIV_CMD =(1UL << 30)|(1UL << 6)|(2UL << 0);

    PERI_DIV_16_CTL2 =(249UL << 8) | (1UL << 0);   /* 24 MHz / 250 = 96 kHz, OVS 10 -> 9600 baud */
                                                   /* for 48 MHz use 499 */

    PERI_DIV_CMD = (1UL << 31) |(3UL << 14) |(63UL << 8) |(1UL << 6) | (2UL << 0);

    PERI_PCLK_CTL3 =(1UL << 6) |(2UL << 0);
}

static void TCPWM_Clock_Init(void)
{
    PERI_DIV_CMD =(1UL << 30)|(1UL << 6)|(1UL << 0);

    PERI_DIV_16_CTL1 =(749UL << 8) | (1UL << 0);   /* 24 MHz / 750 = 32 kHz */
                                                   /* for 48 MHz use 1499   */

    PERI_DIV_CMD = (1UL << 31) |(3UL << 14) |(63UL << 8) |(1UL << 6) | (1UL << 0);

    PERI_PCLK_CTL6 =(1UL << 6) |(1UL << 0);
}

static void TCPWM2_Clock_Init(void)
{
    /* Disable 16-bit integer divider 4 */
    PERI_DIV_CMD =(1UL << 30) |(1UL << 6)  | (4UL << 0);

    /* Configure divider 4: 24 MHz / 24 = 1 MHz */
    PERI_DIV_16_CTL4 =(23UL << 8);                 /* for 48 MHz use 47 */

    /* Enable divider 4 and synchronize it with HFCLK */
    PERI_DIV_CMD =(1UL << 31) |(3UL << 14) |(63UL << 8) |(1UL << 6) |(4UL << 0);

    /* Route divider 4 to TCPWM2 */
    PERI_PCLK_CTL8 =(1UL << 6) |(4UL << 0);
}


/* =========================================
   GPIO
   ========================================= */

static void GPIO_Init(void)
{
    /* UART TX on P7.1 */
    HSIOM_PRT7_PORT_SEL |=(0x9UL<<4);
    GPIO_PRT7_PC &= ~(0x7UL << 3);
    GPIO_PRT7_PC |=  (0x6UL << 3);

    /* ADC pins P2.0, P2.1, P2.2 : high-z analog */
    GPIO_PRT2_PC &= ~(0x7UL << 0);
    GPIO_PRT2_PC &= ~(0x7UL << 3);
    GPIO_PRT2_PC &= ~(0x7UL << 6);

    /* LEDs on P5.0, P5.1, P5.2 : strong drive, off */
    GPIO_PRT5_DR &= ~((1UL << 0) | (1UL << 1) | (1UL << 2));

    GPIO_PRT5_PC &= ~(0x7UL << 0);
    GPIO_PRT5_PC &= ~(0x7UL << 3);
    GPIO_PRT5_PC &= ~(0x7UL << 6);

    GPIO_PRT5_PC |=  (0x6UL << 0);
    GPIO_PRT5_PC |=  (0x6UL << 3);
    GPIO_PRT5_PC |=  (0x6UL << 6);

    /* Select TCPWM2 line 0 for P3[4] (user LED) */
    HSIOM_PORT_SEL3 |=(0X8UL<<16);

    /* Configure P3[4] as Strong Drive */
    GPIO_PRT3_PC |= (6UL << 12);
}


/* =========================================
   UART
   ========================================= */

static void SCB3_Init(void)
{
    SCB3_CTRL &=~(0xFUL<<0);
    SCB3_CTRL |=(9UL<<0);                      /* OVS = 10 */

    SCB3_CTRL &=~(0X3UL<<24);
    SCB3_CTRL |=(0X2UL<<24);                   /* UART mode */

    SCB3_UART_CTRL &=~(0X3UL<<24);

    SCB3_TX_CTRL &=~(0X1UL<<8);

    SCB3_TX_CTRL &=~(0XFUL<<0);
    SCB3_TX_CTRL |=(0X7UL<<0);                 /* 8 data bits */

    SCB3_TX_FIFO_CTRL &=~(0X1UL<<17);

    SCB3_UART_TX_CTRL &= ~(0x7UL<<0);
    SCB3_UART_TX_CTRL |= (0x2UL<<0);           /* 1 stop bit */

    SCB3_UART_TX_CTRL &= ~(1UL << 5);          /* no parity */

    SCB3_TX_FIFO_CTRL |=  (1UL << 16);
    SCB3_TX_FIFO_CTRL &= ~(1UL << 16);

    SCB3_CTRL |= (1UL << 31);
}

static void UART_Write_Char(char c)
{
    while ((SCB3_TX_FIFO_STATUS & 0x1FUL) >= 8UL)
    {
        /* Wait */
    }

    SCB3_TX_FIFO_WR = (uint32_t)(uint8_t)c;
}

static void UART_Write_String(const char *s)
{
    while (*s != '\0')
    {
        UART_Write_Char(*s);
        s++;
    }
}

static void UART_Write_Number(uint32_t n)
{
    char buf[11];
    uint8_t i = 0;

    if (n == 0UL)
    {
        UART_Write_Char('0');
        return;
    }

    while (n != 0UL)
    {
        buf[i] = (char)('0' + (n % 10UL));
        n = n / 10UL;
        i++;
    }

    while (i != 0)
    {
        i--;
        UART_Write_Char(buf[i]);
    }
}


/* =========================================
   SAR ADC : 3 channels, P2.0 pot, P2.1 divider, P2.2 LM35
   ========================================= */

static void ADC_Init(void)
{
    /* Disable ADC before configuration */
    SAR_CTRL = 0u;

    /* VREF = VDDA, negative input = VSSA, sequencer controls the switches */
    SAR_CTRL |= (7UL << 4);

    /* P2.0, P2.1, P2.2 to vplus and VSSA to vminus */
    SAR_MUX_SWITCH0 |= (1UL << 16);
    SAR_MUX_SWITCH0 |= (1UL << 0);
    SAR_MUX_SWITCH0 |= (1UL << 1);
    SAR_MUX_SWITCH0 |= (1UL << 2);

    /* Enable sequencer control of analog switches */
    SAR_MUX_SWITCH_HW_CTRL |= (1UL << 16);
    SAR_MUX_SWITCH_HW_CTRL |= (1UL << 0);
    SAR_MUX_SWITCH_HW_CTRL |= (1UL << 1);
    SAR_MUX_SWITCH_HW_CTRL |= (1UL << 2);

    /* Channel 0 : pot,     SARMUX port, pin 0, averaging on */
    SAR_CHAN0_CONFIG = (1UL << 10) | (0UL << 4) | (0UL << 0);

    /* Channel 1 : divider, SARMUX port, pin 1, averaging on */
    SAR_CHAN1_CONFIG = (1UL << 10) | (0UL << 4) | (1UL << 0);

    /* Channel 2 : LM35,    SARMUX port, pin 2, averaging on */
    SAR_CHAN2_CONFIG = (1UL << 10) | (0UL << 4) | (2UL << 0);

    /* One scan per trigger, 16 samples averaged, result kept in 12 bit scale */
    SAR_SAMPLE_CTRL = (1UL << 7) | (3UL << 4);

    /* Acquisition sample-time setting */
    SAR_SAMPLE_TIME01 = 16UL;

    SAR_INTR |= (1UL << 0);
    SAR_INTR_MASK |= (1UL << 0);

    /* Enable channels 0, 1, 2 */
    SAR_CHAN_EN = 0x7UL;

    /* Enable SAR ADC after configuration */
    SAR_CTRL |= (1UL << 31);
}

void pass_0_interrupt_sar_IRQHandler(void)
{
    if ((SAR_INTR & (1UL << 0)) != 0UL)
    {
        SAR_INTR = (1UL << 0);

        pot_raw  = (uint16_t)SAR_CHAN0_RESULT;
        vin_raw  = (uint16_t)SAR_CHAN1_RESULT;
        temp_raw = (uint16_t)SAR_CHAN2_RESULT;

        adc_flag = 1;
    }
}


/* =========================================
   TIMER : 500 ms
   ========================================= */

static void TCPWM0_Init(void)
{

    TCPWM_CTRL &= ~(1UL << 0);

    TCPWM_CNT0_COUNTER = 0UL;

    TCPWM_CNT0_CTRL = 0UL;

    TCPWM_CNT0_PERIOD = 15999UL;               /* 32 kHz x 0.5 s = 16000 counts */

    TCPWM_CNT0_INTR = (1UL << 0);

    TCPWM_CNT0_INTR_MASK = (1UL << 0);

    TCPWM_CTRL |= (1UL << 0);

    TCPWM_CMD = (1UL << 24);
}

void tcpwm_interrupts_0_IRQHandler(void)
{
    if ((TCPWM_CNT0_INTR & (1UL << 0)) != 0UL)
    {
        TCPWM_CNT0_INTR = (1UL << 0);
        SAR_START_CTRL |= (1UL << 0);          /* start one scan of the 3 channels */
    }
}

/* =========================================
   BREATHING PWM : user LED P3.4, TCPWM counter 2
   ========================================= */

static void TCPWM2_Init(void)
{
    /* Disable Counter 2 */
    TCPWM_CTRL &= ~(1UL << 2);

    /* Reset counter */
    TCPWM_CNT2_COUNTER = 0UL;

    /* PWM mode + AUTO_RELOAD_CC */
    TCPWM_CNT2_CTRL = (4UL << 24) | (1UL << 0);

    /* PWM period = 999 : 1 MHz / 1000 = 1 kHz, one period = 1 ms */
    TCPWM_CNT2_PERIOD = 999UL;

    /* Initial compare values */
    TCPWM_CNT2_CC = 0UL;
    TCPWM_CNT2_CC_BUFF =0UL;

    /* Set output HIGH on overflow and LOW on compare match */
    TCPWM_CNT2_TR_CTRL2 = (1UL << 0);

    /* Terminal count interrupt every 1 ms, used as the breathing time base */
    TCPWM_CNT2_INTR = (1UL << 0);
    TCPWM_CNT2_INTR_MASK = (1UL << 0);

    /* Enable Counter 2 */
    TCPWM_CTRL |= (1UL << 2);

    /* Start Counter 2 */
    TCPWM_CMD = (1UL << 26);
}

static void Breathing_Update(void)
{
    if (fade_direction == 1)
    {
        pwm_cc += 2;

        if (pwm_cc >= 998)
        {
            pwm_cc = 998;
            fade_direction = 0;
        }
    }
    else
    {
        pwm_cc -= 2;

        if (pwm_cc == 0)
        {
            fade_direction = 1;
        }
    }

    TCPWM_CNT2_CC= pwm_cc;
}

void tcpwm_interrupts_2_IRQHandler(void)
{
    if (TCPWM_CNT2_INTR & (1UL << 0))
    {
        /* Clear terminal count interrupt */
        TCPWM_CNT2_INTR = (1UL << 0);

        breath_tick++;

        if (breath_tick >= 10)                 /* 10 x 1 ms = 10 ms step */
        {
            breath_tick = 0;

            /* Update LED brightness */
            Breathing_Update();
        }
    }
}

static void NVIC_TCPWM2_Init(void)
{
    CM0P_IPR4 |= (2UL << 30);                  /* IRQ 19 : lowest priority of the three */
    CM0P_ICPR = (1UL << 19);                   /* Clear pending IRQ 19 */
    CM0P_ISER = (1UL << 19);                   /* Enable IRQ 19 */
}

static void NVIC_TCPWM0_Init(void)
{
    CM0P_IPR4 &=~(3UL<<14);
    CM0P_IPR6 |=(1UL<<14);
    CM0P_ICPR = (1UL << 17);
    CM0P_ICPR = (1UL << 25);
    CM0P_ISER = (1UL << 25);
    CM0P_ISER = (1UL << 17);
}

static void enable_global_irq(void)
{
    __asm volatile ("cpsie i");
}


/* =========================================
   CALCULATION AND LEDS
   ========================================= */

static void Calculate(void)
{
    uint32_t pin_mv;

    /* single ended range is 0 to 2047 for 0 V to VDDA (3300 mV) */
    pot_mv = ((uint32_t)pot_raw * 3300UL) / 2047UL;

    /* divider: 10k on top, 10k at bottom, so Vin = pin voltage x 20000 / 10000 */
    pin_mv = ((uint32_t)vin_raw * 3300UL) / 2047UL;
    vin_mv = (pin_mv * 20000UL) / 10000UL;

    /* LM35 : 10 mV per C, so mV = temperature in 0.1 C */
    temp_x10 = ((uint32_t)temp_raw * 3300UL) / 2047UL;
}

static void LED_Update(void)
{
    /* Pot LED on P5.0 : ON above 2000 mV, OFF below 1800 mV */
    if (pot_mv >= 2000UL)
    {
        GPIO_PRT5_DR |= (1UL << 0);
    }
    else if (pot_mv <= 1800UL)
    {
        GPIO_PRT5_DR &= ~(1UL << 0);
    }

    /* Voltage divider LED on P5.1 : ON above 5000 mV, OFF below 4800 mV */
    if (vin_mv >= 5000UL)
    {
        GPIO_PRT5_DR |= (1UL << 1);
    }
    else if (vin_mv <= 4800UL)
    {
        GPIO_PRT5_DR &= ~(1UL << 1);
    }

    /* Temperature LED on P5.2 : ON above 40.0 C, OFF below 38.0 C */
    if (temp_x10 >= 400UL)
    {
        GPIO_PRT5_DR |= (1UL << 2);
    }
    else if (temp_x10 <= 380UL)
    {
        GPIO_PRT5_DR &= ~(1UL << 2);
    }
}


int main(void)
{
    GPIO_Init();

    /* Configure SAR ADC clock: 8 MHz */
    SARADC_Clock_Init();

    /* Configure UART clock: 96 kHz */
    Clock_Init();

    /* Configure TCPWM clock: 32 kHz */
    TCPWM_Clock_Init();

    /* Configure breathing PWM clock: 1 MHz */
    TCPWM2_Clock_Init();

    SCB3_Init();

    /* Initialize SAR ADC, 3 channels */
    ADC_Init();

    /* Initialize TCPWM Counter 0 : 500 ms */
    TCPWM0_Init();

    /* Initialize TCPWM Counter 2 : breathing PWM on P3.4 */
    TCPWM2_Init();

    /* Enable TCPWM0 and SAR interrupts in NVIC */
    NVIC_TCPWM0_Init();
    NVIC_TCPWM2_Init();

    /* Enable global interrupts */
    enable_global_irq();

    while (1)
    {
        if (adc_flag)
        {
            adc_flag = 0;

            Calculate();
            LED_Update();

            scan_count++;

            if (scan_count >= 2)               /* every 2nd scan = 1 s */
            {
                scan_count = 0;
                send_flag = 1;
            }
        }

        if (send_flag)
        {
            send_flag = 0;

            UART_Write_String("POT=");
            UART_Write_Number(pot_mv);
            UART_Write_String(" mV  VIN=");
            UART_Write_Number(vin_mv);
            UART_Write_String(" mV  TEMP=");
            UART_Write_Number(temp_x10 / 10UL);
            UART_Write_Char('.');
            UART_Write_Number(temp_x10 % 10UL);
            UART_Write_String(" C\r\n");
        }
    }
}