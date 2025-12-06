#ifndef INC_HX711_H_
#define INC_HX711_H_

//	Includes
#include "stdint.h"
#include "stdbool.h"
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_def.h"


//	Defines
#define CHANNEL_A 0
#define CHANNEL_B 1
#define interrupts() __enable_irq()
#define noInterrupts() __disable_irq()

//	Special structure for HX711 constants
typedef struct
{
	GPIO_TypeDef  *clk_gpio;
	GPIO_TypeDef  *data_gpio;

	uint16_t      clk_pin;
	uint16_t      data_pin;

	long       	Aoffset;
	float       Ascale;
	uint8_t		Again;

	long       	Boffset;
	float       Bscale;
	uint8_t		Bgain;

	TIM_HandleTypeDef *htim;

}HX711_Handler;

//	Function declarations

//	Setup funcitons
void HX711_init(HX711_Handler *hx711, GPIO_TypeDef *clk_gpio, uint16_t clk_pin, GPIO_TypeDef *dat_gpio, uint16_t dat_pin, TIM_HandleTypeDef *htim);
void set_offset(HX711_Handler *hx711, long offset, uint8_t channel);
void set_scale(HX711_Handler *hx711, float Ascale, float Bscale);
void set_gain(HX711_Handler *hx711, uint8_t Again, uint8_t Bgain);

/* Load cell reading functions */

long read(HX711_Handler *hx711, uint8_t channel);
long read_average(HX711_Handler *hx711, int8_t times, uint8_t channel);
double get_value(HX711_Handler *hx711, int8_t times, uint8_t channel);
void tare(HX711_Handler *hx711, uint8_t times, uint8_t channel);
void tare_all(HX711_Handler *hx711, uint8_t times);
float get_weight(HX711_Handler *hx711, int8_t times, uint8_t channel);

/* Others */
bool is_ready(HX711_Handler *hx711);
void wait_ready(HX711_Handler *hx711);


#endif
