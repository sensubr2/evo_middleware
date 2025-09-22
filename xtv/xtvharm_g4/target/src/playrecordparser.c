/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  PlayRecord main message parser, which recieves the diferent Play Record
  test basic actions.

  Created by Shlomi Rosenberg Jul 2003
  Changed by Peter Yastrebenetsky Jan 2005, ver G4
===========================================================================

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <string.h>
#include <stdlib.h>
#include "xtvtypes.h"
#include "porting.h"
#include "priorities.h"

#include "harmonizer.h"
#include "harmutil.h"
#include "xcom.h"
#include "xdebug_ng.h"  //
#include "xhdebug.h"
#include "xtvlite.h"
#include "xtvliteh.h"
#include "xhverifier.h"

#include "devmgr.h"
#include "rbtest.h"
#include "xtvmaapi.h"
#include "playrecord.h"

#ifdef PRA
	#include "pra.h"
#endif
#ifdef	XTVSER_FEATURE_XADS
	#include "plo_api.h"
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, HARM)
#define FILE_NAME	   		"$Workfile: playrecordparser.c $"
#define FILE_REVISION       "$Revision: 1 $"
#define FILE_DATE           "$Date: 6/21/05 10:06a $"
#ifdef DSS_PLATFORM
#define SYSTEM 	"(DSS)"
#else
#define SYSTEM 	"(DVB)"
#endif
#undef TARGET_MAX_FILE_NAME
#define TARGET_MAX_FILE_NAME		50 //TARGET_MAX_FILE_NAME in xtvlite.h now 
#define	_GROUP_ID_              XDEBUG_G_HARM
#define	_FILE_NAME_             "playrecordparser.c"


/*****************************************************************************\
  \Constants
\*****************************************************************************/
static const char *HelloString		= FILE_DATE" "FILE_REVISION" "FILE_NAME" "SYSTEM;


/*****************************************************************************\
  \Local Function declarations
\*****************************************************************************/
XSTATUS GetRecordData   (XUCHAR					*data,
						 XH_PROGRAM_DESCRIPTOR	*programDescriptor,
						 XULONG					*tunerNumber,
						 XULONG					*demux,
						 XUCHAR					*fileName,
						 XL_STREAM_CONFIG		*streamConfig,
						 XCONNECTION			*xConnection,
						 XH_SS_DESCRIPTOR		*pSecScrambling);

XSTATUS GetCutData      (XCHAR                  *data,
						 XUCHAR                 *fileName,
						 XULONG                 *timeOffset,
						 XULONG                 *origin);

XSTATUS GetDivideData   (XCHAR                  *data,
						 XUCHAR                 *origFileName, 
						 XUCHAR                 *newFileName,
						 XULONG                 *timeOffset,
						 XULONG                 *origin);

XSTATUS GetRecordDirData(XCHAR                  *data, 
						 XUCHAR                 *origFileName);


XSTATUS RecordStart		(HARM_MSG				*msg);
XSTATUS CutStart		(HARM_MSG				*msg); 
XSTATUS DivideStart		(HARM_MSG				*msg); 
XSTATUS DivideTo2Start	(HARM_MSG				*msg); 

XSTATUS ResetTimeStart	(HARM_MSG				*msg); 
XSTATUS GetDurationStart(HARM_MSG				*msg); 


XSTATUS RecordStop		(XCONNECTION			xCon);

XSTATUS GetPlayData     (XUCHAR *data,
                    XH_PROGRAM_DESCRIPTOR *programDescriptor,
                    XUCHAR *fileName,
                    XULONG *demux,
                    XULONG *decoder,
                    XL_STREAM_CONFIG       *streamConfig,
                    XCONNECTION *xConnection,
					// NEW SS
					XH_SS_DESCRIPTOR		*pSecScrambling,
					int *speed,
					XH_SEEK_MODE *seek_mode,
					XLONG *position);

XSTATUS PlayStart		(HARM_MSG				*msg);

XSTATUS PlayStop		(XCONNECTION			xCon);

#ifdef OLD_XTVLITE
XSTATUS GetSeekData     (XUCHAR					*data,
						 XULONG					*position,
						 XH_SEEK_MODE			*seekMode,
						 XCONNECTION			*xConnection);

XSTATUS GetSetSpeedData (XUCHAR					*data,
						 XULONG					*speed,
						 XH_SEEK_MODE			*direction,
						 XCONNECTION			*xConnection);
#else
  XSTATUS GetSeekData     (XUCHAR                 *data,
                           XLONG                  *position,
                           XH_SEEK_MODE           *seekMode,
                           XCONNECTION            *xConnection);

  XSTATUS GetSetSpeedData (XUCHAR                 *data,
                           XLONG                  *speed,
                           XCONNECTION            *xConnection);
#endif

XSTATUS GetLiveData		(XUCHAR					*data,
						 XH_PROGRAM_DESCRIPTOR	*programDescriptor,
						 XULONG					*tunerNumber,
						 XULONG					*demux,
						 XULONG					*decoder,
						 XL_STREAM_CONFIG		*streamConfig,
						 XCONNECTION			*xConnection);

XSTATUS LiveStart		(HARM_MSG				*msg);

XSTATUS LiveStop		(XCONNECTION			xCon);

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
					XLONG position);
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
/************  External functions *********************/
void XHVerifierPrintVer(void);

void DESTESTPrintVer(void);


/*****************************************************************************\
  \Public Function bodies
\*****************************************************************************/

/*===========================================================================*/
XSTATUS PlayRecordMessageParser(HARM_MSG *item)
{
    XH_STATUS           	xhStatus = XH_OK;
    XSTATUS                 status   = X_OK;
#ifdef OLD_XTVLITE
    XULONG       			position;
    XULONG      	 		speed;
#else
    XLONG                   position;
    XLONG                   speed;
#endif
    XH_SEEK_MODE            seekMode;
#ifdef OLD_XTVLITE
    XH_SEEK_MODE            direction = (XH_SEEK_MODE)0;
#endif
    XCONNECTION		       	xConnection;
	XULONG					statusForPCMsg;
    XUSHORT                 emmPid;
	XBOOL			        includingData2PC = XFALSE;
	XUCHAR                  data[HARM_MSG_DATA_LEN];
#ifdef INCLUDE_GET_POSITION_API
	XULONG      	 		displayPosition;
#endif

	XDEBUG_DEFINE_FUNC(PlayRecordMessageParser)
	XDEBUG_HIGH_REPORT_1(0u,"PlayRecordMessageParser(add1=%d).", item->add1);
    //XDEBUG_HIGH_REPORT_1(0u, "PlayRecordMessageParser(add1=%d).", item->add1);

	switch(item->add1)
	{
		case PLAYRECORD_INIT:
            XDEBUG_HIGH_REPORT_0(0u, "PlayRecordMessageParser: PLAYRECORD_INIT.");
			xhStatus = XH_Init();
			break;

		case PLAYRECORD_TERM:
            XDEBUG_HIGH_REPORT_0(0u, "PlayRecordMessageParser: PLAYRECORD_TERM.");
			xhStatus = XH_Term();
			break;

		case PLAYRECORD_RECORD_OPEN:
            XDEBUG_HIGH_REPORT_0(0u, "PlayRecordMessageParser: PLAYRECORD_RECORD_OPEN.");
            status = RecordStart(item);
			DEVMGR_Display();
			break;

		case PLAYRECORD_RECORD_CLOSE:
            XDEBUG_HIGH_REPORT_0(0u, "PlayRecordMessageParser: PLAYRECORD_RECORD_CLOSE.");
		 	xConnection = cutol(&item->data[0], 4);
            status = RecordStop(xConnection);
#ifdef PRA
			if(status == X_OK) PRA_UnSetTestXcons(xConnection);
#endif
			DEVMGR_Display();
			break;

    	case PLAYRECORD_PLAY_OPEN:
            XDEBUG_HIGH_REPORT_0(0u, "PlayRecordMessageParser: PLAYRECORD_PLAY_OPEN.");
            status = PlayStart(item);
			DEVMGR_Display();
			break;

    	case PLAYRECORD_PLAY_CLOSE:
            XDEBUG_HIGH_REPORT_0(0u, "PlayRecordMessageParser: PLAYRECORD_PLAY_CLOSE.");
			xConnection = cutol(&item->data[0], 4);
            status = PlayStop(xConnection);
/*#ifdef PRA
 * moved onto PlayStop sequence end so it will close pra stuff on c2l which calls PlayStop directly
 * and then that stuff can be re-open in LiveStart
			if(status == X_OK) PRA_UnSetTestXcons(xConnection);
#endif
*/
			DEVMGR_Display();
			break;

    	case PLAYRECORD_SEEK:
			GetSeekData(item->data, &position, &seekMode, &xConnection);
			XDEBUG_HIGH_REPORT_2(0u, "PlayRecordMessageParser: PLAYRECORD_SEEK. position=%ld,seekMode=%lu",position, seekMode);
			xhStatus = XH_Seek( xConnection, position, seekMode );
			break;

#ifdef INCLUDE_GET_POSITION_API
    	case PLAYRECORD_GET_POSITION:
            XDEBUG_HIGH_REPORT_0(0u, "PlayRecordMessageParser: PLAYRECORD_GET_POSITION.");
		 	xConnection = cutol(&item->data[0], 4);
            xhStatus = XH_GetPosition(xConnection, &displayPosition);
            if(xhStatus == XH_OK)
			{
				XDEBUG_HIGH_REPORT_1(0u, "PlayRecordMessageParser: PLAYRECORD_GET_POSITION return with display_position = %d msecs", displayPosition);
				memset(&data, 0, HARM_MSG_DATA_LEN);
				ltoc(displayPosition,	&data[0]);
				includingData2PC = XTRUE;
				/*memcpy((void*)data,(void*)displayPosition, 64);*/
			}
			break;
#endif
		case PLAYRECORD_SET_SPEED:
#ifdef OLD_XTVLITE
			GetSetSpeedData(item->data, &speed, &direction, &xConnection);
			XDEBUG_HIGH_REPORT_2(0u, "PlayRecordMessageParser: PLAYRECORD_SET_SPEED. speed=%lu,direction=%lu",speed, direction);
			xhStatus = XH_SetSpeed( xConnection, speed, direction );
#else
            GetSetSpeedData(item->data, &speed, &xConnection);
			XDEBUG_HIGH_REPORT_1(0u, "PlayRecordMessageParser: PLAYRECORD_SET_SPEED. speed=%ld",speed);
			xhStatus = XH_SetSpeed( xConnection, speed);
#endif
			break;

    	case PLAYRECORD_LIVE_OPEN:
            XDEBUG_HIGH_REPORT_0(0u, "PlayRecordMessageParser: PLAYRECORD_LIVE_OPEN.");
            status = LiveStart(item);
			DEVMGR_Display();
			break;

    	case PLAYRECORD_LIVE_CLOSE:
            XDEBUG_HIGH_REPORT_0(0u, "PlayRecordMessageParser: PLAYRECORD_LIVE_CLOSE.");
			xConnection = cutol(&item->data[0], 4);
            status = LiveStop(xConnection);
#ifdef PRA			
			if(status == X_OK) PRA_UnSetTestXcons(xConnection);
#endif			
			DEVMGR_Display();
			break;

        case PLAYRECORD_EMMS_START:
            XDEBUG_HIGH_REPORT_0(0u, "PlayRecordMessageParser: PLAYRECORD_EMMS_START.");
			xConnection = cutol(&item->data[0], 4);
            emmPid      = (XUSHORT)cutol(&item->data[4], 2);
            status = XH_EmmsStart(xConnection, emmPid);
			break;

        case PLAYRECORD_EMMS_STOP:
            XDEBUG_HIGH_REPORT_0(0u, "PlayRecordMessageParser: PLAYRECORD_EMMS_STOP.");
			xConnection = cutol(&item->data[0], 4);
            status = XH_EmmsStop(xConnection);
			break;

        case PLAYRECORD_CUT_FILE:
            XDEBUG_HIGH_REPORT_0(0u, "PlayRecordMessageParser: PLAYRECORD_CUT_FILE.");
            status = CutStart(item);
			break;

        case PLAYRECORD_DIVIDE_FILE:
            XDEBUG_HIGH_REPORT_0(0u, "PlayRecordMessageParser: PLAYRECORD_DIVIDE_FILE.");
            status = DivideStart(item);
			break;

        case PLAYRECORD_RESET_TIME_BASE:
            XDEBUG_HIGH_REPORT_0(0u, "PlayRecordMessageParser: PLAYRECORD_CUT_FILE.");
            status = ResetTimeStart(item);
			break;

        case PLAYRECORD_GET_DURATION:
            XDEBUG_HIGH_REPORT_0(0u, "PlayRecordMessageParser: PLAYRECORD_DIVIDE_FILE.");
            status = GetDurationStart(item);
			break;

        case PLAYRECORD_DIVIDE_FILE_TO_2:
            XDEBUG_HIGH_REPORT_0(0u, "PlayRecordMessageParser: PLAYRECORD_DIVIDE_FILE_TO_2.");
            status = DivideTo2Start(item);
			break;

		default: /* default */
            XDEBUG_HIGH_REPORT_0(0u, "PlayRecordMessageParser: DEFAULT CASE: Please check that the option is enabled (compilation flag).");
   			break;

  	}/*  switch(item->add1) */
	XDEBUG_HIGH_REPORT_2(0u, "PlayRecordMessageParser: xhStatus=%d, status = %d", xhStatus, status);
    statusForPCMsg = ((xhStatus == XH_OK) && (status == X_OK))? 1:0;
	if (includingData2PC == XTRUE)
	{
		if(SendMsg2PC(5 /*Play*/, HARM_MSG_DATA_LEN, item->add1, statusForPCMsg, data) != X_OK)
		return X_ERROR;
	}
	else
	{
		if(SendMsg2PC(5 /*Play*/, 0, item->add1, statusForPCMsg, NULL) != X_OK)
		return X_ERROR;
	}

	return X_OK;
}

/*===========================================================================*/
void PlayRecordPrintVer()
{
	XDEBUG_DEFINE_FUNC(PlayRecordPrintVer)
    XDEBUG_HIGH_REPORT_1(0u, "%s", HelloString);
 	DevMgrPrintVer();
 	XtvLiteHPrintVer();
 	XHVerifierPrintVer();
	DESTESTPrintVer();
}


