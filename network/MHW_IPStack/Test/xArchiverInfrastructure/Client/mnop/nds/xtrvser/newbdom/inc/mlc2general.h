/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name			:  MLC2
*  Task/Module Name		:
*  File Name			:  mlc2general.h
*  Author				:  
*  Originated			:  
*
*  DESCRIPTION			: stuff used internally by the MLC
******************************************************************************/
#ifndef MLC2_GENERAL_H
#define MLC2_GENERAL_H

/*******************       INCLUDES       ************************/
#include "mlc2types.h"
#include "string.h"


/*
** memory related
*/

#define MAX_TAG_SIZE 20 /* size of tags used to identify memory allocation*/
#define MAX_MH 5		/* number of memory handlers that can exist simultaneously */

/*
** module related
*/
#define MAX_MODULES 50 /* number of modules that can exist simultaneously */

#define MAX_CLIENTS_PER_MODULE 3
#define MAX_VERSIONS_PER_CLIENT 3
#define MAX_MODULE_REQUESTS MAX_CLIENTS_PER_MODULE

/* 
** soruce related
*/
#define MAX_SOURCES 4 /* Number of different sources open simultaniously */

/* 
** DEM constants 
*/
#define MAX_DEM_MODULE_NAME_LEN 16	/* Max length of any module which will appear in the DEM */
#define MAX_DEM_LISTENERS 50		/* Max number of listeners on a single DEM */
#define DEM_RECOVERY_COOLING_TIME_IN_MILLI 5000 /* Time to wait for DEM recovery */


/* 
** TX related
*/
#define MAX_TRANSACTIONS 10		
#define MAX_MODULES_PER_TX 20	/* Number of different modules in one Tx */

/* 
** context constants 
*/

/* the number of context that can be opened on the same source*/
#define MAX_CONTEXTS_PER_SOURCE 3

/* 
** alarm constants 
*/

/* the maximum number of simultanious mlc alarms */
#define MAX_ALARMS	1

/* The frequency (resolution) in milliseconds of the alarm mechanism */
#define ALARM_WAKE_UP_FREQ_IN_MILLI 500

#endif  /* MLC2_GENERAL_H */
