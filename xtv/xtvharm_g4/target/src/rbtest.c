/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  This module come to test basic senarios of RB without including PSC and upper level applications.

  Created by Itzik Costa Nov 2005
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xtvtypes.h"
#include "xporting.h"
#include "harmonizer.h"
#include "xhdebug.h"
#include "xtvlite.h"
#include "xtvliteh.h"
#include "xhverifier.h"
#include "destest.h"
#include "devmgr.h"
#include "rbtest.h"

#include <stddef.h>
#include "meta_def.h"
#include "meta_srv.h"
#include "meta_rpl.h"
#include "meta_utl.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define FILE_NAME	   		"$Workfile: rbtest.c $"
#define FILE_REVISION  		"$Revision: 1 $"
#define FILE_DATE			"$Date: 12/11/05 5:49p $"
#ifdef DSS_PLATFORM
#define SYSTEM 	"(DSS)"
#else
#define SYSTEM 	"(DVB)"
#endif


/*****************************************************************************\
  \Constants
\*****************************************************************************/

#define _GROUP_ID_           XDEBUG_G_HARM
#define _FILE_NAME_          "rbtest.c"

/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Local Function prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Public Function bodies
\*****************************************************************************/

XSTATUS XRB_CutStart(XCHAR *recordDirName, XULONG timeOffset, enum XTVMA_OFFSET_ORIGIN origin, XULONG *actualTimeOffset)
{
 	XSTATUS         cutStatus = X_OK;           

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XRB_CutStart(recordDirName=%s).", recordDirName);

	cutStatus = XTVMA_CutRec((char *)recordDirName, timeOffset, origin, actualTimeOffset );
	if(cutStatus != X_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XRB_CutStart: XTVMA_CutRec() failed! Status[%d]", cutStatus);
        return cutStatus;
    }

	return cutStatus;
}

/*****************************************************************************/
XSTATUS XRB_DivideStart(XCHAR *recordDirName, XULONG timeOffset, enum XTVMA_OFFSET_ORIGIN origin, XCHAR *newRecordDirName, XULONG *actualTimeOffset)
{
 	XSTATUS         divideStatus = X_OK;           

    XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XRB_DivideStart(recordDirName=%s newRecordDirName=%s).", recordDirName, newRecordDirName);

	divideStatus = XTVMA_DivideRec((char *)recordDirName, timeOffset, origin, (char *)newRecordDirName, actualTimeOffset );
	if(divideStatus != X_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XRB_DivideStart: XTVMA_DivideRec() failed! Status[%d]", divideStatus);
        return divideStatus;
    }

	return divideStatus;
}
/*****************************************************************************/

XSTATUS  XRB_ResetRecTimeBase (XCHAR *recordDirName)
{
 	XSTATUS         resetStatus = X_OK;           

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XRB_ResetRecTimeBase(recordDirName=%s).", recordDirName);

	resetStatus = XTVMA_ResetRecTimeBase((char *)recordDirName);
	if(resetStatus != X_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XRB_ResetRecTimeBase: XTVMA_ResetRecTimeBase() failed! Status[%d]", resetStatus);
        return resetStatus;
    }

	return resetStatus;
}
/*****************************************************************************/
XSTATUS XRB_GetDuration(XCHAR *recordDirName, XULONG *actualTimeOffset)
{
 	XSTATUS         getDurationStatus = X_OK;           

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XRB_GetDuration(recordDirName=%s).", recordDirName);

	getDurationStatus = XTVMA_GetRecDuration((char *)recordDirName, actualTimeOffset);
	if(getDurationStatus != X_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XTVMA_GetRecDuration: XTVMA_DivideRec() failed! Status[%d]", getDurationStatus);
        return getDurationStatus;
    }

	return getDurationStatus;
}
/*****************************************************************************/
XSTATUS XRB_DivideTo2(XCHAR *recordDirName, XULONG timeOffset, enum XTVMA_OFFSET_ORIGIN origin, XCHAR *newRecordDirName, XULONG *actualTimeOffset)
{
 	XSTATUS         status = X_OK;      
	XULONG          fileDurationInMsec;
	XULONG			   offsetToDivideInMsec;
	XULONG             contextHandle;
	META_STATUS		   meta_status;
	META_TIME		   timeOffsetBeginFile;
	META_TIME          baseRecTime; /*XI64*/      
	XLONG              high;
	XULONG             low;
#if defined(DUAL_TV_PLATFORM) || defined(USE_MDI_XTV6)
	META_CONTEXT	   playConHandle;
	META_CONTEXT_OFF   contextOff;
	XULONG             MasterContxtHandle;
#endif

#ifdef DSS_PLATFORM
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XRB_DivideTo2: *** The DIVIDE option doesn't supported in DoD (DTV) ***.");
	return status;
#endif

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XRB_DivideTo2: XTVMA_GetRecDuration(recordDirName=%s).", recordDirName);

	/* Get the context of the file to divide*/
#ifndef DSS_PLATFORM
	if ((meta_status = MetaSrvOpenForCut( (META_FILE_DIR)recordDirName, &contextHandle)) != META_SUCCESS)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XRB_DivideTo2: MetaSrvOpenForCut() failed! Status[%d]", meta_status);
        return X_ERROR;
	}
