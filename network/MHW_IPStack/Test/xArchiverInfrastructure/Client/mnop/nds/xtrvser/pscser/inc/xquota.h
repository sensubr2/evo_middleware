/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: xquota.h $    $Revision: 4 $
  VSS last change:    $Author: Rnimrod $    $Date: 6/03/04 7:22p $    $Modtime: 6/03/04 7:18p $
  
\*****************************************************************************/


#ifndef XQUOTA_H
#define XQUOTA_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MSG_XQUOTA_ID			info.l[0]
#define MSG_XQUOTA_ACTUAL_SIZE	info.l[1]

#define XQUOTA_FOR_REVIEW_BUFFER	XQUOTA_ID_USER

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
#define XQUOTA_REVIEW_BUFFER_MIN_SIZE 90*SEC_PER_MIN
#else
#define XQUOTA_REVIEW_BUFFER_MIN_SIZE 0
#endif

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_Init(void);
/*!<
  \Description: initializes XQUOTA module
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_Term(void);
/*!<
  \Description: terminates XQUOTA module
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_Display(void);
/*!<
  \Description: display info about quotas
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_Check(void);
/*!<
  \Description: check whether is enough space on the disk on the current moment
  \Parameters: 
      \- id :	Quota`s identifier
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_GetWarningLimit(XQUOTA_ID id, XULONG* pLimit);
/*!<
  \Description:		Gets current limit of the quota for all recordings
					(quota_limit * num_of_recs)
  \Parameters: 
      \- id :		Quota`s identifier
      \- limit :	Current limit for the quota in KB
  \Returns:			XQUOTA_ERR_INVALID_PARAMS if a quota id is not present
					X_OK if all was done OK
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_GetMaxSizeInKB(XQUOTA_ID id, XULONG* pSize);
/*!<
  \Description:		Gets max size of the quota in KB
  \Parameters: 
      \- id :		Quota`s identifier
      \- size :		Max size of the quota
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_GetFreeSizeInKB(XQUOTA_ID id, XULONG* pSize);
/*!<
  \Description:		Gets size of the free space in the quota
  \Parameters: 
      \- id :		Quota`s identifier
      \- size :		Free size of the quota
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_GetUsedSizeInKB(XQUOTA_ID id, XULONG* pSize);
/*!<
  \Description:		Gets size of the used space in the quota
  \Parameters: 
      \- id :		Quota`s identifier
      \- size :		Used size of the quota
  \Returns:			XQUOTA_ERR_INVALID_PARAMS if quota is not present 					
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_GetMaxSizeInSeconds(XQUOTA_ID id, XDURATION* pDuration);
/*!<
  \Description:		Gets max size of a space in the quota in seconds
  \Parameters: 
      \- id :		Quota`s identifier
      \- duration : Max duration of the quota
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_GetFreeSizeInSeconds(XQUOTA_ID id, XDURATION* pDuration);
/*!<
  \Description:		Gets size of the free space in the quota in seconds
  \Parameters: 
      \- id :		Quota`s identifier
      \- duration : Free duration of the quota
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_GetUsedSizeInSeconds(XQUOTA_ID id, XDURATION* pDuration);
/*!<
  \Description:		Gets size of the free space in the quota in seconds
  \Parameters: 
      \- id :		Quota`s identifier
      \- duration : Used duration of the quota
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_IsRecordingAllowed (XQUOTA_ID id,XBOOL *pIsAllowed);
/*!<
  \Description:		XQUOTA_IsRecordingAllowed return whether there is enough 
					space in the quota to initiate a recording.
					Note: this number is checked when initiating the recording 
					and is much smaller than the size that makes the PSC notify 
					EPG about disk conflict.
  \Parameters:
      \- id :			Quota`s identifier
      \- is_allowed :	Return whether recording is allowed or no.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_GetQuotaByProgramInternal(XPROGRAM_ID prog_id, 
												 XQUOTA_ID *pQuotaID);
/*!<
  \Description:		Searches to which quota id refers the program
  \Parameters: 
	In:
      \- prog_id :	program id	
	Out:
      \- pQuotaID : quota`s identifier
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL XQUOTA_QuotaIsPresent(XQUOTA_ID id);
/*!<
  \Description:		Checks whether the quota is present in the system
  \Parameters: 
      \- id :		quota`s identifier
  \Returns:			XTRUE if the quota is present, otherwise XFALSE
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_SetQuotaMaxSize(XQUOTA_ID id,XULONG newSize);
/*!<
  \Description:		Sets new max size for a quota. 
					Quota must be present
  \Parameters: 
      \- id :		Quota`s identifier
      \- newSize :	New size for the quota
  \Returns:			XQUOTA_ERR_OUT_OF_RANGE - quota id out of range
					XQUOTA_ERR_INVALID_PARAMS - cann`t set max size for 
						default quota
					XQUOTA_ERR_OVER_SIZE - It is not enough disk space to 
						allocate additional space for a quota
					XQUOTA_ERR_DOWN_SIZE - It is used size in a quota more then
						its new size
					X_OK - it is all OK
\*===========================================================================*/

#endif

