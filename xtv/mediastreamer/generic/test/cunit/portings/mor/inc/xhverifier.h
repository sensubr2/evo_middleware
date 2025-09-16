/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
	Simplified CaService Interface

	Created by Shlomi Rosenberg Jul 2003
  ===========================================================================
  VSS file:    $Workfile: xhverifier.h $    $Revision: 1 $
  VSS last change:    $Author: Ysabban $    $Date: 6/21/05 10:06a $    $Modtime: 3/24/05 11:39a $

\*****************************************************************************/
#ifndef _XHVERIFIER_H_
#define _XHVERIFIER_H_

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */

/*****************************************************************************\
  \Includes
\*****************************************************************************/
#include "xtvliteh.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* Stream operations */
#ifndef H_N3T008
typedef enum {
   OP_PLAY_LIVE,
   OP_RECORD,
   OP_PLAY_BACK,
   OP_PREPARE_PLAY_LIVE,
   OP_PREPARE_RECORD,
   OP_PREPARE_PLAY_BACK
} STREAM_OPERATION;
#endif	/* H_N3T008 */

/* Actions */
typedef enum {
	XH_ADD,
	XH_ENABLE,
	XH_UPDATE
} XH_ACTION;

/* Stream type definisions for when adding a service component to the verifier */
#define CHANNEL_CONTAINES_VIDEO	0x80000000	/* bit 31 set: there is video on the channel */
#define CHANNEL_CONTAINES_AUDIO	0x40000000  /* bit 30 set: there is audio on the channel */
#define CHANNEL_CONTAINES_DATA	0x20000000  /* bit 29 set: there is data on the channel */
#define CHANNEL_CONTAINES_AUX	0x10000000  /* bit 28 set: there is data on the channel */
#define THIS_ES_IS_VIDEO		0x00000080  /* bit 7 set: this es is video */
#define THIS_ES_IS_AUDIO		0x00000040  /* bit 6 set: this es is audio */
#define THIS_ES_IS_DATA			0x00000020  /* bit 5 set: this es is data */
#define THIS_ES_IS_AUX 			0x00000010  /* bit 4 set: this es is data */

#define XH_VIDEO_ES_TYPE 	    (CHANNEL_CONTAINES_VIDEO + CHANNEL_CONTAINES_AUDIO + THIS_ES_IS_VIDEO)
#define XH_AUDIO_ES_TYPE 	    (CHANNEL_CONTAINES_VIDEO + CHANNEL_CONTAINES_AUDIO + THIS_ES_IS_AUDIO)
#define XH_VIDEO_ONLY_ES_TYPE 	(CHANNEL_CONTAINES_VIDEO + THIS_ES_IS_VIDEO)
#define XH_AUDIO_ONLY_ES_TYPE 	(CHANNEL_CONTAINES_AUDIO + THIS_ES_IS_AUDIO)

/* Definitions for internal use. */
#define XH_VIDEO_CHANNEL        1
#define XH_AUDIO_CHANNEL        2

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
XH_STATUS XH_CaServiceInit(void); /*!<
	\Description:
  		Initialize the CA services.

  	\Parameters:
		None.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/


/*===========================================================================*/
XH_STATUS XH_CaServiceStart(
		XH_ACTION				action,
		STREAM_OPERATION		operation,
		unsigned long			xConnection,
		XH_PROGRAM_DESCRIPTOR*	xhProgramDescriptor
); /*!<
	\Description:
  		Starting a CA program session.

  	\Parameters:
		action	   			: CA action (see XH_ACTION).
		operation 			: Stream operation (see STREAM_OPERATION).
		xConnection 		: xConnection to assign the program to.
		xhProgramDescriptor	: Program data.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/


/*===========================================================================*/
XH_STATUS XH_CaServiceStop(
		XH_ACTION				action,
		STREAM_OPERATION		operation,
		unsigned long			xConnection,
		XH_PROGRAM_DESCRIPTOR*	xhProgramDescriptor
); /*!<
	\Description:
  		Stoping a CA program session.

  	\Parameters:
		action	   			: CA action (see XH_ACTION).
		operation 			: Stream operation (see STREAM_OPERATION).
		xConnection 		: xConnection assigned to the program.
		xhProgramDescriptor	: Program data.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XH_STATUS XH_EmmsStart(
		unsigned long			xConnection,
		XUSHORT                 emmPid
); /*!<
	\Description:
  		Start EMM reception on an xConnection.

  	\Parameters:
		xConnection     : xConnection to recieve on.
		emmPid          : EMM pid.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XH_STATUS XH_EmmsStop(
		unsigned long			xConnection
); /*!<
	\Description:
  		Stop EMM reception on an xConnection.

  	\Parameters:
		xConnection     : xConnection to recieve on.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
void PrintXHVerifierVer(void);
/*===========================================================================*/

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* XTV_LITEH_H */
