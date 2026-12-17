/**
* \file ReactionGame.c
* \author Soumadeep Maji
* \date 20/11/2026
*
* \brief ReactionGame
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

#include "ReactionGame.h"

/*****************************************************************************/
/* Local pre-processor symbols/macros ('#define')                            */
/*****************************************************************************/

/*****************************************************************************/
/* Global variable definitions (declared in header file with 'extern')       */
/*****************************************************************************/

volatile uint32_t milli_1_ticks=0; //For counting the base 1 milli seconds tick.
volatile reactionGameState_t gameState=IDLE; //The current state of the game.
volatile uint8_t roundNumber=1;// The current round number.
volatile uint32_t startTime=0;// The start time when the number is displayed on the 7-segment displays.
volatile uint32_t stopTime=0;// The stop time when the user presses any of the buttons after displaying the 7-segment displays.
volatile uint32_t totalTime=0;// The total time for all the rounds.
volatile uint8_t randomNumber1Or2=0;// Randomly choosing either 1 or 2.
volatile uint8_t isButton1Pressed=0;// If button 1 is pressed then this is 1 or else 0.
volatile uint8_t isButton2Pressed=0;// If button 2 is pressed then this is 1 or else 0.
/*****************************************************************************/
/* Local type definitions ('typedef')                                        */
/*****************************************************************************/

/*****************************************************************************/
/* Local variable definitions ('static')                                     */
/*****************************************************************************/



/*****************************************************************************/
/* Local function prototypes ('static')                                      */
/*****************************************************************************/
static boolean_t isCorrectButtonPressed();

/*****************************************************************************/
/* Function implementation - global ('extern') and local ('static')          */
/*****************************************************************************/

boolean_t isCorrectButtonPressed()
{
    boolean_t flag=FALSE;
    if(isButton1Pressed && isButton2Pressed)
    {
        flag=FALSE;
    }
    else if((randomNumber1Or2==1 && isButton1Pressed))
    {
        flag=TRUE;
    }
    else if((randomNumber1Or2==2 && isButton2Pressed))
    {
        flag=TRUE;
    }
    else
    {
        flag=FALSE;
    }
    return flag;
}
/**
ISR is called when the Button_1 or Button_2 on the labBoard is pressed.
**/
ISR2(initial_bt_pressed)
{
    isButton1Pressed=Button_1_Read();
    isButton2Pressed=Button_2_Read();
    SetEvent(Task_Isr,ev_isr_called);
    //UART_LOG_PutString("ISR Called\r\n");
    //if(gameState==IDLE || gameState==STOPPED)
    //{
    //    uint32_t randomWaitTime = (rand()%3+1)*1000;
        //UART_LOG_PutString("ISR Called\r\n");
    //    gameState=PRESSED;
    //    SetRelAlarm(Alarm_display,randomWaitTime,0);
        //SetEvent(Task_Display,ev_display);
    //}
    //else if(gameState==DISPLAYED)
    //{
    //    stopTime=EE_systick_get_value();
    //    SetEvent(Task_Calculate_Time,ev_calculate);
    //}
}

/**
ISR is called when the Button_2 of labBoard is pressed.
**/
//ISR2(initial_bt_pressed_1)
//{
//    UART_LOG_PutString("ISR Called\r\n");
//    srand(time(NULL));
//    if(gameState==IDLE || gameState==STOPPED)
//    {
//        uint32_t randomWaitTime = (rand()%3+1)*1000;
//        UART_LOG_PutString("ISR Called\r\n");
//        gameState=PRESSED;
//        SetRelAlarm(Alarm_display,randomWaitTime,0);
        //SetEvent(Task_Display,ev_display);
//    }
//    else if(gameState==DISPLAYED)
//    {
//        stopTime=EE_systick_get_value();
//        SetEvent(Task_Calculate_Time,ev_calculate_1);
//    }
//}
 /**
This task activated every 1 ms by an alarm: alrm_Tick1ms and it increments the milli_1_ticks by 1.
*/
TASK(tsk_Timer)
{
    milli_1_ticks+=1;
    TerminateTask();
}

/**
This task is woken up when the event in the ISR is set. This is the main state machine code,
checking the current state of the game and based on that, making the decisions on the next transitions.
*/
TASK(Task_Isr)
{
    EventMaskType ev = 0;
    while(1)
    {
        WaitEvent(ev_isr_called);
        GetEvent(Task_Isr, &ev);
        ClearEvent(ev);
        if(gameState==IDLE)
        {
            srand(EE_systick_get_value());
            uint32_t randomWaitTime = (rand()%3+1)*1000;
            //UART_LOG_PutString("ISR Called in Random\r\n");
            gameState=BUTTONPRESSED;
            SetRelAlarm(Alarm_display,randomWaitTime,0);
            isButton1Pressed=0;
            isButton2Pressed=0;
            //SetEvent(Task_Display,ev_display);
        }
        else if(gameState==DISPLAYED)
        {
            stopTime=milli_1_ticks;
            if(isButton1Pressed==1 || isButton2Pressed==1)
            {
                SetEvent(Task_Button_Pressed,ev_calculate);
            }
            /**
            else if(isButton2Pressed==1)
            {
                SetEvent(Task_Button_Pressed,ev_calculate_1);
            }
            */
        }
        else if(gameState==TOOSLOW)
        {
            char myString[100];
            snprintf(myString,sizeof(myString),"Reaction game round %d.\r\npress one of the two buttons to start...",roundNumber);
            UART_LOG_PutString(myString);
            gameState=IDLE;
        }
    }
    TerminateTask();
}

