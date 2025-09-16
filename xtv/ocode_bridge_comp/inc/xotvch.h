/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV OtvNatChan
	Module:
	File:			XOtvCh.h
	Author:
	Date:			04/05/2000

	Description:	O-code - Native code Channel Definitions
	History:

	CALLBACK mode for O-code functions call is not implemented
****************************************************************************/

#ifndef XOTVCH_H_
#define XOTVCH_H_

#define DRIVER_NAME "OtvNatChan"


/* O-code modes */
#define FORGET		0
#define WAIT		1
/*#define CALLBACK	2 */

/* error codes */
#define NO_FUNC_ERROR -1

/* OpenTV O_Printf doesn't work on NEC, so we use dsi_be */
/* Avidan's change - NEC does support O_Printf
#ifdef __ghs__
#define o_printf MyPrintf
extern int MyPrintf (const char *format, ...);
#endif Avidan's change!*/ /*__ghs__ */

typedef struct
{
	void* pSemaphore;		/* pointer to semaphore, which calling thread waits */
	int   Res;				/* return value of O-code function */
} InterThreadMessage;

typedef union
{
	void*			pArgument;
	long			ResultCode;
} FirstElement;

typedef struct ChannelMessage
{
 	FirstElement	    Element_1;
	InterThreadMessage* pMessage;
} ChannelMessage;

#define XOTVCH_STATUS unsigned long

#endif /*XOTVCH_H_*/
