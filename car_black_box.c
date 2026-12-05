#include <xc.h>
#include "digital_keypad.h"
#include "clcd.h"
#include "ds1307.h"
#include "i2c.h"
#include "adc.h"
#include "car_black_box.h"
#include <string.h>
#include "external_eeprom.h"

unsigned char time[7]; //HH:MM:SS
unsigned char log[11];
unsigned char pos=0;
unsigned char event_count=0;
static char spassword[5];
static unsigned char pwd_initialized = 0;
extern volatile unsigned char sec, return_time;
unsigned char *menu[]={"view log","clear log","Download log","set time","change password"};

static void load_password(void)
{
    unsigned char k;
    unsigned char valid = 1;

    for (k = 0; k < 4; k++)
    {
        spassword[k] = (char)read_external_eeprom(EEPROM_PWD_ADDR + k);
        if (spassword[k] != '0' && spassword[k] != '1')
        {
            valid = 0;
            break;
        }
    }

    if (!valid)
    {
        spassword[0] = '1';
        spassword[1] = '1';
        spassword[2] = '0';
        spassword[3] = '0';
        spassword[4] = '\0';
        eeprom_at24c04_str_write(EEPROM_PWD_ADDR, spassword);
    }
    else
    {
        spassword[4] = '\0';
    }
    pwd_initialized = 1;
}
static void get_time()
{
    unsigned char clock_reg[3];
    clock_reg[0] = read_ds1307(HOUR_ADDR);//HH->BCD
    clock_reg[1] = read_ds1307(MIN_ADDR);//MM->BCD
    clock_reg[2] = read_ds1307(SEC_ADDR);//SS->BCD
    
  
    //HH->
    time[0]=((clock_reg[0]>>4)&0x03)+ '0';
    time[1]=(clock_reg[0] & 0x0F)+'0';
    clcd_putch(time[0],LINE2(0));
    clcd_putch(time[1],LINE2(1));
    
    clcd_putch(':',LINE2(2));
    
    //MM->
    time[2]=((clock_reg[1]>>4)& 0x07)+ '0';
    time[3]=(clock_reg[1] & 0x0F)+'0';
    clcd_putch(time[2],LINE2(3));
    clcd_putch(time[3],LINE2(4));
    
    clcd_putch(':',LINE2(5));
    
    //SS
    time[4]=((clock_reg[2]>>4)& 0x07)+ '0';
    time[5]=(clock_reg[2] & 0x0F)+'0';
    clcd_putch(time[4],LINE2(6));
    clcd_putch(time[5],LINE2(7));

    
    time[6]='\0';
}


void display_dashboard(unsigned char event[],unsigned int speed)
{
    clcd_print("  TIME   EV  SP",LINE1(0));
    get_time();
    clcd_print(event,LINE2(9));
    clcd_putch((speed / 10) +'0',LINE2(13));
    clcd_putch((speed % 10) +'0',LINE2(14));
}
void log_car_event(unsigned char event[],unsigned int speed)
{
    unsigned char addr;
    get_time();
    strncpy(log,time,6);
    strncpy(&log[6],event,2);
    log[8]=(speed / 10)+'0';
    log[9]=(speed%10)+'0';
    log[10]='\0';
    if(pos==10)
        pos=0;
    addr=pos* 10;//0x00 10 20 30.....90
    pos++;
    if(event_count < 10)
        event_count++;
    eeprom_at24c04_str_write(addr,(char *)log);
}

