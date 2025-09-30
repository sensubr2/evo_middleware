/*
    @mainpage cunk_stat.h -- XTV Services (CHUNK_STAT) public include file

    This file contains all definitions required for access to the XTV Services
    (CNPMON) component's interface for record drive.

    Copyright (c) NDS Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef CHUNK_STAT_H_
#define CHUNK_STAT_H_


#include "xtvtypes.h"


/******************** TYPE DEFINITIONS ****************************************/


#define CHUNKSTAT_NULL_HANDLE	(XULONG)-1       /*!< @brief Invalid CHUNKSTAT handle */
#define CHUNK_SIZE_UNDEFINED 0
#define CHUNK_OFFSET_UNDEFINED 0xFFFFFFFF
#define NUM_CHUNKS_UNDEFINED 0
#define MAX_FILE_PATH_NAME   25 /* should be enough for recording directory name and file name */
#define CHUNK_ID_UNDEFINED   0xFFFFFFFF


/** @brief CHUNKSTAT_HANDLE */
typedef XULONG CHUNKSTAT_HANDLE;

/** @brief CHUNKSTAT_STATUS different values */
typedef enum _CHUNKSTAT_STATUS {
	CHUNKSTAT_STATUS_UNDEFINED = 0,
	CHUNKSTAT_STATUS_OK,
	CHUNKSTAT_STATUS_FILE_NOT_EXISTS, /* chunks file does not exists on the disk */
	CHUNKSTAT_STATUS_ERROR,
	CHUNKSTAT_STATUS_NOT_INITIALIZE,

	CHUNKSTAT_STATUS_LAST

} CHUNKSTAT_STATUS;

/** @brief CHUNKSTAT_CHUNK_STATE different values */
typedef enum _CHUNKSTAT_CHUNK_STATE {
	E_CHUNKSTAT_STATE_UNDEFINED = 0,
	E_CHUNKSTAT_STATE_RECORDED_COMPLETE, /* all packets arrived */
	E_CHUNKSTAT_STATE_NOT_RECORDED,      /* packet lost */
	E_CHUNKSTAT_STATE_RECORDED_NOT_COMPLETE, /* not all packet arrived, but enough 
											    to consider the chunk as recorded	*/
	E_CHUNKSTAT_STATE_FAILED, /* use only for event - All the chunks in the 
	                            event in state E_CHUNKSTAT_STATE_NOT_RECORDED    */
	E_CHUNKSTAT_STATE_LAST
} CHUNKSTAT_CHUNK_STATE;

/** @brief CHUNKSTAT_INIT_STATUS different values */
typedef enum _CHUNKSTAT_INIT_STATUS {
	E_CHUNKSTAT_INIT_STATUS_UNDEFINED = 0,
	E_CHUNKSTAT_INIT_STATUS_INITIALIZED,
	E_CHUNKSTAT_INIT_STATUS_NOT_INITIALIZED,
	E_CHUNKSTAT_INIT_STATUS_INITIALIZING,

	E_CHUNKSTAT_INIT_STATUS_LAST
} CHUNKSTAT_INIT_STATUS;


/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/*===========================================================================*/
/**	  @brief CHUNKSTAT Initialization function
  *
  *   This function initialize CHUNKSTAT moudule. This function must be called
  *   before using any chunkstat functionality.
  *
  *   @param[in]
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *    
  *	  Temporal Properties: Synchronous, Immediate
  */
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_Init(void);


/*===========================================================================*/
/**   @brief CHUNKSTAT Termination function
  *
  *	  This function Terminate CHUNKSTAT moudule.
  *
  *   @param[in]
  *   
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurre
  *	  Temporal Properties: Synchronous, Immediate
  *
  */
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_Term(void);


/*===========================================================================*/
/**   @brief open CHUNKSTAT new session
  *
  *	  This function open(if exist)/create (if not exist) the chunks 
  *	  status file of the BDL recording ,acording to the given path. 
  *	  if the file exist, load all chunks data to memory
  *	  Assuming that no more than 1 client is using at the same time
  *	  to get/set chunks information.
  *	  
  *
  *   @param[in] path - path to recording directory   
  *
  *   @param[in] createNewFile - if XTRUE - if file does not exist, or exists but with bad file format, create a new chunk file
  *                               else - if file does not exist, or a bad file format,return error
  *
  *   @param[out] handle - if CHUNKSTAT_STATUS_OK, set to new CHUNKSTAT Handle, otherwise,
  *						   CHUNKSTAT_NULL_HANDLE.
  * 
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_FILE_NOT_EXISTS if createNewFile=XFALSE, and the file which match to the given path 
  *                                            does not exists on the disk.
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *
  *   Temporal Properties: Synchronous, Long
  */
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_OpenSession(_in_ char *path,
									   _out_ CHUNKSTAT_HANDLE *handle,
									   _in_ XBOOL createNewFile);


/*===========================================================================*/
/**   @brief close CHUNKSTAT session
  *
  *	  This function flush all chunks data to the disk,close chunks status file,
  *	  and close CHUNKSTAT session
  *
  *   @param[in] handle - CHUNKSTAT Handle for the required recording.
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *    
  *	  Temporal Properties: Synchronous, Long
  */
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_CloseSession(_in_ CHUNKSTAT_HANDLE handle);


/*===========================================================================*/
/**   @brief setting chunk status
  *
  *	  This function sets chunk No [chunkId] to the given status
  *   By default, all chunks set to E_CHUNKSTAT_STATE_NOT_RECORDED
  *
  *   @param[in] handle - CHUNKSTAT Handle for the required recording
  *
  *	  @param[in] chunkId - chunk ID. assuming 0,1,2,...numChunks
  *
  *	  @param[in] stat - chunks state
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *
  *	  @pre CHUNKSTAT_SetNumChunks must be called before setting any chunk status.
  *
  *	  Temporal Properties: Synchronous, Immediate
  */
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_SetChunkStatus(_in_ CHUNKSTAT_HANDLE handle, 
										  _in_ XULONG chunkId,
										  _in_ CHUNKSTAT_CHUNK_STATE stat);


/*===========================================================================*/
/**   @brief  getting chunk status
  *
  *	  This function gets chunk status, acording to chunkId
  *
  *   @param[in] handle - CHUNKSTAT Handle for the required recording
  *
  *	  @param[in] chunkId - chunk ID. assuming 0,1,2,...numChunks
  *
  *   @param[out] chunkStat - status of the required chunk (if no error occurred) 
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *
  *	  @pre CHUNKSTAT_SetNumChunks must be called before getting any chunk status.
  *
  *	  Temporal Properties: Synchronous, Immediate
  */
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_GetChunkStatus(_in_ CHUNKSTAT_HANDLE handle, 
										  _in_ XULONG chunkId,
										  _out_ CHUNKSTAT_CHUNK_STATE *chunkStat);

/*===========================================================================*/
/**   @brief sets the number of chunks for this recording
  *
  *	  This function sets the number of chunks for this recording
  *	  The function must be called before any other "chunk action".(set/get)
  *
  *   @param[in] handle - CHUNKSTAT Handle for the required recording
  *            
  *   @param[in] numChunks - chunks number
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *
  *	  Temporal Properties: Synchronous, Immediate
  */
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_SetNumChunks(_in_ CHUNKSTAT_HANDLE handle, _in_ XUSHORT numChunks);

/*===========================================================================*/
/**   @brief  getting number of chunks 
  *
  *   @param[in] handle - CHUNKSTAT Handle for the required recording
  *
  *   @param[out] numChunks - number of chunks ,
  *                           NUM_CHUNKS_UNDEFINED - if number of chunks is not set
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *   @return CHUNKSTAT_STATUS_NOT_INITIALIZE if number of chunks is not set
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *
  *	  Temporal Properties: Synchronous, Immediate
  */
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_GetNumChunks(_in_ CHUNKSTAT_HANDLE handle, 
										_out_ XUSHORT *numChunks);

/*===========================================================================*/
/**   @brief sets the chunk size for this recording
  *
  *	  This function sets the chunk size in bytes for this recording. 
  *	  chunk size is similar for all chunks in the specified recording.    
  *
  *   @param[in] handle - CHUNKSTAT Handle for the required recording
  *            
  *   @param[in] chunkSize - chunk size
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *
  *	  Temporal Properties: Synchronous, Immediate
  */
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_SetChunkSize(_in_ CHUNKSTAT_HANDLE handle,
										_in_ XULONG chunkSizebytes);

