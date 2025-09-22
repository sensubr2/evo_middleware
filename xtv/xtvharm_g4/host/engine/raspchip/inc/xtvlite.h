/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  XtvLite Driver Interface should be implemented by STB manufacturer
  to provide possibility to check STB compatibility with XTV system of NDS.
  It is simple, but provides basic XTV functionality as follows:

    XL_STATUS XL_Init();

	Record Control
	---------------------------
	XL_STATUS XL_RecordOpen();
	XL_STATUS XL_RecordClose();
	XL_STATUS XL_RecordStart();
	XL_STATUS XL_RecordStop();

	Playback Control
	---------------------------
	XL_STATUS XL_PlayOpen();
	XL_STATUS XL_PlayClose();
	XL_STATUS XL_PlayStart();
	XL_STATUS XL_PlayStop();
	XL_STATUS XL_PlaySetPosition();
	XL_STATUS XL_PlaySetSpeed();

	Live Control
	---------------------------
	XL_STATUS XL_LiveOpen();
	XL_STATUS XL_LiveClose();
	XL_STATUS XL_LiveStart();
	XL_STATUS XL_LiveStop();

   Harmonier Utility Functions
   ----------------------------
   XL_STATUS HARMONIZER_ GetXConStreamConfig();
   XL_STATUS HARMONIZER_GetXConConfig();

  Created by Shlomi Rosenberg Jul 2003
  ===========================================================================
  VSS file:    $Workfile: xtvlite.h $    $Revision: 2 $
  VSS last change:    $Author: Obental $    $Date: 7/21/05 12:42p $    $Modtime: 7/21/05 12:42p $

\*****************************************************************************/
#ifndef _XTVLITE_H_
#define _XTVLITE_H_

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* return statuses */
typedef enum xl_status
{
	XL_OK = 0,
	XL_ERROR
} XL_STATUS;

/* Number of ES */
#define XL_MAX_PIDS		32

/* pid type definitions */
typedef enum xl_pid_type
{
	XL_PID_TYPE_VIDEO,
	XL_PID_TYPE_AUDIO,
	XL_PID_TYPE_PCR,
	XL_PID_TYPE_DATA
} XL_PID_TYPE;

/* pid definitions */
typedef struct xl_pid
{
	XUSHORT		pidType;
	XUSHORT		pid;
	XUSHORT		ecmPid;
} XL_PID;

/* Seek modes */
#ifdef OLD_XTVLITE
typedef enum _xl_seek_mode
{
	XL_SEEK_ABSOLUTE,
	XL_SEEK_FORWARD,
	XL_SEEK_BACKWARD
} XL_SEEK_MODE;
#else
typedef enum _xl_seek_mode
{
	XL_SEEK_START,
	XL_SEEK_CURRENT,
	XL_SEEK_END
} XL_SEEK_MODE;
#endif
/* speed definitions */
#define	XL_SPEED_PAUSE	0
#define	XL_SPEED_NORMAL 1000

/*-----------------12/26/2004 12:50PM---------------
 * New types for the G4 XTV Harmonizer compatibility
 * --------------------------------------------------*/
/*-----------------12/26/2004 12:50PM---------------
 * Transport information
 * --------------------------------------------------*/
typedef enum _xl_transport_type{
    XL_TRANSPORT_DSS,
    XL_TRANSPORT_ATSC,                  /* Subtype of DVB for terrestrial */
    XL_TRANSPORT_MPEG2,                 /* Subtype of DVB for satellite */
    XL_TRANSPORT_LAST
} XL_TRANSPORT_TYPE;

/*
 * Encoding information
 */
typedef enum _xl_encoding_type{
    XL_ENCODING_MPEG2_SD,               /* Standard definition under MPEG2 */
    XL_ENCODING_MPEG2_HD,               /* High definition under MPEG2 */
    XL_ENCODING_AVC_SD,                 /* Standard definition under AVC */
    XL_ENCODING_AVC_HD,                 /* High definition under AVC */
    XL_ENCODING_LAST
} XL_ENCODING_TYPE;

/*
 * Polarity
 */
typedef enum _xl_polarity{
    XL_POLARITY_VERTICAL,
    XL_POLARITY_HORIZONTAL,
    XL_POLARITY_LHCP,                            /* Left hand circular polarization */
    XL_POLARITY_RHCP,                             /* Right hand circular polarization */
    XL_POLARITY_NONE
} XL_POLARITY;

/*
 * FEC rates
 */
