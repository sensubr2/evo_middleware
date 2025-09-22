/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: RASP simulation for DSS. Utility module. Header file.

  ===========================================================================
  VSS file:    $Workfile: RASPUtil.h $    $Revision: 1 $
  VSS last change:    $Author: Obental $    $Date: 7/20/05 9:29p $    $Modtime: 2/08/05 11:21a $
  
\*****************************************************************************/
#ifndef _RASPUTIL_H_
#define _RASPUTIL_H_

#include "raspchip.h"
#include "xtvlite.h"
#include "rasp.h"
#include "raspldi.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* General Packet structure */

typedef struct
{
	XBOOL mf;               /* Modifiable flag */ 
	XBOOL cff;              /* Current Field Flag */
	XUCHAR afid;            /* Current Field Flag */
	XUCHAR afs;             /* Aux field id */
	XUCHAR *ADB;            /* Aux data Block */
} DSS_ADPF;


typedef struct
{/*Adaptation field:  */
	XUCHAR adaptation_field_length;
	XBOOL b_discontinuity_indicator;
	XBOOL b_random_access_indicator;
	XBOOL b_elementary_stream_priority_indicator;
	XBOOL b_PCR_flag;
	XBOOL b_OPCR_flag;
	XBOOL b_splicing_point_flag;
	XBOOL b_transport_private_data_flag;
	XBOOL b_adaptation_field_extension_flag;

	XUCHAR *ADPF_Data;            /* Adaptation field data */
} DVB_ADPF;


typedef union {
	/* Auxiliary Data Packet structure */
	DVB_ADPF DVB;
	DSS_ADPF DSS;

} ADPF;

/***
typedef struct
{
	XBOOL b_packet_start_code;
} EVENTS ;
***/

typedef enum scrambling_control_values
{
	NOT_SCRAMBLED = 0,
	RESERVED_FOR_FUTURE_DVB_USE,
	SCRAMBLED_WITH_EVEN_KEY,
	SCRAMBLED_WITH_ODD_KEY
	
} SCRAMBLING_CONTROL_TYPE;

typedef enum adaptation_field_control_values
{
	ADAPTATION_FUTURE_USE = 0,  /* reserved for futur use */
	NO_ADAPTATION_FIELD,		/* payload only */
	ADAPTATION_FIELD_ONLY,		/* no payload */
	ADAPTATION_AND_PAYLOAD		/* adaptation_field followed by payload */
	
} ADAPTATION_FIELD_CONTROL_TYPE;

typedef struct
{
    XUCHAR nb;              /* Number of bytes */
    XUCHAR *NMD;            /* Non MPEG data */
} NMVDP;


/* Redundant Data Packet structure */
typedef struct
{   
    XUCHAR nb;              /* Number of Bytes */
    XUCHAR *rh;             /* Redundant Headers */
    XULONG mef;             /* Media error field - 4 bytes */
} RDP;

typedef union 
{
    NMVDP nmvdp;            /* Non-MPEG Video Data Packets fields*/
    DSS_ADPF adpf;              /* Auxiliary Data Packets fields */
    RDP rdp;                /* Redundant Data Packets field */
}PARTICULAR_FIELDS;



typedef union {
	struct
	{
	  /*Header: */
	/*	XUCHAR sync_byte;						Always 0x47  */
		XBOOL b_transport_error_indicator;
		XBOOL b_payload_unit_start_indicator;
		XBOOL b_transport_priority;
		XUSHORT PID;							/* program ID. */
		XUCHAR transport_scrambling_control;	/* 2 bits that holds scrable inormation. */
		XUCHAR adaptation_field_control;		/* 2 bits that holds inormation about the content of the packet - adaptation or content. */
		XUCHAR continuity_counter;

		DVB_ADPF adpf; /*Adaptation field: */

	/*  EVENTS events; /* Data about events */ 
		
	} DVB;

	/* General Packet structure */
	struct
	{
		XBOOL pf;               /* Packet framing */
		XBOOL bb;               /* Boundle Boundary */
		XBOOL cf;               /* Control Flag */   
		XBOOL cs;               /* Control Sync */
		XUSHORT scid;           /* SCID */
		XUCHAR cc;              /* Continuity Counter - high nibble = 0xf means invalid value */
		XUCHAR hd;              /* Header Designator - low nibble = 0xf means invalid value */
		XUCHAR PType;           /* Packet type */
		PARTICULAR_FIELDS partF;/* particular fields */
	} DSS;
} PLATFORM_FIELDS;

#define INVALID_CONTINUITY_COUNTER 0xFF /* Invalid value for the continuity counter*/



/* Mask structure */
typedef struct
{
    XUSHORT        pid;
    F_RASP_EV_MASK eMask;
    XULONG         polarity;
    XUCHAR         continuityCounter;
} MASK_FOR_PID;

typedef struct _buffered_payload
{
	XUSHORT	pid;
	XUCHAR	payload[DVB_MAX_PAYLOAD_SIZE];
	XULONG	packetNum;
} BUFFERED_PAYLOAD;

typedef enum {
   ODD_POLARITY,
   EVEN_POLARITY,
   NOT_STARTED
}Polarity_State;

typedef struct _corruption_for_pid
{
	XULONG         xconnection;
    XUSHORT        pid;
} CORRUPTION_FOR_PID;

typedef struct _ecm_for_pid
{
	XULONG          xconnection;
    XUSHORT         pid;
	Polarity_State  LastECMPolarity;
} ECM_FOR_PID;

/*
  Define the levels of debug messages that should be printed by the component.
  A message's level can be set to 0 at run time, to suppress printing.
 */
typedef enum
{
	RASP_ALL = 1,
	RASP_DEBUG,
	RASP_ERROR,
	RASP_REQUIRED,
	RASP_NONE
} RASP_MESSAGE_LEVEL;


XSTATUS RASP_UtlPrintf	(RASP_MESSAGE_LEVEL		messageLevel,
							 const char			   *formatString, ...);

#endif /* _DSSRASPUTIL_H_ */

