/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Headers for the server (shared by the STB)

\*****************************************************************************/

#ifndef _XDEBUG_SERVER_H_
#define _XDEBUG_SERVER_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */

#ifdef __cplusplus
extern          "C" {
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* Message Types */
/* Initiated by the STB */
#define AUTH_MSG (1u)
#define IDENTIFICATION_MSG (2u)
#define OPERATION_MSG (3u)
#define AT_YOUR_SERVICE_MSG (4u)
#define END_OPERATION_MSG (5u)

/* Initiated by the server */
#define GET_FILE_INFO_MSG (0x10u)
#define GET_FILE_MSG (0x11u)
#define DELETE_FILE_MSG (0x12u)
#define NO_FURTHER_REQUESTS_MSG (0x13)

/* And their responses... */
#define FILE_INFO_MSG (0x20u)
#define FILE_MSG (0x21u)

#define GET_FILE_INFO_LEN (DRIVE_STR_LEN+DIR_STR_LEN+FILE_STR_LEN)
#define GET_FILE_LEN (DRIVE_STR_LEN+DIR_STR_LEN+FILE_STR_LEN)

#define FILE_INFO_LEN (DRIVE_STR_LEN+DIR_STR_LEN+FILE_STR_LEN+12)

/* Special cases */

#define ACK_MSG (0xF0u) /* Three lined equals in DOS */
#define DENIED_MSG (0xF1u) /* Plus/Minus in DOS */
#define END_OF_SESSION (0xFFu)

/* Not implemented */
#define AUTH_LEN 0

/* Structs for storing messages */
typedef struct _IDENTIFICATION {
		unsigned long   id;
		unsigned char   ip[16];
	} IDENTIFICATION;

/* 4 bytes ID, 16 bytes IP */
#define	IDENTIFICATION_LEN 20


#define OPERATION_STR_LEN 255
	typedef struct _OPERATION {
		unsigned long   operation;
		unsigned long   param;
		char            str[OPERATION_STR_LEN];
	} OPERATION;

	/* 4 bytes operation, 4 bytes param, OPERATION_STR_LEN bytes str */
#define OPERATION_LEN (8+OPERATION_STR_LEN)	

#define DRIVE_STR_LEN 3
#define DIR_STR_LEN 15			 /* \8.3\ */
#define FILE_STR_LEN 13			 /* 8.3 */
	typedef struct _FILE_INFO {
		char            drive[DRIVE_STR_LEN];
		char            dir[DIR_STR_LEN];
		char            filename[FILE_STR_LEN];
		unsigned long   hi_size;
		unsigned long   low_size;
		int             exists;
	} FILE_INFO;
#define GET_FILE_

/* Messages that receive no parameters */
#define ACK_LEN 0
#define AT_YOUR_SERVICE_LEN 0
#define NO_FURTHER_REQUESTS_LEN 0 
#define END_OPERATION_LEN 0
#define END_SESSION_LEN 0

/* Types of operations */
#define ASSERT_OPERATION (1u)
#define EPG_OPERATION (2u)
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


#ifdef __cplusplus
}
#endif
#endif /*_XDEBUG_SERVER_H_*/
