/*
 * bai1.c
 *
 *  Created on: Mar 21, 2026
 *      Author: Admin
 */

#include <stdint.h>
#include <stm32f401re_gpio.h>
#include <stm32f401re_rcc.h>
// Define Logic GPIO_PIN
#define GPIO_PIN_SET						1
#define GPIO_PIN_RESET						0
#define BTN_PRESS							0

// Cấu hình chân PA5 của led trên Board STM32 ở chế độ output.
static void Led_init(void) {
	// Khai bao bien thuoc kieu struct GPIO
	GPIO_InitTypeDef GPIO_InitStructure;

	// Cap xung clock hoat dong cho port A
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);

	// Chon chan su dung chuc nang dieu khien led
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5;

	// Chon chan dieu khien led che do output
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;

	// Toc do xu ly
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

	// PUSH PULL
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;

	// Trang thai ban dau tren chan la Pull down (Ko cần cho Output)
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_DOWN;

	// Khoi tao cac gia tri trên
	GPIO_Init(GPIOA, &GPIO_InitStructure);
}

// Cấu hình chân PC13 của nút nhấn trên Board STM32F401 ở chế độ input.
static void Button_init(void) {
	// Khai báo biến thuộc kiểu struct GPIO
	GPIO_InitTypeDef GPIO_InitStructure;

	// Cấp xung clock hoạt động cho PORT C
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);

	// Chon chan su dung chuc nang dieu khien nut nhan
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13;

	// Chon chan dieu khien nut che do input
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;

	// Toc do xu ly ( Ko cần cho Input)
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

	// Trang thai ban dau tren chan la Pull up
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;

	// Khoi tao cac gia tri
	GPIO_Init(GPIOC, &GPIO_InitStructure);
}

// Hàm điều khiển LED (PA5)
static void Led_Write(GPIO_TypeDef *GPIOx, uint16_t GPIO_PIN, uint8_t Status) {
	// SET bit in BSRRL Registers -> LED sáng
	if (Status == GPIO_PIN_SET) {
		GPIOx->BSRRL = GPIO_PIN;	// Set PA5 = 1
	}

	// RESET bit in BSRRL Registers -> LED tắt
	if (Status == GPIO_PIN_RESET) {
		GPIOx->BSRRH = GPIO_PIN;	// Reset PA5 = 0
	}
}

// Hàm đọc giá trị BUTTON (PC13).
static uint8_t Button_Read(GPIO_TypeDef *GPIOx, uint16_t GPIO_PIN) {
	if ((GPIOx->IDR & GPIO_PIN) != 0) {
		return 1;
	} else {
		return 0;
	}
}

static void delay_ms(uint32_t time) {
             for (uint32_t i = 0; i < time * 5000; i++);
}

int main(void) {
	uint8_t led_state = 0;
	Led_init();
	Button_init();
	while (1) {
		if (Button_Read(GPIOC, GPIO_Pin_13) == BTN_PRESS) {
			delay_ms(20);    // chống dội phím
			if (Button_Read(GPIOC, GPIO_Pin_13) == BTN_PRESS) {
				led_state = ! led_state;	// đảo trạng thái LED
				Led_Write(GPIOA, GPIO_Pin_5, led_state);

				// Chờ nhả nút
				while (Button_Read(GPIOC, GPIO_Pin_13) == BTN_PRESS);
				delay_ms(20);    // chống dội phím
			}
		}
	}
}
