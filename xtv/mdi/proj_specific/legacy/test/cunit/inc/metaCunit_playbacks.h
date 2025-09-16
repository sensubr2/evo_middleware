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

#ifndef _INC_META_CUNIT_PLAYBACKS
#define _INC_META_CUNIT_PLAYBACKS

#include "meta_def.h"
#include "ndstypes.h"
#include "meta_mst.h"

/******************** TYPE DEFINITIONS ****************************************/
typedef struct _PLAYBACK_KEY_PERIOD
{
	int						polarity;
	META_PACKET_NUM			esPolPacketNum;
	META_PACKET_NUM			pecmPacketNum;
	NDS_BYTE				indexInfo;
	int						pecmStatus;
	XBOOL					bPreparePecm;
	XBOOL					bApplyPecm;
	int						retValPrepareCw;
} PLAYBACK_KEY_PERIOD;

#define		MAX_CONVERT_TESTS	20

typedef struct _CONVERT_PTS_TEST
{
	META_PTS				requestedPts;
	META_PLAYBACK_ORIGIN    origin;				/*	Currently should be
													META_PLAYBACK_ORIGIN_INJECTION_POSITION	*/
	META_TIME           	*pTimeOffset; 
	META_PACKET_NUM     	*pPacketOffset;		/*	Currently, should be NULL	*/
	XULONG					maxSearchTime;
	XBOOL               	isSearchForward;	/*	Currently should be XFALSE = search backward	*/
	META_PACKET_NUM			playbackCurrPktNum;
	/*	For verifying the convert pts results	*/
	XBOOL					bIsEqual;	/*	XTRUE - returned time and packet values
													should be equal to what is written in 
													low & high convertedTime and
													ConvertedPktNum.
											XFALSE - returned time and packet values
													should be between low & high 
													convertedTime and ConvertedPktNum
													(in case the params below are valid)
										*/
	/*	if all low and high are invalid - it means convert should fail (i.e not finding PTS)	*/
	META_TIME				lowConvertedTime;	
	META_TIME				highConvertedTime;
	META_PACKET_NUM			lowConvertedPktNum;
	META_PACKET_NUM			highConvertedPktNum;
} CONVERT_PTS_TEST;

enum
{
	TEST_PECM_UNPREPARED,
	TEST_PECM_PREPARING,
	TEST_PECM_PREPARED,
	TEST_PECM_APPLIED
};

/******************* GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
META_STATUS McPlay_P4000_R3000_ClrRec_30Sec_x1000_start(	
										XCONNECTION			xconPlay,
										char				*pDirectorySpec,
										TEST_VAR			*pVars);

/*===========================================================================*/
META_STATUS McPlay_P4000_R3000_ClrRec_30Sec_x1000_start_with_transcoding(	
										XCONNECTION			xconPlay,
										char				*pDirectorySpec,
										TEST_VAR			*pVars,
										ASSIGNMENT_DATA 	*pAssignmentData,
										const int 			numOfAssignmentData);

/*===========================================================================*/
META_STATUS McPlay_P4000_R3000_ClrUpcRec_ConvertPts(	
										XCONNECTION			xconPlay,
										char				*pDirectorySpec,
										TEST_VAR			*pVars,
										CONVERT_PTS_TEST	*pConvertPtsTest);

/*===========================================================================*/
META_STATUS McPlay_P6000_R5000_ScrRec_x1000_start(	
										XCONNECTION				xconPlay,
										char					*pDirectorySpec,
										XUSHORT					videoPid,
										XUSHORT					audioPid,
										XUSHORT					ecmPid,
										TEST_VAR				*pVars,
										PLAYBACK_KEY_PERIOD		*pPlaybackKP,
										int						numOfKP,
										XSTREAM_TRANSPORT_TYPE	transportType,
										XSTREAM_SYSTEM_TYPE		systemType,
										XSTREAM_ENCODING_TYPE	encodingType,
										XSTREAM_DEFINITION_TYPE	definitionType,
										XSTATUS					retValXmwGetFromTag,
										XSTATUS					retValXmwGetStreamComp);

/*===========================================================================*/
META_STATUS McPlay_P6000_R5000_ScrRec_x1000_Rew_RequestRange(	
										XCONNECTION				xconPlay,
										char					*pDirectorySpec,
										XUSHORT					videoPid,
										XUSHORT					audioPid,
										XUSHORT					ecmPid,
										TEST_VAR				*pVars,
										PLAYBACK_KEY_PERIOD		*pPlaybackKP,
										int						numOfKP,
										XSTREAM_TRANSPORT_TYPE	transportType,
										XSTREAM_SYSTEM_TYPE		systemType,
										XSTREAM_ENCODING_TYPE	encodingType,
										XSTREAM_DEFINITION_TYPE	definitionType,
										XSTATUS					retValXmwGetFromTag,
										XSTATUS					retValXmwGetStreamComp);

/*===========================================================================*/
META_STATUS McPlay_P6000_R5000_ScrRec_x1000_Rew(	
										XCONNECTION				xconPlay,
										char					*pDirectorySpec,
										XUSHORT					videoPid,
										XUSHORT					audioPid,
										XUSHORT					ecmPid,
										TEST_VAR				*pVars,
										PLAYBACK_KEY_PERIOD		*pPlaybackKP,
										int						numOfKP,
										XSTREAM_TRANSPORT_TYPE	transportType,
										XSTREAM_SYSTEM_TYPE		systemType,
										XSTREAM_ENCODING_TYPE	encodingType,
										XSTREAM_DEFINITION_TYPE	definitionType,
										XSTATUS					retValXmwGetFromTag,
										XSTATUS					retValXmwGetStreamComp);


/** @} 
    * End of group belonging
    */

#endif /* _INC_META_CUNIT_PLAYBACKS */