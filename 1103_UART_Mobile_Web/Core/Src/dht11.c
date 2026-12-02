/* Nonblocking PC13 single-wire driver. No delay or UART work in the ISR. */
#include "main.h"
#include "dht11.h"
#include <string.h>
DhtState dht11;
static volatile uint32_t rise;
static volatile uint16_t widths[41];
static volatile uint8_t pulses;
static uint32_t deadline;
static uint8_t phase;

static void release_bus(void) {
    GPIO_InitTypeDef gpio = {0};
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);
    gpio.Pin = GPIO_PIN_13;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOC, &gpio);
}
void DHT11_Init(void) {
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    release_bus();
    HAL_NVIC_SetPriority(EXTI15_10_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
    deadline = HAL_GetTick() + 2100;
}
void DHT11_EdgeIRQ(void) {
    if (phase != 2) return;
    uint32_t tick = DWT->CYCCNT;
    if (GPIOC->IDR & GPIO_PIN_13) {
        rise = tick;
    } else if (rise && pulses < 41) {
        widths[pulses++] = (uint16_t)((tick - rise) / (SystemCoreClock / 1000000));
        rise = 0;
    }
}
void EXTI15_10_IRQHandler(void) {
    if (EXTI->PR & GPIO_PIN_13) {
        EXTI->PR = GPIO_PIN_13;
        DHT11_EdgeIRQ();
    }
}
void DHT11_Task(void) {
    uint32_t now = HAL_GetTick();
    if ((int32_t)(now - deadline) < 0 && !(phase == 2 && pulses >= 41)) return;
    if (phase == 0) {
        GPIO_InitTypeDef gpio = {0};
        EXTI->IMR &= ~GPIO_PIN_13;
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);
        gpio.Pin = GPIO_PIN_13;
        gpio.Mode = GPIO_MODE_OUTPUT_OD;
        gpio.Pull = GPIO_NOPULL;
        gpio.Speed = GPIO_SPEED_FREQ_LOW;
        HAL_GPIO_Init(GPIOC, &gpio);
        phase = 1;
        deadline = now + 20;
    } else if (phase == 1) {
        GPIO_InitTypeDef gpio = {0};
        pulses = 0;
        rise = 0;
        phase = 2;
        gpio.Pin = GPIO_PIN_13;
        gpio.Mode = GPIO_MODE_IT_RISING_FALLING;
        gpio.Pull = GPIO_NOPULL;
        HAL_GPIO_Init(GPIOC, &gpio);
        EXTI->PR = GPIO_PIN_13;
        deadline = now + 10;
    } else {
        EXTI->IMR &= ~GPIO_PIN_13;
        uint8_t raw[5] = {0};
        uint8_t status = pulses == 41 ? 0 : 1;
        if (!status) {
            if (widths[0] < 55 || widths[0] > 110) status = 2;
            for (int i = 0; i < 40; ++i) {
                uint16_t w = widths[i + 1];
                if (w < 10 || w > 100) status = 2;
                raw[i / 8] = (uint8_t)((raw[i / 8] << 1) | (w > 50));
            }
            if ((uint8_t)(raw[0] + raw[1] + raw[2] + raw[3]) != raw[4]) status = 3;
        }
#ifdef DHT11_FORCE_ERROR
        status = 1; /* Only enabled in the separately identified fault-test build. */
#endif
        dht11.status = status;
        if (!status) {
            dht11.humidity = raw[0] * 10 + raw[1];
            int16_t t = raw[2] * 10 + (raw[3] & 0x7f);
            dht11.temperature = raw[3] & 0x80 ? -t : t;
            dht11.valid = 1;
            dht11.successes++;
        } else {
            dht11.failures++;
        }
        dht11.completed++;
        release_bus();
        phase = 0;
        deadline = now + 2100;
    }
}
