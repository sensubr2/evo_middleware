/*****************************************************************************
*  Copyright (c) 2002  : NDS - News Digital Systems
*  
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*  
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  
*  Project Name        : XTV Harmonizer
*  Task/Module Name    : 
*  File Name           : Harm_Des_Defines.h
*  Author              : Shlomi Waksman
*  Originated          : 8/21/02
*  
*  Description         : 
*                      : 
*                      : 
*  
******************************************************************************
*  
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  Revision: 1 $$Author: SWaksman $$Date: 8/21/02 12:30:52 PM $
*  
******************************************************************************/

/*****************************************************************************
*                                     VSS                                    *
******************************************************************************
*$Archive: /XTVHarmonizer/ $Author: SWaksman
*$Date: 8/21/02 12:30:52 PM $Modtime:
*$Revision: 1 $Workfile:
*$History:  $ 	File history, VSS format
*/

/******************** TYPE DEFINITIONS ****************************************/

/* Message parser - app_id definition */
#define DES_PARSER_ID			150
/* Des paeser - add1 definitions */
#define	DES_ACTIVATE_MESSAGE	1	/* First time message, includes base key as first 4 bytes of the message data.*/
#define	SET_READ_KEY_MESSAGE	2	/* Includes read key as first 8 bytes of the message data.*/
#define	SET_WRITE_KEY_MESSAGE	3	/* Includes write key as first 8 bytes of the message data.*/
#define	SET_AES_READ_KEY_MESSAGE	4	/* Includes read key as first add2 bytes of the message data.*/
#define	SET_AES_WRITE_KEY_MESSAGE	5	/* Includes write key as first add2 bytes of the message data.*/

#define NUM_OF_TABLE_KEYS		12
#define SECONDARY_KEY_SIZE		12

const unsigned char SecondaryKeyTable[NUM_OF_TABLE_KEYS][SECONDARY_KEY_SIZE] = 
{
	/* Base Key */		   /* read/write key */
	0x01,0x02,0x03,0x04   ,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,   
	0x01,0x02,0x03,0x04   ,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,	 
	0x01,0x02,0x03,0x04   ,0x01,0x02,0x04,0x08,0x10,0x20,0x40,0x80,   
	0xff,0xff,0xff,0xff   ,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,   
	0xff,0xff,0xff,0xff   ,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,   
	0xff,0xff,0xff,0xff   ,0x01,0x02,0x04,0x08,0x10,0x20,0x40,0x80,   
	0x01,0x02,0x04,0x08   ,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,   
	0x01,0x02,0x04,0x08   ,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,  
	0x01,0x02,0x04,0x08   ,0x01,0x02,0x04,0x08,0x10,0x20,0x40,0x80,   
	0x10,0x20,0x40,0x80   ,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,   
	0x10,0x20,0x40,0x80   ,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,   
	0x10,0x20,0x40,0x80   ,0x01,0x02,0x04,0x08,0x10,0x20,0x40,0x80  
};


/******************** LOCAL FUNCTION PROTOTYPES *******************************/

/******************** MODULE-LEVEL DATA ***************************************/

/******************** GLOBAL FUNCTIONS ****************************************/



