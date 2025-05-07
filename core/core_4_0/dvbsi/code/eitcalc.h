/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DVBSI: EIT EVENT 
*  File Name           :  eitcalc.h
*  Author              :  Ian Parsons
*  Originated          :  28/02/96 18:57:03
*
*  Description         :  Header file to take the definitions from eitevent.c
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   CERQUEIA  $$Date:   Feb 14 2002 11:17:22  $
*
******************************************************************************/

/*
Pre-amble notes

  All defines should start with DIS_ (for distiller)
  This file should only be included with eitevent.c once and no other file
most things should be divisable by 4

*/


typedef struct {
    USHORT next_slot;
    USHORT start_time;
    USHORT event_id;
	USHORT synopsis_slot;
    USHORT rating_duration;
    UBYTE  genre;
    UBYTE  content;
}SCH_EVENT_HEADER;


/* need better definitions */
#define NUMBER_STORES (2)
#define MAX_ARRAY_SIZE (10)

#define DBM_NUM_BINS 	0
#define DBM_INC 		1
#define DBM_BASE 		2
#define DBM_MAX_LEN 	3




/* New calculations for bin sizes */
#define DIS_EVENT_SIZE_HEADER	(sizeof(SCH_EVENT_HEADER))		/* should be 12 */


#define DIS_EVENT_TEXT_SIZE_0 (DIS_EVENT_BASE + (DIS_EVENT_INC * 0))
#define DIS_EVENT_TEXT_SIZE_1 (DIS_EVENT_BASE + (DIS_EVENT_INC * 1))
#define DIS_EVENT_TEXT_SIZE_2 (DIS_EVENT_BASE + (DIS_EVENT_INC * 2))
#define DIS_EVENT_TEXT_SIZE_3 (DIS_EVENT_BASE + (DIS_EVENT_INC * 3))
#define DIS_EVENT_TEXT_SIZE_4 (DIS_EVENT_BASE + (DIS_EVENT_INC * 4))
#define DIS_EVENT_TEXT_SIZE_5 (DIS_EVENT_BASE + (DIS_EVENT_INC * 5))
#define DIS_EVENT_TEXT_SIZE_6 (DIS_EVENT_BASE + (DIS_EVENT_INC * 6))
#define DIS_EVENT_TEXT_SIZE_7 (DIS_EVENT_BASE + (DIS_EVENT_INC * 7))


/* calculatiions for event store */
#define DIS_EVENT_SIZE_0	(DIS_EVENT_SIZE_HEADER + DIS_EVENT_TEXT_SIZE_0)
#define DIS_EVENT_SIZE_1	(DIS_EVENT_SIZE_HEADER + DIS_EVENT_TEXT_SIZE_1)
#define DIS_EVENT_SIZE_2	(DIS_EVENT_SIZE_HEADER + DIS_EVENT_TEXT_SIZE_2)
#define DIS_EVENT_SIZE_3	(DIS_EVENT_SIZE_HEADER + DIS_EVENT_TEXT_SIZE_3)
#define DIS_EVENT_SIZE_4	(DIS_EVENT_SIZE_HEADER + DIS_EVENT_TEXT_SIZE_4)
#define DIS_EVENT_SIZE_5	(DIS_EVENT_SIZE_HEADER + DIS_EVENT_TEXT_SIZE_5)
#define DIS_EVENT_SIZE_6	(DIS_EVENT_SIZE_HEADER + DIS_EVENT_TEXT_SIZE_6)
#define DIS_EVENT_SIZE_7	(DIS_EVENT_SIZE_HEADER + DIS_EVENT_TEXT_SIZE_7)


