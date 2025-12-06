#include "HX711.h"




static void HX711_DelayUs(HX711_Handler *hx711, uint16_t us)
{
    __HAL_TIM_SET_COUNTER(hx711->htim, 0);   // reset counter
    HAL_TIM_Base_Start(hx711->htim);
    while (__HAL_TIM_GET_COUNTER(hx711->htim) < us);
    HAL_TIM_Base_Stop(hx711->htim);
}




void HX711_init(HX711_Handler *hx711, GPIO_TypeDef *clk_gpio, uint16_t clk_pin, GPIO_TypeDef *data_gpio, uint16_t data_pin, TIM_HandleTypeDef *htim)
{
  // Setup the pin connections with the STM Board
  hx711->clk_gpio = clk_gpio;
  hx711->clk_pin = clk_pin;
  hx711->data_gpio = data_gpio;
  hx711->data_pin = data_pin;

  hx711->htim = htim;

  GPIO_InitTypeDef  gpio = {0};
  gpio.Mode = GPIO_MODE_OUTPUT_PP;
  gpio.Pull = GPIO_NOPULL;
  gpio.Speed = GPIO_SPEED_FREQ_HIGH;
  gpio.Pin = clk_pin;
  HAL_GPIO_Init(clk_gpio, &gpio);

  gpio.Mode = GPIO_MODE_INPUT;
  gpio.Pull = GPIO_PULLUP;
  gpio.Speed = GPIO_SPEED_FREQ_HIGH;
  gpio.Pin = data_pin;
  HAL_GPIO_Init(data_gpio, &gpio);

  hx711->Ascale = -0.001213286760;


}




void set_scale(HX711_Handler *hx711, float Ascale, float Bscale)
{
  // Set the scale. To calibrate the cell, run the program with a scale of 1, call the tare function and then the get_units function.
  // Divide the obtained weight by the real weight. The result is the parameter to pass to scale
	hx711->Ascale = Ascale;
	hx711->Bscale = Bscale;
}




void set_gain(HX711_Handler *hx711, uint8_t Again, uint8_t Bgain)
{
  // Define A channel's gain
	switch(Again)
	{
			case 128:		// channel A, gain factor 128
				hx711->Again = 1;
				break;
			case 64:		// channel A, gain factor 64
				hx711->Again = 3;
				break;
	}
	hx711->Bgain = 2;
}




void set_offset(HX711_Handler *hx711, int32_t offset, uint8_t channel)
{
	if(channel == CHANNEL_A) hx711->Aoffset = offset;
	else hx711->Boffset = offset;
}




bool is_ready(HX711_Handler *hx711)
{
	if(HAL_GPIO_ReadPin(hx711->data_gpio, hx711->data_pin) == GPIO_PIN_RESET)
	{
		return 1;
	}
	return 0;
}




void wait_ready(HX711_Handler *hx711)
{
	// Wait for the chip to become ready.
	while (!is_ready(hx711))
	{
		HX711_DelayUs(hx711, 1);
	}
}




int32_t read(HX711_Handler *hx711, uint8_t channel)
{
    // Wait until DOUT goes low (data ready)
    while (HAL_GPIO_ReadPin(hx711->data_gpio, hx711->data_pin) == GPIO_PIN_SET);

    int32_t value = 0;

    // Read 24 bits MSB first
    for (int i = 0; i < 24; i++)
    {
        HAL_GPIO_WritePin(hx711->clk_gpio, hx711->clk_pin, GPIO_PIN_SET);
        HX711_DelayUs(hx711, 1);

        value <<= 1;  // Shift left to make room for next bit
        if (HAL_GPIO_ReadPin(hx711->data_gpio, hx711->data_pin))
            value |= 1;  // Set LSB if data pin is high

        HAL_GPIO_WritePin(hx711->clk_gpio, hx711->clk_pin, GPIO_PIN_RESET);
        HX711_DelayUs(hx711, 1);
    }

    // Send extra clock pulses for gain/channel selection
    uint8_t gain = (channel == CHANNEL_A) ? hx711->Again : hx711->Bgain;
    for (uint8_t i = 0; i < gain; i++)
    {
        HAL_GPIO_WritePin(hx711->clk_gpio, hx711->clk_pin, GPIO_PIN_SET);
        HX711_DelayUs(hx711, 1);
        HAL_GPIO_WritePin(hx711->clk_gpio, hx711->clk_pin, GPIO_PIN_RESET);
        HX711_DelayUs(hx711, 1);
    }

    // Sign extension for 24-bit to 32-bit signed int32_t
    if (value & 0x800000)  // if MSB of 24-bit value is 1
        value |= 0xFF000000;

    return value;
}




int32_t read_average(HX711_Handler *hx711, int8_t times, uint8_t channel)
{
	int32_t sum = 0;
	for (int8_t i = 0; i < times; i++)
	{
		sum += read(hx711, channel);
		HX711_DelayUs(hx711, 1);
	}
	return sum / times;
}




double get_value(HX711_Handler *hx711, int8_t times, uint8_t channel)
{
	int32_t offset = 0;
	if(channel == CHANNEL_A) offset = hx711->Aoffset;
	else offset = hx711->Boffset;
	return read_average(hx711, times, channel) - offset;
}




void tare(HX711_Handler *hx711, uint8_t times, uint8_t channel)
{
	read(hx711, channel); // Change channel
	double sum = read_average(hx711, times, channel);
	set_offset(hx711, sum, channel);
}




void tare_all(HX711_Handler *hx711, uint8_t times)
{
	tare(hx711, times, CHANNEL_A);
	tare(hx711, times, CHANNEL_B);
}




float get_weight(HX711_Handler *hx711, int8_t times, uint8_t channel)
{
  // Read load cell
//	read(hx711, channel);
	float scale = 0;
	if(channel == CHANNEL_A) scale = hx711->Ascale;
	else scale = hx711->Bscale;
	return (((Ascale) * get_value(hx711, times, channel)));//-8602.832021 +
}

