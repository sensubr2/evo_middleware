/*===========================================================================*/
/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
/*===========================================================================*/

#ifndef _INC_XTT_048_STUB
#define _INC_XTT_048_STUB

#include "xtvtypes.h"

typedef enum MW_XSTREAM_TYPE_ 
{
    XVIDEO_T,
    XAUDIO_T,
    XSUBTITLE_T,
	XTELETEXT_T
} MW_XSTREAM_TYPE;

typedef MW_XSTREAM_TYPE XSTREAM_TYPE;

typedef struct MW_STREAM_COMPONENT_REF_
{
    MW_XSTREAM_TYPE         stream_type;        /* type of stream */
} MW_STREAM_COMPONENT_REF;

typedef struct MW_STREAM_DATA_
{
    XULONG reserved;
} MW_STREAM_DATA;

typedef struct MW_STREAM_COMPONENT_DATA_
{
    MW_XSTREAM_TYPE         stream_type; /* type of stream */
	XULONG					stream_tag;  /* OpenTV stream tag */
} MW_STREAM_COMPONENT_DATA;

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


/*===========================================================================*/
/** @brief Checks if a stream component of a given reference is currently running on the xconnection, and
                and gets middleware information about the running component.
    @param[in] connection  The connection for which the information is requested.
    @param[in] pComponent_ref  Pointer to the reference to the queried component, or #XNULL to query about the "default" component
    @param[out] pIs_running   XTRUE if such a component is currently running in the stream, XFALSE if not
    @param[out] pComponent_info   Pointer to the returned component information
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
/*===========================================================================*/
XSTATUS XMW_CONN_GetStreamComponentInfo (XCONNECTION		        connection,
                                         MW_STREAM_COMPONENT_REF 	*pComponent_ref,
                                         XBOOL        				*pIs_running,
                                         XSTREAM_COMPONENT_INFO		*pComponent_info);

/*===========================================================================*/
/** @brief Gets xconnection from the identifying MW tag.
    @param[in] tag  MW tag identifying the connection
    @param[out] pConnection   The xconnection matching the tag
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
/*===========================================================================*/
XSTATUS XMW_CONN_GetFromTag (XCONNECTION	tag,
							 XCONNECTION	*pConnection);

/*===========================================================================*/
/** @brief Gets the current system time.
    @param[out] pTime   The current time
    @return #XSTATUS_OK             Upon successful completion.
    @return #XSTATUS_NOT_AVAILABLE  If the time is not currently available. The TV
 				Core will notify XTV PVR Services as soon as the time becomes available
 				using the X48_TIME_Notify_Available() notification..
    @return Other #XSTATUS value if an error occurred.
*/
/*===========================================================================*/
XSTATUS XMW_TIME_GetCurrent(XTIME *pTime);

#endif /*_INC_XTT_048_STUB*/