/* Block size is sum of the (size of each event * percentage  of event) */
#define DIS_EVENT_BLOCK_SIZE ((DIS_EVENT_DIST_BIN0 * DIS_EVENT_SIZE_0)\
						+ (DIS_EVENT_DIST_BIN1 * DIS_EVENT_SIZE_1)\
						+ (DIS_EVENT_DIST_BIN2 * DIS_EVENT_SIZE_2)\
						+ (DIS_EVENT_DIST_BIN3 * DIS_EVENT_SIZE_3)\
						+ (DIS_EVENT_DIST_BIN4 * DIS_EVENT_SIZE_4)\
						+ (DIS_EVENT_DIST_BIN5 * DIS_EVENT_SIZE_5)\
						+ (DIS_EVENT_DIST_BIN6 * DIS_EVENT_SIZE_6)\
						+ (DIS_EVENT_DIST_BIN7 * DIS_EVENT_SIZE_7))

/* DIS_EVENT_BLOCKS must be a multiple of BITS_IN_BYTE */
#define DIS_EVENT_BLOCKS (((DIS_STORAGE_DVB_EVENTS * (SIZE_OF_KILOBYTE / BITS_IN_BYTE)) / DIS_EVENT_BLOCK_SIZE) * BITS_IN_BYTE )

#define DIS_EVENT_BIN_0 (unsigned)( 0              + (DIS_EVENT_DIST_BIN0 * DIS_EVENT_BLOCKS))
#define DIS_EVENT_BIN_1 (unsigned)(DIS_EVENT_BIN_0 + (DIS_EVENT_DIST_BIN1 * DIS_EVENT_BLOCKS))
#define DIS_EVENT_BIN_2 (unsigned)(DIS_EVENT_BIN_1 + (DIS_EVENT_DIST_BIN2 * DIS_EVENT_BLOCKS))
#define DIS_EVENT_BIN_3 (unsigned)(DIS_EVENT_BIN_2 + (DIS_EVENT_DIST_BIN3 * DIS_EVENT_BLOCKS))
#define DIS_EVENT_BIN_4 (unsigned)(DIS_EVENT_BIN_3 + (DIS_EVENT_DIST_BIN4 * DIS_EVENT_BLOCKS))  
#define DIS_EVENT_BIN_5 (unsigned)(DIS_EVENT_BIN_4 + (DIS_EVENT_DIST_BIN5 * DIS_EVENT_BLOCKS))  
#define DIS_EVENT_BIN_6 (unsigned)(DIS_EVENT_BIN_5 + (DIS_EVENT_DIST_BIN6 * DIS_EVENT_BLOCKS))
#define DIS_EVENT_BIN_7 (unsigned)(DIS_EVENT_BIN_6 + (DIS_EVENT_DIST_BIN7 * DIS_EVENT_BLOCKS))


typedef struct {SCH_EVENT_HEADER head; UBYTE name[DIS_EVENT_TEXT_SIZE_0];}SCH_EVENT_SLOT0;
typedef struct {SCH_EVENT_HEADER head; UBYTE name[DIS_EVENT_TEXT_SIZE_1];}SCH_EVENT_SLOT1;
typedef struct {SCH_EVENT_HEADER head; UBYTE name[DIS_EVENT_TEXT_SIZE_2];}SCH_EVENT_SLOT2;
typedef struct {SCH_EVENT_HEADER head; UBYTE name[DIS_EVENT_TEXT_SIZE_3];}SCH_EVENT_SLOT3;
typedef struct {SCH_EVENT_HEADER head; UBYTE name[DIS_EVENT_TEXT_SIZE_4];}SCH_EVENT_SLOT4;
typedef struct {SCH_EVENT_HEADER head; UBYTE name[DIS_EVENT_TEXT_SIZE_5];}SCH_EVENT_SLOT5;
typedef struct {SCH_EVENT_HEADER head; UBYTE name[DIS_EVENT_TEXT_SIZE_6];}SCH_EVENT_SLOT6;
typedef struct {SCH_EVENT_HEADER head; UBYTE name[DIS_EVENT_TEXT_SIZE_7];}SCH_EVENT_SLOT7;



