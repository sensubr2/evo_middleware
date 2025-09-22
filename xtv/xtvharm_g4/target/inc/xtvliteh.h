/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
	XtvLite High level Interface

 	Created by Shlomi Rosenberg Jul 2003
    Changed by Peter Yastrebenetsky Jan 2005, ver G4

\*****************************************************************************/
#ifndef _XTVLITEH_H_
#define _XTVLITEH_H_

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */

#include "xtvlite.h"
#include "harmonizer.h"
#include "ms.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* return statuses */
#define MIN_XH_ERROR_STATUS 100
typedef enum {
	XH_OK,
	XH_ERROR,
	XH_NO_FREE_XCONNECTION_SLOTS,
	XH_XCONNECTION_SLOT_NOT_FOUND,
	XH_ALREADY_INITIALIZED,
	XH_DES_PARAMETERS_SET_FAILED,
	XH_MAX_CONNECTION_COUNT_EXCEED = MIN_XH_ERROR_STATUS
}XH_STATUS;

/* Descriptor containing the set of SCIDs/PIDs for a Record/Playback session */
/* Includes a flag for recording without waiting for the valid CW */

typedef struct _xh_program_descriptor
{
	XUSHORT	numPids;
	XL_PID	pidList[XL_MAX_PIDS];
	XULONG	isScrambled;
	XULONG  isAppend;
	XULONG  isValidCWNeeded;
} XH_PROGRAM_DESCRIPTOR;

typedef struct _xconnection_descriptor
{
	XCONNECTION 			xConnection;
	XH_PROGRAM_DESCRIPTOR   xhProgramDescriptor;
} XCONNECTION_DESCRIPTOR;

// NEW SS
#define MAX_SS_KEY_SIZE 8
// Descriptor of the SS - Secondary Scrmbling 
typedef struct _SS_Descriptor
{
	XUCHAR   isEnable;
	XUCHAR   isInit;
	XUCHAR 	 SSType;
	XUCHAR   BaseKey[MAX_SS_KEY_SIZE];
	XUCHAR   ReadKey[MAX_SS_KEY_SIZE];
	XUCHAR   WriteKey[MAX_SS_KEY_SIZE];
}XH_SS_DESCRIPTOR;


#define WAIT_FOR_CW_TIMEOUT				10

/* Seek modes */
#ifdef OLD_XTVLITE
/* The old seek mode structure for calling the XtvLite old API. */
typedef enum xh_seek_mode
{
	XH_SEEK_ABSOLUTE,
	XH_SEEK_FORWARD,
	XH_SEEK_BACKWARD
} XH_SEEK_MODE;
#else
/* The new seek mode structure for calling the XtvLite new API. */
  typedef enum xh_seek_mode
  {
	XH_SEEK_START,
	XH_SEEK_CURRENT,
	XH_SEEK_END
  } XH_SEEK_MODE;
#endif


/* speed definitions */
#define	XH_SPEED_PAUSE	0
#define	XH_SPEED_NORMAL 1000

/* Other definitions */
#define XH_INVALID_VAL          0xFFFFFFFF

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
XH_STATUS XH_Init(void); /*!<
	\Description:
  		Initializing xtvliteH.

  	\Parameters:
		None.

	\Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XH_STATUS XH_Term(void); /*!<
	\Description:
  		Close and clean up.

  	\Parameters:
		None.

	\Returns:
		None.
\*===========================================================================*/

