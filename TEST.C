/*
*********************************************************************************************************
*                                                uC/OS-II
*                                          The Real-Time Kernel
*
*                           (c) Copyright 1992-2002, Jean J. Labrosse, Weston, FL
*                                           All Rights Reserved
*
*                                    SECJ4423 - Lab 2 (Byte Squad)
*
*  Exercise Lab 2:
*  1. Create two tasks which print their own task number.
*  2. Initially make them equal task period and observe the outputs.
*  3. Vary the task period of lower priority task (in multiple of higher priority task period).
*  4. Observe the outputs and comment your observation.
*
*  HOW TO EXPERIMENT:
*  Change TASK2_PERIOD to observe different scheduling behaviour:
*    #define TASK2_PERIOD  1   --> Equal period   (Task1 : Task2 ratio ~ 1:1)
*    #define TASK2_PERIOD  2   --> 2x Task1 period (Task1 : Task2 ratio ~ 2:1)
*    #define TASK2_PERIOD  3   --> 3x Task1 period (Task1 : Task2 ratio ~ 3:1)
*    #define TASK2_PERIOD  5   --> 5x Task1 period (Task1 : Task2 ratio ~ 5:1)
*
*  Recompile and run after each change to observe the output difference.
*********************************************************************************************************
*/

#include "includes.h"

/*
*********************************************************************************************************
*                                               CONSTANTS
*********************************************************************************************************
*/

#define  TASK_STK_SIZE    512     /* Size of each task's stack (# of WORDs) */

/*
*  ======== EXPERIMENT: Change TASK2_PERIOD here ========
*  Set to 1 for equal period, 2/3/5 for varied period
*/
#define  TASK1_PERIOD     1       /* Task 1 (Higher Priority): delay 1 tick  */
#define  TASK2_PERIOD     1      /* Task 2 (Lower Priority) : delay 1 tick  */
                                  /* Change to 2, 3, or 5 to vary the period */

/*
*********************************************************************************************************
*                                               VARIABLES
*********************************************************************************************************
*/

OS_STK   Task1Stk[TASK_STK_SIZE];
OS_STK   Task2Stk[TASK_STK_SIZE];
OS_STK   TaskStartStk[TASK_STK_SIZE];

INT32U   Task1Count = 0;          /* Counts how many times Task 1 has executed */
INT32U   Task2Count = 0;          /* Counts how many times Task 2 has executed */

/*
*********************************************************************************************************
*                                           FUNCTION PROTOTYPES
*********************************************************************************************************
*/

void  Task1(void *pdata);
void  Task2(void *pdata);
void  TaskStart(void *pdata);
static void  TaskStartDispInit(void);
static void  TaskStartDisp(void);

/*
*********************************************************************************************************
*                                                MAIN
*********************************************************************************************************
*/

void  main (void)
{
    PC_DispClrScr(DISP_FGND_WHITE + DISP_BGND_BLACK);

    OSInit();                                               /* Initialize uC/OS-II                     */

    PC_DOSSaveReturn();                                     /* Save environment to return to DOS       */
    PC_VectSet(uCOS, OSCtxSw);                              /* Install uC/OS-II's context switch vector*/

    OSTaskCreate(TaskStart, (void *)0, &TaskStartStk[TASK_STK_SIZE - 1], 0);
    OSStart();                                              /* Start multitasking                      */
}

/*
*********************************************************************************************************
*                                              STARTUP TASK
*********************************************************************************************************
*/