/* If some synopsis space  */

/* Calculations for synopsis */ 
#define DIS_SYNOPSIS_TEXT_SIZE_0	(DIS_SYNOPSIS_BASE + (DIS_SYNOPSIS_INC * 0))
#define DIS_SYNOPSIS_TEXT_SIZE_1	(DIS_SYNOPSIS_BASE + (DIS_SYNOPSIS_INC * 1))
#define DIS_SYNOPSIS_TEXT_SIZE_2	(DIS_SYNOPSIS_BASE + (DIS_SYNOPSIS_INC * 2))
#define DIS_SYNOPSIS_TEXT_SIZE_3	(DIS_SYNOPSIS_BASE + (DIS_SYNOPSIS_INC * 3))
#define DIS_SYNOPSIS_TEXT_SIZE_4	(DIS_SYNOPSIS_BASE + (DIS_SYNOPSIS_INC * 4))
#define DIS_SYNOPSIS_TEXT_SIZE_5	(DIS_SYNOPSIS_BASE + (DIS_SYNOPSIS_INC * 5))
#define DIS_SYNOPSIS_TEXT_SIZE_6	(DIS_SYNOPSIS_BASE + (DIS_SYNOPSIS_INC * 6))
#define DIS_SYNOPSIS_TEXT_SIZE_7	(DIS_SYNOPSIS_BASE + (DIS_SYNOPSIS_INC * 7))
#define DIS_SYNOPSIS_TEXT_SIZE_8	(DIS_SYNOPSIS_BASE + (DIS_SYNOPSIS_INC * 8))
#define DIS_SYNOPSIS_TEXT_SIZE_9	(DIS_SYNOPSIS_BASE + (DIS_SYNOPSIS_INC * 9))


/* To keep definitions clean with event */ 
#define DIS_SYNOPSIS_SIZE_0	DIS_SYNOPSIS_TEXT_SIZE_0
#define DIS_SYNOPSIS_SIZE_1	DIS_SYNOPSIS_TEXT_SIZE_1
#define DIS_SYNOPSIS_SIZE_2	DIS_SYNOPSIS_TEXT_SIZE_2
#define DIS_SYNOPSIS_SIZE_3	DIS_SYNOPSIS_TEXT_SIZE_3
#define DIS_SYNOPSIS_SIZE_4	DIS_SYNOPSIS_TEXT_SIZE_4
#define DIS_SYNOPSIS_SIZE_5	DIS_SYNOPSIS_TEXT_SIZE_5
#define DIS_SYNOPSIS_SIZE_6	DIS_SYNOPSIS_TEXT_SIZE_6
#define DIS_SYNOPSIS_SIZE_7	DIS_SYNOPSIS_TEXT_SIZE_7
#define DIS_SYNOPSIS_SIZE_8	DIS_SYNOPSIS_TEXT_SIZE_8
#define DIS_SYNOPSIS_SIZE_9	DIS_SYNOPSIS_TEXT_SIZE_9


/* // Block size is sum of the (size of each event * percentage  of event)  */
#define DIS_SYNOPSIS_BLOCK_SIZE  ((DIS_SYNOPSIS_DIST_BIN0 * DIS_SYNOPSIS_SIZE_0)\
							+ (DIS_SYNOPSIS_DIST_BIN1 * DIS_SYNOPSIS_SIZE_1)\
							+ (DIS_SYNOPSIS_DIST_BIN2 * DIS_SYNOPSIS_SIZE_2)\
							+ (DIS_SYNOPSIS_DIST_BIN3 * DIS_SYNOPSIS_SIZE_3)\
							+ (DIS_SYNOPSIS_DIST_BIN4 * DIS_SYNOPSIS_SIZE_4)\
							+ (DIS_SYNOPSIS_DIST_BIN5 * DIS_SYNOPSIS_SIZE_5)\
		  					+ (DIS_SYNOPSIS_DIST_BIN6 * DIS_SYNOPSIS_SIZE_6)\
							+ (DIS_SYNOPSIS_DIST_BIN7 * DIS_SYNOPSIS_SIZE_7)\
							+ (DIS_SYNOPSIS_DIST_BIN8 * DIS_SYNOPSIS_SIZE_8)\
							+ (DIS_SYNOPSIS_DIST_BIN9 * DIS_SYNOPSIS_SIZE_9))

