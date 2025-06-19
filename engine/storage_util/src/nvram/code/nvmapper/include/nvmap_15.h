/******************************************************************************
*			Copyright (c) 2006		 : NDS - News Digital Systems			  *
*																			  *
*			 P R O P R I E T A R Y		 C O N F I D E N T I A L			  *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd. 	  *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*																			  *
*  Project Name 	   :  AppEngine 										  *
*  Task/Module Name    :  NVRAM Module										  *
*  File Name		   :  Nvmap_15.h											  *
*  Author			   :  SHIV KEDIA  									  *
*  Originated		   :													  *
*																			  *
*  Description		   :  Snapshot of NVRAM structure's with 				  *	
*							Nvram format version 15.	  						  *
*					   													      *
*																			  *
******************************************************************************/

#ifndef _NVMAP_15_H_
#define _NVMAP_15_H_

/* Format version header file Includes */
#include "nvmap_14.h"

#define MAX_EXTRA_DATA_NVRAM_BOOKED_PROGRAM_15  (8)

/******** NVRAM structure size defines for version 15.0**************************************/

#define NVRAM_BOOKED_PROGRAM_SZ_15                         ((NVRAM_BYTE)                     \
                                                            + (NVRAM_SHORT)               \
                                                            + (NVRAM_DVB_EVENT_REF_SZ*1)       \
                                                            + (NVRAM_BYTE*MAX_EXTRA_DATA_NVRAM_BOOKED_PROGRAM_15)   \
                                                            + (NVRAM_SHORT)                 \
                                                            + (NVRAM_BYTE*CLIENT_MAX_EVENT_NAME_SIZE_8)   \
                                                            + (NVRAM_BYTE*2)                \
                                                            + (NVRAM_SHORT*2)               \
                                                            + (NVRAM_LONG)                \
                                                            + (NVRAM_SHORT)               \
                                                            + (NVRAM_BYTE*2)                \
                                                            + (NVRAM_LONG)                \
                                                            + (NVRAM_SHORT)               \

#define NVRAM_DU_DIAGNOSTICS_SZ_15                          ((NVRAM_BYTE)  \
                                                             +(NVRAM_LONG)\
                                                             +(NVRAM_BYTE*2)\
                                                             +(NVRAM_LONG*2)\
                                                             +(NVRAM_BYTE)\
                                                             +(NVRAM_SHORT*3))\


/***************************** NVRAM Structures used ****************************/

typedef struct
	_NVRAM_BOOKED_PROGRAM_15
	{
		UBYTE		  _inuse_and_checksum;
			/* in use bit used as read/write semaphore, checksum for error detection */
		USHORT		  booking_status;
			/* Determines whether the reminder has been accepted */
		DVB_EVENT_REF event_ref;
			/*  extra data */
		UBYTE 		 extra_data[MAX_EXTRA_DATA_NVRAM_BOOKED_PROGRAM_15];
			/* NVOD reference event */
		USHORT		  pseudo_ch;
			/* pseudo ch from where this prog was booked. Could be a fav chan as well */
		UBYTE		  event_name[CLIENT_MAX_EVENT_NAME_SIZE_8];
			/* To store the event name */
		UBYTE		  content;
			/* To SI content values and flags */
		UBYTE		  rating;
			/* To store SI Parental rating values */
		USHORT		  booking_flags;
			/* To store the booking type Ex: Reminder/Auto tune etc. */
		USHORT		  start_date;
			/* Event start date */
		ULONG		  start_time;
			/* Event start time */
		USHORT		  duration;
			/* Event duration */
		UBYTE		  ppv_slot;
			/* Used only for PPV prog */
		UBYTE		  currency_format_num;
			/* Used only for PPV prog */
		ULONG		  price_value;
			/* Used only for PPV prog */
		USHORT		  prog_handle;
		UBYTE		  commited;
	} NVRAM_BOOKED_PROGRAM_15;

typedef struct
    _NVRAM_DU_DIAGNOSTICS_15
    {
        UBYTE _inuse_and_checksum ;
        ULONG curr_cfg_ver; /* Timestamp of the update*/
        UBYTE curr_girgit_action; /* Girgit action - can be load or remove */
        UBYTE curr_update_mode; /* Update mode - can be forced, standby/reboot or snooze */
        ULONG curr_start_date; /* Start date from which the update is valid */
	    ULONG curr_end_date; /* End date till which the update is valid */
	    UBYTE curr_tuning_mode; /* Tuning mode - can be through BAT/NIT linkage or direct service reference*/

        union
   		{
    		ULONG linkage_id; /* Linkage id using which EPG can get the service reference*/
    		SERVICE_REF ser_ref; /* Direct Service Reference */
   		}curr_tuning_params;
    }NVRAM_DU_DIAGNOSTICS_15;

#endif  /* _NVMAP_15_H_ */


