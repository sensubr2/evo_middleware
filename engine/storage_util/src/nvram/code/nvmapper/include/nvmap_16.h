/******************************************************************************
*			Copyright (c) 2006		 : NDS - News Digital Systems					*
*																			  *
*			 P R O P R I E T A R Y		 C O N F I D E N T I A L			  *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd. 	  *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*																			  *
*  Project Name 	   	:  AppEngine 										  *
*  Task/Module Name	:  NVRAM Module										  *
*  File Name		   	:  Nvmap_16.h											  *
*  Author			   	:  SHIV KEDIA  									  *
*  Originated		  	:													  *
*																			  *
*  Description		   	:  Snapshot of NVRAM structure's with 				  *	
*							Nvram format version 16.	  						  *
*					   													      *
*																			  *
******************************************************************************/

#ifndef _NVMAP_16_H_
#define _NVMAP_16_H_

/* Format version header file Includes */
#include "nvmap_15.h"


/******** NVRAM structure size defines for version 16.0**************************************/

#define EPGE_MAX_SW_VERSION_SIZE_16							(12)
#define EPGE_NV_MAX_SERVER_ADDRESS_LENGTH_16				(255)
#define EPGE_NV_MAX_PORT_NUM_LENGTH_16						(6)

#define NVRAM_CARD_SLOT_PPVDATA_SZ_16						((NVRAM_BYTE) \
																+(NVRAM_LONG*2) \
										   		       			+(NVRAM_BYTE*3))

#define NVRAM_BOX_INFO_SZ_16								((NVRAM_BYTE) \
														+ (NVRAM_BYTE * EPGE_MAX_SW_VERSION_SIZE_16) \
														+ (NVRAM_BYTE * EPGE_MAX_SW_VERSION_SIZE_16) \
														+ (NVRAM_BYTE) \
														+ (NVRAM_BYTE) \
														+ (NVRAM_LONG))


#define NVRAM_USER_MONITORING_SZ_16                         ((NVRAM_BYTE) \
                                                         +(NVRAM_BYTE) \
                                                         +(NVRAM_SHORT) \
                                                         +(NVRAM_SHORT))

#define NVRAM_OCT_SERVER_INFO_SZ_16                     ((NVRAM_BYTE) \
                                                        + (NVRAM_BYTE * EPGE_NV_MAX_SERVER_ADDRESS_LENGTH_16) \
                                                        + (NVRAM_BYTE * EPGE_NV_MAX_PORT_NUM_LENGTH_16) \
                                                        + (NVRAM_BYTE * 2))


/***************************** NVRAM Structures used ****************************/
typedef struct
    _NVRAM_CARD_SLOT_PPVDATA_16
    {
        UBYTE       _inuse_and_checksum ;
        ULONG       purchase_date;
        ULONG       expiration_date;
        UBYTE        viewed_flag;
        UBYTE       reported_flag;
        UBYTE       card_slot_ref;
    } NVRAM_CARD_SLOT_PPVDATA_16;

typedef struct
	_NVRAM_BOX_INFO_16
	{
		UBYTE		_inuse_and_checksum;
			/* current box software version */
		UBYTE		sw_version[EPGE_MAX_SW_VERSION_SIZE_16];
			/* previous box software version */
		UBYTE		previous_sw_version[EPGE_MAX_SW_VERSION_SIZE_16];
			/* previous box format version */
		UBYTE		previous_format_version;
			/* previous box update version */
		UBYTE		previous_update_version;
		ULONG		diagnostic;
	} NVRAM_BOX_INFO_16;

/* Below Structure can be used to store/retrive the UserMonitoring information*/
typedef struct
	_NVRAM_USER_MONITORING_DATA_16
	{
		UBYTE   _inuse_and_checksum ;     /* inuse&checksum byte can be used to verify the data integrity*/
		UBYTE   user_monitoring_state;    /* This status refers the value of enum USER_MONITORING_STATE*/  
		USHORT  time_duration;            /* Elapsed Time duration refers that how long a user on same service*/   
		USHORT  last_tuned_scrambled_ch ; /* last tuned broadcaster network scrambled channel */
	}NVRAM_USER_MONITORING_DATA_16;

typedef struct
	_NVRAM_OCT_SERVER_INFO_16
    {
        UBYTE _inuse_and_checksum;
        UBYTE server_address[EPGE_NV_MAX_SERVER_ADDRESS_LENGTH_16]; /* The server address, URL/IP */
        UBYTE port_number[EPGE_NV_MAX_PORT_NUM_LENGTH_16]; 
        UBYTE reserved_for_future[2];  /* Reserverd for retries and timeout */
    } NVRAM_OCT_SERVER_INFO_16;

#endif  /* _NVMAP_16_H_ */

