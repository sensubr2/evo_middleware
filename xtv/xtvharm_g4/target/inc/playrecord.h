/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
	Entry point to all Play/Record testing related messages

 	Created by Shlomi Rosenberg Jul 2003
    Changed by Peter Yastrebenetsky Jan 2005, ver G4
\*****************************************************************************/
#ifndef _PLAYRECORD_H_
#define _PLAYRECORD_H_

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* PlayRecord Parser Message Types  */
#define PLAYRECORD_INIT				1
#define	PLAYRECORD_TERM             2
#define	PLAYRECORD_RECORD_OPEN      3
#define	PLAYRECORD_RECORD_CLOSE     4
#define	PLAYRECORD_PLAY_OPEN        5
#define	PLAYRECORD_PLAY_CLOSE       6
#define	PLAYRECORD_SEEK             7
#define	PLAYRECORD_SET_SPEED        8
#define	PLAYRECORD_LIVE_OPEN        9
#define	PLAYRECORD_LIVE_CLOSE       10
#define PLAYRECORD_EMMS_START       11
#define PLAYRECORD_EMMS_STOP        12
#define PLAYRECORD_CUT_FILE         13 
#define PLAYRECORD_DIVIDE_FILE      14 
#define PLAYRECORD_RESET_TIME_BASE  15 
#define PLAYRECORD_GET_DURATION     16 
#define PLAYRECORD_DIVIDE_FILE_TO_2 17 
#define PLAYRECORD_GET_POSITION     18 
	

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
XSTATUS PlayRecordMessageParser(HARM_MSG *item); /*!<
	\Description:
  		Entry point to all Play/Record testing related messages.

  	\Parameters:
		msg: the message to process;

	\Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
void PlayRecordPrintVer( void ); /*!<
	\Description:
  		Print the version strings of the PlayRecord harmonizer module.

  	\Parameters:
		None.

	\Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/
XSTATUS RecordStop		(XCONNECTION			xCon);
XSTATUS PlayStop		(XCONNECTION			xCon);
XSTATUS LiveStop		(XCONNECTION			xCon);
XSTATUS LiveStop_DTT		(XCONNECTION			xCon);

XSTATUS LiveStartEx(XH_PROGRAM_DESCRIPTOR	*xhProgramDescriptor,
					XL_STREAM_CONFIG		*streamConfig,
					XULONG			       	tunerNumber,
					XULONG			       	demux,
					XULONG                  decoder,
					XCONNECTION		       	xCon);
XSTATUS PlayStartEx(XH_PROGRAM_DESCRIPTOR	*xhProgramDescriptor,
					XL_STREAM_CONFIG		*streamConfig,
					XUCHAR					*fileName,
					XH_SS_DESCRIPTOR		*secScrambling,
					XULONG			       	demux,
					XULONG                  decoder,
					XCONNECTION		       	xCon,
					XULONG speed,
					XH_SEEK_MODE seek_mode,
					XLONG poisition);
XSTATUS DivideStartEx(XUCHAR *recordDirName,
					  XUCHAR *newRecordDirName,
					  XULONG origin,
					  XULONG timeOffset);
XSTATUS RecordStartEx(	XH_PROGRAM_DESCRIPTOR	*xhProgramDescriptor,
						XL_STREAM_CONFIG		*streamConfig,
						XUCHAR					*fileName,
						XH_SS_DESCRIPTOR		*secScrambling,
						XULONG					tunerNumber,
						XULONG			       	demux,
						XCONNECTION		       	xCon);
XSTATUS CutStartEx(XUCHAR *recordDirName,
				  XULONG origin,
				  XULONG timeOffset);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _PLAYRECORD_H */

