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

/**   
	@brief Initializing xtvliteH.

  	@return  XH_OK if ok, other if error
*===========================================================================*/
XH_STATUS XH_Init(void);

/**   
	@brief Close and clean up.

  	@return  XH_OK if ok, other if error
*===========================================================================*/
XH_STATUS XH_Term(void);


/**   
	@brief Configure a Record session.

    @param[in] tunerNumber 		: Source Tuner to record from.
	@param[in] demux			: demux to use for the record
	@param[in] fileName         : Target File to record to. {SIZECONST(100)}
	@param[in] xConnection 		: xConnection to start record on.
	@param[in] secScrambling    : Descriptor ofSecndary Scramblig
	@param[in] numPids		number of PIDs in the xlPidList.
	@param[in] xlPidList	list of basic es PIDs to configure. {SIZECONST(5)}
    @param[in] stream_config	: stream configuration.
    @param[in] isScrambled		: is stream scrambled or clear.

  	@return  XH_OK if ok, other if error
*===========================================================================*/
XH_STATUS XH_RecordOpen(
		XULONG					tunerNumber,
		XULONG					demux,
        XUCHAR                  *fileName,
		XCONNECTION				xConnection,
		// NEW SS
		XH_SS_DESCRIPTOR		secScrambling,
		XUSHORT					numPids,
       	XL_PID					*xlPidList,
		XL_STREAM_CONFIG	stream_config,
		XULONG			isScrambled,
		XULONG			isAppend);

/**   
	@brief 
		Start a record.

    @param[in] xConnection	 	: xConnection to start the record on.

  	@return  XH_OK if ok, other if error
*===========================================================================*/
XH_STATUS XH_RecordStart(XCONNECTION xConnection);


/**   
	@brief 
		stop a record.

    @param[in] xConnection	 	: xConnection to stop the record on.

  	@return  XH_OK if ok, other if error
*===========================================================================*/
XH_STATUS XH_RecordStop(XCONNECTION xConnection);

/**   
	@brief 
		Close a record session.

    @param[in] xConnection	 	: xConnection to start the record on.

  	@return  XH_OK if ok, other if error
*===========================================================================*/
XH_STATUS XH_RecordClose(XCONNECTION xConnection); 


/**   
	@brief Configure a playback session.

    @param[in] fileName			: Source file to playback from {SIZECONST(100)}
	@param[in] demux				: demux to use for the playback
	@param[in] decoder             : decoder to use for the playback
	@param[in] xConnection 		: xConnection to open playback on.
	@param[in] secScrambling       : Descriptor ofSecndary Scramblig.
	@param[in] numPids		number of PIDs in the xlPidList.
	@param[in] xlPidList	list of basic es PIDs to configure. {SIZECONST(5)}
    @param[in] stream_config	: stream configuration.
    @param[in] isScrambled		: is stream scrambled or clear.

  	@return  XH_OK if ok, other if error
*===========================================================================*/
XH_STATUS XH_PlayOpen(
		XUCHAR					*fileName,
		XULONG					demux,
        XULONG                  decoder,
        XCONNECTION          	xConnection,
		// NEW SS
		XH_SS_DESCRIPTOR		secScrambling,
		XUSHORT					numPids,
       	XL_PID					*xlPidList,
		XL_STREAM_CONFIG	stream_config,
		XULONG			isScrambled
);


/**   
	@brief 
		Starts a playback.

    @param[in] xConnection	 	: xConnection to start the playback on.

  	@return  XH_OK if ok, other if error
*===========================================================================*/
XH_STATUS XH_PlayStart(XCONNECTION xConnection); 


/**   
	@brief 
		Stops a playback.

    @param[in] xConnection	 	: xConnection to start the playback on.

  	@return  XH_OK if ok, other if error
*===========================================================================*/
XH_STATUS XH_PlayStop(XCONNECTION xConnection);

/**   
	@brief 
		Stoping a playback session.

    @param[in] xConnection	 	: xConnection associated with the playback session to close.

  	@return  XH_OK if ok, other if error
*===========================================================================*/
XH_STATUS XH_PlayClose(XCONNECTION	xConnection); 


/**   
	@brief 
		Skipping to a playback point.
    @param[in] xConnection	 	: xConnection associated with the playback session to close.
    @param[in] position	: the value in mili-seconds.
    @param[in] seekMode	: XH_SEEK_ABSOLUTE, XH_SEEK_FORWARD, or XH_SEEK_BACKWORD.

  	@return  XH_OK if ok, other if error
*===========================================================================*/
XH_STATUS XH_Seek(
		XCONNECTION		xConnection,
#ifdef OLD_XTVLITE
		XULONG			position,
#else
        XLONG           position,
#endif
		XH_SEEK_MODE  	seekMode
); 

/**   
	@brief 
		Get playback position.
    @param[in] xConnection	 	: xConnection associated with the playback session to close.
    @param[out] position		: the value in mili-seconds.

  	@return  XH_OK if ok, other if error
*===========================================================================*/
XH_STATUS XH_GetPosition(   XCONNECTION     xCon,
                                XLONG          *position);

/**   
	@brief 
		Skipping to a playback point.
    @param[in] xConnection	 	: xConnection associated with the playback session to close.
    @param[in] speed	: the speed to set.
    @param[in] seekMode	: XH_SEEK_ABSOLUTE, XH_SEEK_FORWARD, or XH_SEEK_BACKWORD.

  	@return  XH_OK if ok, other if error
*===========================================================================*/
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


/**   
	@brief 
		Configure a live session.

    @param[in] tunerNumber 		: Source Tuner.
    @param[in] demux		 	: demux to use.
    @param[in] decoder          : Target decoder to use.
    @param[in] xConnection 		: xConnection to start record on.
	@param[in] numPids		number of PIDs in the xlPidList.
	@param[in] xlPidList	list of basic es PIDs to configure. {SIZECONST(5)}
    @param[in] stream_config	: stream configuration.
    @param[in] isScrambled		: is stream scrambled or clear.

  	@return  XH_OK if ok, other if error
*===========================================================================*/
XH_STATUS XH_LiveOpen(
		XULONG					tunerNumber,
		XULONG					demux,
        XULONG                  decoder,
		XCONNECTION				xConnection,
		XUSHORT					numPids,
       	XL_PID					*xlPidList,
		XL_STREAM_CONFIG	stream_config,
		XULONG			isScrambled
);


/**   
	@brief
		Start live.

    @param[in] xConnection	 	: xConnection to start the live viewing on.

	@return  XH_OK if ok, other if error
*===========================================================================*/
XH_STATUS XH_LiveStart(XCONNECTION xConnection); 

/**   
	@brief
		stop live.

    @param[in] xConnection	 	: xConnection to start the live viewing on.

	@return  XH_OK if ok, other if error
*===========================================================================*/
XH_STATUS XH_LiveStop(XCONNECTION xConnection); 

/**   
	@brief
		Close a live session.

    @param[in] xConnection	 	: xConnection to start the live viewing on.

	@return  XH_OK if ok, other if error
*===========================================================================*/
XH_STATUS XH_LiveClose(XCONNECTION xConnection); 


/*===========================================================================*/
void SetValidCWReceived(XBOOL didIt);
/*===========================================================================*/

/*===========================================================================*/
XBOOL GetValidCWReceived(void);
/*===========================================================================*/

/*===========================================================================*/
XH_STATUS XtvLiteHPrintVer(void);
/*===========================================================================*/

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* XTV_LITEH_H */