/*****************************************************************************\
  \Local Function bodies
\*****************************************************************************/
XSTATUS CutStart		(HARM_MSG				*msg)
{
	XCHAR                        recordDirName[TARGET_MAX_FILE_NAME];
    XULONG			       	     timeOffset;
    XULONG			       	     origin;

	/* Get the cut parameters from the GUI into variables */
	GetCutData((XCHAR *)msg->data, (XUCHAR *)recordDirName, &timeOffset, &origin);
	return CutStartEx((XUCHAR *)recordDirName,origin,timeOffset);
}

XSTATUS CutStartEx(XUCHAR *recordDirName,
				  XULONG origin,
				  XULONG timeOffset){
    XSTATUS           		     status = X_OK;
    XULONG                       actualTimeOffset;
	enum XTVMA_OFFSET_ORIGIN     ma_origin = XTVMA_FromStart;
	int i=0;
	
	XDEBUG_DEFINE_FUNC(CutStartEx)
	if(recordDirName==0) return X_ERROR;
	while(i!=30)
	{
		if(recordDirName[i]>='a' && recordDirName[i]<='z')
			recordDirName[i] = recordDirName[i]-'a' + 'A';
		i++;
	}
	
	/*if(recordDirName[0]>='a' && recordDirName[0]<='z')
		recordDirName[0] = recordDirName[0]-'a' + 'A';*/
    XDEBUG_HIGH_REPORT_0(0u, "CutStart().");
	XDEBUG_HIGH_REPORT_3(0u, "CutStart: (file name=%s  time offset=%d origin=%d)", recordDirName, timeOffset, origin );

	/* According to origin value sent from GUI we set the ma_origin of type XTVMA_OFFSET_ORIGIN*/
	if (origin == 0)
	{
		ma_origin = XTVMA_FromStart;
	}
	else if(origin == 2)
	{
		ma_origin = XTVMA_FromEnd;
	}
	else
	{
        XDEBUG_HIGH_REPORT_0(0u, "CutStart()... Wrong origin! set origin to be from begin of file");
		ma_origin = XTVMA_FromStart;
	}

	/* Start the cut process */
	status = XRB_CutStart((XCHAR*)recordDirName, timeOffset, ma_origin, &actualTimeOffset );
	if (status != X_OK)
	{
        XDEBUG_HIGH_REPORT_4(0u,"CutStart: XRB_CutStart(recordDirName=%s timeOffset=%d origin=%d, actualTimeOffset=%d) failed!",recordDirName, timeOffset, origin, actualTimeOffset);
		return X_ERROR;
	}
	/* Resets the time base of the specified file (recordDirName\STREAM.STR)*/
/*  // No need to do that on cut process only after SFRB that the we are saving the whole RB file
	status = XRB_ResetRecTimeBase(recordDirName);
	if (status != X_OK)
	{
        XDEBUG_HIGH_REPORT_1(0u,"CutStart: XRB_ResetRecTimeBase(recordDirName=%s) failed!",recordDirName);
		return X_ERROR;
	}
*/
    XDEBUG_HIGH_REPORT_1(0u, "CutStart: XRB_CutStart successed(actualTimeOffset=%d)",actualTimeOffset);
	return XH_OK;
}
/*---------------------------------------------------------------------------*/
XSTATUS DivideStart		(HARM_MSG				*msg)
{
    
	XCHAR                        recordDirName[TARGET_MAX_FILE_NAME];
	XCHAR                        newRecordDirName[TARGET_MAX_FILE_NAME];
    XULONG			       	     timeOffset;
    XULONG			       	     origin;

	/* Get the divide parameters from the GUI into variables */
    GetDivideData((XCHAR *)msg->data, (XUCHAR *)recordDirName, (XUCHAR *)newRecordDirName, &timeOffset, &origin);
	return DivideStartEx((XUCHAR *)recordDirName, (XUCHAR *)newRecordDirName, origin, timeOffset);
}
XSTATUS DivideStartEx(XUCHAR *recordDirName,
					  XUCHAR *newRecordDirName,
					  XULONG origin,
					  XULONG timeOffset){
	XSTATUS           		     status = X_OK;
	XULONG                       actualTimeOffset;
	enum XTVMA_OFFSET_ORIGIN     ma_origin = XTVMA_FromStart;
	int i=0;
	XDEBUG_DEFINE_FUNC(DivideStartEx)
	if(recordDirName==0 || newRecordDirName==0) return X_ERROR;
	while(i!=30)
	{
		if(recordDirName[i]>='a' && recordDirName[i]<='z')
			recordDirName[i] = recordDirName[i]-'a' + 'A';
		i++;
	}
	XDEBUG_HIGH_REPORT_0(0u, "DivideStart().");
	XDEBUG_HIGH_REPORT_4(0u, "DivideStart: (current recording dir name=%s  new recording dir name=%s time offset=%d origin=%d)", recordDirName, newRecordDirName, timeOffset, origin );

	/* According to origin value sent from GUI we set the ma_origin of type XTVMA_OFFSET_ORIGIN*/
	if (origin == 0)
	{
		ma_origin = XTVMA_FromStart;
	}
	else if(origin == 2)
	{
		ma_origin = XTVMA_FromEnd;
	}
	else
	{
        XDEBUG_HIGH_REPORT_0(0u, "CutStart()... Wrong origin! set origin to be from begin of file");
		ma_origin = XTVMA_FromStart;
	}

	/* Start the cut process */
	status = XRB_DivideStart((XCHAR*)recordDirName, timeOffset, ma_origin,  (XCHAR*)newRecordDirName, &actualTimeOffset );
	if (status != X_OK)
	{
        XDEBUG_HIGH_REPORT_5(0u,"DivideStart: XRB_DivideStart(recordDirName=%s timeOffset=%d origin=%d newRecordDirName=%s actualTimeOffset=%d) failed!",recordDirName, timeOffset, origin, newRecordDirName, actualTimeOffset);
		return X_ERROR;
	}
	/* Resets the time base of the specified file (recordDirName\STREAM.STR)*/
/*  // No need to do that on cut process only after SFRB that the we are saving the whole RB file
	status = XRB_ResetRecTimeBase(recordDirName);
	if (status != X_OK)
	{
        XDEBUG_HIGH_REPORT_1(0u,"DivideStart: XRB_ResetRecTimeBase(newRecordDirName=%s) failed!", newRecordDirName);
		return X_ERROR;
	}
*/
    XDEBUG_HIGH_REPORT_1(0u, "DivideStart: XRB_DivideStart successed(actualTimeOffset=%d)",actualTimeOffset);
	return XH_OK;
}


/*---------------------------------------------------------------------------*/
XSTATUS DivideTo2Start		(HARM_MSG				*msg)
{
    XSTATUS           		     status = X_OK;
	XCHAR                        recordDirName[TARGET_MAX_FILE_NAME];
	XCHAR                        newRecordDirName[TARGET_MAX_FILE_NAME];
    XULONG			       	     timeOffset;
    XULONG			       	     origin;
    XULONG                       actualTimeOffset;
	enum XTVMA_OFFSET_ORIGIN     ma_origin = XTVMA_FromStart;

	XDEBUG_DEFINE_FUNC(DivideTo2Start)
    XDEBUG_HIGH_REPORT_0(0u, "DivideStart().");

	/* Get the divide parameters from the GUI into variables */
    GetDivideData((XCHAR *)msg->data, (XUCHAR *)recordDirName, (XUCHAR *)newRecordDirName, &timeOffset, &origin);
	XDEBUG_HIGH_REPORT_4(0u, "DivideStart: (current recording dir name=%s  new recording dir name=%s time offset=%d origin=%d)", recordDirName, newRecordDirName, timeOffset, origin );

	/* According to origin value sent from GUI we set the ma_origin of type XTVMA_OFFSET_ORIGIN*/
	if (origin == 0)
	{
		ma_origin = XTVMA_FromStart;
	}
	else if(origin == 2)
	{
		ma_origin = XTVMA_FromEnd;
	}
	else
	{
        XDEBUG_HIGH_REPORT_0(0u, "CutStart()... Wrong origin! set origin to be from begin of file");
		ma_origin = XTVMA_FromStart;
	}

	/* Start the cut process */
	status = XRB_DivideTo2(recordDirName, timeOffset, ma_origin,  newRecordDirName, &actualTimeOffset );
	if (status != X_OK)
	{
        XDEBUG_HIGH_REPORT_5(0u, "DivideTo2Start: XRB_DivideTo2(recordDirName=%s timeOffset=%d origin=%d newRecordDirName=%s actualTimeOffset=%d) failed!",recordDirName, timeOffset, origin, newRecordDirName, actualTimeOffset);
		return X_ERROR;
	}
	/* Resets the time base of the specified file (recordDirName\STREAM.STR)*/
/*  // No need to do that on cut process only after SFRB that the we are saving the whole RB file
	status = XRB_ResetRecTimeBase(recordDirName);
	if (status != X_OK)
	{
        XDEBUG_HIGH_REPORT_1(0u,"DivideStart: XRB_ResetRecTimeBase(newRecordDirName=%s) failed!", newRecordDirName);
		return X_ERROR;
	}
*/
    XDEBUG_HIGH_REPORT_1(0u, "DivideTo2Start: XRB_DivideTo2 successed(actualTimeOffset=%d)",actualTimeOffset);
	return XH_OK;
}
/*---------------------------------------------------------------------------*/
XSTATUS ResetTimeStart	(HARM_MSG				*msg)
{
    XSTATUS           		     status = X_OK;
	XCHAR                        recordDirName[TARGET_MAX_FILE_NAME];

	XDEBUG_DEFINE_FUNC(ResetTimeStart)
    XDEBUG_HIGH_REPORT_0(0u, "ResetTimeStart().");

	/* Get the divide parameters from the GUI into variables */
    GetRecordDirData((XCHAR *)msg->data, (XUCHAR *)recordDirName);
	XDEBUG_HIGH_REPORT_1(0u, "ResetTimeStart: (current recording dir name=%s)", recordDirName);

	/* Start the reset time base operation */
	status = XRB_ResetRecTimeBase(recordDirName);
	if (status != X_OK)
	{
        XDEBUG_HIGH_REPORT_1(0u,"ResetTimeStart: XRB_ResetRecTimeBase(recording dir name=%s) failed!", recordDirName);
		return X_ERROR;
	}

    XDEBUG_HIGH_REPORT_0(0u, "ResetTimeStart: XRB_ResetRecTimeBase successed");
	return XH_OK;
}
 
/*---------------------------------------------------------------------------*/
XSTATUS GetDurationStart(HARM_MSG				*msg)

