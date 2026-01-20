#include "main.h"
#include "math.h"
#include "tim.h"


#define PI 3.14159265
#define PWM_PERIOD 1000
#define SYSCLK_FREQ 64000000
#define PWM_FREQ 10000.0f   // PWM carrier frequency (10 kHz typical for inverter)

float f = 5.0f;            // Target output frequency (Hz) — can be changed by input later

void SystemClock_Config(void);
static void MX_GPIO_Init(void);

int main(void)
{
  extern TIM_HandleTypeDef htim1;
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_TIM1_Init();

  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
  HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_1);

  float theta = 0.0f;
  float Ts = 1.0f / PWM_FREQ;
  //float dutyMax = 1.0; // the maximum duty cycle we want to see in output
// this loop will output a high/low output with a duty cycle that changes over time
// each phase will have two signals for the two switches on that phase
// the two signals will have opposite duty cycles and sign
// (one is high while other is low, one has D = 0.25 while the other is 0.75)
// first is on pin D11, with its pair on D7
  while (1)
  {
    // placeholder for input update
	// f = get_new_frequency_from_UART();

    float duty = 0.5f + 0.5f * sinf(2 * PI * f * theta); //0.5f + -0.5f to 0.5f, changing over time
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, duty * PWM_PERIOD); //need deadband, sine table

    theta += 2*PI*f*Ts;
    if (theta >= 2*PI) theta -= 2*PI; // resetting theta once it gets too high


    HAL_Delay(1);
  }
}


static void MX_GPIO_Init(void)
{
  __HAL_RCC_GPIOA_CLK_ENABLE();
  // Configure PA8 (TIM1_CH1) and PA7 (TIM1_CH1N)
}

void SystemClock_Config(void)
{

}

void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
	  HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);
	  HAL_Delay(100);
  }
}