/**
Extended TASK activated after 1 to 3 seconds delay by the alarm. 
It displayes 1 or 2 on the seven segment display.
**/
TASK(Task_Display)
{
    EventMaskType ev = 0;
    while(1)
    {
        WaitEvent(ev_display);
        GetEvent(Task_Display, &ev);
        ClearEvent(ev);
        srand(EE_systick_get_value());
        randomNumber1Or2=rand()%2+1;
        //Seg7_A_Write(1);
        //Seg7_B_Write(1);
        //Seg7_C_Write(1);
        //UART_LOG_PutString("Event Called\r\n");
        if(roundNumber<10)
        {
            roundNumber+=1;
        }
        else
        {
            roundNumber=1;
        }
        if(randomNumber1Or2==1)
        {
            //Seg7_A_Write(1);
            Sel_A_Write(0);
            
            Seg7_B_Write(1);
            Seg7_C_Write(1);
            
            Sel_A_Write(1);
            
            Seg7_B_Write(1);
            Seg7_C_Write(1);
            
        }
        else
        {
            Sel_A_Write(0);
            
            Seg7_A_Write(1);
            Seg7_B_Write(1);
            Seg7_D_Write(1);
            Seg7_E_Write(1);
            Seg7_G_Write(1);
            
            Sel_A_Write(1);
            
            Seg7_A_Write(1);
            Seg7_B_Write(1);
            Seg7_D_Write(1);
            Seg7_E_Write(1);
            Seg7_G_Write(1);
        }
        gameState=DISPLAYED;
        startTime=milli_1_ticks;
        SetRelAlarm(Alarm_TimeOut,1000,0);
    }
    TerminateTask();
}

/**
Extended TASK called in two situations:
1. A timeout has occured, means the user has failed to press a button within 1 second.
2. The user has pressed a button, but now if has to be checked if the correct button was pressed.
**/
TASK(Task_Button_Pressed)
{
    EventMaskType ev = 0;
    char myString[200];
    while(1)
    {
        WaitEvent( ev_calculate | ev_timeout);
        GetEvent(Task_Button_Pressed, &ev);
        ClearEvent(ev);
        if (ev & ev_calculate)
        {
            CancelAlarm(Alarm_TimeOut);
            //if((randomNumber1Or2==1 && isButton1Pressed) || (randomNumber1Or2==2 && isButton2Pressed))
            if(isCorrectButtonPressed()==TRUE)
            {
                totalTime+=stopTime-startTime;
                snprintf(myString,sizeof(myString),"\r\nReaction time in ms: %d\r\n",stopTime-startTime);
                UART_LOG_PutStringConst("Great - Correct button pressed.\r\n");
                UART_LOG_PutString(myString);
            }
            else
            {
                UART_LOG_PutStringConst("Pressed wrong button.\r\n");
            }
            if(roundNumber<=MAX_NUMBER_OF_ROUNDS)
            {
                gameState=IDLE;
                snprintf(myString,sizeof(myString),"Reaction game round %d.\r\npress one of the two buttons to start...\r\n",roundNumber);
                UART_LOG_PutString(myString);
            }
            //else if((ev & ev_calculate_1) && randomNumber1Or2==2)
            //{
            //    totalTime=stopTime-startTime;
            //}
        }
        if(ev & ev_timeout)
        {
            gameState=TOOSLOW;
            UART_LOG_PutStringConst("Too slow\r\n");
        }
        
        if(roundNumber>MAX_NUMBER_OF_ROUNDS)
        {
            //UART_LOG_PutString("Game is finished. 10 rounds are done\r\n");
            char myString[200];
            uint32_t wholeMS=(totalTime*1000)/MAX_NUMBER_OF_ROUNDS;
            snprintf(myString, sizeof(myString),"Game is finished. %d rounds are done\r\nAverage Time: %d.%d",MAX_NUMBER_OF_ROUNDS,wholeMS/1000,wholeMS%1000);
            UART_LOG_PutString(myString);
            UART_LOG_PutString("\r\n\nNew Game. Welcome to reaction game.\r\nReaction game round 1.\r\npress one of the two buttons to start...\r\n");
            gameState=IDLE;
        }
        Sel_A_Write(0);
        
        Seg7_A_Write(0);
        Seg7_B_Write(0);
        Seg7_C_Write(0);
        Seg7_D_Write(0);
        Seg7_E_Write(0);
        Seg7_G_Write(0);
        
        Sel_A_Write(1);
        
        Seg7_A_Write(0);
        Seg7_B_Write(0);
        Seg7_C_Write(0);
        Seg7_D_Write(0);
        Seg7_E_Write(0);
        Seg7_G_Write(0);
    }
    TerminateTask();
}