#endif

	// Display the context handle received from the previous function.
	XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XRB_DivideTo2: The Context handle received is --> %ul", contextHandle);

#if defined(DUAL_TV_PLATFORM) || defined(USE_MDI_XTV6)

	// In Dual-TV platforms the context handle that was received is the Master one. We
	// have to convert the Master context handle to the Play Context handle. 
	// Ask the Play Context handle for the Master instance (contextOff = 0).
	contextOff = 0;
	if (meta_status = MetaUtlGetNextPlayContext(contextHandle, &contextOff, &playConHandle) != META_SUCCESS)
	{
		XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XRB_DivideTo2: MetaUtlGetNextPlayContext() failed! Status[%d]", meta_status);
		return X_ERROR;
	}

	// Display the context handle received from the previous function.
	XDEBUG_FLD_LOG_2_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XRB_DivideTo2: The Master handle = %ul, Play handle = %ul ", contextHandle, playConHandle);

	MasterContxtHandle = contextHandle;
	contextHandle = playConHandle;
#endif

	/* Set time offset to 0*/
	XI64SetLong(&timeOffsetBeginFile, 0, 0);

	/* get the time in m sec from beginning of the recording*/
	if ((meta_status = MetaConvertTime(contextHandle, META_ORIGIN_FILE_BEGIN, timeOffsetBeginFile, &baseRecTime, NULL)) != META_SUCCESS)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XRB_DivideTo2: MetaConvertTime() failed! Status[%d]", meta_status);
        return X_ERROR;
	}

	XI64GetLong(&baseRecTime, &high, &low);

#ifndef DSS_PLATFORM
    /* release Context. For XTV6 we have to use the Master Context handle in stead of Play Context.*/
#ifdef USE_MDI_XTV6
	if ((meta_status = MetaSrvCloseAfterCut(MasterContxtHandle)) != META_SUCCESS)
#else
	if ((meta_status = MetaSrvCloseAfterCut(contextHandle)) != META_SUCCESS)
#endif
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XRB_DivideTo2: MetaSrvCloseAfterCut() failed! Status[%d]", meta_status);
        return X_ERROR;
	}
#endif // #ifndef DSS_PLATFORM
	
	/*Get the file duration in seconds from start of recording META_ORIGIN_END, i.e. from offsetr 0 no matter if there was cut or divide*/
	status = XTVMA_GetRecDuration((char *)recordDirName, &fileDurationInMsec);
	if(status != X_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XRB_DivideTo2: XTVMA_GetRecDuration() failed! Status[%d]", status);
        return status;
    }

	/* Calculate the real duration of the recording considering cut or divide operations
	   the formula of getting to offset to divide:
       offsetToDivideInMsec =  ((fileDurationInMsec - low) / 2) + low
    */
	fileDurationInMsec -= low;

	/* determine offsetToDivideInMsec as the 1/2 of the real fileDurationInMsec */
	offsetToDivideInMsec = (fileDurationInMsec / 2);

	/* Check that the real file duration is valid and bigger then 10 second (from alignment and bitrate consideration for this test)*/
	if(fileDurationInMsec <= 10000) 
	{
        XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XRB_DivideTo2: File duration is less then 10000 msec! Not Aloowed in this test!!!");
        return status;
	}

	/* now we add again low to the offset to divide since this is the base file for us */
	offsetToDivideInMsec += low;

    /* Set the point to divide the file to be in the middle*/
	XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XRB_DivideTo2(recordDirName=%s newRecordDirName=%s).", recordDirName, newRecordDirName);

	status = XTVMA_DivideRec((char *)recordDirName, offsetToDivideInMsec, origin, (char *)newRecordDirName, actualTimeOffset );
	if(status != X_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XRB_DivideTo2: XTVMA_DivideRec() failed! Status[%d]", status);
        return status;
    }

	return status;
}
/*****************************************************************************/

