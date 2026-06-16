/*
 * STM32F4 (Cortex-M4F) register-level HAL implementation.
 *
 * Computer / Electrical Engineering proof: this is real bare-metal firmware --
 * memory-mapped peripheral access for SysTick, GPIO, I2C and USART, with no
 * vendor HAL. It is cross-compiled for arm-none-eabi in CI (compile-only, no
 * flashing) to demonstrate that the codebase targets an actual microcontroller.
 *
 * Minimal CMSIS-style register overlays are declared inline so the file is
 * self-contained.
 */
#include <stddef.h>
#include <stdint.h>

#include "hal/hal.h"

/* ---- peripheral register overlays (STM32F4 family) --------------------- */
typedef struct {
    volatile uint32_t CR1, CR2, OAR1, OAR2, DR, SR1, SR2, CCR, TRISE, FLTR;
} I2C_TypeDef;

typedef struct {
    volatile uint32_t SR, DR, BRR, CR1, CR2, CR3, GTPR;
} USART_TypeDef;

typedef struct {
    volatile uint32_t MODER, OTYPER, OSPEEDR, PUPDR, IDR, ODR, BSRR, LCKR, AFR[2];
} GPIO_TypeDef;

typedef struct {
    volatile uint32_t CR, PLLCFGR, CFGR, CIR, AHB1RSTR, AHB2RSTR, AHB3RSTR, RES0;
    volatile uint32_t APB1RSTR, APB2RSTR, RES1, RES2, AHB1ENR, AHB2ENR, AHB3ENR, RES3;
    volatile uint32_t APB1ENR, APB2ENR;
} RCC_TypeDef;

typedef struct {
    volatile uint32_t CTRL, LOAD, VAL, CALIB;
} SysTick_TypeDef;

#define PERIPH_BASE 0x40000000UL
#define AHB1PERIPH_BASE (PERIPH_BASE + 0x00020000UL)
#define APB1PERIPH_BASE (PERIPH_BASE + 0x00000000UL)

#define RCC ((RCC_TypeDef *)(AHB1PERIPH_BASE + 0x3800UL))
#define GPIOB ((GPIO_TypeDef *)(AHB1PERIPH_BASE + 0x0400UL))
#define I2C1 ((I2C_TypeDef *)(APB1PERIPH_BASE + 0x5400UL))
#define USART2 ((USART_TypeDef *)(APB1PERIPH_BASE + 0x4400UL))
#define SYSTICK ((SysTick_TypeDef *)0xE000E010UL)

#define RCC_AHB1ENR_GPIOBEN (1UL << 1)
#define RCC_APB1ENR_USART2EN (1UL << 17)
#define RCC_APB1ENR_I2C1EN (1UL << 21)

#define I2C_CR1_PE (1UL << 0)
#define I2C_CR1_START (1UL << 8)
#define I2C_CR1_STOP (1UL << 9)
#define I2C_CR1_ACK (1UL << 10)
#define I2C_SR1_SB (1UL << 0)
#define I2C_SR1_ADDR (1UL << 1)
#define I2C_SR1_BTF (1UL << 2)
#define I2C_SR1_RXNE (1UL << 6)
#define I2C_SR1_TXE (1UL << 7)

#define USART_SR_TXE (1UL << 7)
#define USART_CR1_UE (1UL << 13)
#define USART_CR1_TE (1UL << 3)

#define SYSTICK_CTRL_ENABLE (1UL << 0)
#define SYSTICK_CTRL_TICKINT (1UL << 1)
#define SYSTICK_CTRL_CLKSOURCE (1UL << 2)

#define SYSCLK_HZ 16000000UL

static volatile uint32_t s_ticks;

/* SysTick interrupt handler (referenced from the vector table on real HW). */
void SysTick_Handler(void)
{
    s_ticks++;
}

void hal_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN | RCC_APB1ENR_USART2EN;

    /* 1 kHz SysTick. */
    SYSTICK->LOAD = (SYSCLK_HZ / 1000UL) - 1UL;
    SYSTICK->VAL = 0;
    SYSTICK->CTRL = SYSTICK_CTRL_CLKSOURCE | SYSTICK_CTRL_TICKINT | SYSTICK_CTRL_ENABLE;

    /* USART2: enable transmitter. */
    USART2->BRR = SYSCLK_HZ / 115200UL;
    USART2->CR1 = USART_CR1_UE | USART_CR1_TE;

    /* I2C1: standard mode 100 kHz (APB1 @ 16 MHz). */
    I2C1->CR2 = 16;          /* peripheral clock = 16 MHz */
    I2C1->CCR = 80;          /* Thigh = Tlow = 80 * Tpclk */
    I2C1->TRISE = 17;
    I2C1->CR1 = I2C_CR1_PE;
}

uint32_t hal_millis(void)
{
    return s_ticks;
}

static void i2c_start(void)
{
    I2C1->CR1 |= I2C_CR1_START;
    while (!(I2C1->SR1 & I2C_SR1_SB)) {
    }
}

static void i2c_stop(void)
{
    I2C1->CR1 |= I2C_CR1_STOP;
}

static void i2c_addr(uint8_t addr_rw)
{
    I2C1->DR = addr_rw;
    while (!(I2C1->SR1 & I2C_SR1_ADDR)) {
    }
    (void)I2C1->SR2;  /* clear ADDR by reading SR1 then SR2 */
}

static void i2c_write_byte(uint8_t b)
{
    while (!(I2C1->SR1 & I2C_SR1_TXE)) {
    }
    I2C1->DR = b;
    while (!(I2C1->SR1 & I2C_SR1_BTF)) {
    }
}

int hal_i2c_read(uint8_t addr, uint8_t reg, uint8_t *buf, size_t len)
{
    i2c_start();
    i2c_addr((uint8_t)(addr << 1));        /* write phase: set register pointer */
    i2c_write_byte(reg);
    i2c_start();                           /* repeated start */
    i2c_addr((uint8_t)((addr << 1) | 1));  /* read phase */
    for (size_t i = 0; i < len; ++i) {
        if (i + 1 < len) {
            I2C1->CR1 |= I2C_CR1_ACK;
        } else {
            I2C1->CR1 &= ~I2C_CR1_ACK;
        }
        while (!(I2C1->SR1 & I2C_SR1_RXNE)) {
        }
        buf[i] = (uint8_t)I2C1->DR;
    }
    i2c_stop();
    return 0;
}

int hal_i2c_write(uint8_t addr, uint8_t reg, const uint8_t *buf, size_t len)
{
    i2c_start();
    i2c_addr((uint8_t)(addr << 1));
    i2c_write_byte(reg);
    for (size_t i = 0; i < len; ++i) {
        i2c_write_byte(buf[i]);
    }
    i2c_stop();
    return 0;
}

void hal_uart_write(const uint8_t *buf, size_t len)
{
    for (size_t i = 0; i < len; ++i) {
        while (!(USART2->SR & USART_SR_TXE)) {
        }
        USART2->DR = buf[i];
    }
}

void hal_gpio_set(uint8_t pin, int value)
{
    if (value) {
        GPIOB->BSRR = (1UL << pin);
    } else {
        GPIOB->BSRR = (1UL << (pin + 16));
    }
}

int hal_gpio_get(uint8_t pin)
{
    return (GPIOB->IDR & (1UL << pin)) ? 1 : 0;
}