typedef enum _xl_fec{
    XL_FEC_1_2,
    XL_FEC_2_3,
    XL_FEC_3_4,
    XL_FEC_5_6,
    XL_FEC_7_8,
    XL_FEC_6_7,
    XL_FEC_NONE = 256
} XL_FEC_RATES;

/*
 * Tuning configurations
 */

typedef struct _xl_tuning_config{
    XULONG frequency;                   /* Frequency to tune to */
    XL_POLARITY polarity;               /* Polarity to use */
    XL_FEC_RATES FEC;                   /* FEC rate */
	XULONG symbol_rate;                 /* Symbol Rate */
} XL_TUNING_CONFIG;

/*
 * Stream configuration
 */

typedef struct _xl_stream_config{
    XL_ENCODING_TYPE coding;            /* Stream coding */
    XL_TRANSPORT_TYPE transport;        /* Stream transport */
    XL_TUNING_CONFIG tuningConfig;      /* Tuning settings' data */
} XL_STREAM_CONFIG;

/*
 * Device number
 */

typedef XULONG XL_DEVICE_NO;

/*
 * Device types
 */

typedef enum _xl_dev_type{
    XL_DEVICE_UNSPECIFIED,
    XL_DEVICE_DEMUX,
    XL_DEVICE_TUNER,
    XL_DEVICE_FILE,
    XL_DEVICE_DECODER
} XL_DEV_TYPE;

/*
 * XConnection device configuration
 */

typedef struct _xl_xcon_device_config{
    XL_DEVICE_NO demux;           /* demux number */
    XL_DEV_TYPE prodType;              /* producer device type */
    XL_DEVICE_NO prodDevice;            /* producer device number */
    XL_DEV_TYPE consType;               /* consumer device type */
    XL_DEVICE_NO consDevice;            /* consumer device number */
} XL_XCON_DEVICE_CONFIG;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
XL_STATUS XL_Init( void );
/*!<
	\Description:
        Initialize the Xtvlite layer.

  	\Parameters:
        None.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/***************************************************\
 *    R E C O R D    C O N T R O L
\***************************************************/
/*===========================================================================*/
XL_STATUS XL_RecordOpen(	XCONNECTION 	xCon,
							XULONG			tuner,
							XUCHAR			*fileName,
							XULONG			*fileTag,
			 		   		XULONG			demux,
							XUSHORT			numPids,
                        	XL_PID			*xlPidList,
							XBOOL			isAppend
); /*!<
	\Description:
  		Open and configure a recording.

  	\Parameters:
		xCon	 	: xConnection to configure the PIDs on.
		tuner		: Tuner device to use.
		fileName	: File to record.
		fileTag 	: Identifier of file opened.
		demux		: demux device to configure the PIDs on.
		numPids		: number of PIDs in the xlPidList.
		*xlPidList	: list of basic es PIDs to configure.
		isAppend	: open the record for append or not.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_RecordClose(XCONNECTION xCon);
/*!<
	\Description:
  		Close a recording session on the specified xConnection.
		Called after recording was stopped to free all recording resources.

  	\Parameters:
		xCon : xConnection associated with the recording session to close.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_RecordStart(XCONNECTION xCon);
/*!<
	\Description:
  		Starts a recording on the specified xConnection.
		It assumes this recording was already configured.

  	\Parameters:
		xCon : xConnection to start the record on.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_RecordStop(XCONNECTION xCon);
/*!<
	\Description:
  		Stops a recording on the specified xConnection.

  	\Parameters:
		xCon : xConnection to start the record on.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/


/***************************************************\
 *    P L A Y B A C K    C O N T R O L
\***************************************************/
/*===========================================================================*/
XL_STATUS XL_PlayOpen(	XCONNECTION		xCon,
				 		XUCHAR			*fileName,
				 		XULONG			*fileTag,
				 		XULONG			decoder,
			 	   		XULONG			demux,
						XUSHORT			numPids,
                       	XL_PID			*xlPidList
); /*!<
	\Description:
  		Open and configure a playback.

  	\Parameters:
		xCon		: xConnection to configure the PIDs on.
		fileName	: File to record.
		fileTag 	: Identifier of file opened.
		decoder		: decoder device to use.
		demux		: demux device to configure the PIDs on.
		numPids		: number of PIDs in the xlPidList.
		*xlPidList	: list of basic es PIDs to configure.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_PlayClose(XCONNECTION xCon);
/*!<
	\Description:
  		Close a playback session on the specified xConnection.
		Called after playback was stopped to free all recording resources.

  	\Parameters:
		xCon : xConnection associated with the playback session to close.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_PlayStart(XCONNECTION xCon);
/*!<
	\Description:
  		Starts a playback on the specified xConnection.
		It assumes this playback was already configured.

  	\Parameters:
		xCon : xConnection to start the playback on.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_PlayStop(XCONNECTION xCon);
/*!<
	\Description:
  		Stops a playback on the specified xConnection.

  	\Parameters:
		xCon : xConnection to start the playback on.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_PlaySetPosition(	XCONNECTION 	xCon,
#ifdef OLD_XTVLITE
                  				XULONG 			position,
#else
                                XLONG          position,
#endif
                  				XL_SEEK_MODE 	seekMode
); /*!<
	\Description:
  		Set position in the active playback associated with an xConnection.

  	\Parameters:
		xCon 		: xConnection associated with a playback.
		position	: position in miliseconds to set position to.
		seekMode	: see XL_SEEK_MODE.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_PlaySetSpeed(	XCONNECTION 	xCon,
#ifdef OLD_XTVLITE
                 		    XULONG	 		speed,
                      		XL_SEEK_MODE 	direction
#else
                            XLONG           speed
#endif
); /*!<
	\Description:
  		Set speed of an active playback associated with an xConnection.

  	\Parameters:
		xCon		: xConnection associated with a playback.
		speed		: speed to set to (Normal == 1000).
		seekMode	: see XL_SEEK_MODE.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/***************************************************\
 *    L I V E    C O N T R O L
\***************************************************/
/*===========================================================================*/
XL_STATUS XL_LiveOpen(	XCONNECTION 			xCon,
				 		XULONG					tuner,
				 		XULONG					decoder,
			 	   		XULONG					demux,
						XUSHORT			numPids,
                       	XL_PID			*xlPidList
); /*!<
	\Description:
  		Open and configure a live viewing.

  	\Parameters:
		xCon		: xConnection to configure the PIDs on.
		tuner		: tuner device to use.
		decoder		: decoder device to use.
		demux		: demux device to configure the PIDs on.
		numPids		: number of PIDs in the xlPidList.
		*xlPidList	: list of basic es PIDs to configure.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_LiveClose(XCONNECTION xCon);
/*!<
	\Description:
  		Close a live viewing session on the specified xConnection.
		Called after live viewing was stopped to free all live viewing resources.

  	\Parameters:
		xCon : xConnection associated with the live viewing session to close.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_LiveStart(XCONNECTION xCon);
/*!<
	\Description:
  		Starts a live viewing on the specified xConnection.
		It assumes this live viewing was already configured.

  	\Parameters:
		xCon : xConnection to start the live viewing on.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_LiveStop(XCONNECTION xCon);
/*!<
	\Description:
  		Stops a live viewing on the specified xConnection.

  	\Parameters:
		xCon : The xconnection on which the live viewing session will be stopped..

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/


   /*-----------------12/26/2004 1:42PM----------------
    * Harmonizer Utility Functions - to be used by the vendor
    * --------------------------------------------------*/