void clear_log(void)
{
    pos = 0;
    event_count = 0;
}
unsigned char check_password(unsigned char key,unsigned char reset_flag)
{
    //read password from user
    static char npassword[5];//to store user entered password
    
    static unsigned char attempts_rem = 3;
    static unsigned char i = 0;

    if(!pwd_initialized)//reset the user entered password
    {
        load_password();
    }

    if(reset_flag==RESET_PASSWORD)//reset the user entered password
    {
        attempts_rem = 3;//giving fresh 3 attempts
        npassword[0] ='\0';
        i = 0;
        key = ALL_RELEASE;//ignore the key press that opened password screen
        return_time = 5;//waiting 5 sec for each password character entry
        clcd_write(LINE2(6), INST_MODE);
    }
    if(return_time==0)
    {
        return RETURN_BACK;//return back to dashboard
    }
    
    /*entering the password
     *SW4=1
     * SW5=0
     */
    __delay_ms(50);
    
    if(key==SW4 && i < 4)//storing new password as 1
    {
        npassword[i]='1';
        clcd_putch('*',LINE2(6+i));//display star(*)
        i++;
        return_time = 5;
    }
    else if(key==SW5 && i < 4)//storing new password as 0
    {
        npassword[i]='0';
        clcd_putch('*',LINE2(6 + i));//display star(*)
        i++;
        return_time = 5;
    }
    if(i==4)//done entering the password
    {
        npassword[4] = '\0';

        //comparing the entered password with the system password
        if(strncmp(spassword, npassword, 4)==0)
        {
            return LOGIN_SUCCESS;//go to login menu screen
        }
        else
        {
            attempts_rem--;//reducing the remaining attempts
            if(attempts_rem == 0)//when no attempts remain
            {
                sec=120;//lock user
                clear_display();
                clcd_write(DISP_ON_AND_CURSOR_OFF,INST_MODE);
                __delay_us(100);
                clcd_print("You Are Blocked",LINE1(0));
                clcd_print("Wait for   sec",LINE2(0));
                while(sec)//printing the countdown
                {
                    clcd_putch((sec / 100)+'0',LINE2(8));
                    clcd_putch(((sec / 10)%10)+'0',LINE2(9));
                    clcd_putch((sec % 10)+'0',LINE2(10));
                }
                attempts_rem = 3;
            }
            else
            {
                clear_display();
                clcd_print("Wrong Password ",LINE1(0));
                clcd_putch(attempts_rem + '0',LINE2(0));
                clcd_print(" Attempt Remain",LINE2(1));
                __delay_ms(2000);
            }
            clear_display();
            clcd_print("ENTER  PASSWORD",LINE1(0));
            i=0;
            return_time = 5;
            clcd_write(LINE2(6),INST_MODE);
            clcd_write(DISP_ON_AND_CURSOR_ON,INST_MODE);
            __delay_us(100);
        }
    }
    return 0x00;
}

//display menu screen

