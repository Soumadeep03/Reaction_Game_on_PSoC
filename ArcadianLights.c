/**
* \file ArcadianLights.c
* \author Soumadeep Maji
* \date <date>
*
* \brief <Symbolic File name>
*
* \copyright Copyright �2016
* Department of electrical engineering and information technology, Hochschule Darmstadt - University of applied sciences (h_da). All Rights Reserved.
* Permission to use, copy, modify, and distribute this software and its documentation for educational, and research purposes in the context of non-commercial
* (unless permitted by h_da) and official h_da projects, is hereby granted for enrolled students of h_da, provided that the above copyright notice,
* this paragraph and the following paragraph appear in all copies, modifications, and distributions.
* Contact Prof.Dr.-Ing. Peter Fromm, peter.fromm@h-da.de, Birkenweg 8 64295 Darmstadt - GERMANY for commercial requests.
*
* \warning This software is a PROTOTYPE version and is not designed or intended for use in production, especially not for safety-critical applications!
* The user represents and warrants that it will NOT use or redistribute the Software for such purposes.
* This prototype is for research purposes only. This software is provided "AS IS," without a warranty of any kind.
*/

/*****************************************************************************/
/* Include files                                                             */
/*****************************************************************************/
#include <stdio.h>
#include <stdlib.h>

#include "ArcadianLights.h"
#include "global.h"

/*****************************************************************************/
/* Local pre-processor symbols/macros ('#define')                            */
/*****************************************************************************/

/*****************************************************************************/
/* Global variable definitions (declared in header file with 'extern')       */
/*****************************************************************************/

/*****************************************************************************/
/* Local type definitions ('typedef')                                        */
/*****************************************************************************/

/*****************************************************************************/
/* Local variable definitions ('static')                                     */
/*****************************************************************************/
/**
A 2D array containting the PWM values of each of the Red Green and Blue parts of the RGB light.
The first field: TimeInMS, is the amount of time in milli seconds it will stay in that particular configuration.
*/
static const RG_Glow_t RG_glowtable_1[] = {
//TimeInMS Red Green Blue
{500,255, 0, 0},
{500,0, 255, 0},
{500,0, 0, 255},
{100,0, 0, 0},
{100,255, 255, 255},
{100,0, 0, 0},
{100,255, 255, 255},
{100,0, 0, 0},
{100,255, 255, 255}
};

static volatile uint32_t RGBWaitcount=0; //Variable to count the number of times a value has waited.
static volatile uint8_t RGBArraycount=0; //Iterator for going through the array of RGB values.

static volatile uint8_t PWM_Red=0; //The PWM compare value for Red LED.
static volatile uint8_t PWM_Red_flag=0; //Variable for changing the direction of change of the PWM compare value of Red LED.
static volatile uint8_t PWM_Yellow=0; //The PWM compare value for Yellow LED.
static volatile uint8_t PWM_Yellow_flag=0; //Variable for changing the direction of change of the PWM compare value of Yellow LED.
static volatile uint8_t PWM_Green=0; //The PWM compare value for Green LED.
static volatile uint8_t PWM_Green_flag=0; //Variable for changing the direction of change of the PWM compare value Green LED.


/*****************************************************************************/
/* Local function prototypes ('static')                                      */
/*****************************************************************************/
/**
Internal function for changing the brightness of the Red, Yellow and Green LEDs.
IN: volatile uint8_t* LED_colour: The LED, Red or Yellow or Green.
IN: volatile uint8_t* LED_flag:   The flag to control the brightness increasing and then decreasing, producing the triangle wave. 
IN: void (*LED_func)(uint8_t):    Function pointer for setting the PWMCompareValue of that specific LED.
*/
static void __changeLEDBrightness(volatile uint8_t* LED_colour, volatile uint8_t* LED_flag, void (*LED_func)(uint8_t));

/*****************************************************************************/
/* Function implementation - global ('extern') and local ('static')          */
/*****************************************************************************/

