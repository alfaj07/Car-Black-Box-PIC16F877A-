#include <xc.h>

void init_adc(void)
{
    /* Right-justified result; AN0..AN4 analog, RE0..RE2 (AN5..AN7) digital */
    ADCON1 = 0x82;

    /* Starting the ADC Module (Fosc/32 clock for 20 MHz) */
    ADCON0 = 0x81;
}

unsigned short read_adc(unsigned char channel)
{
    unsigned short adc_reg_val;
    
    /* Selecting the required channel */
    ADCON0 = (ADCON0 & 0xC7) | (channel << 3);
    
    /* Start the ADC conversion */
    GO = 1;
    /* Wait for the conversion to complete */
    while (nDONE);
    
    adc_reg_val = (ADRESH << 8) | ADRESL; // 10bits
    
    return adc_reg_val;
}

