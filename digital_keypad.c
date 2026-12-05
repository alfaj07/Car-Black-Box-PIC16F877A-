#include<xc.h>
#include "digital_keypad.h"

void init_digital_keypad(void)
{
    KEYPAD_PORT_DDR=KEYPAD_PORT_DDR | INPUT_LINES;
}
unsigned char read_digital_keypad(unsigned char mode)
{
    static unsigned char once=1;
    if(mode==LEVEL_DETECTION)
    {
        return KEYPAD_PORT & INPUT_LINES;
    }
    else
    {
        if(((KEYPAD_PORT & INPUT_LINES)!=ALL_RELEASE) & once)
        {
            once =0;
            return KEYPAD_PORT & INPUT_LINES;
        }
        else if((KEYPAD_PORT & INPUT_LINES)==ALL_RELEASE)
        {
            once=1;
        }
    }
    //if same key is pressed for long time
    //return key| 0x80-> L_sw4,L_sw5
    return ALL_RELEASE;
}

