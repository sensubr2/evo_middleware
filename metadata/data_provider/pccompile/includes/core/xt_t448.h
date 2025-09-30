/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
  \Purpose: defines pieces of XT-T048 API between XTV services and middleware
 that are relevant for 3rd party XTV services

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
#define XMW_PID_ILLEGAL    0xFFFFFFFF  /*!< @brief Illegal PID value. */

/* SARA: REMOVE THOSE DEFINITIONS WHEN THEY ENTER TV_CORE.H */
#ifndef MW_MAX_DEVICE_NAME_LEN
#define MW_MAX_DEVICE_NAME_LEN 1234 /*!< @brief Maximum length of device name string */
#endif

#ifndef MW_MAX_NODE_NAME_LEN
#define MW_MAX_NODE_NAME_LEN 1234 /*!< @brief Maximum length of node name string */
#endif

#ifndef MW_MAX_ACTIVITY_NAME_LEN
#define MW_MAX_ACTIVITY_NAME_LEN 1234 /*!< @brief Maximum length of activity name string */
#endif

/*****************************************************************************/
/* XSTREAM Definitions Section */
/** @addtogroup x48_connections  */
/* @{ */

/** @brief Specifies stream information about a specific stream. */
typedef struct XSTREAM_INFO_
{
    XSTREAM_TRANSPORT_TYPE transport_type; /*!< @brief Transport type */
    XSTREAM_SYSTEM_TYPE    system_type;    /*!< @brief System type */
    MW_STREAM_DATA         stream_data;    /*!< @brief Stream MW-specific data*/

    /* TBD - should we add info about stream components ? */
} XSTREAM_INFO;

/** @brief Specifies information about a specific elementary stream component. */
typedef struct XSTREAM_COMPONENT_INFO_
{
    XSTREAM_INFO             stream_info;     /*!< @brief General stream info */
    XSTREAM_ENCODING_TYPE    encoding_type;   /*!< @brief Encoding type */
    XSTREAM_DEFINITION_TYPE  definition_type; /*!< @brief Definition type */
    XULONG                   pid;             /*!< @brief PID/SCID */
    MW_STREAM_COMPONENT_DATA component_data;  /*!< @brief Component MW-specific data*/
} XSTREAM_COMPONENT_INFO;

/*****************************************************************************/
/* activity definitions */

/** @brief activity type */
typedef enum XACTIVITY_TYPE_
{
    XACTIVITY_TYPE_UNDEF = 0,

    XACTIVITY_TYPE_LOCAL,      /*!< @brief local activity */
    XACTIVITY_TYPE_NETWORK,   /*!< @brief network activity */

    XACTIVITY_TYPE_LAST /* dummy - last enum value */
} XACTIVITY_TYPE;


#define XACTIVITY_ID_ILLEGAL	(0xFFFFFFFF)   /*!< @brief activity id illegal value */


/** @brief activity info */
typedef struct XACTIVITY_INFO_
{
	XULONG	        activity_id;                             /*!< @brief activity id */
	XACTIVITY_TYPE  activity_type;                           /*!< @brief activity type */
	char            activity_name[MW_MAX_ACTIVITY_NAME_LEN]; /*!< @brief activity name string */
	char            node_name[MW_MAX_NODE_NAME_LEN];         /*!< @brief node name string */
} XACTIVITY_INFO;


/*****************************************************************************/
/* device definitions */

/** @brief device type */
typedef enum XDEVICE_TYPE_
{
    XDEVICE_TYPE_UNDEF = 0,

    XDEVICE_TYPE_REMUX, /*!< @brief remux device */
    XDEVICE_TYPE_RASP,  /*!< @brief rasp device */
    XDEVICE_TYPE_CWP,  /*!< @brief cwp device */
    XDEVICE_TYPE_CAP,  /*!< @brief cap device */
    XDEVICE_TYPE_DESC, /*!< @brief desc device */
    XDEVICE_TYPE_SC,    /*!< @brief smart card device */
    XDEVICE_TYPE_TSCHANNEL, /*!< @brief tschannel device */
    XDEVICE_TYPE_SECONDARY_SCRAMBLING,  /*!< @brief secondary scrambling device */
    XDEVICE_TYPE_SECONDARY_SCRAMBLING_CHANNEL,  /*!< @brief secondary scrambling channel device */
    XDEVICE_TYPE_SECONDARY_SCRAMBLING_ATTACH,   /*!< @brief secondary scrambling attach device */
    XDEVICE_TYPE_ECM_CORRUPTOR,   /*!< @brief ecm corruptor device */
    XDEVICE_TYPE_SCREADER,    /*!< @brief smart card reader device */

    XDEVICE_TYPE_LAST /* dummy - last enum value */
} XDEVICE_TYPE;


#define XDEVICE_ID_ILLEGAL	(0xFFFFFFFF)   /*!< @brief device id illegal value */


/** @brief device reference

   Ususally, at least one of the device_id/pid fields will have a legal value in order to refer to the requested
   device. If both are illegal value (#XDEVICE_ID_ILLEGAL, #XMW_PID_ILLEGAL), this type refers to the default (or
   the only) device of that device type that is on the Xconnection. */

