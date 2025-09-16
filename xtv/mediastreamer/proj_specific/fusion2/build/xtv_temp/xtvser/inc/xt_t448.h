/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Coding standards H file template

  ===========================================================================
  VSS file:    $xt_t448.h: $    $Revision: 1.5 $
  VSS last change:    $Author: bpayne $    $Date: 2005/06/23 22:35:02 $    $Modtime: $
  
\*****************************************************************************/

#ifndef _XT_T448_H_
#define _XT_T448_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xtvtypes.h"
#include "tv_core.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define XMW_PID_ILLEGAL    0xFFFFFFFF


/*****************************************************************************/
/* stream definitions */

/* stream info */
typedef struct XSTREAM_INFO_
{
	XSTREAM_TRANSPORT_TYPE  transport_type; /* transport type */
	XSTREAM_SYSTEM_TYPE     system_type;    /* system type */
	MW_STREAM_DATA          stream_data;    /* stream MW-specific data*/
} XSTREAM_INFO;


/* stream component info */
typedef struct XSTREAM_COMPONENT_INFO_
{
	XSTREAM_INFO                stream_info;        /* general stream info */
	XSTREAM_ENCODING_TYPE       encoding_type;      /* encoding type */
	XSTREAM_DEFINITION_TYPE     definition_type;    /* definition type */
	XULONG                      pid;                /* pid/scid */
	MW_STREAM_COMPONENT_DATA    component_data;
} XSTREAM_COMPONENT_INFO;


/*****************************************************************************/
/* activity definitions */

/* activity type */
typedef enum XACTIVITY_TYPE_
{
    XACTIVITY_TYPE_UNDEF = 0,

    XACTIVITY_TYPE_LOCAL,
    XACTIVITY_TYPE_NETWORK,

    XACTIVITY_TYPE_LAST /* dummy - last enum value */
} XACTIVITY_TYPE;


#define XACTIVITY_ID_ILLEGAL	(0xFFFFFFFF)   /* activity id illegal value */


/* activity info */
typedef struct XACTIVITY_INFO_
{
	XULONG	        activity_id;                             /* activity id */
	XACTIVITY_TYPE  activity_type;                           /* activity type */
	char            activity_name[MW_MAX_ACTIVITY_NAME_LEN]; /* activity name string */
	char            node_name[MW_MAX_NODE_NAME_LEN];         /* node name string */
} XACTIVITY_INFO;


/*****************************************************************************/
/* device definitions */

/* device type */
typedef enum XDEVICE_TYPE_
{
    XDEVICE_TYPE_UNDEF = 0,

    XDEVICE_TYPE_REMUX,
    XDEVICE_TYPE_RASP,
    XDEVICE_TYPE_CWP,
    XDEVICE_TYPE_CAP,
    XDEVICE_TYPE_DESC,
    XDEVICE_TYPE_TSCHANNEL,
    XDEVICE_TYPE_SECONDARY_SCRAMBLING,
    XDEVICE_TYPE_SECONDARY_SCRAMBLING_CHANNEL,
    XDEVICE_TYPE_SECONDARY_SCRAMBLING_ATTACH,
    XDEVICE_TYPE_ECM_CORRUPTOR,
    XDEVICE_TYPE_SCREADER,
    XDEVICE_TYPE_A3_ECM,

    XDEVICE_TYPE_LAST /* dummy - last enum value */
} XDEVICE_TYPE;


#define XDEVICE_ID_ILLEGAL	(0xFFFFFFFF)   /* device id illegal value */


/* device reference */
typedef struct XDEVICE_REF_
{
	XDEVICE_TYPE    device_type; /* device type */
	XULONG          device_id;   /* instance of the device */
    XULONG          pid;         /* the pid/scid to which the device is attached 
                                    (used to identify the device if device_id is
                                    XDEVICE_ID_ILLEGAL or 0 if device_id is 
                                    legal) */
} XDEVICE_REF;


/* device info */
typedef struct XDEVICE_INFO_
{
	XULONG          device_id;                           /* instance of the device */
	XDEVICE_TYPE    device_type;                         /* device type */
	char            device_name[MW_MAX_DEVICE_NAME_LEN]; /* device name string */
} XDEVICE_INFO;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
XSTATUS XMW_CONN_GetStreamInfo (_in_    XCONNECTION     connection,
                                _out_   XSTREAM_INFO   *pStream_info);
/*!<
  \Description: get the info about the stream that is running on the 
                xconnection
  \Parameters:
      \- connection : connection to check.
      \- pStream_info :  pointer to the returned stream info
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetStreamComponentInfo (_in_   XCONNECTION                  connection,
                                         _in_   MW_STREAM_COMPONENT_REF     *pComponent_ref,
                                         _out_  XBOOL                       *pIs_running,
                                         _out_  XSTREAM_COMPONENT_INFO      *pComponent_info);
/*!<
  \Description: check if a stream component of a given reference is running on 
                the xconnection, and get information about the component.
  \Parameters:
      \- connection : connection to check.
      \- pComponent_ref : pointer to the reference to queried component, or 
                XNULL to query about the "default" component
      \- pIs_running : XTRUE if such a component is currently running in the 
                stream, XFALSE if not
      \- pComponent_info : pointer to the returned component info
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_TIME_GetCurrent(_out_ XTIME *pTime);
/*!<
  \Description: get the current system time
  \Parameters:
      \- pTime : current time if returns XSTATUS_OK, 0 otherwise.
  \Returns: XSTATUS_OK on successful completion,
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetActivityInfo (_in_   XCONNECTION      connection,
                                  _out_  XACTIVITY_INFO  *pActivityInfo);
/*!<
  \Description: get activity and client node name from the xconnection.
                Names are NULL terminated strings. Length of strings is 
                up to MAX_MODE_NAME_LEN and MAX_ACTIVITY_LEN (defined 
                above). The caller will actualy send an array and the 
                activity/nodeName will be copied to it.
  \Parameters:
      \- connection : XConnection for which to get the PID 
      \- pActivityInfo : Pointer to the activity info data structure associated
                         with this xconnection. 
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetDeviceInfo(_in_   XCONNECTION    connection,
                               _in_   XDEVICE_REF   *pDevice_ref,
                               _out_  XDEVICE_INFO  *pDeviceInfo);  
/*!<
  \Description: get the information on the requested device for the given XConnection
    \Parameters:
      \- connection : Xconnection relevant for the request
      \- pDevice_ref : pointer to the reference of the requested device
      \- pDeviceInfo : Pointer to the structure in which the info will be put.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/ 

/*===========================================================================*/
XSTATUS XMW_CONN_AllocateDevice(_in_   XCONNECTION    connection,
                                _in_   XDEVICE_REF   *pDevice_ref);
/*!<
  \Description: allocate a device on the Xconnection
  \Parameters:
      \- connection : Xconnection relevant for the request
      \- pDevice_ref : pointer to the reference of the requested device
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/ 

/*===========================================================================*/
XSTATUS XMW_CONN_ReleaseDevice(_in_   XCONNECTION     connection,
                               _in_   XDEVICE_REF    *pDevice_ref);
/*!<
  \Description: release a previously allocated device
  \Parameters:
      \- connection : It's the Xconnection relevant for the request
      \- pDevice_ref : pointer to the reference of the requested device
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/ 


#endif /* _XT_T448_H_ */