/* DIS_SYNOPSIS_BLOCKS must be a multiple of BITS_IN_BYTE */

#define DIS_SYNOPSIS_BLOCKS (((DIS_STORAGE_DVB_SYNOPSIS * (SIZE_OF_KILOBYTE / BITS_IN_BYTE)) / DIS_SYNOPSIS_BLOCK_SIZE ) * BITS_IN_BYTE)

#define SYNOPSIS_BIN0 (unsigned)(0             + (DIS_SYNOPSIS_DIST_BIN0 * DIS_SYNOPSIS_BLOCKS)) 
#define SYNOPSIS_BIN1 (unsigned)(SYNOPSIS_BIN0 + (DIS_SYNOPSIS_DIST_BIN1 * DIS_SYNOPSIS_BLOCKS)) 
#define SYNOPSIS_BIN2 (unsigned)(SYNOPSIS_BIN1 + (DIS_SYNOPSIS_DIST_BIN2 * DIS_SYNOPSIS_BLOCKS)) 
#define SYNOPSIS_BIN3 (unsigned)(SYNOPSIS_BIN2 + (DIS_SYNOPSIS_DIST_BIN3 * DIS_SYNOPSIS_BLOCKS)) 
#define SYNOPSIS_BIN4 (unsigned)(SYNOPSIS_BIN3 + (DIS_SYNOPSIS_DIST_BIN4 * DIS_SYNOPSIS_BLOCKS)) 
#define SYNOPSIS_BIN5 (unsigned)(SYNOPSIS_BIN4 + (DIS_SYNOPSIS_DIST_BIN5 * DIS_SYNOPSIS_BLOCKS)) 
#define SYNOPSIS_BIN6 (unsigned)(SYNOPSIS_BIN5 + (DIS_SYNOPSIS_DIST_BIN6 * DIS_SYNOPSIS_BLOCKS)) 
#define SYNOPSIS_BIN7 (unsigned)(SYNOPSIS_BIN6 + (DIS_SYNOPSIS_DIST_BIN7 * DIS_SYNOPSIS_BLOCKS)) 
#define SYNOPSIS_BIN8 (unsigned)(SYNOPSIS_BIN7 + (DIS_SYNOPSIS_DIST_BIN8 * DIS_SYNOPSIS_BLOCKS)) 
#define SYNOPSIS_BIN9 (unsigned)(SYNOPSIS_BIN8 + (DIS_SYNOPSIS_DIST_BIN9 * DIS_SYNOPSIS_BLOCKS)) 


typedef struct {UBYTE synopsis[DIS_SYNOPSIS_TEXT_SIZE_0];}SCH_SYNOPSIS_SLOT0;
typedef struct {UBYTE synopsis[DIS_SYNOPSIS_TEXT_SIZE_1];}SCH_SYNOPSIS_SLOT1;
typedef struct {UBYTE synopsis[DIS_SYNOPSIS_TEXT_SIZE_2];}SCH_SYNOPSIS_SLOT2;
typedef struct {UBYTE synopsis[DIS_SYNOPSIS_TEXT_SIZE_3];}SCH_SYNOPSIS_SLOT3;
typedef struct {UBYTE synopsis[DIS_SYNOPSIS_TEXT_SIZE_4];}SCH_SYNOPSIS_SLOT4;
typedef struct {UBYTE synopsis[DIS_SYNOPSIS_TEXT_SIZE_5];}SCH_SYNOPSIS_SLOT5;
typedef struct {UBYTE synopsis[DIS_SYNOPSIS_TEXT_SIZE_6];}SCH_SYNOPSIS_SLOT6;
typedef struct {UBYTE synopsis[DIS_SYNOPSIS_TEXT_SIZE_7];}SCH_SYNOPSIS_SLOT7;
typedef struct {UBYTE synopsis[DIS_SYNOPSIS_TEXT_SIZE_8];}SCH_SYNOPSIS_SLOT8;
typedef struct {UBYTE synopsis[DIS_SYNOPSIS_TEXT_SIZE_9];}SCH_SYNOPSIS_SLOT9;






