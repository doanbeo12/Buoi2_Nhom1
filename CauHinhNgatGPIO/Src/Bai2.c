/*
 * bai2.c
 *
 *  Created on: Mar 21, 2026
 *      Author: Admin
 */

#include <stdint.h>
#include "stm32f401re_rcc.h"
#include "stm32f401re_gpio.h"
#include "misc.h"                                    // chứa cấu trúc/hàm NVIC
#include "stm32f401re_exti.h"	 // cấu hình EXTI
#include "stm32f401re_syscfg.h"	 // nối chân GPIO với EXTI line

#define GPIO_PIN_SET				1
#define GPIO_PIN_RESET				0

static void delay_ms(uint32_t time) {
             for (volatile uint32_t i = 0; i < time * 5000; i++);
}

// Cấu hình chân PA0 của led green trên Kit STM32 ở chế độ output.
static void Led_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_DOWN;

	GPIO_Init(GPIOA, &GPIO_InitStructure);
}

// Cấu hình cho phép ngắt khi nút nhấn kết nối với chân B2 (PB3)
static void Interrupt_Init(void)
{
	// Khai báo các biến thuộc kiểu dữ liệu cấu trúc của GPIO, EXTI và NVIC.
	GPIO_InitTypeDef GPIO_InitStructure;
	EXTI_InitTypeDef EXTI_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;

	// Khởi tạo chân GPIO PB3
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

	GPIO_Init(GPIOB, &GPIO_InitStructure);

	// Cấu hình sử dụng Line ngắt 3: Enable Clock Syscfg, Connect EXTI Line13 to PB3 Pin
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);
	SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOB, EXTI_PinSource3);

	// Cấu hình sử dụng ngắt EXTI3
	EXTI_InitStructure.EXTI_Line = EXTI_Line3;
	EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
	EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
	EXTI_InitStructure.EXTI_LineCmd = ENABLE;
	EXTI_Init(&EXTI_InitStructure);

	// Cấu hình trình phục vụ ngắt NVIC
	NVIC_InitStructure.NVIC_IRQChannel = EXTI3_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);
}

// Hàm điều khiển LED (PA0)
static void Led_Write(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin, uint8_t Status)
{
	if (Status == GPIO_PIN_SET) {
		GPIOx->BSRRL = GPIO_Pin;	// Set PA0 = 1
	} else {
		GPIOx->BSRRH = GPIO_Pin;	// Reset PA0 = 0
	}
}

// Hàm phục vụ ngắt trên chân PB3
volatile uint8_t Status = 0;   // Chưa có ngắt.

void EXTI3_IRQHandler(void)
{
	// Kiểm tra sự kiện ngắt có đúng trên chân PB3 hay không?
	if(EXTI_GetFlagStatus(EXTI_Line3) == SET) {
		Status = 1;    // Đã có ngắt -> bật/tắt LED
	}
	/* Xóa cờ ngắt sau khi thực hiện xong chương trình ngắt */
	EXTI_ClearITPendingBit(EXTI_Line3);
}

int main()
{
	SystemCoreClockUpdate();

	Led_Init();
	Interrupt_Init();
	uint8_t LedState = 0;
	while(1)
	{
		if (Status == 1)
		{
			uint8_t oldState = LedState;

			LedState = !LedState;
			Led_Write(GPIOA, GPIO_Pin_0, LedState);
			delay_ms(200);
			Led_Write(GPIOA, GPIO_Pin_0, oldState);
			LedState = oldState;

			/* Xóa cờ sau khi xử lý xong */
			Status = 0;
		}
	}
}