{
    XSTATUS           		     status = X_OK;
	XCHAR                        recordDirName[TARGET_MAX_FILE_NAME];
    XULONG                       actualTimeOffset;

	XDEBUG_DEFINE_FUNC(GetDurationStart)
    XDEBUG_HIGH_REPORT_0(0u, "GetDurationStart().");

	/* Get the divide parameters from the GUI into variables */
    GetRecordDirData((XCHAR *)msg->data, (XUCHAR *)recordDirName);
    XDEBUG_HIGH_REPORT_1(0u, "GetDurationStart: (current recording dir name=%s)", recordDirName);

	/* Start the cut process */
	status = XRB_GetDuration(recordDirName, &actualTimeOffset);
	if (status != X_OK)
	{
        XDEBUG_HIGH_REPORT_1(0u, "GetDurationStart: XRB_GetDuration(recording dir name=%s) failed!", recordDirName);
		return X_ERROR;
	}

    XDEBUG_HIGH_REPORT_1(0u, "GetDurationStart: XRB_GetDuration successed(actualTimeOffset=%d)",actualTimeOffset);
	return XH_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS RecordStart(HARM_MSG *msg)
/*!<
  \Description: Starts a record test.
  \Parameters:
		msg : the host message that came from the parser.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
    XUCHAR                  fileName[TARGET_MAX_FILE_NAME];
    XULONG			       	tunerNumber;
    XULONG			       	demux;
    XCONNECTION		       	xCon;
	XL_STREAM_CONFIG		streamConfig;
	// NEW SS
	XH_SS_DESCRIPTOR		secScrambling;
	XSTATUS status;
	
	XDEBUG_DEFINE_FUNC(RecordStart)
	GetRecordData(msg->data, &xhProgramDescriptor, &tunerNumber, &demux, fileName, &streamConfig, &xCon, &secScrambling);
	
#ifdef PRA	
    char info[60];
	sprintf(info,"Tuner:%lu %s",tunerNumber,fileName);
	if(X_OK != PRA_SetTestXcons(xCon,PRA_XconType_REC,(XUCHAR*)info)){
		XDEBUG_HIGH_REPORT_1(0u, "RecordStart() fail, xCon=%d in use",xCon);
		return X_ERROR; 
	}
#endif	
	status = RecordStartEx(&xhProgramDescriptor,&streamConfig,fileName,&secScrambling,tunerNumber,demux,xCon);
#ifdef PRA	
	if(X_OK != status)
		PRA_UnSetTestXcons(xCon);
#endif
	return status;	
}

XSTATUS RecordStartEx(	XH_PROGRAM_DESCRIPTOR	*xhProgramDescriptor,
						XL_STREAM_CONFIG		*streamConfig,
						XUCHAR					*fileName,
						XH_SS_DESCRIPTOR		*secScrambling,
						XULONG					tunerNumber,
						XULONG			       	demux,
						XCONNECTION		       	xCon){
	XH_STATUS           	xhStatus = XH_OK;
    XSTATUS           		status = X_OK;
	XDEBUG_DEFINE_FUNC(RecordStartEx)
    XDEBUG_HIGH_REPORT_0(0u, "RecordStart().");

	/* Allocate an xConnection in the device manager */
	status = DEVMGR_AllocateXcon( xCon, DEVMGR_ACTION_RECORD, streamConfig, xhProgramDescriptor,LLT_CONNECTION_TYPE_RECORD);
	if (status != X_OK)
	{
        XDEBUG_HIGH_REPORT_1(0u,"RecordStart: DEVMGR_AllocateXcon(xCon=%d) failed!", xCon);
		return X_ERROR;
	}

	/* Configure the recording */
    xhStatus = XH_RecordOpen( tunerNumber, demux, fileName, xCon ,*secScrambling);
	if (xhStatus != XH_OK)
	{
        XDEBUG_HIGH_REPORT_1(0u,"RecordStart: XH_RecordOpen(xCon=%d) failed!", xCon);
		status = DEVMGR_FreeXcon( xCon );
                if (status != X_OK)
		{
                        XDEBUG_HIGH_REPORT_1(0u, "RecordStart: DEVMGR_FreeXcon(xCon=%d) failed", xCon);
                        XDEBUG_HIGH_REPORT_0(0u, "RecordStart: RECOMMEND REBOOT");

		}
		return X_ERROR;
	}

	/* Start the recording */
	xhStatus = XH_RecordStart( xCon );
	if (xhStatus != XH_OK)
	{
        XDEBUG_HIGH_REPORT_1(0u,"RecordStart: XH_RecordStart(xCon=%d) failed!", xCon);
		
		xhStatus = XH_RecordClose( xCon );
		if (xhStatus != XH_OK)
		{
                        XDEBUG_HIGH_REPORT_1(0u,"RecordStart: XH_RecordClose(xCon=%d) failed", xCon);
		}

		status = DEVMGR_FreeXcon( xCon );
                if (status != X_OK)
		{
                        XDEBUG_HIGH_REPORT_1(0u,"RecordStart: DEVMGR_FreeXcon(xCon=%d)  failed", xCon);
                        XDEBUG_HIGH_REPORT_0(0u,"RecordStart: RECOMMEND REBOOT");
 
		}
		return X_ERROR;
	}

	return XH_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS RecordStop(XCONNECTION xCon)
/*!<
  \Description: Stops a record test.
  \Parameters:
		xCon : xConnection to stop.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
    XH_STATUS   xhStatus;
    XSTATUS     status;

	XDEBUG_DEFINE_FUNC(RecordStop)
    XDEBUG_HIGH_REPORT_0(0u, "RecordStop().");

	/* Stop the record */
    xhStatus = XH_RecordStop(xCon);
    if (xhStatus != XH_OK)
	{
        XDEBUG_HIGH_REPORT_1(0u,"RecordStop: XH_RecordStop(xCon=%d) failed!", xCon);
		return X_ERROR;
	}

	/* Close the record session */
    xhStatus = XH_RecordClose(xCon);
    if (xhStatus != XH_OK)
	{
        XDEBUG_HIGH_REPORT_1(0u,"RecordStop: XH_RecordClose(xCon=%d) failed!", xCon);
		return X_ERROR;
	}

	/* Free the connection at the device manager */
	status = DEVMGR_FreeXcon(xCon);
	if (status != XH_OK)
	{
        XDEBUG_HIGH_REPORT_1(0u,"RecordStop: DEVMGR_FreeXcon(xCon=%d) failed!", xCon);
		return X_ERROR;
	}

	return X_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS PlayStart(HARM_MSG *msg)
/*!<
  \Description: Starts a playback test.
  \Parameters:
		msg : the host message that came from the parser.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
    XUCHAR                  fileName[TARGET_MAX_FILE_NAME];
    XULONG			       	demux, decoder;
    XL_STREAM_CONFIG        streamConfig;
	XCONNECTION		       	xCon;
	// NEW SS
	XH_SS_DESCRIPTOR		secScrambling;
	int speed;
	XH_SEEK_MODE seek_mode;
	XLONG position;
	XSTATUS status;
#ifdef	XTVSER_FEATURE_XADS
	PL_TYPE pl_type;
	PL_ID pl_id = ILLEGAL_PL_ID;
	//SO_ENTRY so_entry;
#endif
	XDEBUG_DEFINE_FUNC(PlayStart)
	GetPlayData(msg->data, &xhProgramDescriptor, fileName, &demux, &decoder, &streamConfig, &xCon, &secScrambling, &speed, &seek_mode, &position);
	XDEBUG_HIGH_REPORT_5(0u, "PlayStart got play data: xCon = %d, fileName = %s, speed = %u, seek_mode = %d, position = %d",
												xCon, fileName, speed, seek_mode, position);
	if (strncmp((char *)fileName, "PLO:", 4)==0)
	{
#ifdef XTVSER_FEATURE_XADS
		XDEBUG_HIGH_REPORT_1(0u, "PlayStart() called for playlist file %s",&fileName[4]);
		XH_PlaylistLoad(&fileName[4]);
		PLE_TEST_GetGlobalHandle(&pl_id);
		if (ILLEGAL_PL_ID==pl_id)
		{
			XDEBUG_HIGH_REPORT_1(0u,  "PlayStart() playlist load %s failed", &fileName[4]);
			return X_ERROR;
		}
		if (PLO_GetPlaylistType(pl_id, &pl_type)!=X_OK)
		{
			XDEBUG_HIGH_REPORT_1(0u, "PlayStart() failed: no type for %d pl_id", pl_id);
			return X_ERROR;
		}
		if (pl_type!=E_PL_PLAY)
		{
			return X_OK;
		}
		if (XL_isPB(xCon))
			return X_OK;
		//we get here when loaded a plyback playlist and the playback isn't yet running: so we continue and get the real file to play in lower level: see XL_PlayOpen
#else
		XDEBUG_HIGH_REPORT_1(0u, "PlayStart() failed: %s not supported", fileName);
		return X_ERROR;
#endif //XTVSER_FEATURE_XADS shortcut with no PRA xcon stuff
	}
#ifdef PRA	
	if(X_OK != PRA_SetTestXcons(xCon,PRA_XconType_PB,fileName)){
		XDEBUG_HIGH_REPORT_1(0u, "PlayStart() fail, xCon=%d in use",xCon);
		return X_ERROR; 
	}
#endif
	status = PlayStartEx(&xhProgramDescriptor,&streamConfig,fileName,&secScrambling,demux,decoder,xCon,speed,seek_mode,position);
#ifdef PRA
	if(X_OK != status)
		PRA_UnSetTestXcons(xCon);
#endif
	return status;
}

XSTATUS PlayStartEx(XH_PROGRAM_DESCRIPTOR	*xhProgramDescriptor,
					XL_STREAM_CONFIG		*streamConfig,
					XUCHAR					*fileName,
					XH_SS_DESCRIPTOR		*secScrambling,
					XULONG			       	demux,
					XULONG                  decoder,
					XCONNECTION		       	xCon,
					XULONG speed,
					XH_SEEK_MODE seek_mode,
					XLONG position){
	XH_STATUS  xhStatus = XH_OK;
    XSTATUS    status = X_OK;

	XDEBUG_DEFINE_FUNC(PlayStartEx)
	if(xhProgramDescriptor==0 || streamConfig==0 || fileName==0 || fileName[0]=='\0' || secScrambling==0) return X_ERROR;
	XDEBUG_HIGH_REPORT_0(0u, "PlayStart().");
	/* Allocate an xConnection in the device manager */
    status = DEVMGR_AllocateXcon( xCon, DEVMGR_ACTION_PLAYBACK, streamConfig, xhProgramDescriptor,LLT_CONNECTION_TYPE_PLAYBACK);
	if (status != X_OK)
	{
        XDEBUG_HIGH_REPORT_1(0u, "PlayStart: DEVMGR_AllocateXcon(xCon=%d) failed!", xCon);
		return X_ERROR;
	}

	/* Configure the playback */
    xhStatus = XH_PlayOpen(fileName, demux, decoder, xCon, *secScrambling );
	if (xhStatus != XH_OK)
	{
        XDEBUG_HIGH_REPORT_1(0u,"PlayStart: XH_PlayOpen(xCon=%d) failed!", xCon);
		status = DEVMGR_FreeXcon( xCon );
		if(status != X_OK)
		{
            XDEBUG_HIGH_REPORT_1(0u,"PlayStart: DEVMGR_FreeXcon(xCon=%d) failed!", xCon);
		}
		return X_ERROR;
	}

#ifdef XTVSER_FEATURE_XADS	
{
	if (position || (seek_mode!=
#ifdef OLD_XTVLITE
	XH_SEEK_FORWARD
#else
	XH_SEEK_START
#endif
	))
	XH_Seek( xCon, position, seek_mode );
	if (speed!=1000)
		XH_SetSpeed( xCon, speed);	
} 
#endif

	xhStatus = XH_PlayStart( xCon );
	if (xhStatus != XH_OK)
	{
                XDEBUG_HIGH_REPORT_1(0u,"PlayStart: XH_PlayStart(xCon=%d) failed!", xCon);

		/* Close the playback */
		xhStatus = XH_PlayClose(xCon);
		if (xhStatus != XH_OK)
		{
                        XDEBUG_HIGH_REPORT_1(0u,"PlayStop: XH_PlayClose(xCon=%d) failed!", xCon);
		}

		/* Free the connection at the device manager */
		status = DEVMGR_FreeXcon( xCon );
		if(status != X_OK)
		{
                        XDEBUG_HIGH_REPORT_1(0u,"PlayStart: DEVMGR_FreeXcon(xCon=%d) failed!", xCon);
                        XDEBUG_HIGH_REPORT_0(0u,"RecordStart: RECOMMEND REBOOT");
		}
		return X_ERROR;
	}

	return XH_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS PlayStop(XCONNECTION xCon)
/*!<
  \Description: Stops a playback test.
  \Parameters:
		xCon : xConnection to stop.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
    XH_STATUS   xhStatus;
    XSTATUS     status;
	XDEBUG_DEFINE_FUNC(PlayStop)
    XDEBUG_HIGH_REPORT_0(0u, "PlayStop().");

	/* Stop the playback */
    xhStatus = XH_PlayStop(xCon);
    if (xhStatus != XH_OK)
	{
        XDEBUG_HIGH_REPORT_1(0u,"PlayStop: XH_PlayStop(xCon=%d) failed!", xCon);
		return X_ERROR;
	}

	/* Close the playback */
    xhStatus = XH_PlayClose(xCon);
    if (xhStatus != XH_OK)
	{
        XDEBUG_HIGH_REPORT_1(0u,"PlayStop: XH_PlayClose(xCon=%d) failed!", xCon);
		return X_ERROR;
	}

	/* Free the connection at the device manager */
	status = DEVMGR_FreeXcon(xCon);
	if (status != XH_OK)
	{
        XDEBUG_HIGH_REPORT_1(0u,"PlayStop: DEVMGR_FreeXcon(xCon=%d) failed!", xCon);
		return X_ERROR;
	}
#ifdef PRA
	PRA_UnSetTestXcons(xCon);
#endif

	return X_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS LiveStart(HARM_MSG *msg)
/*!<
  \Description: Starts a live test.
  \Parameters:
		msg : the host message that came from the parser.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
    XULONG                  decoder;
    XULONG			       	tunerNumber;
    XULONG			       	demux;
    XCONNECTION		       	xCon;
	XL_STREAM_CONFIG		streamConfig;
	XSTATUS status;
	XDEBUG_DEFINE_FUNC(LiveStart)
#ifdef XTVSER_FEATURE_XADS	
	//used for C2L when StartLive is called from lower level with NULL param
	static HARM_MSG livestart_harmmsg_cache;
	if (!msg)
	{
		msg = &livestart_harmmsg_cache;
	}
#endif	
    GetLiveData(msg->data, &xhProgramDescriptor, &tunerNumber, &demux, &decoder, &streamConfig, &xCon);
#ifdef PRA
    char info[20];	
	sprintf(info,"Tuner:%lu",tunerNumber);
	if(X_OK != PRA_SetTestXcons(xCon,PRA_XconType_LIVE,(XUCHAR*)info)){
		XDEBUG_HIGH_REPORT_1(0u, "LiveStart() fail, xCon=%d in use",xCon);
		return X_ERROR; 
	}
#endif
	status = LiveStartEx(&xhProgramDescriptor,&streamConfig,tunerNumber,demux,decoder,xCon);
#ifdef PRA
	if(X_OK != status)
		PRA_UnSetTestXcons(xCon);
#endif
#ifdef XTVSER_FEATURE_XADS // cache for re-use in C2L
	livestart_harmmsg_cache = *msg;
#endif
	return status;
}

XSTATUS LiveStartEx(XH_PROGRAM_DESCRIPTOR	*xhProgramDescriptor,
					XL_STREAM_CONFIG		*streamConfig,
					XULONG			       	tunerNumber,
					XULONG			       	demux,
					XULONG                  decoder,
					XCONNECTION		       	xCon){
	XH_STATUS  xhStatus = XH_OK;
    XSTATUS    status = X_OK;
	XDEBUG_DEFINE_FUNC(LiveStartEx)
	if(xhProgramDescriptor==0 || streamConfig==0) return X_ERROR;				
	XDEBUG_HIGH_REPORT_0(0u, "LiveStart().");
	/* Allocate an xConnection in the device manager */
	status = DEVMGR_AllocateXcon( xCon, DEVMGR_ACTION_LIVE, streamConfig, xhProgramDescriptor,LLT_CONNECTION_TYPE_LIVE);
	if (status != X_OK)
	{
        XDEBUG_HIGH_REPORT_1(0u,"LiveStart: DEVMGR_AllocateXcon(xCon=%d) failed!", xCon);
		return X_ERROR;
	}

#ifdef XTVSER_FEATURE_XADS
	/* Allocate pb  xConnection in the device manager */
		status = DEVMGR_AllocateXcon( xCon + PLAYBACK_XCON_OFFSET, DEVMGR_ACTION_LIVE,&streamConfig, &xhProgramDescriptor,LLT_CONNECTION_TYPE_LIVE);
		if (status != X_OK)
		{
			XDEBUG_HIGH_REPORT_1(0u,"LiveStart: DEVMGR_AllocateXcon(xCon=%d) for playback xconn failed!", xCon);
			return X_ERROR;
		}
#endif
	/* Configure the live */
    xhStatus = XH_LiveOpen( tunerNumber, demux, decoder, xCon );
	if (xhStatus != XH_OK)
	{
    XDEBUG_HIGH_REPORT_1(0u,"LiveStart: XH_LiveOpen(xCon=%d) failed!", xCon);
		status = DEVMGR_FreeXcon( xCon );
		XDEBUG_HIGH_REPORT_2(0u,"LiveStart: DEVMGR_FreeXcon(xCon=%d) status=%d", xCon,  status);
#ifdef XTVSER_FEATURE_XADS
		status = DEVMGR_FreeXcon( xCon + PLAYBACK_XCON_OFFSET);
		XDEBUG_HIGH_REPORT_2(0u,"LiveStart: DEVMGR_FreeXcon(xCon=%d) status=%d", xCon + PLAYBACK_XCON_OFFSET,  status);
#endif
    
		return X_ERROR;
	}

	/* Start the Live */
	xhStatus = XH_LiveStart( xCon );
	if (xhStatus != XH_OK)
	{
        XDEBUG_HIGH_REPORT_1(0u,"LiveStart: XH_LiveStart(xCon=%d) failed!", xCon);
		status = DEVMGR_FreeXcon( xCon );
        XDEBUG_HIGH_REPORT_2(0u,"LiveStart: DEVMGR_FreeXcon(xCon=%d) status=%d", xCon, status);
		xhStatus = XH_LiveClose( xCon );
        XDEBUG_HIGH_REPORT_2(0u,"LiveStart: XH_LiveClose(xCon=%d) xhStatus=%d", xCon, xhStatus);
		return X_ERROR;
	}

	return X_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS LiveStop(XCONNECTION xCon)
/*!<
  \Description: Stops a live test.
  \Parameters:
		xCon : xConnection to stop.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
    XH_STATUS   xhStatus;
    XSTATUS     status;
	
	XDEBUG_DEFINE_FUNC(LiveStop)
    XDEBUG_HIGH_REPORT_0(0u, "LiveStop().");

	/* Stop the live */
    xhStatus = XH_LiveStop(xCon);
    if (xhStatus != XH_OK)
	{
        XDEBUG_HIGH_REPORT_1(0u,"LiveStop: XH_LiveStop(xCon=%d) failed!", xCon);
		return X_ERROR;
	}

	/* Close the live session */
    xhStatus = XH_LiveClose(xCon);
    if (xhStatus != XH_OK)
	{
        XDEBUG_HIGH_REPORT_1(0u,"LiveStop: XH_RecordClose(xCon=%d) failed!", xCon);
		return X_ERROR;
	}

	/* Free the connection at the device manager */
	status = DEVMGR_FreeXcon(xCon);
	if (status != XH_OK)
	{
        XDEBUG_HIGH_REPORT_1(0u,"LiveStop: DEVMGR_FreeXcon(xCon=%d) failed!", xCon);
		return X_ERROR;
	}

	return X_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS GetRecordData   (XUCHAR					*data,
						 XH_PROGRAM_DESCRIPTOR	*programDescriptor,
						 XULONG					*tunerNumber,
						 XULONG					*demux,
						 XUCHAR					*fileName,
						 XL_STREAM_CONFIG		*streamConfig,
						 XCONNECTION			*xConnection,
						 // NEW SS
						 XH_SS_DESCRIPTOR		*pSecScrambling)
/*!<
  \Description: Parsing function, which takes data from host and returns.
				parameters for start record.
  \Parameters:
		data 				: the data buffer.                  _in_
		*programDescriptor	: descriptor for what to record.    _out_
		*tunerNumber		: fileName to record to.            _out_
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	int	i		= 0;
	int offset	= 0;

	XDEBUG_DEFINE_FUNC(GetRecordData)
	/* xConnection */
	*xConnection 					= cutol(&data[offset], 4);
	offset += 4;

	/* isScrambled */
	programDescriptor->isScrambled	= cutol(&data[offset], 4);
	offset += 4;

	/* isAppend */
	programDescriptor->isAppend		= cutol(&data[offset], 4);
	offset += 4;

	/* tunerNumber */
	*tunerNumber 					= cutol(&data[offset], 4);
	offset += 4;

	/* demuxNumber */
	*demux		 					= cutol(&data[offset], 4);
	offset += 4;

	/* num of Pids */
	programDescriptor->numPids		= (XUSHORT)cutol(&data[offset], 2);
	offset += 2;

	/* Get all the pids */
	for(i = 0; i < programDescriptor->numPids; i++)
	{
		programDescriptor->pidList[i].pid		= (XUSHORT)cutol(&data[offset], 2);
		offset += 2;
		programDescriptor->pidList[i].pidType	= (XUSHORT)cutol(&data[offset], 2);
		offset += 2;
		programDescriptor->pidList[i].ecmPid	= (XUSHORT)cutol(&data[offset], 2);
		offset += 2;
	}

	/* Stream Config */
	GetStreamData(data+offset, streamConfig);
	offset += STREAM_CONFIG_SIZE;

	/* filename */
	memcpy( fileName, &data[offset], TARGET_MAX_FILE_NAME);

	offset += TARGET_MAX_FILE_NAME;

	// NEW SS
	pSecScrambling->isEnable = (XUCHAR)data[offset];
	offset ++;
	pSecScrambling->SSType   = (XUCHAR)data[offset];
	offset ++;
	memcpy( pSecScrambling->BaseKey, &data[offset], MAX_SS_KEY_SIZE);
	offset += MAX_SS_KEY_SIZE;
	memcpy( pSecScrambling->ReadKey, &data[offset], MAX_SS_KEY_SIZE);
	offset += MAX_SS_KEY_SIZE;
	memcpy( pSecScrambling->WriteKey, &data[offset], MAX_SS_KEY_SIZE);
	offset += MAX_SS_KEY_SIZE;

	return X_OK;
}