unsigned char menu_screen(unsigned char key, unsigned char reset_flag)
{
    static unsigned char menu_pos = 0;

    if (reset_flag == RESET_MENU)
    {
        menu_pos = 0;
        clear_display();
    }

    if (key == SW4 && menu_pos > 0)
    {
        menu_pos--;
        clear_display();
    }
    else if (key == SW5 && menu_pos < 4)
    {
        menu_pos++;
        clear_display();
    }

    if (menu_pos == 0)
    {
        clcd_putch('*', LINE1(0));
        clcd_print(menu[0], LINE1(1));
        clcd_putch(' ', LINE2(0));
        clcd_print(menu[1], LINE2(1));
    }
    else
    {
        clcd_putch(' ', LINE1(0));
        clcd_print(menu[menu_pos - 1], LINE1(1));
        clcd_putch('*', LINE2(0));
        clcd_print(menu[menu_pos], LINE2(1));
    }

    return menu_pos;
}
unsigned char change_password(unsigned char key, unsigned char reset_flag)
{
    static char new_pwd[5];
    static char re_pwd[5];
    static unsigned char i = 0;
    static unsigned char stage = 0;

    if(reset_flag == RESET_CHANGE_PASSWORD)
    {
        stage = 0;
        i = 0;
        key = ALL_RELEASE;
        clear_display();
        clcd_print("Enter New Pwd   ", LINE1(0));
        clcd_write(LINE2(6), INST_MODE);
        clcd_write(DISP_ON_AND_CURSOR_ON, INST_MODE);
    }

    __delay_ms(50);

    if(stage == 0)
    {
        if(key == SW4 && i < 4)
        {
            new_pwd[i] = '1';
            clcd_putch('*', LINE2(6 + i));
            i++;
        }
        else if(key == SW5 && i < 4)
        {
            new_pwd[i] = '0';
            clcd_putch('*', LINE2(6 + i));
            i++;
        }

        if(i == 4)
        {
            new_pwd[4] = '\0';
            stage = 1;
            i = 0;
            clear_display();
            clcd_print("Re-enter New Pwd", LINE1(0));
            clcd_write(LINE2(6), INST_MODE);
            clcd_write(DISP_ON_AND_CURSOR_ON, INST_MODE);
        }
    }
    else
    {
        if(key == SW4 && i < 4)
        {
            re_pwd[i] = '1';
            clcd_putch('*', LINE2(6 + i));
            i++;
        }
        else if(key == SW5 && i < 4)
        {
            re_pwd[i] = '0';
            clcd_putch('*', LINE2(6 + i));
            i++;
        }

        if(i == 4)
        {
            re_pwd[4] = '\0';
            clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
            __delay_us(100);
            clear_display();

            if(strncmp(new_pwd, re_pwd, 4) == 0)
            {
                spassword[0] = new_pwd[0];
                spassword[1] = new_pwd[1];
                spassword[2] = new_pwd[2];
                spassword[3] = new_pwd[3];
                spassword[4] = '\0';
                pwd_initialized = 1;
                eeprom_at24c04_str_write(EEPROM_PWD_ADDR, spassword);
                clcd_print("Password Changed", LINE1(0));
                clcd_print("Successfully    ", LINE2(0));
            }
            else
            {
                clcd_print("Password Not    ", LINE1(0));
                clcd_print("Matched         ", LINE2(0));
            }
            __delay_ms(1500);
            clear_display();
            return CHANGE_PWD_DONE;
        }
    }

    return 0x00;
}

unsigned char view_log(unsigned char key, unsigned char reset_flag)
{
    static unsigned char idx = 0;
    unsigned char refresh = 0;
    unsigned char log_buf[10];
    unsigned char addr;
    unsigned char k;

    if(reset_flag == RESET_VIEW_LOG)
    {
        if(event_count == 0)
        {
            clear_display();
            clcd_print("No Logs Found   ", LINE1(0));
            __delay_ms(1500);
            clear_display();
            return VIEW_LOG_DONE;
        }
        idx = 0;
        refresh = 1;
        clear_display();
    }

    if(key == SW4 && idx > 0)
    {
        idx--;
        refresh = 1;
    }
    else if(key == SW5 && idx < (event_count - 1))
    {
        idx++;
        refresh = 1;
    }

    if(refresh)
    {
        addr = idx * 10;
        for(k = 0; k < 10; k++)
        {
            log_buf[k] = read_external_eeprom(addr + k);
        }

        clcd_print("  TIME   EV  SP", LINE1(0));
        clcd_putch(idx + '0', LINE2(0));
        clcd_putch(' ', LINE2(1));
        clcd_putch(log_buf[0], LINE2(2));
        clcd_putch(log_buf[1], LINE2(3));
        clcd_putch(':', LINE2(4));
        clcd_putch(log_buf[2], LINE2(5));
        clcd_putch(log_buf[3], LINE2(6));
        clcd_putch(':', LINE2(7));
        clcd_putch(log_buf[4], LINE2(8));
        clcd_putch(log_buf[5], LINE2(9));
        clcd_putch(' ', LINE2(10));
        clcd_putch(log_buf[6], LINE2(11));
        clcd_putch(log_buf[7], LINE2(12));
        clcd_putch(' ', LINE2(13));
        clcd_putch(log_buf[8], LINE2(14));
        clcd_putch(log_buf[9], LINE2(15));
    }

    return 0x00;
}