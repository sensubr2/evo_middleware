/*******************************************************************************
*
*	File name   : rasp_com . h
*
*   This file is common for ldi and cdi. It's make possible to convert the all
*   to a common language for the MDI.   
*
*
*******************************************************************************/


#ifndef _H_RASP_COM
#define _H_RASP_COM
/*
#ifdef X_OK
#define UNISTD_X_OK X_OK
#undef X_OK
#endif
*/
#include "xtvtypes.h"	/* Use standard XTV types. */
#include "meta_def.h"

#define COMMON_PAYLOAD_UNIT_START_INDICATOR	   0x00000001
#define COMMON_CHANGES_ES_TO_NOT_SCRAMBLED     0x00000002
#define COMMON_CHANGES_ES_TO_EVEN_SCRAMBLED    0x00000004
#define COMMON_CHANGES_ES_TO_ODD_SCRAMBLED     0x00000008
#define COMMON_ENTIRE_SECTION_FILTER_MATCH     0x00000020
#define COMMON_DISCONTINUITY_INDICATOR         0x00000100
#define COMMON_RANDOM_ACCESS_INDICATOR         0x00000200
#define COMMON_ES_PRIORITY_INDICATOR           0x00000400
#define COMMON_PCR_FLAG                        0x00000800
#define COMMON_OPCR_FLAG                       0x00001000
#define COMMON_SPLICING_POINT_FLAG             0x00002000
#define COMMON_TRANSPORT_PRIVATE_DATA_FLAG     0x00004000
#define COMMON_ADAPTATION_FIELD_EXTENSION_FLAG 0x00008000
#define COMMON_PACKET_REPLACEMENT              0x00010000
#define COMMON_FIRST_RECORDED_PACKET           0x01000000
#define COMMON_INTERNAL_RASP_TICK              0x02000000
#define COMMON_EVENT_MASK_SPARE                0xFCFE00D0


#define COMMON_F_RASP_EV_BUNDLE_BOUNDARY	   0x00000001
#define COMMON_F_RASP_EV_TIME_CODE			   0x00000400
#define COMMON_F_RASP_EV_RTS				   0x00000800
#define COMMON_F_RASP_EV_AUX				   0x00001000
#define COMMON_F_RASP_EV_MODIFIABLE			   0x00002000
#define COMMON_F_RASP_EV_CURRENT_FIELD		   0x00004000

#define COMMON_F_RASP_EV_RESERVED_DSS   	   0xFCFE83F0

/* define the events with the indexer */
#define COMMON_RASP_INDEXER_EVENT_I_FRAME     0x00000001
#define COMMON_RASP_INDEXER_EVENT_P_FRAME     0x00000002
#define COMMON_RASP_INDEXER_EVENT_B_FRAME     0x00000004
#define COMMON_RASP_INDEXER_EVENT_IDR_FRAME   0x00000008
#define COMMON_RASP_INDEXER_EVENT_I_FIELD     0x00000100
#define COMMON_RASP_INDEXER_EVENT_P_FIELD     0x00000200
#define COMMON_RASP_INDEXER_EVENT_B_FIELD     0x00000400
#define COMMON_RASP_INDEXER_EVENT_IDR_FIELD   0x00000800
#define COMMON_RASP_INDEXER_EVENT_SEQUENCE    0x00010000

/*
	Define the possible event types that the MDI can request according to the stream type
 */
typedef enum
{
	UNDEF_EVENT_TYPE = 0,
	RASP_EVENT_TYPE,
	INDEXER_EVENT_TYPE
}RASP_INDEXER_EVENT_TYPE;

/*
	Define the several TS modes
*/
typedef enum
{
	RASP_TS_MODE_UNDEF,
	RASP_TS_MODE_MPEG2,
	RASP_TS_MODE_DSS
}RASP_TS_MODE;


typedef XULONG      COMMON_F_RASP_EV_MASK;


typedef struct {
	COMMON_F_RASP_EV_MASK	event_descriptor;
	XULONG					pid;
	XUSHORT					reserved;
	META_PACKET_NUM			packet_number;
	XULONG					timer;
	XULONG					PCR;
	RASP_INDEXER_EVENT_TYPE event_type;
	
} COMMON_RASP_EVENT;

typedef struct {
	COMMON_F_RASP_EV_MASK	supported_events;
	XULONG			event_timer_rate;
	XUSHORT			num_rasps;
	XUSHORT			max_event_num_in_fifo;
	XUSHORT			num_of_payload_buffers;
	XUSHORT			number_of_filters;
	XBOOL			event_generation_every_slot_time;
	XBOOL			PCR_stamp;
	XBOOL			local_clock_stamp;
	XBOOL			trigger_by_event;
	XBOOL			trigger_by_time;
} COMMON_RASP_CAPS;



#endif /* _H_RASPLDI */
