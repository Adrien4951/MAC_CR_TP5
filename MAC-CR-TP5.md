### 1) Question 1 Write the trigger part of the application: • configuration of the sensor pin PA10 as an output. • interrupt @10Hz using TIM6. • generation of the Trigger signal.

```C
#include "pinAccess.h"

void TimerInit(){
    //input clock = 64MHz.
    RCC->APB1ENR |= RCC_APB1ENR_TIM6EN;
    __asm("nop");
    //reset peripheral (mandatory!)
    RCC->APB1RSTR |= RCC_APB1RSTR_TIM6RST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_TIM6RST;
    __asm("nop");
    
    TIM6->PSC = 64000-1;		//Tick de 1ms
    TIM6->ARR = 100-1;			//T = 100 * 1ms = 100ms soit f=10Hz 
    TIM6->EGR=TIM_EGR_UG;       // Prise en compte du nouveau PSC
    TIM6->CNT=0;                // RAZ du compteur
    TIM6->SR &= ~TIM_SR_UIF;    // RAZ du flag UIF
    TIM6->CR1 |= TIM_CR1_CEN;   // Lancement du Timer 6
}

void setup()
{
	//Activation de l'IT TIM6
	TIM6->DIER |= TIM_DIER_UIE;		
	NVIC_EnableIRQ(TIM6_DAC1_IRQn);	
	
	pinMode(GPIOB, 0, OUTPUT);	
	
	attachInterrupt(GPIOA, 10, RISING);
}

extern "C" void TIM6_DAC1_IRQHandler(){
	pinMode(GPIOA, 10, OUTPUT);
	
	digitalWrite(GPIOA, 0, 1); 	// set PA10
	for(volatile int i = 0; i<20; i++);
	digitalWrite(GPIOA, 0, 0);	// reset PA10
	
	digitalToggle(GPIOB, 0);	//Toggle de la led PB0 pour debug
	pinMode(GPIOA, 10, INPUT);
	
	TIM6->SR &= ~(TIM_SR_UIF);
}
```


### Question 2 Program the whole application, that refresh the value of measure periodically. check the correct value using the debugger.
``` C
Tft.setTextCursor(4, 5); //col,line
Tft.print("Distance =");
Tft.setTextCursor(15, 5); //col,line
Tft.eraseText(4);
Tft.print(Measure/58);
```