/**
Internal function for changing the brightness of the Red, Yellow and Green LEDs.
IN: volatile uint8_t* LED_colour: The LED, Red or Yellow or Green. Each time this function is called, they are either incremented or decremented by 5.
IN: volatile uint8_t* LED_flag:   The flag to control the brightness increasing and then decreasing, producing the triangle wave. 
IN: void (*LED_func)(uint8_t):    Function pointer for setting the PWMCompareValue of that specific LED.
*/
void __changeLEDBrightness(volatile uint8_t* LED_colour, volatile uint8_t* LED_flag, void (*LED_func)(uint8_t) )
{
    if(*LED_colour==125)
    {
        *LED_flag=0;
    }
    else if(LED_colour==0)
    {
        *LED_flag=1;
    }
    if(*LED_flag==0)
    {
        *LED_colour-=5;
    }
    else
    {
        *LED_colour+=5;
    }
    LED_func(*LED_colour);
    
}

/**
Extended task for changing the LED brightness of the Red, Yellow, Green LEDs
by changing their PWM compare values, when called cyclically by each of the LEDs' alarms.
*/
TASK(Task_LED)
{
    EventMaskType ev = 0;
    while(1)
    {
        WaitEvent(ev_red | ev_green | ev_yellow);
        GetEvent(Task_LED, &ev);
        ClearEvent(ev);
        if(ev & ev_red)
        {
            //UART_LOG_PutString("ssss ");
            __changeLEDBrightness(&PWM_Red,&PWM_Red_flag,PWM_Red_WriteCompare);
        }
        if(ev & ev_yellow)
        {
            __changeLEDBrightness(&PWM_Yellow,&PWM_Yellow_flag,PWM_Yellow_WriteCompare);
        }
        if(ev & ev_green)
        {
            __changeLEDBrightness(&PWM_Green,&PWM_Green_flag,PWM_Green_WriteCompare);
        }
        
        
    }
    TerminateTask();
}

/**
Extended task for controlling the RGB LED. It reads from the array provided above and sets the
different Red, Green, Blue values according to the array and in specifications to the delays
associated to them.
*/
TASK(Task_RGB)
{
    EventMaskType ev = 0;
    while(1)
    {
        WaitEvent(ev_rgb);
        GetEvent(Task_RGB, &ev);
        ClearEvent(ev);
        RGB_PWM_Red_WriteCompare(RG_glowtable_1[RGBArraycount].Red);
        RGB_PWM_Green_WriteCompare(RG_glowtable_1[RGBArraycount].Green);
        RGB_PWM_Blue_WriteCompare(RG_glowtable_1[RGBArraycount].Blue);
        char s[50];
        snprintf(s,sizeof(s),"%d %d %d\r\n",RG_glowtable_1[RGBArraycount].Red,RG_glowtable_1[RGBArraycount].Green,RG_glowtable_1[RGBArraycount].Blue);
        //UART_LOG_PutString(s);
        if(RG_glowtable_1[RGBArraycount].TimeInMS>Alarm_RGB_INTERVAL_MS)
        {
            RGBWaitcount+=(uint32_t)Alarm_RGB_INTERVAL_MS;
            if(RGBWaitcount>=RG_glowtable_1[RGBArraycount].TimeInMS)
            {
                if(RGBArraycount<(sizeof(RG_glowtable_1) / sizeof(RG_glowtable_1[0])))
                {
                    RGBArraycount+=1;
                }
                else
                {
                    RGBArraycount=0;
                }
                RGBWaitcount=0;
            }
            
        }
        else
        {
            //if(RGBArraycount<9)
            if(RGBArraycount<(sizeof(RG_glowtable_1) / sizeof(RG_glowtable_1[0])))
            {
                RGBArraycount+=1; 
            }
            else
            {
                RGBArraycount=0;
            }
        }
    }
    TerminateTask();
}