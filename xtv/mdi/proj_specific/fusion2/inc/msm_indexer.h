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

#ifndef MSM_INDEXER_H_
#define MSM_INDEXER_H_

#include "msm_common.h"
#include "nds/xstd.h"	   /* for xoff_t */
#include "msm_mfs.h"       /* for MSM_MFS_SHREC_HANDLE/MSM_MFS_VFILE_HANDLE */
#include "mcm_mediaconn.h" /* for MCM_MEDIACONN_HANDLE */

/*===========================================================================*/
/* A brief explanation for working with index and assignments
   ----------------------------------------------------------
   Each index may have several assignments. Each assignment represents a new
   value for the index and it contains a packet number and time from the 
   beginning of the recording and the data itself. An assignment is in effect
   from its packet number untill the packet number of the next assignment of
   the same index. The current assignment is the assignment that is in effect
   at the current play position.
   An example (with packets, the API with time has similar logic): 
   Assume there are assignments of the same index at packets 10, 20, 30, 40
   and 50. Assume also that the current play position is at packet 35. 
   Calling MSM_INDEXER_GetCurrentAssignment will result in returning the
   assignment at packet 30.
   Calling MSM_INDEXER_GetAssignmentByPacket with packet 30 or 35 will result
   in returning the assignment at packet 30.
   Calling MSM_INDEXER_GetNextAssignmentsAfterPacket with packet 30 or 35 and 2 
   requested assignments will result in returning the assignments at packet 40
   and packet 50.
   Calling MSM_INDEXER_GetNextAssignmentsFromPacket with packet 30 or 35 and 2 
   requested assignments will result in returning the assignments at packet 30
   and packet 40.
   Calling MSM_INDEXER_GetPreviousAssignmentsBeforePacket with packet 30 or 35
   and 2 requested assignments will result in returning the assignments at
   packet 20 and packet 10.
   Calling MSM_INDEXER_GetPreviousAssignmentsFromPacket with packet 30 or 35
   and 2 requested assignments will result in returning the assignments at
   packet 30 and packet 20.

   Note that the direction of the playback is irrelevant to the returned
   assignments.
/*===========================================================================*/

/**
 * @defgroup MSM_INDEXER_GROUP MSM_INDEXER interface
 *
 * @{
 */


#define MSM_INDEXER_MAX_NAME_SIZE  (16)   /*!< @brief The maximum size of an index name in bytes */

#define MSM_INDEXER_MAX_REQ_ASSIGNS  (6)  /*!< @brief The maximum number of requested assignments */

/** @brief MSM_INDEXER_STATUS different values */
enum MSM_IND_STAT_VAL
{
	MSM_IND_STAT_VAL_OK = 0,						
	MSM_IND_STAT_VAL_ERROR,					
	MSM_IND_STAT_VAL_INDEX_ALREADY_EXIST,
	MSM_IND_STAT_VAL_INVALID_INDEX_HANDLE,
	MSM_IND_STAT_VAL_INVALID_MCM_HANDLE,		
	MSM_IND_STAT_VAL_INVALID_SHREC_HANDLE,
	MSM_IND_STAT_VAL_INVALID_VFILE_HANDLE,
	MSM_IND_STAT_VAL_DATA_ALREADY_EXIST,		
	MSM_IND_STAT_VAL_POSITION_OUT_OF_BOUNDS,
	MSM_IND_STAT_VAL_POSITION_IS_INVALID,		
	MSM_IND_STAT_VAL_INDEX_DOES_NOT_EXIST,		
	MSM_IND_STAT_VAL_RECORDING_IS_NOT_ACTIVE,
	MSM_IND_STAT_VAL_PLAYBACK_IS_NOT_ACTIVE,		
	MSM_IND_STAT_VAL_MAX_NAME_SIZE_EXCEEDED,	
	MSM_IND_STAT_VAL_DATA_DOES_NOT_EXIST,		
	MSM_IND_STAT_VAL_LISTENER_ALREADY_REGISTERED,
	MSM_IND_STAT_VAL_INVALID_LISTENER,
	MSM_IND_STAT_VAL_LISTENER_NOT_REGISTERED,
	MSM_IND_STAT_VAL_MAX_REQ_ASSIGNS_EXCEEDED,
	MSM_IND_STAT_VAL_TOO_MANY_INDEXES,	
	MSM_IND_STAT_VAL_TOO_MANY_HANDLES
};

