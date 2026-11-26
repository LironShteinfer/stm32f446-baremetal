



#ifndef BUTTON_H_
#define BUTTON_H_

#include <stdbool.h>
#include <stdint.h>

void button_init(uint32_t priority);
bool button_was_pressed(void);     

#endif /* BUTTON_H_ */