/* two dimensional arrays for ease of use */
const unsigned int dbm_max_slot_num[NUMBER_STORES][MAX_ARRAY_SIZE + 1] = 
{
{
0
, DIS_EVENT_BIN_0
, DIS_EVENT_BIN_1
, DIS_EVENT_BIN_2
, DIS_EVENT_BIN_3
, DIS_EVENT_BIN_4
, DIS_EVENT_BIN_5
, DIS_EVENT_BIN_6
, DIS_EVENT_BIN_7
},
{
0
, SYNOPSIS_BIN0
, SYNOPSIS_BIN1
, SYNOPSIS_BIN2
, SYNOPSIS_BIN3
, SYNOPSIS_BIN4
, SYNOPSIS_BIN5
, SYNOPSIS_BIN6
, SYNOPSIS_BIN7
, SYNOPSIS_BIN8
, SYNOPSIS_BIN9
}
};






const unsigned int dbm_defines[NUMBER_STORES][4]=
{
	{
		DIS_EVENT_NUM_BINS				
		,DIS_EVENT_INC
		,DIS_EVENT_BASE
		,(DIS_EVENT_NUM_BINS - 1) * DIS_EVENT_INC	/* only required for space savings */
	}
	,
	{
		DIS_SYNOPSIS_NUM_BINS
		,DIS_SYNOPSIS_INC
		,DIS_SYNOPSIS_BASE
		,(DIS_SYNOPSIS_NUM_BINS - 1) * DIS_SYNOPSIS_INC /* only required for space savings */
	}
};









typedef struct
{
    UBYTE *name;
    UBYTE *synopsis;
    UBYTE name_length;
    UBYTE synopsis_length;
}SHORT_EVENT;


typedef struct
{
	SCH_EVENT_HEADER  event_header;
	ULONG duration;
	UBYTE rating; 
	SHORT_EVENT *preftype;
    SHORT_EVENT pref;
    SHORT_EVENT def;
    USHORT slot_number;
    USHORT	start_day;
	UBYTE	ca_priv1;
	UBYTE	ca_priv0;
}	SCH_TEMP_EVENT_STORAGE;

typedef struct
{
	SCH_EVENT_SLOT * first_slot_pointer;
	SCH_EVENT_SLOT * last_slot_pointer;
	SERVICE_REF	ts_service;
	BOOLEAN first_event;
	BOOLEAN store_synopsis;
	USHORT  section_start_time;
	USHORT  first_slot;
	USHORT  previous_slot;
 	USHORT  nvod_indicator;
    USHORT  event_count;
}SCH_TIME_INFO;

typedef	struct
{
	SCH_EVENT_SLOT	*event_store;
	USHORT		  	event_number;
	USHORT		  	start_time;
	ULONG		  	duration;
}	SCH_NVOD_EVENT_TIMINGS;



#define FULL						(0)
#define MAYBE_FULL					(1)

#define NVOD_MIN_CONTAINER_SIZE		(sizeof(SCH_EVENT_SLOT) - DIS_EVENT_SIZE_HEADER)	/* Should be 12 */



#define DIS_TOTAL_NUM_EVENTS	(DIS_EVENT_BIN_7)
#define DIS_TOTAL_NUM_SYNOPSIS	(SYNOPSIS_BIN9)



