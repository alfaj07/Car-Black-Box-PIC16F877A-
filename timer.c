#include <xc.h>
#include "timer.h"

void init_timer2(void)
{
    PR2=250;
    TMR2IF=0;
    TMR2IE=1;
    TMR2ON=0;
}
