/*
 * File:   main.c
 * Author: alfaj
 *
 * Created on 6 November, 2026, 12:07 PM
 */


#include <xc.h>
#include "digital_keypad.h"
#include "clcd.h"
#include "ds1307.h"
#include "i2c.h"
#include "adc.h"
#include "car_black_box.h"
#include <string.h>
#include "external_eeprom.h"
#include "timer.h"

#pragma config WDTE =OFF

static void init_config() {
    init_adc();
    init_clcd();
    init_digital_keypad();
    init_i2c(100000);
    init_ds1307();
    init_timer2();//timer2 for calculating time out during password entry
    PEIE=1;
    GIE=1;
}

void main(void) {
    init_config();
    unsigned char key,gr=0;
    unsigned char *gear[]={"G1","G2","G3","G4","GN","GR"};
    unsigned sceen_flag=DASHBOARD_SCREEN;
    unsigned char reset_flag=RESET_NOTHING;
    unsigned char menu_pos = 0;
    unsigned char long_press = 0;
    unsigned char prev_menu_key = ALL_RELEASE;
    unsigned char wait_release = 0;
    unsigned char menu_key = ALL_RELEASE;
    unsigned char level_key;
    unsigned int speed;
    unsigned char event[3]="ON";
    while (1) {
        //storing the event
        //->read SW,port,rtc,store in eeprom
        speed=read_adc(CHANNEL0) / 10;//0 to 1023 -> 0 to 99
        if(speed>99)
            speed=99;
        key = read_digital_keypad(STATE);
        if(sceen_flag==DASHBOARD_SCREEN)
        {
            if(key==SW1)
            {
                //INCREMENT the gear
                if(gr < 5)
                    gr++;
                strcpy(event,gear[gr]);
                //store time ent speed
                log_car_event(event, speed);
            }
            else if(key==SW2)
            {
                //Decrement the gear
                if(gr >0)
                    gr--;
                strcpy(event,gear[gr]);
                //store time ent speed
                log_car_event(event, speed);
            }
            else if(key==SW3)
            {
                //collision
                strcpy(event,"C ");
                //store time ent speed
                log_car_event(event, speed);
            }
        }
        if((key==SW4 || key==SW5)&& sceen_flag==DASHBOARD_SCREEN)
        {
            sceen_flag = PASSWORD_SCREEN;
            //clear the screen
            clear_display();
            //display enter password
            clcd_print("ENTER  PASSWORD",LINE1(0));
            //position and turn on the underline cursor
            clcd_write(LINE2(6), INST_MODE);
            clcd_write(DISP_ON_AND_CURSOR_ON, INST_MODE);
            //start timer
            TMR2ON =1;
            reset_flag=RESET_PASSWORD;
        }
        else if(sceen_flag==MAIN_MENU_SCREEN)
        {
            menu_key = ALL_RELEASE;
            level_key = read_digital_keypad(LEVEL);
            if(level_key == SW4 || level_key == SW5)
            {
                if(!wait_release)
                {
                    if(level_key != prev_menu_key)
                    {
                        prev_menu_key = level_key;
                        long_press = 1;
                    }
                    else if(++long_press >= 8)
                    {
                        long_press = 0;
                        wait_release = 1;
                        clear_display();
                        if(prev_menu_key == SW5)
                        {
                            sceen_flag = DASHBOARD_SCREEN;
                        }
                        else
                        {
                            switch(menu_pos)
                            {
                                case 0:
                                    sceen_flag = VIEW_LOG_SCREEN;
                                    reset_flag = RESET_VIEW_LOG;
                                    break;
                                case 1:
                                    clear_log();
                                    clcd_print("Logs Cleared    ", LINE1(0));
                                    __delay_ms(1000);
                                    clear_display();
                                    reset_flag = RESET_MENU;
                                    break;
                                case 2:
                                    sceen_flag = DOWNLOAD_LOG_SCREEN;
                                    break;
                                case 3:
                                    sceen_flag = SET_TIME_SCREEN;
                                    break;
                                case 4:
                                    sceen_flag = CHANGE_PASSWORD_SCREEN;
                                    reset_flag = RESET_CHANGE_PASSWORD;
                                    break;
                            }
                        }
                        prev_menu_key = ALL_RELEASE;
                    }
                }
            }
            else
            {
                if(!wait_release && (prev_menu_key == SW4 || prev_menu_key == SW5))
                {
                    menu_key = prev_menu_key;
                }
                prev_menu_key = ALL_RELEASE;
                long_press = 0;
                wait_release = 0;
            }
        }
        
        //
        //switch between screen
        //->based on key press,select the screen and display it
        switch(sceen_flag)
        {
            case DASHBOARD_SCREEN :
                display_dashboard(event, speed);
                break;
            case PASSWORD_SCREEN:
                switch(check_password(key,reset_flag))
                {
                    case RETURN_BACK://login timed out
                        sceen_flag=DASHBOARD_SCREEN;//go back to dashboard
                        TMR2ON=0;//turn off the timer2
                        clcd_write(DISP_ON_AND_CURSOR_OFF,INST_MODE);
                        __delay_us(100);
                        clear_display();
                        break;
                    case LOGIN_SUCCESS:
                        sceen_flag=MAIN_MENU_SCREEN;//GO TO LOGIN menu
                        reset_flag=RESET_MENU;//setting the default position of login menu screen
                        wait_release=1;
                        prev_menu_key=ALL_RELEASE;
                        long_press=0;
                        clcd_write(DISP_ON_AND_CURSOR_OFF,INST_MODE);
                        TMR2ON=0;//turn off the timer2
                        __delay_us(100);
                        clear_display();
                        continue;
                }
                break;
            //CASES MAIN_MANU_SCREEN
            case MAIN_MENU_SCREEN:
                menu_pos = menu_screen(menu_key,reset_flag);//scroll between menu and selecting of menu based on sw5 and sw4
                break;
            case VIEW_LOG_SCREEN:
                menu_key = ALL_RELEASE;
                level_key = read_digital_keypad(LEVEL);
                if(level_key == SW4 || level_key == SW5)
                {
                    if(!wait_release)
                    {
                        if(level_key != prev_menu_key)
                        {
                            prev_menu_key = level_key;
                            long_press = 1;
                        }
                        else if(++long_press >= 20)
                        {
                            long_press = 0;
                            wait_release = 1;
                            prev_menu_key = ALL_RELEASE;
                            clear_display();
                            sceen_flag = MAIN_MENU_SCREEN;
                            reset_flag = RESET_MENU;
                            continue;
                        }
                    }
                }
                else
                {
                    if(!wait_release && (prev_menu_key == SW4 || prev_menu_key == SW5))
                    {
                        menu_key = prev_menu_key;
                    }
                    prev_menu_key = ALL_RELEASE;
                    long_press = 0;
                    wait_release = 0;
                }

                if(view_log(menu_key, reset_flag) == VIEW_LOG_DONE)
                {
                    sceen_flag = MAIN_MENU_SCREEN;
                    reset_flag = RESET_MENU;
                    wait_release = 1;
                    prev_menu_key = ALL_RELEASE;
                    long_press = 0;
                    continue;
                
                }
                __delay_ms(50);
                break;
            case DOWNLOAD_LOG_SCREEN:
                clcd_print("DOWNLOAD LOG    ", LINE1(0));
                if(key == SW5)
                {
                    clear_display();
                    sceen_flag = MAIN_MENU_SCREEN;
                    reset_flag = RESET_MENU;
                    wait_release = 1;
                }
                break;
            case SET_TIME_SCREEN:
                clcd_print("SET TIME        ", LINE1(0));
                if(key == SW5)
                {
                    clear_display();
                    sceen_flag = MAIN_MENU_SCREEN;
                    reset_flag = RESET_MENU;
                    wait_release = 1;
                }
                break;
            case CHANGE_PASSWORD_SCREEN:
                if(change_password(key, reset_flag) == CHANGE_PWD_DONE)
                {
                    sceen_flag = MAIN_MENU_SCREEN;
                    reset_flag = RESET_MENU;
                    wait_release = 1;
                    continue;
                }
                break;
        }
        reset_flag=RESET_NOTHING;
    }
    return;
}
