/* ========================================
 *
 * Copyright YOUR COMPANY, THE YEAR
 * All Rights Reserved
 * UNPUBLISHED, LICENSED SOFTWARE.
 *
 * CONFIDENTIAL AND PROPRIETARY INFORMATION
 * WHICH IS THE PROPERTY OF your company.
 *
 * ========================================
*/
#include "project.h"
#include "global.h"

//ISR which will increment the systick counter every ms
ISR(systick_handler)
{
    CounterTick(myCounter_1_systick);
}

int main(void)
{
    CyGlobalIntEnable; /* Enable global interrupts. */

    /* Place your initialization/startup code here (e.g. MyInst_Start()) */
    //Set systick period to 1 ms. Enable the INT and start it.
	EE_systick_set_period(MILLISECONDS_TO_TICKS(1, BCLK__BUS_CLK__HZ));
	EE_systick_enable_int();
    for(;;)
    {
        /* Place your application code here. */
        StartOS(OSDEFAULTAPPMODE);
        
    }
}

/**
The main first task that is called when the OS starts. This task has the highest priority and
cannot be interrupted by the schedular. It activates all the required components and activates
the tasks as required.
*/
TASK(task_autostart)
{
    UART_LOG_Start();
    //This line MUST be called after the hardware driver initialisation!
    EE_system_init();
	
    //Start SysTick
	//Must be done here, because otherwise the isr vector is not overwritten yet
    EE_systick_start(); 
    
    ActivateTask(Task_Display);
    ActivateTask(Task_Button_Pressed);
    ActivateTask(Task_Isr);
    ActivateTask(Task_LED);
    ActivateTask(Task_RGB);
    
    Sel_A_Write(0);
    Seg7_A_Write(0);
    Seg7_B_Write(0);
    Seg7_C_Write(0);
    Seg7_D_Write(0);
    Seg7_E_Write(0);
    Seg7_F_Write(0);
    Seg7_G_Write(0);
    //Sel_A_Write(1);
    //Seg7_A_Write(1);
    //Seg7_B_Write(1);
    //Seg7_C_Write(1);
    //Seg7_D_Write(1);
    //Seg7_E_Write(1);
    //Seg7_F_Write(1);
    //Seg7_G_Write(1);
    Sel_A_Write(1);
    Seg7_A_Write(0);
    Seg7_B_Write(0);
    Seg7_C_Write(0);
    Seg7_D_Write(0);
    Seg7_E_Write(0);
    Seg7_F_Write(0);
    Seg7_G_Write(0);
    //Seg7_A_Write(1);
    //Seg7_B_Write(1);
    //Seg7_C_Write(1);
    //Seg7_D_Write(1);
    
    PWM_Green_Start();
    PWM_Yellow_Start();
    PWM_Red_Start();
    
    RGB_PWM_Green_Start();
    RGB_PWM_Red_Start();
    RGB_PWM_Blue_Start();
    
    SetRelAlarm(Alarm_Red_LED,100,10);
    SetRelAlarm(Alarm_Yellow_LED,1100,10);
    SetRelAlarm(Alarm_Green_LED,1200,10);
    SetRelAlarm(Alarm_RGB,60,Alarm_RGB_INTERVAL_MS);
    SetRelAlarm(alrm_Tick1ms,1,1);
    
    UART_LOG_PutStringConst("Welcome message.\r\nWelcome to reaction game.\r\nReaction game round 1.\r\npress one of the two buttons to start...\r\n");
    TerminateTask();
}


TASK(Task_cyclic)
{
    SetRelAlarm(Alarm_1_100ms,100,100);
    TerminateTask();
}

/* [] END OF FILE */
