/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  	This file is the communication module header.

 	Created by Shlomi Rosenberg Oct 2003
  ===========================================================================
  VSS file:    $Workfile: harmonizer.h $    $Revision: 1 $
  VSS last change:    $Author: Ysabban $    $Date: 6/21/05 10:06a $    $Modtime: 6/08/05 1:29p $

\*****************************************************************************/
#ifndef _HARMONIZER_H_
#define _HARMONIZER_H_

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */


// Delted by Yoram 12 - Jul - 06 #include "xcom.h"


/*****************************************************************************\
  \Entry point function prototype
\*****************************************************************************/

/*===========================================================================*/
XSTATUS HARMONIZER_Init(int mode);
XSTATUS  XtvfsInit( int initFlags );/*Tomer this for the flash drivers problem we remove the 
									static define in harmonizer.c file and add it to here*/
void Dump_Flash(char* fileName);

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* Modes for initializing the harmonizer with (should be masked in e Mode parameter)
*/
#define HARM_INIT_FLAG_NO_MDI_DEBUG       0x0001  /* Use metadata nondebug */
#define HARM_INIT_FLAG_PRINT10_NONE       0x0002  /* setNDS_OS_Print10DebugLevel to not print any params */
#define HARM_INIT_FLAG_PRINT10_FIRST      0x0004  /* setNDS_OS_Print10DebugLevel to print only the message first param */
#define HARM_INIT_FLAG_FS_RETURN_API      0x0008  /* setIsSendLogToolAPIPlusParams to send the LogTool fs API called.*/
#define HARM_INIT_FLAG_NO_MDI_INIT        0x0010  /* Do not initialize the Metadata */
#define HARM_INIT_FLAG_NO_XTVFS_INIT      0x0020  /* Do not initialize the XTVFS */
#define HARM_INIT_FLAG_NO_CA_INIT         0x0040  /* Do not initialize the CA system */


/* Harmonizer message add_id's
*/
#define HARM_MSG_FS_TESTS 			1
#define HARM_MSG_RASP_TESTS			2
#define HARM_MSG_FILETRANSFER		4
#define HARM_MSG_PLAYREC_TESTS		5
#define HARM_MSG_PRA_TESTS			(6)
#define HARM_MSG_XANALYZER_TESTS	10
#define HARM_MSG_FSLOW_TESTS		50
#define HARM_MSG_DB_TESTS			100
#define HARM_MSG_DES_TESTS			150
#define HARM_MSG_GENERIC			1000
#define HARM_MSG_EXCEPTION          9999  /* A special message ro the Target. */

/* Harmonizer message structure
*/
#define HARM_MSG_DATA_LEN       256U
typedef struct
{ 
	XULONG app_id;
	XULONG length;
	XULONG add1;
	XULONG add2;
	XULONG counter;
	XUCHAR data[HARM_MSG_DATA_LEN];
} HARM_MSG;


// NEW SS
#define XH_SS_TYPE_DES  0x00
#define	XH_SS_TYPE_ECB  0x01
#define	XH_SS_TYPE_AES  0x02

/* Harmonizer task definitions
*/
/* #define HARM_TASK_STACK_SIZE    0x6000  *//* 24K stack size - Peter(G4) */
#ifdef LLT_VGV_DRM       /* REVISIT  to analyse for the usecase requirement */
#define HARM_TASK_STACK_SIZE    0xF400  /* 16K stack size - Omer 2/6/05(G4) */
#else
#define HARM_TASK_STACK_SIZE    0x4000
#endif
#define HARM_TASK_QUEUE_SIZE    0x64U



#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif
