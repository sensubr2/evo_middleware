/*
    @mainpage cunk_stat_task.h -- XTV Services (CHUNK_STAT) private include file

    Copyright (c) NDS Limited 2010

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef CHUNK_STAT_TASK_H_
#define CHUNK_STAT_TASK_H_

#include "post_process.h"

/******************** TYPE DEFINITIONS ****************************************/

/** @brief CHUNKSTAT_MSG_TYPE different values */
typedef enum CHUNKSTAT_MSG_TYPE {
	CHUNKSTAT_MSG_TYPE_UNDEFINED = 0,
	CHUNKSTAT_MSG_TYPE_MERGE, /* merging 2 assets */
	CHUNKSTAT_MSG_TYPE_PAD,   /* pad asset with NULL packets */ 

	CHUNKSTAT_MSG_TYPE_LAST

} CHUNKSTAT_MSG_TYPE;

/** @brief merge msg parameters */
typedef struct _CHUNKSTAT_MSG_MERGE_PARAMS
{
	POST_PROCESS_HANDLE		postProcessHandle;
	char assetA[MAX_FILE_PATH_NAME];
	char assetB[MAX_FILE_PATH_NAME];
    
} CHUNKSTAT_MSG_MERGE_PARAMS;

/** @brief pad msg parameters */
typedef struct _CHUNKSTAT_MSG_PAD_PARAMS
{
	POST_PROCESS_HANDLE		postProcessHandle;
	char fileNameToPad[MAX_FILE_PATH_NAME];
    
} CHUNKSTAT_MSG_PAD_PARAMS;

/** @brief msg structure*/
typedef struct _CHUNKSTAT_MSG
{
    CHUNKSTAT_MSG_TYPE type;
    union
    {
        CHUNKSTAT_MSG_MERGE_PARAMS 	mergeParams;	
		CHUNKSTAT_MSG_PAD_PARAMS    padParams; 
	}params;

} CHUNKSTAT_MSG;


/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/*===========================================================================*/
/**	  @brief CHUNKSTAT_TASK Initialization function.
  *
  *   This function initialize CHUNKSTAT_TASK moudule. This function must be called
  *   before using any CHUNKSTAT_TASK functionality.
  *   
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *    
  *	  Temporal Properties: Synchronous, Immediate
  */
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_TASK_Init();

/*===========================================================================*/
/**   @brief send msg to the task
  *
  *	  This function sends the given msg to the chunkStat task.
  *
  *   @param[in] msg - msg to deliver to the task.
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *    
  *	  Temporal Properties: Synchronous, Immediate
  */
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_TASK_SendMesg(_in_ CHUNKSTAT_MSG msg);


#endif /* CHUNK_STAT_TASK_H_ */
