/*****************************************************************************
*  Copyright (c) 1997  : NDS - News Digital Systems	Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems	Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form, or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Interactive Demo
*  Task/Module Name    :    HDI CORE 2.0i
*  File Name           :	hdikeybd.h
*  Author              :    Bernard Wozny
*  Originated          :	November 1997
*
*  Description         :	Header file for driver specific keyboard
*                      :	interaction for the IRD
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.1  $$Author:   BERRYW  $$Date:   Jan 23 2002 11:47:36  $
*
******************************************************************************/


#ifndef _HDIKEYBD_H
#define _HDIKEYBD_H

/*
	Note the following will be designed to handle keyboard input. 
		1) initialy the RS-232 port will be used for demo purposes
		   and to develop the basic engine.
		2) full implementation will require use of micro-controller
*/


/* definitions for ascii remote mappings */
#define HDI_KEYBOARD_TV_KEY				0x88  /* F9  */
#define HDI_KEYBOARD_STANDBY_KEY		0x89  /* F12 */

#define HDI_KEYBOARD_UP_KEY				0x80  /* cursors */
#define HDI_KEYBOARD_DOWN_KEY			0x81  
#define HDI_KEYBOARD_LEFT_KEY			0x83  
#define HDI_KEYBOARD_RIGHT_KEY			0x82  
#define HDI_KEYBOARD_SELECT_KEY			0x0D  /* carrige return */

#define HDI_KEYBOARD_CANCEL_KEY			0x1B /* ESC */
#define HDI_KEYBOARD_GUIDE_KEY			0x90  /* F1 */
#define HDI_KEYBOARD_MENU_KEY			0x91  /* F2 */
#define HDI_KEYBOARD_INFO_KEY			0x92  /* F3 */
#define HDI_KEYBOARD_MOSAIC_KEY			0x93  /* F4 */
#define HDI_KEYBOARD_MUTE_KEY			0x07  /* CTRL-G*/
#define HDI_KEYBOARD_CHANNEL_UP_KEY		0x94  /* page up */
#define HDI_KEYBOARD_CHANNEL_DN_KEY		0x95  /* page down */
#define HDI_KEYBOARD_VOLUME_UP_KEY		0x96  /* home */
#define HDI_KEYBOARD_VOLUME_DN_KEY		0x97  /* end */

#define HDI_KEYBOARD_RED				0x84  /* F5 */
#define HDI_KEYBOARD_GREEN				0x85  /* F6 */
#define HDI_KEYBOARD_YELLOW				0x86  /* F7 */
#define HDI_KEYBOARD_BLUE				0x87  /* F8 */


#endif /* _HDIKEYBD_H */
