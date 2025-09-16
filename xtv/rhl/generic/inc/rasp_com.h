/*===========================================================================*/
/** @mainpage  rasp_com . h
 *
 * This file is common for ldi and cdi. It's make possible to convert the all
 * to a common language for the MDI.   
 *
 * @image html nds_color.jpg
 *
 */
/*===========================================================================*/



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


/* DVB only + common(DVB, DSS)	*/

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


/* DSS only */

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


/* MPEG2 Rasp Payload Es events */
#define MPEG2_RASP_PAYLOAD_ES_EVENT_SEQUENCE_START 	0x00000001
#define MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_I_START	0x00000010
#define MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_P_START	0x00000020
#define MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_B_START	0x00000040

/* Rasp Payload Pes events */
#define RASP_PAYLOAD_PES_EVENT_PTS 	0x00000001

/*
  Define all pid RASP events for DSS and DVB.
*/

#define DVB_ONLY_RASP_EVENTS (COMMON_PAYLOAD_UNIT_START_INDICATOR	|	 \
							  COMMON_ENTIRE_SECTION_FILTER_MATCH	|	 \
							  COMMON_DISCONTINUITY_INDICATOR    	|	 \
							  COMMON_RANDOM_ACCESS_INDICATOR    	|	 \
							  COMMON_ES_PRIORITY_INDICATOR      	|	 \
							  COMMON_PCR_FLAG						|	 \
							  COMMON_OPCR_FLAG                  	|	 \
							  COMMON_SPLICING_POINT_FLAG         	|	 \
							  COMMON_TRANSPORT_PRIVATE_DATA_FLAG  	|	 \
							  COMMON_ADAPTATION_FIELD_EXTENSION_FLAG )
											              

#define DSS_ONLY_RASP_EVENTS (COMMON_F_RASP_EV_BUNDLE_BOUNDARY	|	COMMON_F_RASP_EV_TIME_CODE	|	 \
							  COMMON_F_RASP_EV_RTS				|	COMMON_F_RASP_EV_AUX		|	 \
							  COMMON_F_RASP_EV_MODIFIABLE		|	COMMON_F_RASP_EV_CURRENT_FIELD)


#define DVB_AND_DSS_RASP_EVENTS (COMMON_CHANGES_ES_TO_NOT_SCRAMBLED   | \
								 COMMON_CHANGES_ES_TO_EVEN_SCRAMBLED  | \
								 COMMON_CHANGES_ES_TO_ODD_SCRAMBLED   | \
								 COMMON_PACKET_REPLACEMENT				)

/*
  Define all pid Indexer events for DSS and DVB.
*/

#define RASP_INDEXER_EVENTS (COMMON_RASP_INDEXER_EVENT_I_FRAME	 | \
							 COMMON_RASP_INDEXER_EVENT_P_FRAME	 | \
							 COMMON_RASP_INDEXER_EVENT_B_FRAME	 | \
							 COMMON_RASP_INDEXER_EVENT_IDR_FRAME | \
							 COMMON_RASP_INDEXER_EVENT_I_FIELD   | \
							 COMMON_RASP_INDEXER_EVENT_P_FIELD   | \
							 COMMON_RASP_INDEXER_EVENT_B_FIELD   | \
							 COMMON_RASP_INDEXER_EVENT_IDR_FIELD | \
							 COMMON_RASP_INDEXER_EVENT_SEQUENCE  )


/* 
	Define "maximum difference" between rasp events, above which is considered out of order events.
	Actually, this threshold goal is to check if the new event is before its previous.
	If difference is bigger than this threshold - there is a wrap around, 
	i.e., it is negative - out of order.
	This is needed when the compared numbers are 32 bits. 
	In CDI it is relevant to the timer field in COMMON_RASP_EVENT (SEE RASP_COM.H).
	In LDI it was also relevant to packet_number (which is 64 bits in CDI).
*/
#define OUT_OF_ORDER_THRESHOLD 0x80000000

/** @defgroup enums Enumerations
 *
 * @{
 */

/** @brief Define the possible event types that the MDI can request according to the stream type */

typedef enum _RASP_INDEXER_EVENT_TYPE
{
	UNDEF_EVENT_TYPE = 0, /*!< @brief */
	RASP_EVENT_TYPE,/*!< @brief */
	INDEXER_EVENT_TYPE/*!< @brief */
}RASP_INDEXER_EVENT_TYPE;

/** @brief Define the several TS modes */
typedef enum _RASP_TS_MODE
{
	RASP_TS_MODE_UNDEF,/*!< @brief */
	RASP_TS_MODE_MPEG2,/*!< @brief */
	RASP_TS_MODE_DSS/*!< @brief */
}RASP_TS_MODE;

typedef enum _RASP_ENCODING_STREAM_TYPE
{
	RASP_ENCODING_STREAM_UNDEF = 0,
	RASP_ENCODING_STREAM_MPEG2,
    RASP_ENCODING_STREAM_AVC,
	RASP_ENCODING_STREAM_HEVC,
	RASP_ENCODING_STREAM_AUDIO
}RASP_ENCODING_STREAM_TYPE;

