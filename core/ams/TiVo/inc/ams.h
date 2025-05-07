/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  TiVo AMS interface.
*  File Name           :  ams.h
*  Author              :  L.Rosin
*  Originated          :  21-7-2009
*
*  Description         :  AMS ...
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
* 
*
******************************************************************************/
#ifndef AMS_AMSAPI_H
#define AMS_AMSAPI_H

/*****************************************************************************/
/* from  xtvtypes.h                                                          */
/*****************************************************************************/
/* basic types */

#ifndef XNULL
#define XNULL ((void *)0)   /*!< @brief Null pointer value */
#endif

typedef	signed char		XCHAR;      /*!< @brief Signed    8 bit quantity  */
typedef	unsigned char	XUCHAR;     /*!< @brief Unsigned  8 bit quantity  */
typedef	signed short	XSHORT;     /*!< @brief Signed   16 bit quantity  */
typedef	unsigned short	XUSHORT;    /*!< @brief Unsigned 16 bit quantity  */
typedef	signed long		XLONG;      /*!< @brief Signed   32 bit quantity  */
typedef	unsigned long	XULONG;     /*!< @brief Unsigned 32 bit quantity  */

/** @brief boolean type */
typedef enum xbool
{
    XFALSE = 0U,    /*!< @brief FALSE */
    XTRUE  = 1U     /*!< @brief TRUE */
} XBOOL;

/** @brief Null-terminated string {SIZENULL}*/
typedef XUCHAR*     XSTRING           /* \XRPC_T SIZENULL */ ;

/** @brief General handle */
typedef  XULONG     XHANDLE;

/** @brief Structure that defines the time in the system. */
typedef struct XTIME_
{
    XULONG time;    /*!< @brief The standard ANSI time in seconds (from Jan 1970) */
    XULONG milli;   /*!< @brief The number of milliseconds, if the TOD clock supports it, 0 otherwise.*/
} XTIME;

#define XTIME_NULL  {0U,0U} /*!< @brief Null value for #XTIME */

/*****************************************************************************/
/* from  x37_gen.h                                                           */
/*****************************************************************************/
/* XQUOTA definitions section */
#define XQUOTA_ID_DEFAULT		(0) /*!< @brief The default quota ID. */
#define XQUOTA_ID_USER			(1) /*!< @brief The user quota ID. */
#define XQUOTA_ID_NETWORK		(2) /*!< @brief The  network quota ID */

/*****************************************************************************/

/*****************************************************************************/
/* TiVo porting headers                                                      */
/*****************************************************************************/
extern "C" {
	#include "xi64h.h"
	#include "porting.h"
	#include "p_tivohr_timer.h"
	#include "tivo_os.h"
}
/*****************************************************************************/
#include "ams_tivo_api.h"
#ifdef AMS_DEBUG
const char _AmsApiStatusName[AMS_API_STATUS_LAST+1][32] =
{
	"AMS_API_STATUS_OK",
	"AMS_API_STATUS_FAILURE",
	"AMS_API_WRONG_PARAM",
	"AMS_API_QUEUE_FULL",
	"AMS_API_NOT_INITIALIZED",
	"UNDEFINED_AMS_API_EVENT"
};

const char _AmsApiEventName[AMS_API_EVENT_TYPE_LAST+1][32] =
{
	"NO_AMS_API_EVENT",
	"AMS_API_EVENT_TYPE_POWER_UP", /* STB power up */
	"AMS_API_EVENT_TYPE_PROGRAM_ON", /* Tune to the channel */
	"AMS_API_EVENT_TYPE_PROGRAM_OFF", /* Tune away from the channel */
	"AMS_API_EVENT_TYPE_LIVE_OFF", /* Live connection destroyed */
	"AMS_API_EVENT_TYPE_STANDBY_IN", /* Enter standby mode */
	"AMS_API_EVENT_TYPE_STANDBY_OUT", /* Exit standby mode */
	/* Audio, Video, and Data Stream Events */
	"AMS_API_EVENT_TYPE_STREAM_ON", /* Open new stream */
	"AMS_API_EVENT_TYPE_STREAM_OFF", /* Close stream */
	/* Playback Events */
	"AMS_API_EVENT_TYPE_PLAY_ON", /* Start playback */
	"AMS_API_EVENT_TYPE_OFFSET", /* Change play location */
	"AMS_API_EVENT_TYPE_SPEED", /* Change speed  */
	"AMS_API_EVENT_TYPE_PLAY_EOF", /* End of playback file */
	"AMS_API_EVENT_TYPE_PLAY_OFF", /* Play connection destroyed */
	/* DVR Events */
	"AMS_API_EVENT_TYPE_RECORDING", /* Recording action */
	"AMS_API_EVENT_TYPE_DELETION", /* Event deleted from the disk */
	/* STB Events */
	"AMS_API_EVENT_TYPE_SIGNAL_LOSS", /* Signal loss */
	"AMS_API_EVENT_TYPE_SIGNAL_LOCK", /* Signal lock */
	/* Application Events */
	"AMS_API_EVENT_TYPE_APP_START", /* Application launch */
	"AMS_API_EVENT_TYPE_APP_END", /* Application exit */
	"AMS_API_EVENT_TYPE_APP_DATA", /* Application send data */

	"UNDEFINED_AMS_API_EVENT"
};
#endif /* AMS_DEBUG */
char* getAmsApiEventName(AMS_API_EVENT_TYPE);
char* getAmsApiStatusName(AMS_API_STATUS);

#endif /*AMS_AMSAPI_H*/

