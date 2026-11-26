


#ifndef BUTTON_H_
#define BUTTON_H_

#include <stdbool.h>
#include <stdint.h>


#define BUTTON_DEBOUNCE_MS  20U

void button_init(uint32_t priority);
void button_tick_1ms(void);        
bool button_was_pressed(void);     

#endif /* BUTTON_H_ */