/** @} 
    * End of group belonging
    */

typedef XULONG      COMMON_F_RASP_EV_MASK;


/** @defgroup structs Structs
 *
 * @{ 
 */

/** @brief */

typedef struct _COMMON_RASP_EVENT{
	COMMON_F_RASP_EV_MASK	event_descriptor;	/*!< @brief The events detected in this packet */
	XUSHORT					pid;				/*!< @brief The pid of the packet that was set with the filter. This parameter is valid only if pid-specific bits are set in event_description */
	XUSHORT					reserved;			/*!< @brief Defined to maintain field alignment within the structure*/
	META_PACKET_NUM			packet_number;		/*!< @brief The number of the packet, within the recorded stream, that causes the event. */
	XULONG					timer;				/*!< @brief The local timer of the RASP when the event occurs (i.e., the RASP internal time). The units of this timer are reported via a call to  */
	XULONG					PCR;				/*!< @brief */
	RASP_INDEXER_EVENT_TYPE event_type;
	
} COMMON_RASP_EVENT;


typedef struct _COMMON_RASP_PAYLOAD_QUEUE_EVENT{
	XULONG					pesEventDescriptor;	/*!< @brief The PES events detected in this packet */
	XULONG					esEventDescriptor;	/*!< @brief The ES events detected in this packet */
	XULONG					pid;				/*!< @brief The pid of the packet that was set with the filter. This parameter is valid only if pid-specific bits are set in event_description */
	META_PACKET_NUM			packet_number;		/*!< @brief The number of the packet, within the recorded stream, that causes the event. */
	XULONG					timer;				/*!< @brief The local timer of the RASP when the event occurs (i.e., the RASP internal time). The units of this timer are reported via a call to  */
	XI64					pts;				/*!< @brief The PTS if the appropriate PTS bit is set in pesEventDescriptor */
	XUCHAR					picType;			/*!< @brief If a PIC bit is set in esEventDescriptor, and capabilities reports DEMUX_RASP_TP_PAYLOAD_FEATURE_ES_MPEG2_FRAME_FIELD then this tells whether it is a frame or a field */
} COMMON_RASP_PAYLOAD_EVENT;


/** @brief */

typedef struct _COMMON_RASP_CAPS{

	COMMON_F_RASP_EV_MASK	supported_events;				/*!< @brief A bit mask showing which events are supported by the RASP Driver  */
	XULONG			event_timer_rate;						/*!< @brief Clock rate of the RASP_EVENT timer field in ticks per second */
	XUSHORT			num_rasps;								/*!< @brief The number of RASP components in the system */
	XUSHORT			max_event_num_in_fifo;					/*!< @brief Maximum number of events allowed in the FIFO */
	XUSHORT			num_of_payload_buffers;					/*!< @brief The number of internal buffers for holding the requested transport packet */
	XUSHORT			number_of_filters;						/*!< @brief Number of software filters (minimum 16 - to support at least 16 different PIDs) */
	XBOOL			event_generation_every_slot_time;		/*!< @brief Support of Internal RASP Tick events */
	XBOOL			PCR_stamp;								/*!< @brief */
	XBOOL			local_clock_stamp;						/*!< @brief Support local clock stamp in event log */
	XBOOL			trigger_by_event;						/*!< @brief Support for triggering according to event */
	XBOOL			trigger_by_time;						/*!< @brief Support for triggering according to time */
	XBOOL			get_timer_in_ticks;						/*!< @brief Support for returning the value of the ioctl DEMUX_RASP_GET_TIMER_AND_TP_NUMBER triggering according to time */
	XBOOL			tp_payload_indexing;					/*!< @brief Support for indexing on the Transport Packet payload (separate queue) */
} COMMON_RASP_CAPS;


typedef struct _COMMON_RASP_TP_PAYLOAD_QUEUE_CAPS{

	XULONG			supported_pes_events;					/*!< @brief A bit mask showing which PES header events are supported by the RASP Driver  */
	XULONG			supported_es_encoding_formats;			/*!< @brief A bit mask showing which ES encoding formats are supported */
	XULONG			supported_es_events;					/*!< @brief A bit mask showing which ES events are supported by the RASP Driver  */
	XUSHORT			max_event_num_in_fifo;					/*!< @brief Maximum number of events allowed in the TP Payload Queue FIFO */
	XUSHORT			number_of_filters;						/*!< @brief Number of software filters (minimum 16 - to support at least 16 different PIDs) */
	XUCHAR			tp_payload_data_block_version;			/*!< @brief Payload data block structure supported by the device */
	XBOOL			local_clock_stamp;						/*!< @brief Support local clock stamp in event log */
	XBOOL			trigger_by_event;						/*!< @brief Support for triggering according to event */
	XBOOL			trigger_by_time;						/*!< @brief Support for triggering according to time */
	XBOOL			es_mpeg2_frame_field;					/*!< @brief Support for indicating whether mpeg2 events occurred on the frame or field */
} COMMON_RASP_TP_PAYLOAD_QUEUE_CAPS;


/** @} 
    * End of group belonging
    */

#endif /* _H_RASP_COM */