/*--------------------------------------------------------------------------*/

XSTATUS GetCutData      (XCHAR                  *data,
						 XUCHAR                 *fileName,
						 XULONG                 *timeOffset,
						 XULONG                 *origin)
/*!<
  \Description: Parsing function, which takes data from host and returns.
				parameters for start cut process.
  \Parameters:
		data 				: the data buffer.                  _in_
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	int offset	= 0;

	XDEBUG_DEFINE_FUNC(GetCutData)
	/* Time offset to cut in msec */
	*timeOffset 					= ctol((char *)&data[offset], 4);
	offset += 4;
	
	/* The Offset relative to start of the recording, or to the end of it. */
	*origin		 					= ctol((char *)&data[offset], 4);
	offset += 4;

	/* Recording dir name */
	memcpy( fileName, &data[offset], TARGET_MAX_FILE_NAME);

	return X_OK;
}
/*-----------------------------------------------------*/
XSTATUS GetDivideData   (XCHAR                  *data,
						 XUCHAR                 *origFileName, 
						 XUCHAR                 *newFileName,
						 XULONG                 *timeOffset,
						 XULONG                 *origin)
/*!<
  \Description: Parsing function, which takes data from host and returns.
				parameters for start cut process.
  \Parameters:
		data 				: the data buffer.                  _in_
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	int offset	= 0;
	
	XDEBUG_DEFINE_FUNC(GetDivideData)
	/* Time offset to divide in msec */
	*timeOffset 					= ctol((char *)&data[offset], 4);
	offset += 4;

	/* The Offset relative to start of the recording, or to the end of it. */
	*origin		 					= ctol((char *)&data[offset], 4);
	offset += 4;
    
	/* Recording dir name */
	memcpy( origFileName, &data[offset], TARGET_MAX_FILE_NAME);

	offset += 50;

	/* new divided recording dir name */
	memcpy( newFileName, &data[offset], TARGET_MAX_FILE_NAME);

	return X_OK;
}
/*---------------------------------------------------------------------------*/
XSTATUS GetRecordDirData(XCHAR                  *data, 
						 XUCHAR                 *origFileName)