/*===========================================================================*/
/**   @brief  getting event status
  *
  *	  This function gets event status, acording to its chunks status.
  *	  Assuming that this call is made after all chunks were set for this recording.
  *
  *   @param[in] handle - CHUNKSTAT Handle for the required recording
  *
  *   @param[out] eventStat - status of the event (if no error occurred) 
  *							  If All chunks are not recorded 
  *							  stat=E_CHUNKSTAT_STATE_FAILED
  *						      Else - if one or more chunks are not recorded (not all) - 
  *						      stat=E_CHUNKSTAT_STATE_NOT_RECORDED 
  *							  Else - if one or more chunks are recorded not complete - 
  *							  stat=E_CHUNKSTAT_STATE_RECORDED_NOT_COMPLETE
  *							  Else - if all chunks recorded
  *							  stat=E_CHUNKSTAT_STATE_RECORDED_COMPLETE
  *							  
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *
  *	  Temporal Properties: Synchronous, Immediate
  */
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_GetEventStatus(_in_ CHUNKSTAT_HANDLE handle,
										  _out_ CHUNKSTAT_CHUNK_STATE *eventStat);

/*===========================================================================*/
/**   @brief  set expected chunk size
  *
  *	  This function sets expected chunk size. the expected chunk size determine 
  *	  according to the chunk size which is in the CNP.
  *	  This size reflects content and CNP.
  *
  *   @param[in] handle - CHUNKSTAT Handle for the required recording
  *
  *	  @param[in] chunkId - chunk ID. assuming 0,1,2,...numChunks
  *   
  *   @param[in] chunkSizeBytes - chunk size in bytes
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *
  *	  Temporal Properties: Synchronous, Immediate
  */
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_SetExpectedChunkSize(_in_ CHUNKSTAT_HANDLE handle,
												_in_ XULONG chunkId,
												_in_ XULONG chunkSizeBytes);
/*===========================================================================*/
/**   @brief  get expected chunk size
  *
  *	  This function gets the expected chunk size. 
  *	  This size reflects content and CNP.
  *
  *   @param[in] handle - CHUNKSTAT Handle for the required recording
  *
  *	  @param[in] chunkId - chunk ID. assuming 0,1,2,...numChunks
  *   
  *   @param[out] chunkSizeBytes - chunk size in bytes
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_NOT_INITIALIZE if expected chunk size is not initialized
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *	
  *	  Temporal Properties: Synchronous, Immediate
  */
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_GetExpectedChunkSize(_in_ CHUNKSTAT_HANDLE handle,
												_in_ XULONG chunkId,
												_out_ XULONG *chunkSizeBytes);

/*===========================================================================*/
/**   @brief  set actual chunk size
  *
  *	  This function sets actual chunk size. the expected chunk size determine 
  *	  according to actual bytes arrived and written to disk for this chunk.
  *	  This size reflects content and CNP.
  *	  If the chunk is complete,then actual size = expected size.
  *
  *   @param[in] handle - CHUNKSTAT Handle for the required recording
  *
  *	  @param[in] chunkId - chunk ID. assuming 0,1,2,...numChunks
  *   
  *   @param[in] chunkSizeBytes - chunk size in bytes
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *
  *	  Temporal Properties: Synchronous, Immediate
  */
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_SetActualChunkSize(_in_ CHUNKSTAT_HANDLE handle,
											  _in_ XULONG chunkId,
											  _in_ XULONG chunkSizeBytes);

/*===========================================================================*/
/**   @brief  get actual chunk size
  *
  *	  This function gets the actual chunk size. 
  *	  This size reflects content and CNP.
  *
  *   @param[in] handle - CHUNKSTAT Handle for the required recording
  *
  *	  @param[in] chunkId - chunk ID. assuming 0,1,2,...numChunks
  *   
  *   @param[out] chunkSizeBytes - chunk size in bytes
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_NOT_INITIALIZE if expected chunk size is not initialized
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *	
  *	  Temporal Properties: Synchronous, Immediate
  */
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_GetActualChunkSize(_in_ CHUNKSTAT_HANDLE handle,
											  _in_ XULONG chunkId,
											  _out_ XULONG *chunkSizeBytes);

/*===========================================================================*/
/**   @brief  set expected chunk offset
  *
  *	  This function sets expected chunk offset. the expected chunk offset determine 
  *	  according to the chunk offset which is in the CNP.
  *	  This size reflects the chunk offset and not its CNP offset.
  *
  *   @param[in] handle - CHUNKSTAT Handle for the required recording
  *
  *	  @param[in] chunkId - chunk ID. assuming 0,1,2,...numChunks
  *   
  *   @param[in] chunkOffsetBytes - chunk offset in packets
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *
  *	  Temporal Properties: Synchronous, Immediate
  */
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_SetExpectedOffset(_in_ CHUNKSTAT_HANDLE handle,
											 _in_ XULONG chunkId,
											 _in_ XULONG chunkOffsetPackets);

