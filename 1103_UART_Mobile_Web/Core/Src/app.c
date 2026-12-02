#include "app.h"
#include "dht11.h"
#include <stdio.h>
#include <string.h>
static volatile uint8_t clock_fields[7] = {26,12,2,3,8,0,0};
static volatile uint8_t rx_queue[128], rx_write, rx_read;
volatile uint32_t uart_bytes, uart_errors, uart_overflows, uart_frames;
static uint8_t packet[7], pos, ack;
static uint32_t shown_sample, shown_second = 0xffffffff;
static const char *week[] = {"Monday","Tuesday","Wednesday","Thursday","Friday","Saturday","Sunday"};

static void send_text(const char *text) {
    uint32_t begin = HAL_GetTick();
    for (; *text; text++) {
        while (!(USART1->SR & USART_SR_TXE)) {
            if (HAL_GetTick() - begin > 30) return;
        }
        USART1->DR = (uint8_t)*text;
    }
}
static void stamp(char *out) {
    uint8_t p[7];
    NVIC_DisableIRQ(TIM6_DAC_IRQn);
    for (int i = 0; i < 7; i++) p[i] = clock_fields[i];
    NVIC_EnableIRQ(TIM6_DAC_IRQn);
    sprintf(out, "%02u-%02u-%02u %02u:%02u:%02u", p[0],p[1],p[2],p[4],p[5],p[6]);
}
void USART1_IRQHandler(void) {
    uint32_t status = USART1->SR;
    if (status & (USART_SR_RXNE | USART_SR_ORE | USART_SR_FE | USART_SR_NE)) {
        uint8_t b = (uint8_t)USART1->DR;
        if (status & (USART_SR_ORE | USART_SR_FE | USART_SR_NE)) uart_errors++;
        if (status & USART_SR_RXNE) {
            uint8_t next = (rx_write + 1) & 127;
            uart_bytes++;
            if (next != rx_read) { rx_queue[rx_write] = b; __DMB(); rx_write = next; }
            else uart_overflows++;
        }
    }
}
void TIM6_DAC_IRQHandler(void) {
    if (TIM6->SR & TIM_SR_UIF) {
        TIM6->SR = 0;
        if (++clock_fields[6] == 60) {
            clock_fields[6] = 0;
            if (++clock_fields[5] == 60) {
                clock_fields[5] = 0;
                if (++clock_fields[4] == 24) clock_fields[4] = 0;
            }
        }
    }
}
void TIM7_IRQHandler(void) {
    static uint8_t digit;
    const uint8_t segments[] = {0xc0,0xf9,0xa4,0xb0,0x99,0x92,0x82,0xf8,0x80,0x90};
    if (TIM7->SR & TIM_SR_UIF) {
        TIM7->SR = 0;
        uint8_t value = clock_fields[4 + digit / 2];
        value = digit & 1 ? value % 10 : value / 10;
        *(volatile uint16_t *)0x68000000 = ((uint16_t)(0xff ^ (1 << digit)) << 8) | segments[value];
        digit = (digit + 1) % 6;
    }
}
static void hardware_init(void) {
    __HAL_RCC_GPIOA_CLK_ENABLE(); __HAL_RCC_GPIOC_CLK_ENABLE(); __HAL_RCC_GPIOE_CLK_ENABLE();
    __HAL_RCC_GPIOG_CLK_ENABLE(); __HAL_RCC_USART1_CLK_ENABLE();
    __HAL_RCC_TIM6_CLK_ENABLE(); __HAL_RCC_TIM7_CLK_ENABLE();
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = GPIO_PIN_9 | GPIO_PIN_10; gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Alternate = GPIO_AF7_USART1; gpio.Pull = GPIO_PULLUP; gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(GPIOA, &gpio);
    USART1->BRR = (HAL_RCC_GetPCLK2Freq() + 57600) / 115200;
    USART1->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE;
    HAL_NVIC_SetPriority(USART1_IRQn,5,0); HAL_NVIC_EnableIRQ(USART1_IRQn);
    gpio.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2; gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP; HAL_GPIO_Init(GPIOE,&gpio);
    /* NE4 is the LCD; NE3 is the six-digit latch. Shared FSMC data bus. */
    gpio.Pin = GPIO_PIN_12; gpio.Mode = GPIO_MODE_AF_PP; gpio.Pull = GPIO_NOPULL;
    gpio.Alternate = GPIO_AF12_FSMC; HAL_GPIO_Init(GPIOG,&gpio);
    FSMC_Bank1->BTCR[6] = FSMC_Bank1->BTCR[4];
    FSMC_Bank1->BTCR[7] = FSMC_Bank1->BTCR[5];
    FSMC_Bank1E->BWTR[6] = FSMC_Bank1E->BWTR[4];
    TIM6->PSC=8399; TIM6->ARR=9999; TIM6->EGR=TIM_EGR_UG; TIM6->SR=0;
    TIM6->DIER=TIM_DIER_UIE;
    HAL_NVIC_SetPriority(TIM6_DAC_IRQn,6,0); HAL_NVIC_EnableIRQ(TIM6_DAC_IRQn);
    TIM7->PSC=83; TIM7->ARR=999; TIM7->EGR=TIM_EGR_UG; TIM7->SR=0;
    TIM7->DIER=TIM_DIER_UIE;
    HAL_NVIC_SetPriority(TIM7_IRQn,6,0); HAL_NVIC_EnableIRQ(TIM7_IRQn);
    TIM6->CR1=TIM_CR1_CEN; TIM7->CR1=TIM_CR1_CEN;
}
void App_Init(void) {
    hardware_init();
    Display_Init();
    DHT11_Init();
    Display_Text(12,24,"USART Clock + DHT11 Monitor",1,0x001f,0xffff);
    Display_Fill(0,120,320,120,0x001f);
    send_text("BOOT,1103_UART_Mobile_Web,168MHz\r\n");
}
static void receive_task(void) {
    char text[96], date[32];
    if (rx_read == rx_write) return;
    packet[pos++] = rx_queue[rx_read]; rx_read = (rx_read + 1) & 127;
    sprintf(text,"ACK,%u\r\n",ack++); send_text(text);
    if (pos == 7) {
        pos = 0; uart_frames++;
        if (Clock_Valid(packet)) {
            NVIC_DisableIRQ(TIM6_DAC_IRQn);
            for(int i=0;i<7;i++) clock_fields[i]=packet[i];
            TIM6->CNT=0; TIM6->SR=0;
            NVIC_EnableIRQ(TIM6_DAC_IRQn);
            stamp(date); sprintf(text,"TIME,OK,%s\r\n",date);
        } else sprintf(text,"TIME,ERR,INVALID_DATE\r\n");
        send_text(text);
    }
}
static void keys_task(void) {
    static uint8_t previous[3]={1,1,1}, stable[3]={1,1,1};
    static uint32_t changed[3];
    uint32_t now=HAL_GetTick();
    for (int i=0;i<3;i++) {
        uint8_t value=(GPIOE->IDR >> i)&1;
        if(value!=previous[i]) {previous[i]=value; changed[i]=now;}
        if(value!=stable[i] && now-changed[i]>=30) {
            stable[i]=value;
            if(!value) {
                NVIC_DisableIRQ(TIM6_DAC_IRQn);
                clock_fields[4+i]=(clock_fields[4+i]+1) % (i==0?24:60);
                NVIC_EnableIRQ(TIM6_DAC_IRQn);
            }
        }
    }
}
void App_Task(void) {
    char text[96], date[32];
    receive_task(); keys_task(); DHT11_Task();
    uint32_t second=clock_fields[4]*3600+clock_fields[5]*60+clock_fields[6];
    if(second!=shown_second) {
        shown_second=second;
        sprintf(text,"%02u:%02u:%02u",clock_fields[4],clock_fields[5],clock_fields[6]);
        Display_Text(80,64,text,2,0xf800,0x07e0);
        sprintf(text,"20%02u-%02u-%02u %s",clock_fields[0],clock_fields[1],clock_fields[2],week[clock_fields[3]-1]);
        Display_Fill(0,100,320,16,0xffff);
        Display_Text((320-(int)strlen(text)*8)/2,100,text,1,0x001f,0xffff);
    }
    if(dht11.completed != shown_sample) {
        shown_sample=dht11.completed;
        if(!dht11.status) {
            stamp(date);
            sprintf(text,"ENV,%s,%d,%u,0\r\n",date,dht11.temperature,dht11.humidity);
            send_text(text);
        } else {sprintf(text,"ERR,DHT11,%u\r\n",dht11.status);send_text(text);}
        if(dht11.valid) {
            int t=dht11.temperature;
            sprintf(text,"Temp: %s%d.%d C  ",t<0?"-":"",(t<0?-t:t)/10,(t<0?-t:t)%10);
            Display_Text(16,128,text,2,0xffff,0x001f);
            sprintf(text,"Humi: %u.%u %%RH ",dht11.humidity/10,dht11.humidity%10);
            Display_Text(16,168,text,2,0xffff,0x001f);
        } else {
            Display_Text(16,128,"Temp: --.- C",2,0xffff,0x001f);
            Display_Text(16,168,"Humi: --.- %RH",2,0xffff,0x001f);
        }
        Display_Fill(0,214,320,20,0x001f);
        sprintf(text,"DHT11: %s%s",dht11.status?"ERROR":"OK",dht11.status&&dht11.valid?" (LAST DATA)":"");
        Display_Text(16,216,text,1,0xffff,0x001f);
    }
}
