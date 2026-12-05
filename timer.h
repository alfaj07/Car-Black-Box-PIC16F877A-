/* 
 * File:   timer.h
 * Author: alfaj
 *
 * Created on 26 October, 2026, 11:07 AM
 */

#ifndef TIMER_H
#define	TIMER_H

#define LED0        RD0
#define LED1        RD1
#define LED2        RD2

#define LED0_DDR    TRISD0
#define LED1_DDR    TRISD1
#define LED2_DDR    TRISD2

void init_timer0(void);
void init_timer1(void);
void init_timer2(void);

#endif	/* TIMER_H */

