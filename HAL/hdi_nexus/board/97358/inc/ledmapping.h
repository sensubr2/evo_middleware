/***u************************************************************
**
** Broadcom Corp. Confidential
** Copyright @ 1998-2005 Broadcom Corp. All Rights Reserved.
**
** THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED 
** SOFTWARE LICENSE AGREEMENT BETWEEN THE USER AND BROADCOM. 
** YOU HAVE NO RIGHT TO USE OR EXPLOIT THIS MATERIAL EXCEPT 
** SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
**
** File:        ledmapping.h
** Description: mapping of LEDs
**              used by NDS Hardware Driver Interface - User I/O
**
** REVISION:
**
** $Log: $
**
****************************************************************/

#ifndef _LEDMAPPING_H
#define _LEDMAPPING_H

/***********************************************************************/
/* Constants                                                           */
/***********************************************************************/
#define LED_STATUS1         0x00
#define LED_STATUS2         0x01
#define LED_STATUS3         0x02
#define LED_STATUS4         0x03

#define B_COMMAND_LED       LED_STATUS2
#define B_STANDBY_LED       LED_STATUS1

#define B_MAIL_LED          LED_STATUS3
#define B_ALARM_LED         LED_STATUS4

#define B_FORMAT_480I_LED   LED_STATUS3
#define B_FORMAT_480P_LED   LED_STATUS4
#define B_FORMAT_720P_LED   LED_STATUS3
#define B_FORMAT_1080I_LED  LED_STATUS4

#endif /* _LEDMAPPING_H */

