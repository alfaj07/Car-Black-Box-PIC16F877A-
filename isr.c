#include <xc.h>
#include "timer.h"

volatile unsigned char sec, return_time;
void __interrupt() isr(void)
{
    static unsigned int count0=0;
    if(TMR2IF)
    {
        if(++count0==20000)
        {
            count0=0;
            if(return_time>0)
                return_time--;
            if(sec>0)
                sec--;
        }
        TMR2IF=0;
    }
}
