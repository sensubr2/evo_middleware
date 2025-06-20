/*****************************************************************************
*  Copyright (c) 2004-2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EPGServices
*  Task/Module Name    :  EPGServices
*  File Name           :  XSEGStubs.c
*  Author              :  ibriskma
*  Originated          :  2005/05/19 15:22:40 GMT
*
******************************************************************************/

#include "xtvtypes.h"

typedef void*			XCONTENT_ID_PTR;
typedef XULONG			XSEG_HANDLE;
typedef XSEG_HANDLE		XSEG_SEGMENT_HANDLE;
typedef XSEG_HANDLE		XSEG_CONTENT_HANDLE;


typedef enum _XPOSITION_UNIT_TYPE {
	E_XPOSITION_UNIT_TYPE_ILLEGAL = 0,
	E_XPOSITION_UNIT_TYPE_RECORDING_MILLI_SECONDS,
	E_XPOSITION_UNIT_TYPE_TIME_CODE
} XPOSITION_UNIT_TYPE;


typedef enum _XSEG_STATUS
{
	XSEG_OK	= 0,
	XSEG_ERROR,
	XSEG_UNAVAILABLE_UNITS
} XSEG_STATUS;

typedef struct _XPOSITION_TIME_CODE	{
	XUCHAR	hours;
	XUCHAR	minutes;
	XUCHAR	seconds;
	XUCHAR	frames;
} XPOSITION_TIME_CODE;


typedef struct _XPOSITION_RECORDING_MSECS {
	XPOSITION_OFFSET		offset;
	XDURATION				milli;
} XPOSITION_RECORDING_MSECS;


typedef struct _XPOSITION {
	XPOSITION_UNIT_TYPE units;
	union _position{
		XPOSITION_TIME_CODE			timeCode;
		XPOSITION_RECORDING_MSECS	milliSeconds;
	} position;
} XPOSITION;

typedef struct _XSEG_SEGMENT_INFO {
	XPOSITION segment_start;	/* beginning of segment - cannot be specified in MSECS */
	XPOSITION segment_end;		/* end of segment - cannot be specified in MSECS */
	XBOOL	  notify;			/* Should notifications be sent for this segment */
	XLONG	  source;			/* for future use */
	XULONG	  user_data;		/* User data associated with the segment */
} XSEG_SEGMENT_INFO;



typedef enum _XSEG_MSG_TYPE
{
	E_XSEG_NOTIFY_ILLEGAL = 0,
	E_XSEG_NOTIFY_REACHED_BEGIN, /* Payload : xcon */
	E_XSEG_NOTIFY_REACHED_END,   /* Payload : xcon */
	E_XSEG_NOTIFY_SPEED,		 /* Payload : xcon, speed */
	E_XSEG_NOTIFY_OFFSET,		 /* Payload : content_handle, time_code  */
	E_XSEG_NOTIFY_SEGMENT_ENTRY, /* Payload : content_handle, segment_handle */
	E_XSEG_NOTIFY_SEGMENT_EXIT	 /* Payload : content_handle, segment_handle */
} XSEG_MSG_TYPE;

typedef struct _XSEG_MSG_PAYLOAD
{
	union _first {
		XCONNECTION				xconnection;
		XSEG_CONTENT_HANDLE 	content_handle;
	} first;

	union _second {
		XLONG					speed;
		XSEG_SEGMENT_HANDLE		segment_handle;
		XPOSITION				*p_position;
	} second;

} XSEG_MSG_PAYLOAD;


typedef void (*XSEG_CALLBACK)(_in_ XSEG_MSG_TYPE	msg_type,
							  _in_ XSEG_MSG_PAYLOAD *payload);


XSEG_STATUS XSEG_RegisterContent (_in_ XCONNECTION			xconnection,
								  _in_ XCONTENT_ID_PTR		content_id,
								  _in_ XUSHORT				content_id_length,
								  _out_ XSEG_CONTENT_HANDLE	*content_handle)
{
  return XSEG_ERROR;
}

XSEG_STATUS XSEG_SetPosition(_in_ XSEG_CONTENT_HANDLE content_handle,
							 _in_ XPOSITION			  *position)
{
  return XSEG_ERROR;
}

XSEG_STATUS XSEG_GetPosition(_in_ XSEG_CONTENT_HANDLE	content_handle,
							 _in_ XPOSITION_UNIT_TYPE	units,
							 _out_ XPOSITION			*pPosition)
{
  return XSEG_ERROR;
}

XSEG_STATUS XSEG_GetSpeed(_in_ XCONNECTION		xconnection,
						  _out_ XLONG			*pSpeed)
{
  return XSEG_ERROR;
}

XSEG_STATUS XSEG_SetSpeed(_in_ XCONNECTION		xconnection,
						  _in_ XLONG			speed)
{
  return XSEG_ERROR;
}

XSEG_STATUS XSEG_UnregisterContent(_in_ XSEG_CONTENT_HANDLE content_handle)
{
  return XSEG_ERROR;
}

XSEG_STATUS XSEG_RemoveSegment (_in_ XSEG_SEGMENT_HANDLE segment_handle)
{
  return XSEG_ERROR;
}

XSEG_STATUS XSEG_GetSegmentInfo (_in_  XSEG_SEGMENT_HANDLE	segment,
								 _out_ XSEG_SEGMENT_INFO	*pSegment_info)
{
  return XSEG_ERROR;
}

XSEG_STATUS XSEG_AddSegment (_in_ XSEG_CONTENT_HANDLE	content_handle,
							 _in_ XSEG_SEGMENT_INFO		*pSegment_info,
							 _out_ XSEG_SEGMENT_HANDLE	*pSegment_handle)
{
  return XSEG_ERROR;
}
/*
XSEG_STATUS XSEG_RegisterXconnectionCallback(_in_ XCONNECTION	xconnection,
											 _in_ XSEG_CALLBACK callback)
{
  return XSEG_ERROR;
}
*/
