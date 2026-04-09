/*
 * bai1.c
 *
 *  Created on: Mar 21, 2026
 *      Author: Admin
 */

#include <stdint.h>
#include "stm32f401re_rcc.h"
#include "stm32f401re_gpio.h"
#include "misc.h"                // chứa cấu trúc/hàm NVIC
#include "stm32f401re_exti.h"	 // cấu hình EXTI
#include "stm32f401re_syscfg.h"	 // nối chân GPIO với EXTI line

#define GPIO_PIN_SET				1
#define GPIO_PIN_RESET				0

static void delay_ms(uint32_t time) {
             for (volatile uint32_t i = 0; i < time * 5000; i++);
}

// Cấu hình chân PA5 của led trên Board STM32 ở chế độ output.
static void Led_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_DOWN;

	GPIO_Init(GPIOA, &GPIO_InitStructure);
}

// Cấu hình cho phép ngắt khi nút nhấn kết nối với chân PC13 khi được ấn
static void Interrupt_Init(void)
{
	// Khai báo các biến thuộc kiểu dữ liệu cấu trúc của GPIO, EXTI và NVIC.
	GPIO_InitTypeDef GPIO_InitStructure;
	EXTI_InitTypeDef EXTI_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;

	// Khởi tạo chân GPIO PC13
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

	GPIO_Init(GPIOC, &GPIO_InitStructure);

	// Cấu hình sử dụng Line ngắt 13: Enable Clock Syscfg, Connect EXTI Line13 to PC13 Pin
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);
	SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOC, EXTI_PinSource13);

	// Cấu hình sử dụng ngắt EXTI13
	EXTI_InitStructure.EXTI_Line = EXTI_Line13;
	EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
	EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
	EXTI_InitStructure.EXTI_LineCmd = ENABLE;

	EXTI_Init(&EXTI_InitStructure);

	// Cấu hình trình phục vụ ngắt NVIC: Bật kênh ngắt cho nhóm EXTI từ 10 đến 15.
	NVIC_InitStructure.NVIC_IRQChannel = EXTI15_10_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;

	NVIC_Init(&NVIC_InitStructure);
}
// Hàm điều khiển LED (PA5)
static void Led_Write(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin, uint8_t Status)
{
	if (Status == GPIO_PIN_SET) {
		GPIOx->BSRRL = GPIO_Pin;	// Set PA5 = 1
	}
	else
	{
		GPIOx->BSRRH = GPIO_Pin;	// Reset PA5 = 0
	}
}

// Hàm phục vụ ngắt trên chân PC13
volatile uint8_t Status = 0;   // Chưa có ngắt.
volatile uint8_t Getstatus = 0;

void EXTI15_10_IRQHandler(void)
{
	// Kiểm tra sự kiện ngắt có đúng trên chân PC13 hay không? /* EXTI_PR */
	Getstatus= EXTI_GetFlagStatus(EXTI_Line13);
	if(EXTI_GetFlagStatus(EXTI_Line13) == SET) {
		/* Cách 2 : Set cờ ngắt Status */
		Status = 1;    // Đã có ngắt -> bật/tắt LED
	}
	/* Xóa cờ ngắt sau khi thực hiện xong chương trình ngắt -> clear pending bit PR13 về 0       (Nếu không xóa: CPU có thể tiếp tục vào ISR liên tục, chương trình bị lặp ngắt)*/
	EXTI_ClearITPendingBit(EXTI_Line13);    /* EXTI_PR */
}

int main()
{
	SystemCoreClockUpdate();

	Led_Init();
	Interrupt_Init();
	while(1)
	{
		/* Cách 2: Nhấn nút PC13 thì LED PA5 bật và sáng 200ms sau đó tắt */
		if (Status == 1)
		{
			Led_Write(GPIOA, GPIO_Pin_5, GPIO_PIN_SET);
			delay_ms(200);
			Led_Write(GPIOA, GPIO_Pin_5, GPIO_PIN_RESET);

			/* Xóa cờ sau khi xử lý xong */
			Status = 0;
		}
	}
}
