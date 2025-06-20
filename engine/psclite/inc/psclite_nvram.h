/****************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             					*
*                                                                             								*
*            P R O P R I E T A R Y       C O N F I D E N T I A L              						*
*****************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       				*
* without whose prior written permission its contents must not be published,  				*
* adapted or reproduced in any form or disclosed or issued to any third party.			*
*****************************************************************************
*                                                                             								*
*  Project Name        :  PSC Lite                                           							*
*  Task/Module Name    :  							                        				*
*  File Name           :  psclite_nvram.h                                            					*
*  Author              :  Pranay Jain                                       							*
*  Originated          :                                                      								*
*                                                                             								*
*  Description         :  								                  					*
*                      :                                                      								*
*                                                                             								*
*****************************************************************************
*                                                                             								*
*  Last Modification  (Ref. PVCS for Modification History)                    					*
*  -------------------------------------------------------                    		*
*  $Revision:   1.0  $$Author:   pranayj  $$Date:   May 25 2009 16:01:58  $ 				*
*                                                                             								*
****************************************************************************/

#ifndef _PSCLITE_NVRAM_H_
#define _PSCLITE_NVRAM_H_


typedef struct
	_NVRAM_BOOKED_PROGRAM
	{
		UBYTE		  _inuse_and_checksum;
			/* in use bit used as read/write semaphore, checksum for error detection */
		USHORT		  booking_status;
			/* Determines whether the reminder has been accepted */
		DVB_EVENT_REF event_ref;
			/*  extra data */
			/*This filed is an byte arry of 8 byte [replacment of nvod event ref structure of size 8].
			   This filed can be used to store extra data related to booking or purchase*/
		UBYTE 		 extra_data[EPGE_NV_MAX_EXTRA_DATA_NVRAM_BOOKED_PROGRAM];
			/* NVOD reference event */
		USHORT		  pseudo_ch;
			/* pseudo ch from where this prog was booked. Could be a fav chan as well */
		UBYTE		  event_name[EPGE_NV_MAX_EVENT_NAME_SIZE];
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
	} NVRAM_BOOKED_PROGRAM;

#endif