/* @brief return status for MSM_INDEXER */
#define MSM_INDEXER_STATUS_OK							(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_NONE, MSM_IND_STAT_VAL_OK))							/*!< @brief Success status */
#define MSM_INDEXER_STATUS_ERROR						(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_ERROR))						/*!< @brief General failure status */
#define MSM_INDEXER_STATUS_INDEX_ALREADY_EXIST			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_INDEX_ALREADY_EXIST))		/*!< @brief An index with that name already exists in the system */
#define MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_INVALID_INDEX_HANDLE))		/*!< @brief Invalid index handle */
#define MSM_INDEXER_STATUS_INVALID_MCM_HANDLE			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_INVALID_MCM_HANDLE))		/*!< @brief Invalid MCM handle */
#define MSM_INDEXER_STATUS_INVALID_SHREC_HANDLE			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_INVALID_SHREC_HANDLE))		/*!< @brief Invalid shrec handle */
#define MSM_INDEXER_STATUS_INVALID_VFILE_HANDLE			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_INVALID_VFILE_HANDLE))		/*!< @brief Invalid vfile handle */
#define MSM_INDEXER_STATUS_DATA_ALREADY_EXIST			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_DATA_ALREADY_EXIST))		/*!< @brief A data at the specified time for that index already exists */
#define MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS		(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_POSITION_OUT_OF_BOUNDS))	/*!< @brief The position is out of the recording boundary */
#define MSM_INDEXER_STATUS_POSITION_IS_INVALID			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_POSITION_IS_INVALID))		/*!< @brief The position is in the recording boundary but it is not at about the current end of the recording */
#define MSM_INDEXER_STATUS_INDEX_DOES_NOT_EXIST			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_INDEX_DOES_NOT_EXIST))		/*!< @brief An index with that name does not exist in the system */
#define MSM_INDEXER_STATUS_RECORDING_IS_NOT_ACTIVE		(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_RECORDING_IS_NOT_ACTIVE))	/*!< @brief A new data for the index cannot be set when recording is not active */
#define MSM_INDEXER_STATUS_PLAYBACK_IS_NOT_ACTIVE		(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_PLAYBACK_IS_NOT_ACTIVE))	/*!< @brief The current data for the index cannot be retrieved when playback is not active */
#define MSM_INDEXER_STATUS_MAX_NAME_SIZE_EXCEEDED		(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_MAX_NAME_SIZE_EXCEEDED))	/*!< @brief The index name size exceeds the maximum length */
#define MSM_INDEXER_STATUS_DATA_DOES_NOT_EXIST			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_DATA_DOES_NOT_EXIST))		/*!< @brief An index data does not exist */
#define MSM_INDEXER_STATUS_LISTENER_ALREADY_REGISTERED  (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_LISTENER_ALREADY_REGISTERED)) /*!< @brief A listener is already registered for this index handle */
#define MSM_INDEXER_STATUS_INVALID_LISTENER				(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_INVALID_LISTENER))			/*!< @brief If the given listener is NULL */
#define MSM_INDEXER_STATUS_LISTENER_NOT_REGISTERED		(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_LISTENER_NOT_REGISTERED))	    /*!< @brief A listener is NOT already registered for this index handle */
#define MSM_INDEXER_STATUS_MAX_REQ_ASSIGNS_EXCEEDED		(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_MAX_REQ_ASSIGNS_EXCEEDED))	/*!< @brief The requested number of assignments exceeds the maximum number */
#define MSM_INDEXER_STATUS_TOO_MANY_INDEXES				(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_TOO_MANY_INDEXES))			/*!< @brief Cannot create more indexes */
#define MSM_INDEXER_STATUS_TOO_MANY_HANDLES				(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_TOO_MANY_HANDLES))			/*!< @brief Too many allocated handles */


/** @brief MSM_INDEXER_HANDLE Defines a handle to an index */
typedef uint32_t MSM_INDEXER_HANDLE;

#define MSM_INDEXER_ILLEGAL_HANDLE  (0XFFFFFFFF)  /*!< @brief Illegal handle value for MSM_INDEXER_HANDLE */

/** @} 
    * End of group belonging
    */

/** @brief An index assignment */
typedef struct MSM_INDEXER_ASSIGNMENT_TAG
{
	uint32_t		data_length;	    /*!< @brief The length of the data in bytes */
	uint8_t		   *pData;			    /*!< @brief Pointer to the data {SIZEPARAM(data_length) SIZECONST(UNDEFINED)} */
	xoff_t			position_by_time;   /*!< @brief The position (in milliseconds) from the beginning of the recording */
	xoff_t			position_by_packet; /*!< @brief The position (in packet number) from the beginning of the recording */
} MSM_INDEXER_ASSIGNMENT;

/*===========================================================================*/
/**   @brief Notifies that a new assignment of the specified index has become
	  @brief current. 
      
	  This notification is sent from the MSM_INDEXER when it has detected that
	  an assignment of a requested index has gone into effect, based on the
	  current playback position. {ASYNC}

	  @param[in] index_handle A handle to the index.
      @param[in] assignment The current assignment of the specified index handle

      @sa MSM_INDEXER_RegisterNotifyAssignment
 */
/*===========================================================================*/
typedef void (*MSM_INDEXER_ASSIGNMENT_LISTENER) (MSM_INDEXER_HANDLE		index_handle,
												 MSM_INDEXER_ASSIGNMENT	assignment);


 /*===========================================================================*/