void  TaskStart (void *pdata)
{
#if OS_CRITICAL_METHOD == 3
    OS_CPU_SR  cpu_sr;
#endif
    INT16S     key;

    pdata = pdata;

    TaskStartDispInit();                                    /* Initialize the display                  */

    OS_ENTER_CRITICAL();
    PC_VectSet(0x08, OSTickISR);                            /* Install uC/OS-II's clock tick ISR       */
    PC_SetTickRate(OS_TICKS_PER_SEC);                       /* Reprogram tick rate                     */
    OS_EXIT_CRITICAL();

    OSStatInit();                                           /* Initialize uC/OS-II's statistics        */

    /* Create Task 1 - Higher Priority (1) */
    OSTaskCreate(Task1, (void *)0, &Task1Stk[TASK_STK_SIZE - 1], 1);

    /* Create Task 2 - Lower Priority (2) */
    OSTaskCreate(Task2, (void *)0, &Task2Stk[TASK_STK_SIZE - 1], 2);

    for (;;) {
        TaskStartDisp();                                    /* Update display stats                    */

        if (PC_GetKey(&key) == TRUE) {                      /* Check for keypress                      */
            if (key == 0x1B) {                              /* ESC key = quit                          */
                PC_DOSReturn();
            }
        }

        OSCtxSwCtr = 0;
        OSTimeDlyHMSM(0, 0, 1, 0);                         /* Wait 1 second                           */
    }
}

/*
*********************************************************************************************************
*                                        INITIALIZE THE DISPLAY
*********************************************************************************************************
*/

