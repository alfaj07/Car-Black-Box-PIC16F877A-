#include <xc.h>
#include "i2c.h"
#include "external_eeprom.h"

#define _XTAL_FREQ 20000000

void write_external_eeprom(unsigned char address,unsigned char data)
{
    i2c_start();
    i2c_write(SLAVE_WRITE_E);
    i2c_write(address);
    i2c_write(data);
    i2c_stop();
    __delay_ms(5);
}

unsigned char read_external_eeprom(unsigned char address)
{
    unsigned char data;
    i2c_start();
    i2c_write(SLAVE_WRITE_E);
    i2c_write(address);
    i2c_rep_start();
    i2c_write(SLAVE_READ_E);
    data=i2c_read(1);
    i2c_stop();
    return data;
}

void eeprom_at24c04_str_write(unsigned char memory_loc,char *data)
{
    while(*data !='\0')
    {
        write_external_eeprom(memory_loc, *data);
        data++;
        memory_loc++;
    }
}