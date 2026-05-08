// PIC16F877A Configuration Bit Settings
#pragma config FOSC = EXTRC
#pragma config WDTE = OFF
#pragma config PWRTE = OFF
#pragma config BOREN = OFF
#pragma config LVP = OFF
#pragma config CPD = OFF
#pragma config WRT = OFF
#pragma config CP = OFF

#include <xc.h>
#define _XTAL_FREQ 6000000

#define RS RC2
#define EN RC1


void init_lcd(void);
void lcd_command(unsigned char);
void lcd_data(unsigned char);

void i2c_init(const unsigned long);
void i2c_start(void);
void i2c_stop(void);
void i2c_wait(void);
void i2c_write(unsigned char);
unsigned char i2c_read(int);

int bcd_2_dec(int);
int dec_2_bcd(int);

void settime(void);
void update(void);
void clear_osf(void);


char msg1[] = "TIME:";
char msg2[] = "DATE:";
int i;

int sec  = 30;      // 11:59:30 PM
int min  = 32;
int hour = 11;      // 12-hour mode
int date = 28;
int month = 4;
int year = 26;

char sec1,sec2,min1,min2,hour1,hour2,date1,date2,month1,month2,year1,year2;
char ampm;


void main(void)
{
    init_lcd();
    i2c_init(100);
    clear_osf();     
    settime();

    while(1)
    {
        update();

        sec1 = sec/10; sec2 = sec%10;
        min1 = min/10; min2 = min%10;
        hour1 = hour/10; hour2 = hour%10;
        date1 = date/10; date2 = date%10;
        month1 = month/10; month2 = month%10;
        year1 = year/10; year2 = year%10;

        lcd_command(0x80);
        for(i=0;i<5;i++) lcd_data(msg1[i]);
        lcd_data(hour1+'0');
        lcd_data(hour2+'0');
        lcd_data(':');
        lcd_data(min1+'0');
        lcd_data(min2+'0');
        lcd_data(':');
        lcd_data(sec1+'0');
        lcd_data(sec2+'0');
        lcd_data(' ');
        lcd_data(ampm);
        lcd_data('M');

        lcd_command(0xC0);
        for(i=0;i<5;i++) lcd_data(msg2[i]);
        lcd_data(date1+'0');
        lcd_data(date2+'0');
        lcd_data('-');
        lcd_data(month1+'0');
        lcd_data(month2+'0');
        lcd_data('-');
        lcd_data(year1+'0');
        lcd_data(year2+'0');

        __delay_ms(500);
    }
}


void init_lcd(void)
{
    TRISD = 0x00;
    TRISC = 0x18; // RC3=SCL, RC4=SDA
    PORTD = 0x00;

    lcd_command(0x38); __delay_ms(5);
    lcd_command(0x0C); __delay_ms(5);
    lcd_command(0x06); __delay_ms(5);
    lcd_command(0x01); __delay_ms(5);
}

void lcd_command(unsigned char cmd)
{
    RS = 0;
    PORTD = cmd;
    EN = 1; __delay_us(10);
    EN = 0;
    __delay_ms(2);
}

void lcd_data(unsigned char data)
{
    RS = 1;
    PORTD = data;
    EN = 1; __delay_us(10);
    EN = 0;
    __delay_ms(2);
}


void i2c_init(const unsigned long freq_k)
{
    SSPCON = 0x28;
    SSPSTAT = 0;
    SSPCON2 = 0;
    SSPADD = (_XTAL_FREQ/(4*freq_k*100))-1;
}

void i2c_start(void)
{
    i2c_wait();
    SEN = 1;
}

void i2c_stop(void)
{
    i2c_wait();
    PEN = 1;
}

void i2c_wait(void)
{
    while((SSPCON2 & 0x1F) || (SSPSTAT & 0x04));
}

void i2c_write(unsigned char data)
{
    i2c_wait();
    SSPBUF = data;
}

unsigned char i2c_read(int ack)
{
    unsigned char temp;
    i2c_wait();
    RCEN = 1;
    i2c_wait();
    temp = SSPBUF;
    i2c_wait();
    ACKDT = (ack)?0:1;
    ACKEN = 1;
    return temp;
}


int dec_2_bcd(int val)
{
    return ((val/10)<<4)+(val%10);
}

int bcd_2_dec(int val)
{
    return ((val>>4)*10)+(val&0x0F);
}


void clear_osf(void)
{
    // Clear status register (OSF bit) in DS3232
    i2c_start();
    i2c_write(0xD0);
    i2c_write(0x0F); // status register
    i2c_write(0x00); // clear OSF and alarms
    i2c_stop();
}


void settime(void)
{
    i2c_start();
    i2c_write(0xD0); // DS3232 write
    i2c_write(0x00); // seconds register
    i2c_write(dec_2_bcd(sec) & 0x7F); // clear CH
    i2c_write(dec_2_bcd(min));
    i2c_write((dec_2_bcd(hour) & 0x1F) | 0x60); // 12h mode + PM
    i2c_write(1); // day
    i2c_write(dec_2_bcd(date));
    i2c_write(dec_2_bcd(month));
    i2c_write(dec_2_bcd(year));
    i2c_stop();
}


void update(void)
{
    i2c_start();
    i2c_write(0xD0);
    i2c_write(0x00); // pointer to seconds
    i2c_stop();

    i2c_start();
    i2c_write(0xD1); // read mode

    sec  = bcd_2_dec(i2c_read(1) & 0x7F);
    min  = bcd_2_dec(i2c_read(1));
    unsigned char hr_reg = i2c_read(1);
    ampm = (hr_reg & 0x20) ? 'P' : 'A';
    hour = bcd_2_dec(hr_reg & 0x1F);
    i2c_read(1); // day
    date  = bcd_2_dec(i2c_read(1));
    month = bcd_2_dec(i2c_read(1));
    year  = bcd_2_dec(i2c_read(0));
    i2c_stop();
}
