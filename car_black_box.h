/* 
 * File:   ccb.h
 * Author: alfaj
 *
 * Created on 6 November, 2026, 12:39 PM
 */

#ifndef CBB_H
#define	CBB_H
#define DASHBOARD_SCREEN        0x01
#define PASSWORD_SCREEN         0x02
#define MAIN_MENU_SCREEN        0x03
#define VIEW_LOG_SCREEN         0x04
#define SET_TIME_SCREEN         0x05
#define CHANGE_PASSWORD_SCREEN  0x06
#define DOWNLOAD_LOG_SCREEN     0x07

#define RESET_NOTHING           0x00
#define RESET_PASSWORD          0xF1
#define RESET_MENU              0xF2
#define RESET_CHANGE_PASSWORD   0xF3
#define RESET_VIEW_LOG          0xF4

#define RETURN_BACK             0xAA
#define LOGIN_SUCCESS           0xBB
#define CHANGE_PWD_DONE         0xCC
#define VIEW_LOG_DONE           0xDD

#define EEPROM_PWD_ADDR         0x70

void display_dashboard(unsigned char event[],unsigned int speed);
void log_car_event(unsigned char event[],unsigned int speed);
unsigned char check_password(unsigned char key,unsigned char reset_flag);//successfully,time out
unsigned char menu_screen(unsigned char key,unsigned char reset_flag);
unsigned char change_password(unsigned char key,unsigned char reset_flag);
void clear_log(void);
unsigned char view_log(unsigned char key,unsigned char reset_flag);
#endif	/* CCB_H */