static  void  TaskStartDispInit (void)
{
    PC_DispStr( 0,  0, "                         uC/OS-II, The Real-Time Kernel                         ", DISP_FGND_WHITE + DISP_BGND_RED + DISP_BLINK);
    PC_DispStr( 0,  1, "                       SECJ4423 Lab 2 - Byte Squad                              ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
    PC_DispStr( 0,  2, "                  Two Tasks: Priority Scheduling Observation                     ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
    PC_DispStr( 0,  3, "                                                                                 ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
    PC_DispStr( 0,  4, "  Task 1 (Priority 1) [HIGHER]: Period = 1 tick                                 ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);

#if   TASK2_PERIOD == 1
    PC_DispStr( 0,  5, "  Task 2 (Priority 2) [LOWER] : Period = 1 tick  (EQUAL to Task 1)              ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
#elif TASK2_PERIOD == 2
    PC_DispStr( 0,  5, "  Task 2 (Priority 2) [LOWER] : Period = 2 ticks (2x Task 1)                   ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
#elif TASK2_PERIOD == 3
    PC_DispStr( 0,  5, "  Task 2 (Priority 2) [LOWER] : Period = 3 ticks (3x Task 1)                   ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
#else
    PC_DispStr( 0,  5, "  Task 2 (Priority 2) [LOWER] : Period = 5 ticks (5x Task 1)                   ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
#endif

    PC_DispStr( 0,  6, "                                                                                 ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
    PC_DispStr( 0,  7, "  Task 1 Count:                                                                  ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
    PC_DispStr( 0,  8, "  Task 2 Count:                                                                  ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
    PC_DispStr( 0,  9, "                                                                                 ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
    PC_DispStr( 0, 10, "  --- Task Output Log ---                                                        ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
    PC_DispStr( 0, 11, "                                                                                 ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
    PC_DispStr( 0, 12, "                                                                                 ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
    PC_DispStr( 0, 13, "                                                                                 ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
    PC_DispStr( 0, 14, "                                                                                 ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
    PC_DispStr( 0, 15, "                                                                                 ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
    PC_DispStr( 0, 16, "                                                                                 ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
    PC_DispStr( 0, 17, "                                                                                 ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
    PC_DispStr( 0, 18, "                                                                                 ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
    PC_DispStr( 0, 19, "                                                                                 ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
    PC_DispStr( 0, 20, "                                                                                 ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
    PC_DispStr( 0, 21, "                                                                                 ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
    PC_DispStr( 0, 22, "#Tasks          :        CPU Usage:     %                                        ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
    PC_DispStr( 0, 23, "#Task switch/sec:                                                                ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
    PC_DispStr( 0, 24, "                            <-PRESS 'ESC' TO QUIT->                             ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY + DISP_BLINK);
}

/*
*********************************************************************************************************
*                                           UPDATE THE DISPLAY
*********************************************************************************************************
*/

static  void  TaskStartDisp (void)
{
    char   s[80];

    sprintf(s, "%5d", OSTaskCtr);
    PC_DispStr(18, 22, s, DISP_FGND_YELLOW + DISP_BGND_BLUE);

#if OS_TASK_STAT_EN > 0
    sprintf(s, "%3d", OSCPUUsage);
    PC_DispStr(36, 22, s, DISP_FGND_YELLOW + DISP_BGND_BLUE);
#endif

    sprintf(s, "%5d", OSCtxSwCtr);
    PC_DispStr(18, 23, s, DISP_FGND_YELLOW + DISP_BGND_BLUE);

    sprintf(s, "V%1d.%02d", OSVersion() / 100, OSVersion() % 100);
    PC_DispStr(75, 24, s, DISP_FGND_YELLOW + DISP_BGND_BLUE);

    /* Display live task execution counts */
    sprintf(s, "%10lu", Task1Count);
    PC_DispStr(18, 7, s, DISP_FGND_YELLOW + DISP_BGND_BLUE);

    sprintf(s, "%10lu", Task2Count);
    PC_DispStr(18, 8, s, DISP_FGND_YELLOW + DISP_BGND_BLUE);
}

/*
*********************************************************************************************************
*                                      TASK 1 - Higher Priority (1)
*
*  - Prints "Task 1 is running" on the LEFT side of screen
*  - Delays TASK1_PERIOD ticks (always 1 tick)
*  - Being higher priority, it preempts Task 2 every time it wakes up
*********************************************************************************************************
*/

void  Task1 (void *pdata)
{
    INT8U  row;

    pdata = pdata;
    row   = 11;

    for (;;) {
        Task1Count++;                                       /* Increment Task 1 execution counter      */

        /* Print Task 1 message on LEFT side of screen */
        PC_DispStr(2, row, ">>> Task 1 is running <<<", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);

        row++;
        if (row > 20) {
            row = 11;                                       /* Wrap back to top of log area            */
            /* Clear left column log area */
            PC_DispStr(2, 11, "                         ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
            PC_DispStr(2, 12, "                         ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
            PC_DispStr(2, 13, "                         ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
            PC_DispStr(2, 14, "                         ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
            PC_DispStr(2, 15, "                         ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
            PC_DispStr(2, 16, "                         ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
            PC_DispStr(2, 17, "                         ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
            PC_DispStr(2, 18, "                         ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
            PC_DispStr(2, 19, "                         ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
            PC_DispStr(2, 20, "                         ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
        }

        OSTimeDly(TASK1_PERIOD);                            /* Delay 1 tick then preempt Task 2        */
    }
}

/*
*********************************************************************************************************
*                                      TASK 2 - Lower Priority (2)
*
*  - Prints "Task 2 is running" on the RIGHT side of screen
*  - Delays TASK2_PERIOD ticks (change this to experiment)
*  - Only runs when Task 1 is sleeping (delayed)
*  - The higher TASK2_PERIOD is, the less often Task 2 gets to run
*********************************************************************************************************
*/

void  Task2 (void *pdata)
{
    INT8U  row;

    pdata = pdata;
    row   = 11;

    for (;;) {
        Task2Count++;                                       /* Increment Task 2 execution counter      */

        /* Print Task 2 message on RIGHT side of screen */
        PC_DispStr(35, row, ">>> Task 2 is running <<<", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);

        row++;
        if (row > 20) {
            row = 11;                                       /* Wrap back to top of log area            */
            /* Clear right column log area */
            PC_DispStr(35, 11, "                         ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
            PC_DispStr(35, 12, "                         ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
            PC_DispStr(35, 13, "                         ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
            PC_DispStr(35, 14, "                         ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
            PC_DispStr(35, 15, "                         ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
            PC_DispStr(35, 16, "                         ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
            PC_DispStr(35, 17, "                         ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
            PC_DispStr(35, 18, "                         ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
            PC_DispStr(35, 19, "                         ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
            PC_DispStr(35, 20, "                         ", DISP_FGND_BLACK + DISP_BGND_LIGHT_GRAY);
        }

        OSTimeDly(TASK2_PERIOD);                            /* Delay TASK2_PERIOD ticks                */
    }
}