#ifndef __LED_H
#define __LED_H

#include "stm32f10x.h" 
#include "system.h"

void LED_Init(void);

#define BEEP                PAout(12)
#define RELAY              PAout(11)

#endif
