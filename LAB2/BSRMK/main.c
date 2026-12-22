// ЛБ2
#include <K1921VG015.h>
#include <stdint.h>
#include <system_k1921vg015.h>

#define LED1_PIN       4
#define LED2_PIN       5
#define LED1_MSK       (1U << LED1_PIN)
#define LED2_MSK       (1U << LED2_PIN)
#define BIT_PERIOD_MS  500U

static const uint8_t sequence1[] = {0x55,0x55}; //01010101 01010101
static const uint8_t sequence2[] = {0x11, 0x11}; //00010001 00010001

static uint32_t byte_index = 0;
static uint8_t bit_mask = 0x80;

void TMR32_IRQHandler(void);

void LED_Init(void)
{
    RCU->CGCFGAHB_bit.GPIOBEN = 1;
    RCU->RSTDISAHB_bit.GPIOBEN = 1;
    GPIOB->ALTFUNCCLR = LED1_MSK | LED2_MSK;
    GPIOB->DATAOUTCLR = LED1_MSK | LED2_MSK;
    GPIOB->OUTENSET = LED1_MSK | LED2_MSK;
}

void LED_ShowBits(void)
{
    if (sequence1[byte_index] & bit_mask)
    {
        GPIOB->DATAOUTSET = LED1_MSK;
    }
    else
    {
        GPIOB->DATAOUTCLR = LED1_MSK;
    }

    if (sequence2[byte_index] & bit_mask)
    {
        GPIOB->DATAOUTSET = LED2_MSK;
    }
    else
    {
        GPIOB->DATAOUTCLR = LED2_MSK;
    }
}

void TMR32_Init(void)
{
    RCU->CGCFGAPB_bit.TMR32EN = 1;
    RCU->RSTDISAPB_bit.TMR32EN = 1;
    TMR32->CTRL_bit.MODE = 0;
    TMR32->CTRL_bit.CLR = 1;
    TMR32->CTRL_bit.CLR = 0;
    TMR32->CTRL_bit.DIV = 0;

    TMR32->CAPCOM[0].VAL = (SystemCoreClock / 1000U) * BIT_PERIOD_MS - 1U;
    TMR32->IC = TMR32_IC_CAP0_Msk;
    TMR32->IM_bit.CAP0 = 1;

    PLIC_SetIrqHandler(Plic_Mach_Target, IsrVect_IRQ_TMR32, TMR32_IRQHandler);
    PLIC_SetPriority(IsrVect_IRQ_TMR32, 1);
    PLIC_IntEnable(Plic_Mach_Target, IsrVect_IRQ_TMR32);
    TMR32->CTRL_bit.MODE = TMR32_CTRL_MODE_Up;
}

void TMR32_IRQHandler(void)
{
    if (TMR32->RIS_bit.CAP0)
    {
        TMR32->IC = TMR32_IC_CAP0_Msk;

        bit_mask >>= 1;
        if (bit_mask == 0)
        {
            bit_mask = 0x80;
            byte_index++;
            if (byte_index == sizeof(sequence1))
            {
                byte_index = 0;
            }
        }
        LED_ShowBits();
    }
}

int main(void)
{
    SystemInit();
    SystemCoreClockUpdate();
    LED_Init();
    LED_ShowBits();
    TMR32_Init();
    InterruptEnable();

    while (1)
    {
        __asm volatile ("wfi");
    }
}
