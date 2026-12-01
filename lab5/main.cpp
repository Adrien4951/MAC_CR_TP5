#include "stm32f3xx.h"
#include "Adafruit_GFX.h"
#include "Adafruit_ST7735.h"
#include "adc.h"
#include "tft.h"
#include "pinAccess.h"
#include "exti.h"

void setup()
{

	Tft.setup();
	Tft.setTextCursor(4, 1); //col,line
	Tft.print("Hello World! ");

	ADCInit();
pinMode(GPIOB, 0, OUTPUT); //led
pinMode(GPIOA, 10, OUTPUT); //potentiometer

//input clock = 64MHz.
RCC->APB1ENR |= RCC_APB1ENR_TIM6EN;
__asm("nop");
//reset peripheral (mandatory!)
RCC->APB1RSTR |= RCC_APB1RSTR_TIM6RST;
RCC->APB1RSTR &= ~RCC_APB1RSTR_TIM6RST;
__asm("nop");
TIM6->PSC = 640-1; //tick@10us
TIM6->EGR = TIM_EGR_UG;
TIM6->ARR = 10000-1; //counts 1000 ticks
TIM6->CR1 |= TIM_CR1_CEN;

RCC->APB1ENR |= RCC_APB1ENR_TIM7EN;
__asm("nop");

TIM7->PSC = 640-1; //tick@10us
TIM7->EGR = TIM_EGR_UG;
TIM7->CNT = 0;
TIM7->SR &= ~TIM_SR_UIF;
TIM7->ARR = 65000-1; //counts 1000 ticks
 TIM7-> CR1 |= TIM_CR1_CEN; //start timer

//enable interrupt
TIM6->DIER |= TIM_DIER_UIE;
NVIC_EnableIRQ(TIM6_DAC1_IRQn);

//interruption external on PA10
attachInterrupt(GPIOA, 10, RISING);


}
	
extern "C" void TIM6_DAC1_IRQHandler()
{
	EXTI-> IMR &= ~ EXTI_IMR_MR10 ;
// generate trigger signal ..


	pinMode(GPIOA, 10, OUTPUT); //pin en ECHO
	digitalWrite(GPIOA, 10, 1); //pin en TRIG
	for( volatile int i =0; i <20; i ++);
	digitalWrite(GPIOA, 10, 0); //pin en TRIG

	pinMode(GPIOA, 10, INPUT); //pin en ECHO
	EXTI-> IMR |= EXTI_IMR_MR10 ;
	TIM6->SR &= ~TIM_SR_UIF; //clear interrupt flag

}
volatile uint32_t distance;
extern "C" void EXTI15_10_IRQHandler(){

 	TIM7->CNT = 0;
	digitalWrite(GPIOB, 0,1); //led on
	while(digitalRead(GPIOA, 10)==1); //wait for echo to go low
	digitalWrite(GPIOB, 0,0); //led off
	distance=TIM7->CNT; 
 	EXTI->PR |= EXTI_PR_PR10; //clear pending flag
 
 //restart timer
}


//this is a simple application that uses the TFT display.
// => it first write a string in the top of the screen (in setup)
// => it writes the ADC value of the potentiometer in green, and
//    refreshes it each time the value differs more than 5.
int main()
{
	static int prevPot = -1;
	setup();
	while(1)
	{
		//potentiometer
		int pot = ADCRead(); //12 bits -> 4096 -> 4 digits
		//update only we value changes significantly
		if(abs(prevPot - pot) > 5)
		{
			//set cursor centered on line 4.
			Tft.setTextCursor(Tft.getTextWidth()/2-2,4);
			Tft.eraseText(4);	//remove previous value (4 digits)
			Tft.print(pot);
			prevPot = pot;
		}
		Tft.setTextCursor(Tft.getTextWidth()/2-2,6);
			Tft.eraseText(6);	//remove previous value (4 digits)
			Tft.print(distance/6);
	}
}