/**   @brief Initialises the MSM_INDEXER interface
	  
	  @return    MSM_INDEXER_STATUS_OK If successful,
				 MSM_INDEXER_STATUS_ERROR otherwise 
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_Init (void);		

/*===========================================================================*/
/**   @brief Terminates the MSM_INDEXER interface
	  
	  @return    MSM_INDEXER_STATUS_OK If successful,
				 MSM_INDEXER_STATUS_ERROR otherwise 
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_Terminate (void);
	
/*===========================================================================*/											
/**   @brief Creates a new index in the active recording
	  
	  The returned index handle will be used to store data for that index in
	  a different time position in the recording.
	  In append mode, the index may already exist and this is legal.
	  
	  @param[in] MCM_handle The MCM handle of the active recoding.
      @param[in] pIndex_name A null terminated string that presents a unique
				 name for the index with maximum MSM_INDEXER_MAX_NAME_SIZE. 
				 The prefix of the name is the client name.
				 {SIZENULL SIZECONST(MSM_INDEXER_MAX_NAME_SIZE)}
      @param[out] pIndex_handle A unique handle to the index.
	  
	  @return    MSM_INDEXER_STATUS_OK If successful

			     Returns an error in the following cases:
	  @return    MSM_INDEXER_STATUS_INVALID_MCM_HANDLE If the MCM handle is not an 
				 handle for an active recording.
	  @return    MSM_INDEXER_STATUS_INDEX_ALREADY_EXIST If an index of the same name
				 already exists and this is not a recording in append mode.
	  @return    MSM_INDEXER_STATUS_MAX_NAME_SIZE_EXCEEDED If the index name exceedes
				 MSM_INDEXER_MAX_NAME_SIZE
	  @return    MSM_INDEXER_STATUS_TOO_MANY_INDEXES Cannot create more indexes
	  @return    MSM_INDEXER_STATUS_ERROR otherwise
	  
	  @pre       The MCM handle exists in the system.  
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_CreateIndexByMCMHandle (MCM_MEDIACONN_HANDLE MCM_handle,
												  uint8_t			   *pIndex_name,
											      MSM_INDEXER_HANDLE   *pIndex_handle);
	
/*===========================================================================*/											
/**   @brief Creates a new index in the recorded file
	  
	  The returned index handle will be used to store data for that index in
	  a different time position in the recording.
	  
	  @param[in] shrec_handle Shrec handle of the recording.
      @param[in] pIndex_name A null terminated string that presents a unique
				 name for the index with maximum MSM_INDEXER_MAX_NAME_SIZE. 
				 The prefix of the name is the client name.
				 {SIZENULL SIZECONST(MSM_INDEXER_MAX_NAME_SIZE)}
      @param[out] pIndex_handle A unique handle to the index.
	  
	  @return    MSM_INDEXER_STATUS_OK If successful

			     Returns an error in the following cases:
	  @return    MSM_INDEXER_STATUS_INVALID_SHREC_HANDLE If the shrec handle is invalid
	  @return    MSM_INDEXER_STATUS_INDEX_ALREADY_EXIST If an index of the same name
				 already exists and this is not a recording in append mode.
	  @return    MSM_INDEXER_STATUS_MAX_NAME_SIZE_EXCEEDED If the index name exceedes
				 MSM_INDEXER_MAX_NAME_SIZE
	  @return    MSM_INDEXER_STATUS_TOO_MANY_INDEXES Cannot create more indexes
	  @return    MSM_INDEXER_STATUS_ERROR otherwise
	  
	  @pre       The content exists in the system.
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_CreateIndexByShrecHandle (MSM_MFS_SHREC_HANDLE		shrec_handle,
												    uint8_t				   *pIndex_name,
											        MSM_INDEXER_HANDLE	   *pIndex_handle);

/*===========================================================================*/
/**   @brief Gets an index handle during playback to an existing index in the
	  @brief recording.
       
	  The index handle is opened for playback it order to get existing data
      
	  @param[in] MCM_handle The MCM handle of the playback.
	  @param[in] pIndex_name A null terminated string that presents a unique 
	             name for the index with maximum MSM_INDEXER_MAX_NAME_SIZE. 
				 The prefix of the name is the client name.
				 {SIZENULL SIZECONST(MSM_INDEXER_MAX_NAME_SIZE)}
      @param[out] pIndex_handle  A handle to the index.
	  
	  @return    MSM_INDEXER_STATUS_OK If successful

      @return    Returns an error in the following case: 
	  @return    MSM_INDEXER_STATUS_INVALID_MCM_HANDLE If the MCM handle is not an 
				 handle for an active playback.
	  @return    MSM_INDEXER_STATUS_INDEX_DOES_NOT_EXIST If the index does not exist
				 in the content
	  @return    MSM_INDEXER_STATUS_MAX_NAME_SIZE_EXCEEDED If the index name exceedes
				 MSM_INDEXER_MAX_NAME_SIZE
	  @return    MSM_INDEXER_STATUS_TOO_MANY_HANDLES Cannot allocate new index handle
	  @return    MSM_INDEXER_STATUS_ERROR otherwise
	  
      @pre       The MCM handle exists in the system.   	   
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_OpenIndexByMCMHandle (MCM_MEDIACONN_HANDLE	MCM_handle,
												uint8_t				   *pIndex_name,
												MSM_INDEXER_HANDLE	   *pIndex_handle);

/*===========================================================================*/
/**   @brief Gets an index handle to an existing index in the non-active 
	  @brief recording. 
       
	  The index handle is opened for non-active contents in order to get
	  existing data. The functions MSM_INDEXER_RegisterNotifyAssignment and 
	  MSM_INDEXER_GetCurrentAssignment must not be called in such a case.
      
	  @param[in] shrec_handle Shrec handle of the recording.
	  @param[in] pIndex_name A null terminated string that presents a unique 
	             name for the index with maximum MSM_INDEXER_MAX_NAME_SIZE. 
				 The prefix of the name is the client name.
				 {SIZENULL SIZECONST(MSM_INDEXER_MAX_NAME_SIZE)}
      @param[out] pIndex_handle  A handle to the index.
	  
	  @return    MSM_INDEXER_STATUS_OK If successful

      @return    Returns an error in the following case: 
	  @return    MSM_INDEXER_STATUS_INVALID_SHREC_HANDLE If the shrec handle is invalid
	  @return    MSM_INDEXER_STATUS_INDEX_DOES_NOT_EXIST If the index does not exist
				 in the content
	  @return    MSM_INDEXER_STATUS_MAX_NAME_SIZE_EXCEEDED If the index name exceedes
				 MSM_INDEXER_MAX_NAME_SIZE
	  @return    MSM_INDEXER_STATUS_TOO_MANY_HANDLES Cannot allocate new index handle
	  @return    MSM_INDEXER_STATUS_ERROR otherwise
	  
      @pre       The content exists in the system.	   
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_OpenIndexByShrecHandle (MSM_MFS_SHREC_HANDLE		shrec_handle,
												  uint8_t				   *pIndex_name,
												  MSM_INDEXER_HANDLE	   *pIndex_handle);

/*===========================================================================*/
/**   @brief Gets an index handle to an existing index in the non-active 
	  @brief recording. 
       
	  The index handle is opened for non-active contents in order to get
	  existing data. The functions MSM_INDEXER_RegisterNotifyAssignment and 
	  MSM_INDEXER_GetCurrentAssignment must not be called in such a case.
      
	  @param[in] vfile_handle VFile handle of the recording.
	  @param[in] pIndex_name A null terminated string that presents a unique 
	             name for the index with maximum MSM_INDEXER_MAX_NAME_SIZE. 
				 The prefix of the name is the client name.
				 {SIZENULL SIZECONST(MSM_INDEXER_MAX_NAME_SIZE)}
      @param[out] pIndex_handle  A handle to the index.
	  
	  @return    MSM_INDEXER_STATUS_OK If successful

      @return    Returns an error in the following case: 
	  @return    MSM_INDEXER_STATUS_INVALID_VFILE_HANDLE If the vfile handle is invalid
	  @return    MSM_INDEXER_STATUS_INDEX_DOES_NOT_EXIST If the index does not exist
				 in the content
	  @return    MSM_INDEXER_STATUS_MAX_NAME_SIZE_EXCEEDED If the index name exceedes
				 MSM_INDEXER_MAX_NAME_SIZE
	  @return    MSM_INDEXER_STATUS_TOO_MANY_HANDLES Cannot allocate new index handle
	  @return    MSM_INDEXER_STATUS_ERROR otherwise
	  
      @pre       The content exists in the system.	   
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_OpenIndexByVFileHandle (MSM_MFS_VFILE_HANDLE		vfile_handle,
												  uint8_t				   *pIndex_name,
												  MSM_INDEXER_HANDLE	   *pIndex_handle);
	
/*===========================================================================*/
/**   @brief Releases the index handle when the client is finished using it.
      
	  It is the client's responsibity to release the index handle when it will
	  not be in use anymore. The MSM_INDEXER releases all resources related to 
	  this handle.
	  
	  @param[in] index_handle  The handle to the index.

	  @return    MSM_INDEXER_STATUS_OK If successful

      @return    Returns an error in the following cases: 
	  @return    MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid.
	  @return    MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_CloseIndex (MSM_INDEXER_HANDLE	index_handle);	

/*===========================================================================*/
/**   @brief Sets the data of an index that is in effect from the current end of
	  @brief the recording.
	  
	  This function adds a new assignment for an index of an active recording
	  at the current end of the recording.
	  
	  @param[in] index_handle The handle to the specified index.
	  @param[in] data_length The length of the data in bytes.
	  @param[in] pData Pointer to the data to store.
	  {SIZEPARAM(data_length) SIZECONST(UNDEFINED)}

      @return    MSM_INDEXER_STATUS_OK If successful

      @return    Returns an error in the following cases: 
	  @return    MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid.
	  @return    MSM_INDEXER_STATUS_RECORDING_IS_NOT_ACTIVE If the index_handle was not
	             generated for recording so it is not possible to set
				 an assignmnet with it.
	  @return    MSM_INDEXER_STATUS_DATA_ALREADY_EXIST If assignment at the specified
	             time for that index already exists.	  
	  @return    MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_SetCurrentAssignment (MSM_INDEXER_HANDLE	index_handle,
									 			uint32_t			data_length,
												const uint8_t	   *pData);

/*===========================================================================*/
/**   @brief Sets the data of an index that is in effect from a specific time.
	  
	  This function adds a new assignment for an index of an active recording
	  at a specific time. The time should be at about the current end of the
	  active recording, i.e. let e be the current end of the active recording 
	  and let t be the specified time then:
		e - (a few minutes) < t <= e.
	  
	  @param[in] index_handle The handle to the specified index.
	  @param[in] data_length The length of the data in bytes.
	  @param[in] pData Pointer to the data to store.
      {SIZEPARAM(data_length) SIZECONST(UNDEFINED)}
	  @param[in] position_by_time The position (in units of milli-seconds) from
	             the beginning of the recording.
	  
	  @return    MSM_INDEXER_STATUS_OK If successful

      @return    Returns an error in the following cases: 
	  @return    MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid.
	  @return    MSM_INDEXER_STATUS_RECORDING_IS_NOT_ACTIVE If the index_handle was not
	             generated for recording so it is not possible to set
				 an assignmnet with it.
	  @return    MSM_INDEXER_STATUS_DATA_ALREADY_EXIST If assignment at the specified
	             time for that index already exists.	  
	  @return    MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @return	 MSM_INDEXER_STATUS_POSITION_IS_INVALID If the position is not at 
				 about the current end of the recording.
	  @return    MSM_INDEXER_STATUS_ERROR otherwise
	  
	  @pre		 The specified time was already recorded.
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_SetNewAssignmentByTime (MSM_INDEXER_HANDLE	index_handle,
									 			  uint32_t				data_length,
												  const uint8_t		   *pData,
												  xoff_t				position_by_time);											 

/*===========================================================================*/
/**   @brief Sets the data of an index that is in effect from a specific packet
      @brief number.
      
	  This function adds a new assignment for an index of an active recording
	  at a specific packet. The packet should be at about the current end of the
	  active recording, i.e. let e be the current end of the active recording 
	  and let p be the specified packet then:
		e - (a few minutes) < p <= e.
      
	  @param[in] index_handle The handle to the index.
	  @param[in] data_length The length of the data in bytes.
	  @param[in] pData Pointer to the data to store.
	  {SIZEPARAM(data_length) SIZECONST(UNDEFINED)}
	  @param[in] position_by_packet The position, expressed in units of packet
	             number, from the beginning of the recording.
	  
	  @return    MSM_INDEXER_STATUS_OK If successful

      @return    Returns an error in the following cases: 
	  @return    MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid.
	  @return    MSM_INDEXER_STATUS_RECORDING_IS_NOT_ACTIVE If the index_handle was not
	             generated for recording so it is not possible to set
				 an assignmnet with it.
	  @return    MSM_INDEXER_STATUS_DATA_ALREADY_EXIST If assignment at the specified
	             packet for that index already exists.	  
	  @return    MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @return	 MSM_INDEXER_STATUS_POSITION_IS_INVALID If the position is not at 
				 about the current end of the recording.
	  @return    MSM_INDEXER_STATUS_ERROR otherwise
	  
	  @pre		 The specified packet was already recorded.
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_SetNewAssignmentByPacket (MSM_INDEXER_HANDLE	index_handle,
													uint32_t			data_length,
													const uint8_t	   *pData,
													xoff_t				position_by_packet);

/*===========================================================================*/
/**   @brief Gets an index assignment corresponding to the current playback
	  @brief position.
			 
	  This function must not be called if the index handle is for non-active
	  contents or for recording.

	  Note: If the content referred by the index handle is open for recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation but executed
	  before the set operation because of task priority. It is
	  client's responsibility to synchronize the set and get activities.

      
	  @param[in] index_handle The handle to the index.
      @param[out] pAssignment The current assignment of the specified index
				  handle
	  
	  @return    MSM_INDEXER_STATUS_OK If successful

      @return    Returns an error in the following cases: 
	  @return    MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid
	  @return	 MSM_INDEXER_STATUS_PLAYBACK_IS_NOT_ACTIVE If the index_handle was not
	             generated for playback so there is no current assignment.
	  @return    MSM_INDEXER_STATUS_DATA_DOES_NOT_EXIST If there is no current
	             assignment for this index
	  @return    MSM_INDEXER_STATUS_ERROR otherwise
	  
	  @pre		 The content is open for playback.
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetCurrentAssignment (MSM_INDEXER_HANDLE			index_handle,
		 										MSM_INDEXER_ASSIGNMENT	   *pAssignment);

/*===========================================================================*/
/**   @brief Gets the index assignment that is in effect at the given time
	  
	  This function may be used in record/play/read mode.

	  Note: If the content referred by the index handle is open for recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation but executed
	  before the set operation because of task priority. It is
	  client's responsibility to synchronize the set and get activities.
	  
	  @param[in] index_handle The handle to the index 
      @param[in] position_by_time The time from the beginning of the recording
	             (in milliseconds) from which to start searching for the new
				 assignment. The time of the assignment (if exists) will
				 always be smaller or equal to this time.
      @param[out] pAssignment The assignment of the specified index handle that
				  is in effect in the specified time.
	  
	  @return    MSM_INDEXER_STATUS_OK If successful

      @return    Returns an error in the following cases: 
	  @return    MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid
	  @return    MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @return    MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetAssignmentByTime (MSM_INDEXER_HANDLE			index_handle,
											   xoff_t						position_by_time,
	   										   MSM_INDEXER_ASSIGNMENT	   *pAssignment);

/*===========================================================================*/
/**   @brief Gets the index assignment that is in effect at the given packet
      @brief number. 
	  
	  This function may be used in record/play/read mode.

	  Note: If the content referred by the index handle is open for recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation but executed
	  before the set operation because of task priority. It is
	  client's responsibility to synchronize the set and get activities.
	  
	  @param[in] index_handle The handle to the index
      @param[in] position_by_packet The packet number from beginning of the
	             recording from which to start searching for the new 
				 assignment. The packet of the assignment (if exists) will
				 always be smaller or equal to this packet.
	  @param[out] pAssignment The assignment of the specified index handle that
				  is in effect in the specified packet.
	  
	  @return    MSM_INDEXER_STATUS_OK If successful

      @return    Returns an error in the following cases: 
	  @return    MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid
	  @return    MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @return    MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetAssignmentByPacket (MSM_INDEXER_HANDLE			index_handle,
												 xoff_t						position_by_packet,
	   											 MSM_INDEXER_ASSIGNMENT	   *pAssignment);

/*===========================================================================*/
/**   @brief Gets the index assignments that are in effect immediately after the
      @brief given time. 
	  
	  This function may be used in record/play/read mode.
	  See an example at the beginning of the file.

	  Note: If the content referred by the index handle is open for recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation but executed
	  before the set operation because of task priority. It is
	  client's responsibility to synchronize the set and get activities.

	  @param[in] index_handle The handle to the index 
      @param[in] position_by_time The time from the beginning of the recording
	             (in milliseconds) from which to start searching for the new
				 assignment. The time of a next assignment (if exists) will
				 always be greater than this time.
	  @param[in] requested_assignments_count The requested number of assignments
      @param[out] pAssignment_array An array, allocated by the caller, of 
				  assignments of the specified index handle. The order of the 
				  assignments in the array is as the order in the recording and
				  the assignment with the smallest packet number will be the
				  first in the array and the assignment with the biggest packet
				  number will be the last in the array.
	  @param[out] pReturned_assignments_count The actual returned number of 
				  assignments or 0 if no assignmnets were found
	  
	  @return    MSM_INDEXER_STATUS_OK If successful

      @return    Returns an error in the following cases: 
	  @return    MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid
	  @return    MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @return	 MSM_INDEXER_STATUS_MAX_REQ_ASSIGNS_EXCEEDED requested_assignments_count
				 exceeds MSM_INDEXER_MAX_REQ_ASSIGNS.
	  @return    MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetNextAssignmentsAfterTime (MSM_INDEXER_HANDLE		index_handle,
													   xoff_t					position_by_time,
	   												   uint16_t					requested_assignments_count,
	   												   MSM_INDEXER_ASSIGNMENT  *pAssignment_array,
													   uint16_t				   *pReturned_assignments_count);

/*===========================================================================*/
/**   @brief Gets the index assignments that are in effect immediately after
      @brief the given packet number. 
	  
	  This function may be used in record/play/read mode.
	  See an example at the beginning of the file.

	  Note: If the content referred by the index handle is open for recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation but executed
	  before the set operation because of task priority. It is
	  client's responsibility to synchronize the set and get activities.

	  @param[in] index_handle The handle to the index
      @param[in] position_by_packet The packet number from beginning of the 
	             recording from which to start searching for the new
				 assignment. The packet of a next assignment (if exists) will
				 always be greater than this packet.
      @param[in] requested_assignments_count The requested number of assignments
	  @param[out] pAssignment_array An array, allocated by the caller, of
				  assignments of the specified index handle. The order of the 
				  assignments in the array is as the order in the recording and
				  the assignment with the smallest packet number will be the
				  first in the array and the assignment with the biggest packet
				  number will be the last in the array.
	  @param[out] pReturned_assignments_count The actual returned number of 
				  assignments or 0 if no assignmnets were found
	  
	  @return    MSM_INDEXER_STATUS_OK If successful

      @return    Returns an error in the following cases: 
	  @return    MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid
	  @return    MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @return	 MSM_INDEXER_STATUS_MAX_REQ_ASSIGNS_EXCEEDED requested_assignments_count
				 exceeds MSM_INDEXER_MAX_REQ_ASSIGNS.
	  @return    MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetNextAssignmentsAfterPacket (MSM_INDEXER_HANDLE			index_handle,
													     xoff_t						position_by_packet,
													     uint16_t					requested_assignments_count,
	   												     MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
													     uint16_t				   *pReturned_assignments_count);

/*===========================================================================*/
/**   @brief Gets the index assignments that are in effect at or after the
      @brief given time. 
	  
	  This function is equal to calling MSM_INDEXER_GetAssignmentByTime and 
	  MSM_INDEXER_GetNextAssignmentsAfterTime.
	  This function may be used in record/play/read mode.
	  See an example at the beginning of the file.

	  Note: If the content referred by the index handle is open for recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation but executed
	  before the set operation because of task priority. It is
	  client's responsibility to synchronize the set and get activities.

	  @param[in] index_handle The handle to the index 
      @param[in] position_by_time The time from the beginning of the recording
	             (in milliseconds) from which the returned assignments must be
				 in effect.
	  @param[in] requested_assignments_count The requested number of assignments
      @param[out] pAssignment_array An array, allocated by the caller, of 
				  assignments of the specified index handle. The order of the 
				  assignments in the array is as the order in the recording and
				  the assignment with the smallest packet number will be the
				  first in the array and the assignment with the biggest packet
				  number will be the last in the array.
	  @param[out] pReturned_assignments_count The actual returned number of 
				  assignments or 0 if no assignmnets were found
	  
	  @return    MSM_INDEXER_STATUS_OK If successful

      @return    Returns an error in the following cases: 
	  @return    MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid
	  @return    MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @return	 MSM_INDEXER_STATUS_MAX_REQ_ASSIGNS_EXCEEDED requested_assignments_count
				 exceeds MSM_INDEXER_MAX_REQ_ASSIGNS.
	  @return    MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetNextAssignmentsFromTime (MSM_INDEXER_HANDLE		index_handle,
													  xoff_t					position_by_time,
	   												  uint16_t					requested_assignments_count,
	   												  MSM_INDEXER_ASSIGNMENT   *pAssignment_array,
													  uint16_t				   *pReturned_assignments_count);

/*===========================================================================*/
/**   @brief Gets the index assignments that are in effect at or after
      @brief the given packet number. 
	  
	  This function is equal to calling MSM_INDEXER_GetAssignmentByPacket and 
	  MSM_INDEXER_GetNextAssignmentsAfterPacket.
	  This function may be used in record/play/read mode.
	  See an example at the beginning of the file.

	  Note: If the content referred by the index handle is open for recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation but executed
	  before the set operation because of task priority. It is
	  client's responsibility to synchronize the set and get activities.

	  @param[in] index_handle The handle to the index
      @param[in] position_by_packet The packet number from beginning of the 
	             recording from which the returned assignments must be
				 in effect.
      @param[in] requested_assignments_count The requested number of assignments
	  @param[out] pAssignment_array An array, allocated by the caller, of
				  assignments of the specified index handle. The order of the 
				  assignments in the array is as the order in the recording and
				  the assignment with the smallest packet number will be the
				  first in the array and the assignment with the biggest packet
				  number will be the last in the array.
	  @param[out] pReturned_assignments_count The actual returned number of 
				  assignments or 0 if no assignmnets were found
	  
	  @return    MSM_INDEXER_STATUS_OK If successful

      @return    Returns an error in the following cases: 
	  @return    MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid
	  @return    MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @return	 MSM_INDEXER_STATUS_MAX_REQ_ASSIGNS_EXCEEDED requested_assignments_count
				 exceeds MSM_INDEXER_MAX_REQ_ASSIGNS.
	  @return    MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetNextAssignmentsFromPacket (MSM_INDEXER_HANDLE			index_handle,
													    xoff_t						position_by_packet,
													    uint16_t					requested_assignments_count,
	   												    MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
													    uint16_t				   *pReturned_assignments_count);


/*===========================================================================*/
/**   @brief Gets the index assignments that are in effect immediately before
      @brief the assignment corresponding to the given time. 
	  
	  This function may be used in record/play/read mode.
	  See an example at the beginning of the file.

	  Note: If the content referred by the index handle is open for recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation but executed
	  before the set operation because of task priority. It is
	  client's responsibility to synchronize the set and get activities.

	  @param[in] index_handle The handle to the index
      @param[in] position_by_time The time (in milliseconds) in the content from
	             which to start searching for the new assignment. The time of
				 a previous assignment (if exists) will always be less than
				 this time.
      @param[in] requested_assignments_count The requested number of assignments
      @param[out] pAssignment_array An array, allocated by the caller, of 
				  assignments of the specified index handle. The order of the 
				  assignments in the array is as the order in the recording and
				  the assignment with the biggest packet number will be the
				  first in the array and the assignment with the smallest packet
				  number will be the last in the array.
	  @param[out] pReturned_assignments_count The actual returned number of 
				  assignments or 0 if no assignmnets were found
	  
	  @return    MSM_INDEXER_STATUS_OK If successful

      @return    Returns an error in the following cases: 
	  @return    MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid.
	  @return    MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @return	 MSM_INDEXER_STATUS_MAX_REQ_ASSIGNS_EXCEEDED requested_assignments_count
				 exceeds MSM_INDEXER_MAX_REQ_ASSIGNS.
	  @return    MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetPreviousAssignmentsBeforeTime (MSM_INDEXER_HANDLE			index_handle,
															xoff_t						position_by_time,
	   														uint16_t					requested_assignments_count,
	   														MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
															uint16_t				   *pReturned_assignments_count);

/*===========================================================================*/
/**   @brief Gets the index assignments that are in effect immediately before
      @brief the assignment corresponding to the given packet. 
	  
	  This function may be used in record/play/read mode.
	  See an example at the beginning of the file.

      Note: If the content referred by the index handle is open for recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation but executed
	  before the set operation because of task priority. It is
	  client's responsibility to synchronize the set and get activities.

      @param[in] index_handle The handle to the index.
      @param[in] position_by_packet The packet number in the content from which
	             to start searching for the new assignment. The packet of
				 a previous assignment (if exists) will always be less than
				 this packet.
	  @param[in] requested_assignments_count The requested number of assignments
      @param[out] pAssignment_array An array, allocated by the caller, of
				  assignments of the specified index handle. The order of the 
				  assignments in the array is as the order in the recording and
				  the assignment with the biggest packet number will be the
				  first in the array and the assignment with the smallest packet
				  number will be the last in the array.
	  @param[out] pReturned_assignments_count The actual returned number of 
				  assignments or 0 if no assignmnets were found
	  
	  @return    MSM_INDEXER_STATUS_OK If successful

      @return    Returns an error in the following cases: 
	  @return    MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid.
	  @return    MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @return	 MSM_INDEXER_STATUS_MAX_REQ_ASSIGNS_EXCEEDED requested_assignments_count
				 exceeds MSM_INDEXER_MAX_REQ_ASSIGNS.
	  @return    MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetPreviousAssignmentsBeforePacket (MSM_INDEXER_HANDLE		index_handle,
															  xoff_t					position_by_packet,
	   														  uint16_t					requested_assignments_count,
	   														  MSM_INDEXER_ASSIGNMENT   *pAssignment_array,
															  uint16_t				   *pReturned_assignments_count);


/*===========================================================================*/
/**   @brief Gets the index assignments that are in effect at or before the
      @brief given time. 
	  
	  This function is equal to calling MSM_INDEXER_GetAssignmentByTime and 
	  MSM_INDEXER_GetPreviousAssignmentsBeforeTime.
	  This function may be used in record/play/read mode.
	  See an example at the beginning of the file.

	  Note: If the content referred by the index handle is open for recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation but executed
	  before the set operation because of task priority. It is
	  client's responsibility to synchronize the set and get activities.

	  @param[in] index_handle The handle to the index 
      @param[in] position_by_time The time from the beginning of the recording
	             (in milliseconds) from which the returned assignments must be
				 in effect.
	  @param[in] requested_assignments_count The requested number of assignments
      @param[out] pAssignment_array An array, allocated by the caller, of 
				  assignments of the specified index handle. The order of the 
				  assignments in the array is as the order in the recording and
				  the assignment with the smallest packet number will be the
				  first in the array and the assignment with the biggest packet
				  number will be the last in the array.
	  @param[out] pReturned_assignments_count The actual returned number of 
				  assignments or 0 if no assignmnets were found
	  
	  @return    MSM_INDEXER_STATUS_OK If successful

      @return    Returns an error in the following cases: 
	  @return    MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid
	  @return    MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @return	 MSM_INDEXER_STATUS_MAX_REQ_ASSIGNS_EXCEEDED requested_assignments_count
				 exceeds MSM_INDEXER_MAX_REQ_ASSIGNS.
	  @return    MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetPreviousAssignmentsFromTime (MSM_INDEXER_HANDLE		index_handle,
														  xoff_t					position_by_time,
	   													  uint16_t					requested_assignments_count,
	   													  MSM_INDEXER_ASSIGNMENT   *pAssignment_array,
														  uint16_t				   *pReturned_assignments_count);

/*===========================================================================*/
/**   @brief Gets the index assignments that are in effect at or before
      @brief the given packet number. 
	  
	  This function is equal to calling MSM_INDEXER_GetAssignmentByPacket and 
	  MSM_INDEXER_GetPreviousAssignmentsBeforePacket.
	  This function may be used in record/play/read mode.
	  See an example at the beginning of the file.

	  Note: If the content referred by the index handle is open for recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation but executed
	  before the set operation because of task priority. It is
	  client's responsibility to synchronize the set and get activities.

	  @param[in] index_handle The handle to the index
      @param[in] position_by_packet The packet number from beginning of the 
	             recording from which the returned assignments must be
				 in effect.
      @param[in] requested_assignments_count The requested number of assignments
	  @param[out] pAssignment_array An array, allocated by the caller, of
				  assignments of the specified index handle. The order of the 
				  assignments in the array is as the order in the recording and
				  the assignment with the smallest packet number will be the
				  first in the array and the assignment with the biggest packet
				  number will be the last in the array.
	  @param[out] pReturned_assignments_count The actual returned number of 
				  assignments or 0 if no assignmnets were found
	  
	  @return    MSM_INDEXER_STATUS_OK If successful

      @return    Returns an error in the following cases: 
	  @return    MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid
	  @return    MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @return	 MSM_INDEXER_STATUS_MAX_REQ_ASSIGNS_EXCEEDED requested_assignments_count
				 exceeds MSM_INDEXER_MAX_REQ_ASSIGNS.
	  @return    MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetPreviousAssignmentsFromPacket (MSM_INDEXER_HANDLE			index_handle,
															xoff_t						position_by_packet,
															uint16_t					requested_assignments_count,
	   														MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
															uint16_t				   *pReturned_assignments_count);

/*===========================================================================*/
/**   @brief Gets the first index assignment in the content.
	  
	  This function may be used in record/play/read mode.
      
	  Note: If the content referred by the index handle is open for recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation but executed
	  before the set operation because of task priority. It is
	  client's responsibility to synchronize the set and get activities.
      
	  @param[in]  index_handle The handle to the index.
      @param[out] pAssignment The first assignment of the specified index handle
	  
	  @return    MSM_INDEXER_STATUS_OK If successful

      @return    Returns an error in the following case: 
	  @return    MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid.
 	  @return    MSM_INDEXER_STATUS_DATA_DOES_NOT_EXIST If there are no assignments
	             for this index
	  @return    MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetFirstAssignment (MSM_INDEXER_HANDLE			index_handle,
	   										  MSM_INDEXER_ASSIGNMENT	   *pAssignment);

/*===========================================================================*/
/**   @brief Registers a listener for the client to be notified during
      @brief playback when a new assignment for the index has become current.
	  
	  This function must not be called if the index handle is for non-active
	  contents or for recording. When the index handle is released, the 
	  MSM_INDEXER also un-registers this listener if it wasn't 
	  already un-registered.
      
	  @param[in] index_handle The handle to the index.
      @param[in] assign_listener The listener to be called when a new assignment
				 for the index has become current
      
	  @return	 MSM_INDEXER_STATUS_OK If successful

	  @return    Returns an error in the following cases: 
	  @return	 MSM_INDEXER_STATUS_PLAYBACK_IS_NOT_ACTIVE If the index_handle was not
				 generated for playback so it is not possible to register 
				 a listener.
	  @return    MSM_INDEXER_STATUS_LISTENER_ALREADY_REGISTERED A listener
                 is already registered for this index handle
	  @return    MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid
	  @return	 MSM_INDEXER_STATUS_INVALID_LISTENER If the given listener is NULL
	  @return	 MSM_INDEXER_STATUS_ERROR otherwise

	  @sa MSM_INDEXER_ASSIGNMENT_LISTENER
*/
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_RegisterAssignmentListener(MSM_INDEXER_HANDLE					index_handle,
												     MSM_INDEXER_ASSIGNMENT_LISTENER	assign_listener);

/*===========================================================================*/
/**   @brief Un-registers a listener for the client
      
	  @param[in] index_handle The handle to the index.
      
	  @return	 MSM_INDEXER_STATUS_OK If successful

	  @return    Returns an error in the following cases: 
	  @return	 MSM_INDEXER_STATUS_PLAYBACK_IS_NOT_ACTIVE If the index_handle was not
				 generated for playback so it is not possible to set 
				 a listener.
	  @return    MSM_INDEXER_STATUS_LISTENER_NOT_REGISTERED A listener
                 is not already registered for this index handle
	  @return    MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid
	  @return	 MSM_INDEXER_STATUS_ERROR otherwise

      @pre A listener was already registered for the given index handle

	  @sa MSM_INDEXER_ASSIGNMENT_LISTENER
	  @sa MSM_INDEXER_RegisterAssignmentListener
*/
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_UnRegisterAssignmentListener(MSM_INDEXER_HANDLE		index_handle);

/*=======================================================================================================*/

/** @} 
    * End of group belonging
    */

#endif /* MSM_INDEXER_H_ */

 