/*===========================================================================*/
/**   @brief  get expected chunk offset
  *
  *	  This function gets the expected chunk offset. 
  *	  This size reflects the chunk offset and not its CNP offset.
  *
  *   @param[in] handle - CHUNKSTAT Handle for the required recording
  *
  *	  @param[in] chunkId - chunk ID. assuming 0,1,2,...numChunks
  *   
  *   @param[out] chunkOffsetBytes - chunk offset in packets
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_NOT_INITIALIZE if expected chunk size is not initialized
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *	
  *	  Temporal Properties: Synchronous, Immediate
  */
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_GetExpectedOffset(_in_  CHUNKSTAT_HANDLE handle,
											 _in_  XULONG chunkId,
											 _out_ XULONG *chunkOffsetPackets);

#ifdef HDI_SYS
/*===========================================================================*/
/**   @brief  set actual chunk offset
  *
  *	  This function sets the actual chunk offset in the recording file.
  *	  This size reflects the chunk offset and not its CNP offset.
  *
  *   @param[in] handle - CHUNKSTAT Handle for the required recording
  *
  *	  @param[in] chunkId - chunk ID. assuming 0,1,2,...numChunks
  *   
  *   @param[in] chunkOffsetBytes - chunk offset in packets
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *
  *	  Temporal Properties: Synchronous, Immediate
  */
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_SetActualOffset(_in_ CHUNKSTAT_HANDLE handle,
										   _in_ XULONG chunkId,
										   _in_ XULONG chunkOffsetPackets);

/*===========================================================================*/
/**   @brief  get actual chunk offset
  *
  *	  This function gets the actual chunk offset in the recording file.
  *	  This size reflects the chunk offset and not its CNP offset.
  *
  *   @param[in] handle - CHUNKSTAT Handle for the required recording
  *
  *	  @param[in] chunkId - chunk ID. assuming 0,1,2,...numChunks
  *   
  *   @param[out] chunkOffsetBytes - chunk offset in packets
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_NOT_INITIALIZE if expected chunk size is not initialized
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *	
  *	  Temporal Properties: Synchronous, Immediate
  */
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_GetActualOffset(_in_ CHUNKSTAT_HANDLE handle,
										   _in_ XULONG chunkId,
										   _out_ XULONG *chunkOffsetPackets);

/*===========================================================================*/
/**   @brief sets chunks validations
  *
  *	  This function sets whether the chunks data for the recording are valid.
  *
  *   @param[in] handle - CHUNKSTAT Handle for the required recording
  *
  *	  @param[in] is_valid - XTRUE in case of a valid data, XFALSE otherwise.
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *
  *	  Temporal Properties: Synchronous, Immediate
  */
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_SetChunksValidation(_in_ CHUNKSTAT_HANDLE handle,_in_ XBOOL is_valid);

/*===========================================================================*/
/**   @brief gets chunks validations
  *
  *	  This function gets whether the chunks data for the recording are valid.
  *	  Chunks data may not be valid if a power failure occurred during merge 
  *	  (stiching) operation.
  *
  *   @param[in] path - path to recording directory 
  *
  *	  @param[out] is_valid - XTRUE in case of a valid data, XFALSE otherwise.
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *
  *	  Temporal Properties: Synchronous, Long
  */
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_GetChunksValidation(_in_ char *path,_out_ XBOOL *is_valid);

#endif /*HDI_SYS */

/*===========================================================================*/
/**   @brief flushing chunks status to the disk
  *
  *	  This function flush chunks information into the disk  
  *
  *   @param[in] handle - CHUNKSTAT Handle for the required recording
  *
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *
  *	  Temporal Properties: Synchronous, Long
  */
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_FlushSession(_in_ CHUNKSTAT_HANDLE handle);

/*===========================================================================*/
/**   @brief flushing chunk status to the disk
  *
  *	  This function flush chunks information into the disk  
  *
  *   @param[in] handle - CHUNKSTAT Handle for the required recording
  *	  @param[in] chunk id - chunk id to be flushed to disk
  *	  @return CHUNKSTAT_STATUS_OK if successful
  *
  *	  @return CHUNKSTAT_STATUS_ERROR if an error occurred
  *
  *	  Temporal Properties: Synchronous, Long
  */
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_FlushChunk(_in_ CHUNKSTAT_HANDLE handle,_in_ XULONG chunkId);

#endif /* CHUNK_STAT_H_ */
