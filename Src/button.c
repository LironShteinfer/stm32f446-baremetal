
#include "button.h"
#include "board.h"
#include "gpio.h"

#define BTN_LINE    (1UL << BTN_PIN)


#define EXTICR_LINES_PER_REG    4U
#define EXTICR_BITS_PER_LINE    4U
#define EXTICR_FIELD_MASK       0xFUL
#define BTN_EXTICR_REG      (BTN_PIN / EXTICR_LINES_PER_REG)        
#define BTN_EXTICR_SHIFT    \
    ((BTN_PIN % EXTICR_LINES_PER_REG) * EXTICR_BITS_PER_LINE)  

static volatile uint8_t  s_debounce_ms;     
static volatile uint32_t s_press_events;    

void button_init(uint32_t priority)
{
    gpio_clock_enable(BTN_PORT);
    gpio_set_mode(BTN_PORT, BTN_PIN, GPIO_MODE_INPUT);

    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
    (void)RCC->APB2ENR;

    SYSCFG->EXTICR[BTN_EXTICR_REG] &= ~(EXTICR_FIELD_MASK << BTN_EXTICR_SHIFT);
    SYSCFG->EXTICR[BTN_EXTICR_REG] |=
        (gpio_port_index(BTN_PORT) << BTN_EXTICR_SHIFT);

    EXTI->RTSR &= ~BTN_LINE;        
    EXTI->FTSR |=  BTN_LINE;        
    EXTI->PR    =  BTN_LINE;        
    EXTI->IMR  |=  BTN_LINE;       

    NVIC_SetPriority(EXTI15_10_IRQn, priority);
    NVIC_EnableIRQ(EXTI15_10_IRQn); 
}


void EXTI15_10_IRQHandler(void)
{
    if ((EXTI->PR & BTN_LINE) != 0U) {
        EXTI->IMR &= ~BTN_LINE;             
        EXTI->PR   =  BTN_LINE;             
        s_debounce_ms = BUTTON_DEBOUNCE_MS;
    }
}

void button_tick_1ms(void)
{
    if (s_debounce_ms == 0U) {
        return;
    }

    s_debounce_ms--;

    if (s_debounce_ms == 0U) {
        if (!gpio_read(BTN_PORT, BTN_PIN)) {    
            s_press_events++;
        }
        EXTI->PR   = BTN_LINE;                 
        EXTI->IMR |= BTN_LINE;                  
    }
}

bool button_was_pressed(void)
{
    bool pressed = false;

    /* Critical section: "check and decrement" must not be interrupted by
     * the ISR that increments the same variable. */
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    if (s_press_events > 0U) {
        s_press_events--;
        pressed = true;
    }

    __set_PRIMASK(primask);     /* restore, do not blindly enable */

    return pressed;
}