/*!<
  \Description: Parsing function, which takes data from host and returns.
				parameters for start cut process.
  \Parameters:
		data 				: the data buffer.                  _in_
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	int offset	= 0;
	
	/* Recording dir name */
	memcpy( origFileName, &data[offset], TARGET_MAX_FILE_NAME);
	return X_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS GetPlayData(XUCHAR *data,
                    XH_PROGRAM_DESCRIPTOR *programDescriptor,
                    XUCHAR *fileName,
                    XULONG *demux,
                    XULONG *decoder,
                    XL_STREAM_CONFIG       *streamConfig,
                    XCONNECTION *xConnection,
					// NEW SS
					XH_SS_DESCRIPTOR		*pSecScrambling,
					int *speed,
					XH_SEEK_MODE *seek_mode,
					XLONG *position
					)
/*!<
  \Description: Parsing function, which takes data from host and returns.
				parameters for start play.
  \Parameters:
		data 				: the data buffer.      		_in_
		*programDescriptor	: descriptor for what to play.  _out_
		*tunerNumber		: fileName to play from.        _out_
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	int	i		= 0;
	int offset	= 0;

	*xConnection 					= cutol(&data[offset], 4);
	offset += 4;
	programDescriptor->isScrambled	= cutol(&data[offset], 4);
	offset += 4;
	programDescriptor->isAppend		= 0; /* playback - not relevant */
	offset += 0;
	*demux		 					= cutol(&data[offset], 4);
	offset += 4;
	*decoder	 					= cutol(&data[offset], 4);
	offset += 4;
	programDescriptor->numPids		= (XUSHORT)cutol(&data[offset], 2);
	offset += 2;

	/* Get all the pids */
	for(i = 0; i < programDescriptor->numPids; i++)
	{
		programDescriptor->pidList[i].pid		= (XUSHORT)cutol(&data[offset], 2);
		offset += 2;
		programDescriptor->pidList[i].pidType	= (XUSHORT)cutol(&data[offset], 2);
		offset += 2;
		programDescriptor->pidList[i].ecmPid	= (XUSHORT)cutol(&data[offset], 2);
		offset += 2;
	}

    GetStreamData(data+offset, streamConfig);

    offset += STREAM_CONFIG_SIZE;

    memcpy(fileName, &data[offset], TARGET_MAX_FILE_NAME);
	offset += TARGET_MAX_FILE_NAME;

	// NEW SS
	pSecScrambling->isEnable = (XUCHAR)data[offset];
	offset ++;
	pSecScrambling->SSType   = (XUCHAR)data[offset];
	offset ++;
	memcpy( pSecScrambling->BaseKey, &data[offset], MAX_SS_KEY_SIZE);
	offset += MAX_SS_KEY_SIZE;
	memcpy( pSecScrambling->ReadKey, &data[offset], MAX_SS_KEY_SIZE);
	offset += MAX_SS_KEY_SIZE;
	memcpy( pSecScrambling->WriteKey, &data[offset], MAX_SS_KEY_SIZE);
	offset += MAX_SS_KEY_SIZE;
	*speed = (int)cutol(&data[offset], sizeof(int));
	offset += sizeof(int);
	*seek_mode = (XH_SEEK_MODE)cutol(&data[offset], sizeof(XH_SEEK_MODE));
	offset += sizeof(XH_SEEK_MODE);
	*position = (XLONG)cutol(&data[offset], sizeof(XLONG));
	offset += sizeof(XLONG);
	return X_OK;
}