/*===========================================================================*/
XH_STATUS XH_RecordOpen(
		XULONG					tunerNumber,
		XULONG					demux,
        XUCHAR                  *fileName,
		XCONNECTION				xConnection,
		// NEW SS
		XH_SS_DESCRIPTOR		secScrambling
);/*!<
	\Description:
  		Configure a Record session.

  	\Parameters:
		TunerNumber 		: Source Tuner to record from.
		demux				: demux to use for the record
        FileName            : Target File to record to.
		xConnection 		: xConnection to start record on.
		secScrambling       : Descriptor ofSecndary Scramblig

	\Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XH_STATUS XH_RecordStart(XCONNECTION xConnection); /*!<
  \Description:
		Start a record.

  \Parameters:
		XConnIndex	: xConnection to stop.

  \Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XH_STATUS XH_RecordStop(XCONNECTION xConnection); /*!<
  \Description:
		stop a record.

  \Parameters:
		XConnIndex	: xConnection to stop.

  \Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XH_STATUS XH_RecordClose(XCONNECTION xConnection); /*!<
  \Description:
		Close a record session.

  \Parameters:
		XConnIndex	: index in the xConnection array. to stop.

  \Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XH_STATUS XH_PlayOpen(
		XUCHAR					*fileName,
		XULONG					demux,
        XULONG                  decoder,
        XCONNECTION          	xConnection,
		// NEW SS
		XH_SS_DESCRIPTOR		secScrambling
); /*!<
  \Description:
		Configure a playback session.

  \Parameters:
		FileName			: Source file to playback from
		demux				: demux to use for the playback
        decoder             : decoder to use for the playback
		xConnection 		: xConnection to open playback on.
		secScrambling       : Descriptor ofSecndary Scramblig.

  \Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XH_STATUS XH_PlayStart(XCONNECTION xConnection); /*!<
  \Description:
		Start a playback.

  \Parameters:
		XConnIndex	: xConnection to stop.

  \Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XH_STATUS XH_PlayStop(XCONNECTION xConnection); /*!<
  \Description:
		Stop a playback.

  \Parameters:
		XConnIndex	: xConnection to stop.

  \Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XH_STATUS XH_PlayClose(XCONNECTION	xConnection); /*!<
  \Description:
		Stoping a playback session.

  \Parameters:
		XConnection		: index in the xConnection array. to stop.

  \Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/
#ifdef INCLUDE_GET_POSITION_API
XH_STATUS XH_GetPosition(XCONNECTION    xConnection,   XULONG   *position); /*!<
  \Description:
		Get the current position in the active playback associated with an xConnection..

  \Parameters:
		XConnection		: index in the xConnection array. to stop.
		position (out)	: position in miliseconds to set position to.

  \Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/
#endif
/*===========================================================================*/
//XH_STATUS XH_SetPosition_OTT(XCONNECTION    xConnection,  MS_POSITION  position, XBOOL bstartDecoders); 
/*===========================================================================*/
XH_STATUS XH_Seek(
		XCONNECTION		xConnection,
#ifdef OLD_XTVLITE
		XULONG			position,
#else
        XLONG           position,
#endif
		XH_SEEK_MODE  	seekMode
);  /*!<
  \Description:
		Skipping to a playback point.

  \Parameters:
		XConnIndex	: index in the xConnection array.
		position	: the value in mili-seconds.
		seekMode	: XH_SEEK_ABSOLUTE, XH_SEEK_FORWARD, or XH_SEEK_BACKWORD.

  \Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

XSTATUS XH_GetFileDuration(XULONG xcon, XULONG* pFileDuration);
XH_STATUS XH_LiveClose_DTT(XCONNECTION xConnection);
XH_STATUS XH_LiveStart_DTT(XCONNECTION xConnection);
XH_STATUS XH_LiveDTTOpen(

		XULONG					tunerNumber,
		XULONG					demux,
		XULONG					decoder,
		XCONNECTION				xConnection,
		DTTV_MODULATION_PARAMS *DTT_streamConfig
);

/*===========================================================================*/
#ifdef OLD_XTVLITE
XH_STATUS XH_SetSpeed(
		XCONNECTION	 	xConnection,
		XULONG			speed,
		XH_SEEK_MODE  	direction
);
#else
XH_STATUS XH_SetSpeed(
		XCONNECTION	 	xConnection,
		XLONG			speed
);
#endif
/*!<

  \Description:
		Setting playback speed.

  \Parameters:
		XConnIndex	: index in the xConnection array.
		speed		: the speed to set.
		direction	: XL_FORWARD or XL_BACKWARD

  \Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XH_STATUS XH_LiveOpen(
		XULONG					tunerNumber,
		XULONG					demux,
        XULONG                  decoder,
		XCONNECTION				xConnection
);/*!<
	\Description:
  		Configure a live session.

  	\Parameters:
		TunerNumber 		: Source Tuner.
		demux		 		: demux to use.
        decoder             : Target decoder to use.
		xConnection 		: xConnection to start record on.

	\Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XH_STATUS XH_LiveStart(XCONNECTION xConnection); /*!<
  \Description:
		Start live.

  \Parameters:
		XConnIndex	: xConnection to stop.

  \Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XH_STATUS XH_LiveStop(XCONNECTION xConnection); /*!<
  \Description:
		stop live.

  \Parameters:
		XConnIndex	: xConnection to stop.

  \Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XH_STATUS XH_LiveClose(XCONNECTION xConnection); /*!<
  \Description:
		Close a live session.

  \Parameters:
		XConnIndex	: index in the xConnection array. to stop.

  \Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/


XH_STATUS XH_StreamOpen_OTT(
		XUCHAR					*url,
		XULONG					demux,
		XULONG					decoder,
        XCONNECTION          	xConnection,
		XH_SS_DESCRIPTOR		secScrambling
);
XH_STATUS XH_StreamStart_OTT(XCONNECTION xConnection);
XH_STATUS XH_StreamStop_OTT(XCONNECTION xConnection);
XH_STATUS XH_StreamClose_OTT(XCONNECTION xConnection);


XH_STATUS XH_Play_NETOpen(
		XUCHAR					*url,
		XULONG					demux,
		XULONG					decoder,
        XCONNECTION          	xConnection,
		XLONG                   position
		//XH_SS_DESCRIPTOR		secScrambling
);
XH_STATUS XH_Play_NETStart(XCONNECTION xConnection);
XH_STATUS XH_Play_NETStop(XCONNECTION xConnection);
XH_STATUS XH_Play_NETClose(XCONNECTION xConnection);


XH_STATUS XH_NON_TS_Open(
		XUCHAR					*url,
		XULONG					demux,
		XULONG					decoder,
        XCONNECTION          	xConnection,
		XLONG                   position
		//XH_SS_DESCRIPTOR		secScrambling
);
XH_STATUS XH_NON_TS_Start(XCONNECTION xConnection);
XH_STATUS XH_NON_TS_Stop(XCONNECTION xConnection);
XH_STATUS XH_NON_TS_Close(XCONNECTION xConnection);

/*===========================================================================*/
XH_STATUS XH_LiveStop_DTT(XCONNECTION xConnection); /*!<
  \Description:
		stop live DTT.

  \Parameters:
		XConnIndex	: xConnection to stop.

  \Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/


/***************************************************\
 *    DTT R E C O R D    C O N T R O L
\***************************************************/
/*===========================================================================*/
XL_STATUS XL_RecordOpen_DTT(	XCONNECTION 	xCon,
							XULONG			tuner,
							XUCHAR			*fileName,
							XULONG			*fileTag,
			 		   		XULONG			demux,
							XUSHORT			numPids,
                        	XL_PID			*xlPidList,
							XBOOL			isAppend,
							DTTV_MODULATION_PARAMS *DTT_streamConfig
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
XL_STATUS XL_RecordClose_DTT(XCONNECTION xCon);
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
XL_STATUS XL_RecordStart_DTT(XCONNECTION xCon);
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
XL_STATUS XL_RecordStop_DTT(XCONNECTION xCon);
/*!<
	\Description:
  		Stops a recording on the specified xConnection.

  	\Parameters:
		xCon : xConnection to start the record on.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/


/*===========================================================================*/
XH_STATUS XH_RecordOpen_DTT( XULONG					tunerNumber,
							 XULONG					demux,
							 XUCHAR                  *fileName,
							 XCONNECTION				xConnection,
							 // NEW SS
							 XH_SS_DESCRIPTOR		secScrambling,
							 DTTV_MODULATION_PARAMS *DTT_streamConfig
);/*!<
	\Description:
  		Configure a Record session.

  	\Parameters:
		TunerNumber 		: Source Tuner to record from.
		demux				: demux to use for the record
        FileName            : Target File to record to.
		xConnection 		: xConnection to start record on.
		secScrambling       : Descriptor ofSecndary Scramblig

	\Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XH_STATUS XH_RecordStart_DTT(XCONNECTION xConnection); /*!<
  \Description:
		Start a record.

  \Parameters:
		XConnIndex	: xConnection to stop.

  \Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XH_STATUS XH_RecordStop_DTT(XCONNECTION xConnection); /*!<
  \Description:
		stop a record.

  \Parameters:
		XConnIndex	: xConnection to stop.

  \Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XH_STATUS XH_RecordClose_DTT(XCONNECTION xConnection); /*!<
  \Description:
		Close a record session.

  \Parameters:
		XConnIndex	: index in the xConnection array. to stop.

  \Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

XH_STATUS XH_Play_UDPOpen(
		XUCHAR					*url,
		XULONG					demux,
		XULONG					decoder,
        XCONNECTION          	xConnection
		//XH_SS_DESCRIPTOR		secScrambling
);
XH_STATUS XH_Play_UDPStart(XCONNECTION xConnection);
XH_STATUS XH_Play_UDPStop(XCONNECTION xConnection);
XH_STATUS XH_Play_UDPClose(XCONNECTION xConnection);

#ifdef LLT_DRM_OTT

XH_STATUS XH_StreamOpen_LIVE_OTT_DRM(
		XUCHAR					*url,
		char                    *asset_id,
		XULONG					demux,
		XULONG					decoder,
        XCONNECTION          	xConnection,
		XH_SS_DESCRIPTOR		secScrambling);
XH_STATUS XH_StreamStart_LIVE_OTT_DRM(XCONNECTION xConnection);
XH_STATUS XH_StreamStop_LIVE_OTT_DRM(XCONNECTION xConnection);
XH_STATUS XH_StreamClose_LIVE_OTT_DRM(XCONNECTION xConnection);

XH_STATUS XH_LiveOpen_Using_VG_SESSION(
		XULONG					tunerNumber,
		XULONG					demux,
		XULONG					decoder,
		XCONNECTION				xConnection,
		unsigned short network_id,
		unsigned short service_id,
		unsigned short CAS_ID
);
XH_STATUS XH_LiveClose_Using_VG_SESSION(XCONNECTION xConnection);
XH_STATUS XH_LiveStart_Using_VG_SESSION(XCONNECTION xConnection);
XH_STATUS XH_LiveStop_Using_VG_SESSION(XCONNECTION xConnection);

#endif
/*===========================================================================*/
void SetValidCWReceived(XBOOL didIt);
/*===========================================================================*/

/*===========================================================================*/
XBOOL GetValidCWReceived(void);
/*===========================================================================*/

/*===========================================================================*/
XH_STATUS XtvLiteHPrintVer(void);
/*===========================================================================*/
#ifdef XTVSER_FEATURE_XADS
/*===========================================================================*/
#ifdef SOCKET_GLUE_SERVER
XH_STATUS XH_PlaylistLoad(XUCHAR *filename);
#endif
/*===========================================================================*/
#endif
#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* XTV_LITEH_H */

