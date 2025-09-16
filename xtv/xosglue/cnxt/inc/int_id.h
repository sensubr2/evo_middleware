/******************************************************************************/
/*                   CONEXANT PROPRIETARY AND CONFIDENTIAL                    */
/*                        SOFTWARE FILE/MODULE HEADER                         */
/*                    Copyright Conexant Systems Inc. 2004                    */
/*                                 Austin, TX                                 */
/*                            All Rights Reserved                             */
/******************************************************************************/
/*
 * Filename:        int_id.h
 *
 *
 * Description:     Interrupt Identifier definitions and associated macros.
 *
 *
 * Author:          Dave Wilson
 *
 ******************************************************************************/
/* $Id: int_id.h,v 1.8, 2005-08-09 18:57:07Z, Bobby Bradford$
 ******************************************************************************/

#ifndef _INT_ID_H_
#define _INT_ID_H_

/**********************************************************************/
/* Use this macro to generate the dwIntID parameter to any of the     */
/* KAL interrupt service functions. Parameter x is either 0 or 1 and  */
/* indicates the PIC in use, parameter y is the bit number associated */
/* with the requested interrupt.                                      */
/**********************************************************************/
#define CALC_INT_ID(x, y) ((x << 16) | (y))
#define PIC_FROM_INT_ID(x) (x >> 16)
#define INT_FROM_INT_ID(x) (x & 0xFF)

#define PIC_0            0x00
#define PIC_1            0x01
#define PIC_TIMERS       0x02
#define PIC_GPIO         0x03

/************************/
/* Useful Interrupt IDs */
/************************/

/* First interrupt status register */

#define INT_UART0         CALC_INT_ID(ITC_UART0_PIC,       ITC_UART0_POS)
#define INT_UART1         CALC_INT_ID(ITC_UART1_PIC,       ITC_UART1_POS)
#define INT_UART2         CALC_INT_ID(ITC_UART2_PIC,       ITC_UART2_POS)
#define INT_SMARTCARD0    CALC_INT_ID(ITC_SMARTCARD0_PIC,  ITC_SMARTCARD0_POS)
#define INT_SMARTCARD1    CALC_INT_ID(ITC_SMARTCARD1_PIC,  ITC_SMARTCARD1_POS)
#define INT_SMARTCARD2    CALC_INT_ID(ITC_SMARTCARD2_PIC,  ITC_SMARTCARD2_POS)
#define INT_I2C0          CALC_INT_ID(ITC_I2C0_PIC,        ITC_I2C0_POS)
#define INT_I2C1          CALC_INT_ID(ITC_I2C1_PIC,        ITC_I2C1_POS)
#define INT_SYNCSERIAL    CALC_INT_ID(ITC_SYNCSERIAL_PIC,  ITC_SYNCSERIAL_POS)
#define INT_IR0           CALC_INT_ID(ITC_IR0_PIC,         ITC_IR0_POS)
#define INT_IR1           CALC_INT_ID(ITC_IR1_PIC,         ITC_IR1_POS)
#define INT_PULSETIMER0   CALC_INT_ID(ITC_PULSETIMER0_PIC, ITC_PULSETIMER0_POS)
#define INT_PULSETIMER1   CALC_INT_ID(ITC_PULSETIMER1_PIC, ITC_PULSETIMER1_POS)
#define INT_USB           CALC_INT_ID(ITC_USB_PIC,         ITC_USB_POS)
#define INT_GPIO          CALC_INT_ID(ITC_GPIO_PIC,        ITC_GPIO_POS)
#define INT_PWM           CALC_INT_ID(ITC_PWM_PIC,         ITC_PWM_POS)
#define INT_HSUART0       CALC_INT_ID(ITC_HSUART0_PIC,     ITC_HSUART0_POS)

#if !(ISTRINITYREVA)
#define INT_I2C2          CALC_INT_ID(ITC_I2C2_PIC,        ITC_I2C2_POS)
#endif

/* Second interrupt status register */

#define INT_DBGCOMMTX     CALC_INT_ID(ITC_DBGCOMMTX_PIC,   ITC_DBGCOMMTX_POS)
#define INT_DBGCOMMRX     CALC_INT_ID(ITC_DBGCOMMRX_PIC,   ITC_DBGCOMMRX_POS)
#define INT_CRYPTO        CALC_INT_ID(ITC_CRYPTO_PIC,      ITC_CRYPTO_POS)
#define INT_ATAPI         CALC_INT_ID(ITC_ATAPI_PIC,       ITC_ATAPI_POS)
#define INT_DMA           CALC_INT_ID(ITC_DMA_PIC,         ITC_DMA_POS)
#define INT_PCI           CALC_INT_ID(ITC_PCI_PIC,         ITC_PCI_POS)
#define INT_DVT           CALC_INT_ID(ITC_DVT_PIC,         ITC_DVT_POS)
#define INT_TIMERS        CALC_INT_ID(ITC_TIMER_PIC,       ITC_TIMER_POS)
#define INT_AFE           CALC_INT_ID(ITC_AFE_PIC,         ITC_AFE_POS)
#define INT_DAA           CALC_INT_ID(ITC_DAA_PIC,         ITC_DAA_POS)
#define INT_SATA          CALC_INT_ID(ITC_SATA_PIC,        ITC_SATA_POS)
#define INT_MCX           CALC_INT_ID(ITC_MCX_PIC,         ITC_MCX_POS)
#define INT_IMP           CALC_INT_ID(ITC_IMP_PIC,         ITC_IMP_POS)
#define INT_HDCP          CALC_INT_ID(ITC_HDCP_PIC,        ITC_HDCP_POS)
#define INT_TSS           CALC_INT_ID(ITC_TSS_PIC,         ITC_TSS_POS)
#define INT_GXA           CALC_INT_ID(ITC_GXA_PIC,         ITC_GXA_POS)
#define INT_DEINT         CALC_INT_ID(ITC_DEINT_PIC,       ITC_DEINT_POS)
#define INT_DRM0          CALC_INT_ID(ITC_DRM0_PIC,        ITC_DRM0_POS)
#define INT_DRM1          CALC_INT_ID(ITC_DRM1_PIC,        ITC_DRM1_POS)
#define INT_SSP           CALC_INT_ID(ITC_SSP_PIC,         ITC_SSP_POS)
#define INT_ICAM0         CALC_INT_ID(ITC_ICAM0_PIC,       ITC_ICAM0_POS)
#define INT_ICAM1         CALC_INT_ID(ITC_ICAM1_PIC,       ITC_ICAM1_POS)
#define INT_TSP0          CALC_INT_ID(ITC_TSP0_PIC,        ITC_TSP0_POS)
#define INT_TSP1          CALC_INT_ID(ITC_TSP1_PIC,        ITC_TSP1_POS)
#define INT_TSP2          CALC_INT_ID(ITC_TSP2_PIC,        ITC_TSP2_POS)
#define INT_AMP           CALC_INT_ID(ITC_AMP_PIC,         ITC_AMP_POS)
#define INT_APP           CALC_INT_ID(ITC_APP_PIC,         ITC_APP_POS)
#define INT_PVC           CALC_INT_ID(ITC_PVC_PIC,         ITC_PVC_POS)