/*---------------------------------------------------------------------------*/
#ifdef OLD_XTVLITE
XSTATUS GetSeekData(XUCHAR *data, XULONG *position, XH_SEEK_MODE *seekMode, XCONNECTION *xConnection)
#else
XSTATUS GetSeekData(XUCHAR *data, XLONG *position, XH_SEEK_MODE *seekMode, XCONNECTION *xConnection)
#endif
/*!<
  \Description: Parsing function, which takes data from host and returns.
				parameters for seek operation.
  \Parameters:
		data 			: the data buffer.		_in_
		*positions		: position to seek to.  _out_
		*seekMode		: seek mode.            _out_
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	int offset = 0;

	*position 		= cutol(&data[offset], 4);
	offset += 4;
    *seekMode       = (XH_SEEK_MODE)cutol(&data[offset], 4);
	offset += 4;
	*xConnection	= cutol(&data[offset], 4);
	offset += 4;

	return X_OK;
}

/*---------------------------------------------------------------------------*/
#ifdef OLD_XTVLITE
XSTATUS GetSetSpeedData(XUCHAR *data, XULONG *speed, XH_SEEK_MODE *direction, XCONNECTION *xConnection)
#else
XSTATUS GetSetSpeedData(XUCHAR *data, XLONG *speed, XCONNECTION *xConnection)
#endif
/*!<
  \Description: Parsing function, which takes data from host and returns.
				parameters for set speed operation.
  \Parameters:
		data 		: the data buffer. 	_in_
		*speed		: speed to set.    	_out_
        *xConnection  : xConnection to set. _out_
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	int offset = 0;
#ifdef OLD_XTVLITE
	long lspeed = 0;
	
	lspeed     		= cutol(&data[offset], 4);
	offset += 4;

	/* Convert the speed that received from the Host (can be with sign +/-) */
	/* to the old format speed and direction.      */
	if (lspeed >= 0)
	{
		*speed = lspeed;
		*direction = XH_SEEK_FORWARD;
	}
	else
	{
		*speed = lspeed*(-1);
		*direction = XH_SEEK_BACKWARD;
	}
#else
	*speed     		= cutol(&data[offset], 4);
	offset += 4;
#endif
	*xConnection 	= cutol(&data[offset], 4);
	offset += 4;

	return X_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS GetLiveData		(XUCHAR					*data,
						 XH_PROGRAM_DESCRIPTOR	*programDescriptor,
						 XULONG					*tunerNumber,
						 XULONG					*demux,
						 XULONG					*decoder,
						 XL_STREAM_CONFIG		*streamConfig,
						 XCONNECTION			*xConnection)
/*!<
  \Description: Parsing function, which takes data from host and returns.
				parameters for start record.
  \Parameters:
		data 				: the data buffer.                  _in_
		*programDescriptor	: descriptor for what to record.    _out_
		*tunerNumber		: fileName to record to.            _out_
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	int	i		= 0;
	int offset	= 0;

	*xConnection 					= cutol(&data[offset], 4);
	offset += 4;
	programDescriptor->isScrambled	= cutol(&data[offset], 4);
	offset += 4;
	programDescriptor->isAppend		= 0; /* playback - not relevant */
	offset += 0;
	*demux		 					= cutol(&data[offset], 4);
	offset += 4;
	*decoder	 					= cutol(&data[offset], 4);
	offset += 4;
	programDescriptor->numPids		= (XUSHORT)cutol(&data[offset], 2);
	offset += 2;

	/* Get all the pids */
	for(i = 0; i < programDescriptor->numPids; i++)
	{
		programDescriptor->pidList[i].pid		= (XUSHORT)cutol(&data[offset], 2);
		offset += 2;
		programDescriptor->pidList[i].pidType	= (XUSHORT)cutol(&data[offset], 2);
		offset += 2;
		programDescriptor->pidList[i].ecmPid	= (XUSHORT)cutol(&data[offset], 2);
		offset += 2;
	}

    GetStreamData(data+offset, streamConfig);

    offset += STREAM_CONFIG_SIZE;

    *tunerNumber                    = cutol(&data[offset], 4);
	offset += 4;


	return X_OK;
}
/*---------------------------------------------------------------------------*/