/*===========================================================================*/
XL_STATUS HARMONIZER_GetXConStreamConfig(XCONNECTION xconnection, XL_STREAM_CONFIG *xstreamConfig);
/*!<
   \Description:
        This function returns all the transport settings associated with a single XConnection.
        It returns the transport, stream and tuner settings associated with the XConnection.
   \Parameters
        In Parameters
        *   xconnection
                The XConnection for which the data is needed.
        Out Parameters
        *   xstreamConfig
                Structure containing all the transport and stream settings set for the XConnection.
    \Returns
        XL_OK       This request was successfully processed.
        XL_ERROR    This request failed.
        Other       This request cannot be carried out.
\*===========================================================================*/

/*===========================================================================*/
XL_STATUS HARMONIZER_GetXConConfig(XCONNECTION xconnection, XL_XCON_DEVICE_CONFIG *xconDeviceConfig);
/*!<
   \Description:
        It returns the values COREResolveXconnectionXt function returned in the previous versions of the XTV Harmonizer,
        in a single struct. The COREResolveXconnectionXt function will no longer be implemented as part of the XTV Harmonizer,
        however it will still be supported in the G4 XTV Harmonizer for the backward compatibility with older versions of the
        XTVLite API.
   \Parameters
        In Parameters
        *   xconnection
            The XConnection which should be resolved.
        Out Parameters
        *   xstreamConfig
            Structure containing all the settings set for the XConnection, including demux, source device and target device.
    \Returns
        XL_OK       This request was successfully processed.
        XL_ERROR    This request failed.
        Other       This request cannot be carried out.
\*===========================================================================*/


#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif  /* _XTVLITE_H_ */