/***************************/
/* Timer interrupt sources */
/***************************/
#define INT_SYSTIMER      CALC_INT_ID(PIC_TIMERS, SYS_TIMER)
#define INT_WATCHDOG      CALC_INT_ID(PIC_TIMERS, WATCHDOG_TIMER)
#define INT_TICKTIMER     CALC_INT_ID(PIC_TIMERS, 2)
#define INT_RTC           CALC_INT_ID(PIC_TIMERS, TIMER_RTC)
#define INT_TIMER0        CALC_INT_ID(PIC_TIMERS, 0)
#define INT_TIMER1        CALC_INT_ID(PIC_TIMERS, 1)
#define INT_TIMER2        CALC_INT_ID(PIC_TIMERS, 2)
#define INT_TIMER3        CALC_INT_ID(PIC_TIMERS, 3)
#define INT_TIMER4        CALC_INT_ID(PIC_TIMERS, 4)
#define INT_TIMER5        CALC_INT_ID(PIC_TIMERS, 5)
#define INT_TIMER6        CALC_INT_ID(PIC_TIMERS, 6)
#define INT_TIMER7        CALC_INT_ID(PIC_TIMERS, 7)
#define INT_TIMER8        CALC_INT_ID(PIC_TIMERS, 8)
#define INT_TIMER9        CALC_INT_ID(PIC_TIMERS, 9)
#define INT_TIMER10       CALC_INT_ID(PIC_TIMERS, 10)
#define INT_TIMER11       CALC_INT_ID(PIC_TIMERS, 11)
#define INT_TIMER12       CALC_INT_ID(PIC_TIMERS, 12)
#define INT_TIMER13       CALC_INT_ID(PIC_TIMERS, 13)
#define INT_TIMER14       CALC_INT_ID(PIC_TIMERS, 14)
#define INT_TIMER15       CALC_INT_ID(PIC_TIMERS, 15)

/**************************/
/* GPIO interrupt sources */
/**************************/
#define INT_GPIO_PIN(x)   CALC_INT_ID(PIC_GPIO, (x))

#endif /* INT_ID_H_ */

/*******************************************************************************
 * Modifications:
 * $Log: 
 *  9    mpeg      1.8         8/9/2005 1:57:07 PM    Bobby Bradford  Add 
 *        definitions for HSUART0 interrupts.
 *  8    mpeg      1.7         6/30/2005 11:31:17 AM  Dave Wilson     CR(s) 
 *        14840 : Added definitions related to the 3rd IIC interface on Trinity
 *         rev B.
 *  7    mpeg      1.6         5/31/2005 6:31:52 PM   Adrian Kwong    CR(s) 
 *        14463 : Added Serial ATA references for rev B support.
 *  6    mpeg      1.5         8/9/2004 1:03:20 PM    Joe Kroesche    CR(s) 
 *        9869 : change referenced macro name from RTC_TIMER to TIMER_RTC to 
 *        match the
 *        way it was used everywhere else in the code
 *  5    mpeg      1.4         6/23/2004 8:49:28 AM   Ganesh Banghar  CR(s) 
 *        9139 : removed old definitions INT_PAW1,2,3 used in demux driver and 
 *        mapped to new definitions INT_TSP0-2 hence removed temp definitions 
 *        from this file for INT_PAW1,2,3.
 *  4    mpeg      1.3         6/15/2004 5:50:43 PM   Billy Jackman   CR(s) 
 *        9284 : Proper interrupt specification for Trinity.  Parameterize to 
 *        construct GPIO interrupt ID instead of listing them all.
 *  3    mpeg      1.2         4/9/2004 4:45:33 PM    Dave Wilson     CR(s) 
 *        8821 : Updated with the lateset set of values used in emulation.
 *  2    mpeg      1.1         4/7/2004 4:51:06 PM    Joe Kroesche    CR(s) 
 *        8697 : updated with changes needed for trinity
 *  1    mpeg      1.0         3/29/2004 9:07:05 PM   Joe Kroesche    CR(s) 
 *        8697 : header containing macros for interrupt identification and 
 *        processing
 * $
 *
 ******************************************************************************/

