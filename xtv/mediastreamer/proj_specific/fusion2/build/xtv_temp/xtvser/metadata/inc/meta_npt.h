/*******************************************************************************
 *
 * meta_npt.h -- Metadata Indexer NPT Monitor support include file
 *
 * This file contains public definitions for the Metadata Indexer module that
 * supports the NPT Monitor.  The module source code is platform-specific,
 * depending on the platform's definition of Time Code.
 *
 * Copyright (C) 2001 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 2-05-04 9:40 $
 *					 $Revision: 6 $
 *
 ******************************************************************************/


#include "npt_mon.h"	/* for NPT Monitor type definitions used below */

/******************** TYPE DEFINITIONS ****************************************/

/*
  Define a buffer for the (null-terminated) name of a Variable for a set of
  content.
 */
typedef char					META_NPT_CONT_NAME_BUF[32];

/*
  Define a buffer for a Time Code.
 */
typedef XUCHAR					META_NPT_TIMECODE_BUF[20];

/*
  Define a buffer for MetaNptTimeCodeString to store a time code as a printable
  string.  Its length must be consistent with the format string in the function.
 */
#define META_NPT_CODE_STRING_LEN	20
typedef char						META_NPT_CODE_STRING[META_NPT_CODE_STRING_LEN];

typedef XUCHAR TCO_FRAME_RATE;

/*
  Define a Time Code structure 
 */
typedef struct
{
	XULONG						hours;
	XULONG						minutes;
	XULONG						seconds;
	XULONG						pictures;
} TIMECODE_STRUCT;

/*
  Define a Time Code Assignment.
 */
typedef struct
{
	META_NPT_TIMECODE_BUF		timeCode;
	XUCHAR						active;
	TCO_FRAME_RATE				frame_rate;
} META_NPT_TIMECODE_ASGN;

/*
  Define the different frame rates.
*/
enum 
{
	TCO_FRAME_RATE_UNDEF = 1,
	TCO_FRAME_RATE_23_976,
	TCO_FRAME_RATE_24,
	TCO_FRAME_RATE_25,
	TCO_FRAME_RATE_29_97,
	TCO_FRAME_RATE_30,
	TCO_FRAME_RATE_50,
	TCO_FRAME_RATE_59_94,
	TCO_FRAME_RATE_60
};


/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

META_STATUS MetaNptInit	(unsigned int			   *pTimeCodeLength,
						 unsigned int			   *pContentIdLength);

META_STATUS MetaNptContentGroupName	(const char				  **ppContGroupName);

META_STATUS MetaNptContentVarName	(NPT_CONTENT_ID_PTR			pContentId,
									 META_NPT_CONT_NAME_BUF		contentName);

META_STATUS MetaNptValueToStruct	(const XUCHAR			   *pValue,
									 META_NPT_TIMECODE_ASGN	   *pStruct);

META_STATUS MetaNptCompareCodes	(NPT_TIMECODE_PTR			pTimeCode1,
								 NPT_TIMECODE_PTR			pTimeCode2,
								 int					   *pResult);

META_STATUS MetaNptCodeToMsec	(META_NPT_TIMECODE_ASGN	   *pBaseStruct,
								 NPT_TIME_MSEC				baseTimeMsec,
								 NPT_TIMECODE_PTR			pTimeCode,
								 NPT_TIME_MSEC			   *pTimeMsec);

META_STATUS MetaNptMsecToCode	(META_NPT_TIMECODE_ASGN	   *pBaseStruct,
								 NPT_TIME_MSEC				baseTimeMsec,
								 NPT_TIME_MSEC				timeMsec,
								 NPT_TIMECODE_PTR			pTimeCode);


META_STATUS MetaNptProcessTimeCode (META_CONTEXT				contextHandle,
					                const TIMECODE_STRUCT	   *pTimeCodeStruct,
									NPT_CONTENT_ID_PTR			pContentId,
									const META_RASP_EVENT	   *pMetaRaspEvent,
									XUCHAR                      frameRate);


char *MetaNptTimeCodeString	(NPT_TIMECODE_PTR			pTimeCode,
							 META_NPT_CODE_STRING		timeCodeString);

META_STATUS MetaNptPrintStatus	(META_CONTEXT				contextHandle,
								 int						fullStat);

/*
  The following are implemented in the NPT Monitor source file.  They are
  defined here because they are not part of the NPT Monitor API.
 */

XSTATUS NptMonInit	(void);

XSTATUS NptMonPlayStatus	(META_CONTEXT				contextHandle,
							 int						fullStat);