typedef struct XDEVICE_REF_
{
	XDEVICE_TYPE    device_type; /*!< @brief  device type */
	XULONG          device_id;   /*!< @brief  instance of the device */
    XULONG          pid;         /*!< @brief  the pid/scid to which the device is
                                    attached */
} XDEVICE_REF;


/** @brief device info */
typedef struct XDEVICE_INFO_
{
	XULONG          device_id;                           /*!< @brief   instance of the device */
	XDEVICE_TYPE    device_type;                         /*!< @brief   device type */
	char            device_name[MW_MAX_DEVICE_NAME_LEN]; /*!< @brief   device name string */
} XDEVICE_INFO;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Gets information about the stream that is running on the xconnection.
    @param[in] connection  The connection for which the information is requested
    @param[out] pStream_info  Pointer to the returned stream information
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_CONN_GetStreamComponentInfo(), XMW_CONN_GetMWInfo()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_GetStreamInfo (_in_  XCONNECTION		 connection,
                                _out_ XSTREAM_INFO		*pStream_info /* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Checks if a stream component of a given reference is currently running on the xconnection, and
                and gets middleware information about the running component.
    @param[in] connection  The connection for which the information is requested.
    @param[in] pComponent_ref  Pointer to the reference to the queried component, or #XNULL to query about the "default" component
    @param[out] pIs_running   XTRUE if such a component is currently running in the stream, XFALSE if not
    @param[out] pComponent_info   Pointer to the returned component information
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XMW_CONN_GetStreamInfo(), XMW_CONN_QueryStreamComponent()

	Currently running means that the connection is
	actually running, that the stream is running, or if the connection is not currently running, this stream
	will be running after the call to XMW_CONN_Run().
    @Called_By XTV PVR Services
*/
XSTATUS XMW_CONN_GetStreamComponentInfo (_in_  XCONNECTION		        connection,
                                         _in_  MW_STREAM_COMPONENT_REF 	*pComponent_ref /* \XRPC IN */,
                                         _out_ XBOOL        			*pIs_running /* \XRPC OUT */,
                                         _out_ XSTREAM_COMPONENT_INFO	*pComponent_info /* \XRPC OUT */);
/*===========================================================================*/

/* \XRPC_OFF */
/*===========================================================================*/
/** @brief Get activity and client node name from the xconnection.
    @param[in] connection  XConnection for which to get the PID
    @param[out] pActivityInfo Pointer to the activity info data structure associated
                         with this xconnection.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

	Names are NULL terminated strings. Length of strings is up to #MW_MAX_NODE_NAME_LEN
 	and #MW_MAX_ACTIVITY_NAME_LEN (defined above). The caller will actualy send an array and the
    activity/nodeName will be copied to it.
*/
XSTATUS XMW_CONN_GetActivityInfo (_in_   XCONNECTION      connection,
                                  _out_  XACTIVITY_INFO  *pActivityInfo /* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief get the information on the requested device for the given XConnection
    @param[in] connection Xconnection relevant for the request
    @param[in] pDevice_ref pointer to the reference of the requested device
    @param[out] pDeviceInfo : Pointer to the structure in which the info will be put.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS XMW_CONN_GetDeviceInfo(_in_   XCONNECTION    connection,
                               _in_   XDEVICE_REF   *pDevice_ref /* \XRPC IN */,
                               _out_  XDEVICE_INFO  *pDeviceInfo /* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief allocate a device on the Xconnection
    @param[in] connection Xconnection relevant for the request
    @param[in] pDevice_ref pointer to the reference of the requested device
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS XMW_CONN_AllocateDevice(_in_   XCONNECTION    connection,
                                _in_   XDEVICE_REF   *pDevice_ref /* \XRPC IN */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief release a previously allocated device
    @param[in] connection It's the Xconnection relevant for the request
    @param[in] pDevice_ref Pointer to the reference of the requested device
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS XMW_CONN_ReleaseDevice(_in_   XCONNECTION     connection,
                               _in_   XDEVICE_REF    *pDevice_ref /* \XRPC IN */);
/*===========================================================================*/

 /* @} */

/* \XRPC_ON */
/** @addtogroup x48_time  */
/* @{ */

/*===========================================================================*/
/** @brief Gets the current system time.
    @param[out] pTime   The current time
    @return #XSTATUS_OK             Upon successful completion.
    @return #XSTATUS_NOT_AVAILABLE  If the time is not currently available. The TV
 				Core will notify XTV PVR Services as soon as the time becomes available
 				using the X48_TIME_Notify_Available() notification..
    @return Other #XSTATUS value if an error occurred.
    @see	 X48_TIME_Notify_Available()

    @Called_By XTV PVR Services
*/
XSTATUS XMW_TIME_GetCurrent(_out_ XTIME *pTime /* \XRPC OUT */);
/*===========================================================================*/

 /* @} */


#endif /* _XT_T448_H_ */
