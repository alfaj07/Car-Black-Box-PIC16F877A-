/* 
 * File:   external_eeprom.h
 * Author: alfaj
 *
 * Created on 16 November, 2026, 5:17 AM
 */

#ifndef EXTERNAL_EEPROM_H
#define	EXTERNAL_EEPROM_H

#define SLAVE_READ_E        0xA1
#define SLAVE_WRITE_E       0xA0

void write_external_eeprom(unsigned char address1,unsigned char data);
unsigned char read_external_eeprom(unsigned char address1);
void eeprom_at24c04_str_write(unsigned char memory_loc,char *data);

#endif	/* EXTERNAL_EEPROM_H */

