/*
    Copyright (c) NDS Limited 2009
 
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

#ifndef META_BUILD_CUNIT
#include "msm_common.h"
#include "nds/xstd.h"	   /* for xint64_t */
#include "msm_mfs.h"       /* for MSM_MFS_SHREC_HANDLE/MSM_MFS_VFILE_HANDLE */
#include "mcm_mediaconn.h" /* for MCM_MEDIACONN_HANDLE */
#else
#include "fusion_mock.h" 
#endif

/*===========================================================================*/
/* A brief explanation for working with index and assignments
   ----------------------------------------------------------
   Each index may have several assignments. Each assignment represents a new
   value for the index and it contains a packet number and time from the 
   beginning of the recording and the data itself. An assignment is in effect
   from its packet number until the packet number of the next assignment of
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
*/
/*===========================================================================*/

/**
 * @addtogroup MSM_INDEXER
 *
 * @{
 */


#define MSM_INDEXER_MAX_NAME_SIZE  (20)   /*!< @brief The maximum size of an index name in bytes */
#define MSM_INDEXER_MAX_PATH_SIZE   (100U)  /*!< @brief The maximum size of an index path in bytes */
#define MSM_INDEXER_MAX_REQ_ASSIGNS  (6)  /*!< @brief The maximum number of requested assignments */

/** @brief MSM_INDEXER_STATUS different values */
enum MSM_IND_STAT_VAL
{
	MSM_IND_STAT_VAL_OK = 0,						
	MSM_IND_STAT_VAL_NO_ASSIGN_IN_EFFECT,
	MSM_IND_STAT_VAL_DATA_NOT_CACHED,
	MSM_IND_STAT_VAL_END_OF_FILE,
	MSM_IND_STAT_VAL_END_OF_SEGMENT,
	MSM_IND_STAT_VAL_BEGINNING_OF_FILE,
	MSM_IND_STAT_VAL_BEGINNING_OF_SEGMENT,
	MSM_IND_STAT_VAL_ERROR,					
	MSM_IND_STAT_VAL_REQUEST_NOT_IN_BOUNDARIES,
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
	MSM_IND_STAT_VAL_TOO_MANY_HANDLES,
	MSM_IND_STAT_VAL_BUFFER_TOO_SMALL,
	MSM_IND_STAT_VAL_NOT_SUPPORTED,
	MSM_IND_STAT_VAL_NOT_IMPLEMENTED,
	MSM_IND_STAT_VAL_DISK_READ_FAILURE,
	MSM_IND_STAT_VAL_DISK_WRITE_FAILURE,
	MSM_IND_STAT_VAL_DISK_OUT_OF_SPACE,
	MSM_IND_STAT_VAL_MSM_NOT_READY,
	MSM_IND_STAT_VAL_INDEX_TYPE_NOT_ALLOWED
};

/* @brief return status for MSM_INDEXER */
#define MSM_INDEXER_STATUS_OK							(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_NONE, MSM_IND_STAT_VAL_OK))							/*!< @brief Success status */
/* warnings */
#define MSM_INDEXER_STATUS_END_OF_FILE					(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_WARNING, MSM_IND_STAT_VAL_END_OF_FILE))				/*!< @brief End of vfile */
#define MSM_INDEXER_STATUS_END_OF_SEGMENT				(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_WARNING, MSM_IND_STAT_VAL_END_OF_SEGMENT))			/*!< @brief End of segment */
#define MSM_INDEXER_STATUS_BEGINNING_OF_FILE			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_WARNING, MSM_IND_STAT_VAL_BEGINNING_OF_FILE))		/*!< @brief Beginning of vfile */
#define MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_WARNING, MSM_IND_STAT_VAL_BEGINNING_OF_SEGMENT))		/*!< @brief Beginning of segment */
#define MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_WARNING, MSM_IND_STAT_VAL_NO_ASSIGN_IN_EFFECT))		/*!< @brief There is no assignment in effect in the given position */
#define MSM_INDEXER_STATUS_INDEX_DOES_NOT_EXIST			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_WARNING, MSM_IND_STAT_VAL_INDEX_DOES_NOT_EXIST))		/*!< @brief An index with that name does not exist in the system */
#define MSM_INDEXER_STATUS_DATA_NOT_CACHED				(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_WARNING, MSM_IND_STAT_VAL_DATA_NOT_CACHED))			/*!< @brief Requested data not in buffer */
/* errors */
#define MSM_INDEXER_STATUS_ERROR						(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_ERROR))						/*!< @brief General failure status */
#define MSM_INDEXER_STATUS_REQUEST_NOT_IN_BOUNDARIES	(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_REQUEST_NOT_IN_BOUNDARIES))	/*!< @brief The given parameter is not in the played segment */
#define MSM_INDEXER_STATUS_INDEX_ALREADY_EXIST			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_INDEX_ALREADY_EXIST))		/*!< @brief An index with that name already exists in the system */
#define MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_INVALID_INDEX_HANDLE))		/*!< @brief Invalid index handle */
#define MSM_INDEXER_STATUS_INVALID_MCM_HANDLE			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_INVALID_MCM_HANDLE))		/*!< @brief Invalid MCM handle */
#define MSM_INDEXER_STATUS_INVALID_SHREC_HANDLE			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_INVALID_SHREC_HANDLE))		/*!< @brief Invalid shrec handle */
#define MSM_INDEXER_STATUS_INVALID_VFILE_HANDLE			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_INVALID_VFILE_HANDLE))		/*!< @brief Invalid vfile handle */
#define MSM_INDEXER_STATUS_DATA_ALREADY_EXIST			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_DATA_ALREADY_EXIST))		/*!< @brief Data at or before the specified time or packet for that index already exists */
#define MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS		(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_POSITION_OUT_OF_BOUNDS))	/*!< @brief The position is out of the recording boundary */
#define MSM_INDEXER_STATUS_POSITION_IS_INVALID			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_POSITION_IS_INVALID))		/*!< @brief The position is in the recording boundary but it is not at or near the current end of the recording */
#define MSM_INDEXER_STATUS_DATA_DOES_NOT_EXIST			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_DATA_DOES_NOT_EXIST))		/*!< @brief Index data does not exist */
#define MSM_INDEXER_STATUS_RECORDING_IS_NOT_ACTIVE		(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_RECORDING_IS_NOT_ACTIVE))	/*!< @brief New data for the index cannot be set when recording is not active */
#define MSM_INDEXER_STATUS_PLAYBACK_IS_NOT_ACTIVE		(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_PLAYBACK_IS_NOT_ACTIVE))	/*!< @brief The current data for the index cannot be retrieved when playback is not active */
#define MSM_INDEXER_STATUS_MAX_NAME_SIZE_EXCEEDED		(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_MAX_NAME_SIZE_EXCEEDED))	/*!< @brief The index name size exceeds the maximum length */
#define MSM_INDEXER_STATUS_LISTENER_ALREADY_REGISTERED  (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_LISTENER_ALREADY_REGISTERED)) /*!< @brief A listener is already registered for this index handle */
#define MSM_INDEXER_STATUS_INVALID_LISTENER				(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_INVALID_LISTENER))			/*!< @brief If the given listener is NULL */
#define MSM_INDEXER_STATUS_LISTENER_NOT_REGISTERED		(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_LISTENER_NOT_REGISTERED))	    /*!< @brief A listener is NOT already registered for this index handle */
#define MSM_INDEXER_STATUS_MAX_REQ_ASSIGNS_EXCEEDED		(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_MAX_REQ_ASSIGNS_EXCEEDED))	/*!< @brief The requested number of assignments exceeds the maximum number */
#define MSM_INDEXER_STATUS_TOO_MANY_INDEXES				(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_TOO_MANY_INDEXES))			/*!< @brief Cannot create more indexes */
#define MSM_INDEXER_STATUS_TOO_MANY_HANDLES				(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_TOO_MANY_HANDLES))			/*!< @brief Too many allocated handles */
#define MSM_INDEXER_STATUS_BUFFER_TOO_SMALL				(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_BUFFER_TOO_SMALL))			/*!< @brief The given buffer is too small */
#define MSM_INDEXER_STATUS_NOT_SUPPORTED				(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_NOT_SUPPORTED))				/*!< @brief The function is not supported */
#define MSM_INDEXER_STATUS_NOT_IMPLEMENTED				(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_NOT_IMPLEMENTED))			/*!< @brief The function is not implemented */
#define MSM_INDEXER_STATUS_DISK_READ_FAILURE			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_DISK_READ_FAILURE))			/*!< @brief Disk read (hardware) failure */
#define MSM_INDEXER_STATUS_DISK_WRITE_FAILURE			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_DISK_WRITE_FAILURE))		/*!< @brief Disk write (hardware) failure */
#define MSM_INDEXER_STATUS_DISK_OUT_OF_SPACE			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_DISK_OUT_OF_SPACE))			/*!< @brief Disk is out of space and thus couldn't write to it */
#define MSM_INDEXER_STATUS_MSM_NOT_READY				(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_MSM_NOT_READY))				/*!< @brief MSM is not ready - it is not in proper RunLevel state */
#define MSM_INDEXER_STATUS_INDEX_TYPE_NOT_ALLOWED		(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_INDEXER_IF_ID, SEVERITY_SEVERE, MSM_IND_STAT_VAL_INDEX_TYPE_NOT_ALLOWED))	/*!< @brief The operation is not allowed for this index type */

/* 
  @brief MSM_INDEXER_INDEX_TYPE index type, the type indicates which APIs will be called
  when an assignment is stored 
 */
typedef enum MSM_INDEXER_INDEX_TYPE_TAG
{
	MSM_INDEXER_INDEX_TYPE_INVALID = 0,				
	MSM_INDEXER_INDEX_TYPE_GENERAL,		
	MSM_INDEXER_INDEX_TYPE_PACKET_TIME_NOT_AWARE,	
	MSM_INDEXER_INDEX_TYPE_LAST						
}MSM_INDEXER_INDEX_TYPE;

/** @brief MSM_INDEXER_HANDLE Defines a handle to an index */
typedef uint32_t MSM_INDEXER_HANDLE;

#define MSM_INDEXER_ILLEGAL_HANDLE  (0XFFFFFFFF)  /*!< @brief Illegal handle value for MSM_INDEXER_HANDLE */

typedef	uint32_t MSM_INDEXER_ASSIGNMENT_HANDLE; /*!< @brief Assignment handle */

#define MSM_INDEXER_NULL_HANDLE   0U

/** @brief MSM_INDEXER_USER_COOKIE User Context parameter (aka user cookie) */
typedef uint32_t MSM_INDEXER_USER_COOKIE;

/** @brief An index assignment */
typedef struct MSM_INDEXER_ASSIGNMENT_TAG
{
	uint32_t		data_length;	    /*!< @brief The length of the data in bytes */
	uint8_t		   *pData;			    /*!< @brief Pointer to the data {SIZEPARAM(data_length) SIZECONST(UNDEFINED)} */
	xint64_t		position_by_time;   /*!< @brief The position (in milliseconds) from the beginning of the recording */
	xint64_t		position_by_packet; /*!< @brief The position (in packet number) from the beginning of the recording */
} MSM_INDEXER_ASSIGNMENT;

/** @brief A handle to an assignment */
typedef struct MSM_INDEXER_ASSIGN_HANDLE_TAG
{
	xint64_t		 			position_by_packet; /*!< @brief The position (in packets) from the beginning of the shrec */
	bool						bIs_dummy_handle;	/*! <@brief indicate if this handle is real or not, the handle may indicate 
															non a real assignment i.e. segment boundary */
} MSM_INDEXER_ASSIGN_HANDLE;

/** @brief A segment boundary, the first or last packet at a segment */
typedef struct MSM_INDEXER_BOUNDARY_TAG
{
	MSM_INDEXER_ASSIGN_HANDLE	assign_handle;		/*!< @brief handle to the assignment, use for requesting the next/prev (dummy handle) */
	xint64_t		 			position_by_packet; /*!< @brief The position (in packets) from the beginning of the shrec */
	xint64_t		 			position_by_time; /*!< @brief The position (in time) from the beginning of the shrec */
} MSM_INDEXER_BOUNDARY;

/** @brief The position of assignment, time & packet */
typedef struct _MSM_INDEXER_ASSIGNMENT_POSITION
{
	xint64_t	position_by_time;   /*!< @brief The position (in milliseconds) from the beginning of the shrec */
	xint64_t	position_by_packet; /*!< @brief The position (in packets) from the beginning of the shrec */
} MSM_INDEXER_ASSIGNMENT_POSITION;

/** @brief An index assignment with an assignment_handle (without time) */
typedef struct MSM_INDEXER_LINKED_ASSIGNMENT_TAG
{
	uint32_t		 			data_length;		 /*!< @brief The length of the data in bytes */
	uint8_t						*pData; 			 /*!< @brief Pointer to the data at position_by_packet {SIZEPARAM(data_length) SIZECONST(UNDEFINED)} */
	MSM_INDEXER_ASSIGN_HANDLE	assign_handle;		 /*!< @brief handle to the assignment, use for, requesting the next/prev*/
	xint64_t		 			position_by_packet; /*!< @brief The position (in packets) from the beginning of the shrec */
} MSM_INDEXER_LINKED_ASSIGNMENT;

/*===========================================================================*/
/**   @brief Notifies that a new assignment of the specified index has become current, or new assignmetn was stored {ASYNC}
      
	  This notification is sent from the MSM_INDEXER when it has detected that
	  an assignment of a requested index has gone into effect, based on the current playback position,
	  or new assignment was stored (in case of playback of active recording).

	  @param[in] index_handle A handle to the index.
	  @param[in] assignment The current assignment of the specified index handle
	  @param[in] cookie The cookie sent with the call to 
				 #MSM_INDEXER_RegisterAssignmentListener
				 or
				 #MSM_INDEXER_RegisterNewAssignmentStoredListener

      @sa MSM_INDEXER_RegisterNotifyAssignment
      @sa MSM_INDEXER_RegisterNewAssignmentStoredListener
 */
/*===========================================================================*/
typedef void (*MSM_INDEXER_ASSIGNMENT_LISTENER) (MSM_INDEXER_HANDLE			index_handle,
												 MSM_INDEXER_ASSIGNMENT		assignment,
												 MSM_INDEXER_USER_COOKIE	cookie);

/*===========================================================================*/
/**  @brief Notifies the client that the index was closed{ASYNC}
  
	 This notification is sent from the MSM_INDEXER when the index handle
	 is no longer valid.
    
     @param[in] index_handle The handle to the index
     @param[in] cookie cookie The cookie sent with the call to 
   				#MSM_INDEXER_RegisterAssignCloseListener
   
     @retval void
   
     @sa MSM_INDEXER_RegisterAssignCloseListener()
 */
typedef void (*MSM_INDEXER_CLOSE_LISTENER)(MSM_INDEXER_HANDLE		index_handle,
										   MSM_INDEXER_USER_COOKIE	cookie);

 /*===========================================================================*/
 /**   @brief Notifies that the cache window moved {ASYNC}
	   
	   This notification is sent from the MSM_INDEXER when it has detected that
	   there is a new assignment of the type of index_handle in the cache window
	   even if few new assignment where added to the cache, the callback will be called only once.
 
	   only data that within the vfile boundaries will be retrieved.
	   
	   @param[in] index_handle The handle of the index that registered to MSM_INDEXER_RegisterCacheWindowListener
 
	   @param[in] cookie The cookie sent with the call to this callback
 
	   @retval void
 
	   @sa MSM_INDEXER_RegisterCacheWindowListener()
  */
 /*===========================================================================*/
 typedef void (*MSM_INDEXER_CACHE_WINDOW_LISTENER) (MSM_INDEXER_HANDLE			index_handle,
													MSM_INDEXER_USER_COOKIE 	cookie);

 /*===========================================================================*/
/**   @brief Initialises the MSM_INDEXER interface
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful,
				 #MSM_INDEXER_STATUS_ERROR otherwise 
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_Init (void);		

/*===========================================================================*/
/**   @brief Terminates the MSM_INDEXER interface
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful,
				 #MSM_INDEXER_STATUS_ERROR otherwise 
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
				 name for the index with maximum #MSM_INDEXER_MAX_NAME_SIZE. 
				 The prefix of the name is the client name.
				 {SIZENULL SIZECONST(MSM_INDEXER_MAX_NAME_SIZE)}
	  @param[in] index_type  The type of the index, define the APIs that will be 
				 used when an assignment is stored. If the type is
				 #MSM_INDEXER_INDEX_TYPE_GENERAL then all the APIs for storing
				 assignments are allowed to be called.
				 In such a case the client must register to a close listener
				 via a call to #MSM_INDEXER_RegisterAssignCloseListener.
				 If the type is #MSM_INDEXER_INDEX_TYPE_PACKET_TIME_NOT_AWARE
				 then only the APIs for storing assignments which do not include
				 packet or time are allowed to be called, such as 
				 #MSM_INDEXER_SetCurrentAssignment. In this case there is no
				 need to register to #MSM_INDEXER_RegisterAssignCloseListener.
      @param[out] pIndex_handle A unique handle to the index.
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful

			     Returns an error in the following cases:
	  @retval    #MSM_INDEXER_STATUS_INVALID_MCM_HANDLE If the MCM handle is not an 
				 handle for an active recording.
	  @retval    #MSM_INDEXER_STATUS_INDEX_ALREADY_EXIST If an index of the same name
				 already exists and this is not a recording in append mode.
	  @retval    #MSM_INDEXER_STATUS_MAX_NAME_SIZE_EXCEEDED If the index name exceeds
				 #MSM_INDEXER_MAX_NAME_SIZE
	  @retval    #MSM_INDEXER_STATUS_TOO_MANY_INDEXES Cannot create more indexes
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
	  
	  @pre       The MCM handle exists in the system.  
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_CreateIndexByMCMHandle (MCM_MEDIACONN_HANDLE MCM_handle,
												  uint8_t			   *pIndex_name,
												  MSM_INDEXER_INDEX_TYPE   index_type,
											      MSM_INDEXER_HANDLE   *pIndex_handle);
	
/*===========================================================================*/											
/**   @brief Creates a new index in the recorded file
	  
	  The returned index handle will be used to store data for that index in
	  a different time position in the recording.
	  
	  @param[in] shrec_handle Shrec handle of the recording.
      @param[in] pIndex_name A null terminated string that presents a unique
				 name for the index with maximum #MSM_INDEXER_MAX_NAME_SIZE. 
				 The prefix of the name is the client name.
				 {SIZENULL SIZECONST(MSM_INDEXER_MAX_NAME_SIZE)}
	  @param[in] index_type  The type of the index, define the APIs that will be 
				 used when an assignment is stored. If the type is
				 #MSM_INDEXER_INDEX_TYPE_GENERAL then all the APIs for storing
				 assignments are allowed to be called.
				 In such a case the client must register to a close listener
				 via a call to #MSM_INDEXER_RegisterAssignCloseListener.
				 If the type is #MSM_INDEXER_INDEX_TYPE_PACKET_TIME_NOT_AWARE
				 then only the APIs for storing assignments which do not include
				 packet or time are allowed to be called, such as 
				 #MSM_INDEXER_SetCurrentAssignment. In this case there is no
				 need to register to #MSM_INDEXER_RegisterAssignCloseListener.
      @param[out] pIndex_handle A unique handle to the index.
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful

			     Returns an error in the following cases:
	  @retval    #MSM_INDEXER_STATUS_INVALID_SHREC_HANDLE If the shrec handle is invalid
	  @retval    #MSM_INDEXER_STATUS_INDEX_ALREADY_EXIST If an index of the same name
				 already exists and this is not a recording in append mode.
	  @retval    #MSM_INDEXER_STATUS_MAX_NAME_SIZE_EXCEEDED If the index name exceeds
				 MSM_INDEXER_MAX_NAME_SIZE
	  @retval    MSM_INDEXER_STATUS_TOO_MANY_INDEXES Cannot create more indexes
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
	  
	  @pre       The content exists in the system.
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_CreateIndexByShrecHandle (MSM_MFS_SHREC_HANDLE	shrec_handle,
												    uint8_t				   *pIndex_name,
													MSM_INDEXER_INDEX_TYPE	index_type,
											        MSM_INDEXER_HANDLE	   *pIndex_handle);

/*===========================================================================*/
/**   @brief Gets an index handle for an existing index in the recording.
	  @brief Can be called with both playback or record MCM handle
       
	  The index handle is opened in order to get existing data
      
	  @param[in] MCM_handle The MCM handle of the playback or record.
	  @param[in] pIndex_name
				 in case of Fusion recording: 
					pIndex_name A null terminated string that presents a unique 
	             name for the index with maximum #MSM_INDEXER_MAX_NAME_SIZE.
				 The prefix of the name is the client name.
				 in case of Legacy Recording:
					 pIndex_name A null terminated string that presents a unique 
				 name and full path as it was stored in legacy during recording,
				 (i.e "Legacy_parent_gropup/Legacy_Index_name") 
				 for the index with maximum #MSM_INDEXER_MAX_PATH_SIZE. 
				{SIZENULL SIZECONST(MSM_INDEXER_MAX_PATH_SIZE)}
      @param[out] pIndex_handle  A handle to the index.
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful

      @retval    Returns an error in the following case: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_MCM_HANDLE If the MCM handle is not an 
				 handle for an active playback.
	  @retval    #MSM_INDEXER_STATUS_INDEX_DOES_NOT_EXIST If the index does not exist
				 in the content
	  @retval    #MSM_INDEXER_STATUS_MAX_NAME_SIZE_EXCEEDED If the index name exceeds
				 #MSM_INDEXER_MAX_NAME_SIZE
	  @retval    #MSM_INDEXER_STATUS_TOO_MANY_HANDLES Cannot allocate new index handle
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
	  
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
	  existing data. The functions #MSM_INDEXER_RegisterAssignmentListener and 
	  #MSM_INDEXER_GetCurrentAssignment must not be called in such a case.
      
	  @param[in] shrec_handle Shrec handle of the recording.
	  @param[in] pIndex_name A null terminated string that presents a unique 
	             name for the index with maximum #MSM_INDEXER_MAX_NAME_SIZE. 
				 The prefix of the name is the client name.
				 {SIZENULL SIZECONST(MSM_INDEXER_MAX_NAME_SIZE)}
      @param[out] pIndex_handle  A handle to the index.
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful

      @retval    Returns an error in the following case: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_SHREC_HANDLE If the shrec handle is invalid
	  @retval    #MSM_INDEXER_STATUS_INDEX_DOES_NOT_EXIST If the index does not exist
				 in the content
	  @retval    #MSM_INDEXER_STATUS_MAX_NAME_SIZE_EXCEEDED If the index name exceeds
				 #MSM_INDEXER_MAX_NAME_SIZE
	  @retval    #MSM_INDEXER_STATUS_TOO_MANY_HANDLES Cannot allocate new index handle
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk
	  @retval    #MSM_INDEXER_STATUS_DISK_WRITE_FAILURE If there was a 
				 hardware failure when writing to the disk
	  @retval    #MSM_INDEXER_STATUS_DISK_OUT_OF_SPACE If there is no more 
				 room on the disk 
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
	  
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
	  existing data. The functions #MSM_INDEXER_RegisterAssignmentListener and 
	  #MSM_INDEXER_GetCurrentAssignment must not be called in such a case.
      
	  @param[in] vfile_handle VFile handle of the recording.
	  @param[in] pIndex_name A null terminated string that presents a unique 
	             name for the index with maximum #MSM_INDEXER_MAX_NAME_SIZE. 
				 The prefix of the name is the client name.
				 {SIZENULL SIZECONST(MSM_INDEXER_MAX_NAME_SIZE)}
      @param[out] pIndex_handle  A handle to the index.
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful

      @retval    Returns an error in the following case: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_VFILE_HANDLE If the vfile handle is invalid
	  @retval    #MSM_INDEXER_STATUS_INDEX_DOES_NOT_EXIST If the index does not exist
				 in the content
	  @retval    #MSM_INDEXER_STATUS_MAX_NAME_SIZE_EXCEEDED If the index name exceeds
				 #MSM_INDEXER_MAX_NAME_SIZE
	  @retval    #MSM_INDEXER_STATUS_TOO_MANY_HANDLES Cannot allocate new index handle
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk
	  @retval    #MSM_INDEXER_STATUS_DISK_WRITE_FAILURE If there was a 
				 hardware failure when writing to the disk
	  @retval    #MSM_INDEXER_STATUS_DISK_OUT_OF_SPACE If there is no more 
				 room on the disk 
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
	  
      @pre       The content exists in the system.	   
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_OpenIndexByVFileHandle (MSM_MFS_VFILE_HANDLE		vfile_handle,
												  uint8_t				   *pIndex_name,
												  MSM_INDEXER_HANDLE	   *pIndex_handle);
	
/*===========================================================================*/
/**   @brief Releases the index handle when the client is finished using it.
      
	  It is the client's responsibility to release the index handle when it will
	  not be in use anymore. The MSM_INDEXER releases all resources related to 
	  this handle.
	  
	  @param[in] index_handle  The handle to the index.

	  @retval    #MSM_INDEXER_STATUS_OK If successful

      @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk
	  @retval    #MSM_INDEXER_STATUS_DISK_WRITE_FAILURE If there was a 
				 hardware failure when writing to the disk
	  @retval    #MSM_INDEXER_STATUS_DISK_OUT_OF_SPACE If there is no more 
				 room on the disk to flush the files before closing
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_CloseIndex (MSM_INDEXER_HANDLE	index_handle);	

/*===========================================================================*/
/**   @brief retrive assignemet that in effect at specified time, and related to v-file to shrec locator 
      
	  Open and close a minmal playback or using an already opened one, in order
	  to retrive an assignment thta is in effect at the requested time.

	 NOTE: this funciton assuming that it is fusion recording.
	 NOTE: this functino is intended for single data receiving, if more than one assignment is
	 	    requested, a session (openIndex) should be opend.
	  
	  @param[in] locator			vFile of shrec locator
	  @param[in] pIndex_name 		A null terminated string that presents a unique 
	             		name for the index with maximum #MSM_INDEXER_MAX_NAME_SIZE. 
				 The prefix of the name is the client name.
				 {SIZENULL SIZECONST(MSM_INDEXER_MAX_NAME_SIZE)}
	  @param[in] position_by_time 	The position (in units of milliseconds) from the beginning of the recording.
	  @param[out] pAssignment 		The assignment of the index that is in effect in the specified time.
	  							the filed pData & data_length should be allocated & updated by the caller.

	  @retval    #MSM_INDEXER_STATUS_OK If successful

      @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk
	  @retval    #MSM_INDEXER_STATUS_DISK_WRITE_FAILURE If there was a 
				 hardware failure when writing to the disk
	  @retval    #MSM_INDEXER_STATUS_DISK_OUT_OF_SPACE If there is no more 
				 room on the disk to flush the files before closing
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetAssignmentByLocatorByTime (
				            SYSTEMLOCATOR_Handle			locator,
				            uint8_t							*pIndex_name,
				            xint64_t						position_by_time,
				            MSM_INDEXER_ASSIGNMENT			*pAssignment);

/*===========================================================================*/
/**   @brief Sets the data of an index that is in effect from the current end of
	  @brief the recording.
	  
	  This function adds a new assignment for an index of an active recording
	  at the current end of the recording.
	  
	  @param[in] index_handle The handle to the specified index.
	  @param[in] data_length The length of the data in bytes.
	  @param[in] pData Pointer to the data to store.
	  {SIZEPARAM(data_length) SIZECONST(UNDEFINED)}

      @retval    #MSM_INDEXER_STATUS_OK If successful

      @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid.
	  @retval    #MSM_INDEXER_STATUS_RECORDING_IS_NOT_ACTIVE If the index_handle
				 was not
	             generated for recording, it is not possible to set
				 an assignment with it.
	  @retval    #MSM_INDEXER_STATUS_DATA_ALREADY_EXIST If assignment at or 
				 before the current end of the recording for that index already
				 exists.	  
	  @retval    #MSM_INDEXER_STATUS_DISK_WRITE_FAILURE If there was a 
				 hardware failure when writing to the disk
	  @retval    #MSM_INDEXER_STATUS_DISK_OUT_OF_SPACE If there is no more 
				 room on the disk 
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_SetCurrentAssignment (MSM_INDEXER_HANDLE	index_handle,
									 			uint32_t			data_length,
												const uint8_t	   *pData);

/*===========================================================================*/
/**   @brief Sets the data of an index that is in effect from the last start
      @brief position of the recording.
      
	  This function adds a new assignment for an index of an active recording
	  at the last start position. The last start position
	  is the initial start position if this recording is not in append mode
	  and the last append start position if this recording is in append mode.
	  The last start position should be at or near the current end of the
	  active recording, i.e. let e be the current end of the active recording 
	  and let p be the last start position then:
		e - (a few minutes) < p <= e.

	  NOTE: It is assumed that this is called during the PREPARE or right
	  away after RUNNING; if called much later in recording process
	  it is possible that the variable will not be able to be stored since
	  it will be too old.
      
	  @param[in] index_handle The handle to the index.
	  @param[in] data_length The length of the data in bytes.
	  @param[in] pData Pointer to the data to store.
	  {SIZEPARAM(data_length) SIZECONST(UNDEFINED)}
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful

      @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid.
	  @retval    #MSM_INDEXER_STATUS_RECORDING_IS_NOT_ACTIVE If the index_handle was not
	             generated for recording, it is not possible to set
				 an assignment with it.
	  @retval    #MSM_INDEXER_STATUS_DATA_ALREADY_EXIST If assignment at or
				 before the last start position for that index already exists.
	  @retval	 #MSM_INDEXER_STATUS_POSITION_IS_INVALID If the last start
				 position is not at or near the current end of the recording.
	  @retval    #MSM_INDEXER_STATUS_DISK_WRITE_FAILURE If there was a 
				 hardware failure when writing to the disk
	  @retval    #MSM_INDEXER_STATUS_DISK_OUT_OF_SPACE If there is no more 
				 room on the disk 
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_SetNewAssignmentAtLastStartPosition (
										MSM_INDEXER_HANDLE	index_handle,
										uint32_t			data_length,
										const uint8_t	   *pData);

/*===========================================================================*/
/**   @brief Sets the data of an index that is in effect from a specific time.
	  
	  This function adds a new assignment for an index of an active recording
	  at a specific time. The time should be at or near the current end of the
	  active recording, i.e. let e be the current end of the active recording 
	  and let t be the specified time then:
		e - (a few minutes) < t <= e.
	  
	  @param[in] index_handle The handle to the specified index.
	  @param[in] data_length The length of the data in bytes.
	  @param[in] pData Pointer to the data to store.
      {SIZEPARAM(data_length) SIZECONST(UNDEFINED)}
	  @param[in] position_by_time The position (in units of milliseconds) from
	             the beginning of the recording.
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful

      @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid.
	  @retval    #MSM_INDEXER_STATUS_RECORDING_IS_NOT_ACTIVE If the index_handle was not
	             generated for recording so it is not possible to set
				 an assignment with it.
	  @retval    #MSM_INDEXER_STATUS_DATA_ALREADY_EXIST If assignment at or
				 before the specified time for that index already exists.	  
	  @retval    #MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @retval	 #MSM_INDEXER_STATUS_POSITION_IS_INVALID If the position is not at or 
				 near the current end of the recording.
	  @retval    #MSM_INDEXER_STATUS_DISK_WRITE_FAILURE If there was a 
				 hardware failure when writing to the disk
	  @retval    #MSM_INDEXER_STATUS_DISK_OUT_OF_SPACE If there is no more 
				 room on the disk 
	  @retval	 #MSM_INDEXER_STATUS_INDEX_TYPE_NOT_ALLOWED The operation is not
				 allowed for this index type
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
	  
	  @pre		 The specified time was already recorded.
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_SetNewAssignmentByTime (MSM_INDEXER_HANDLE	index_handle,
									 			  uint32_t				data_length,
												  const uint8_t		   *pData,
												  xint64_t				position_by_time);											 

/*===========================================================================*/
/**   @brief Sets the data of an index that is in effect from a specific packet
      @brief number.
      
	  This function adds a new assignment for an index of an active recording
	  at a specific packet. The packet should be at or near the current end of the
	  active recording, i.e. let e be the current end of the active recording 
	  and let p be the specified packet then:
		e - (a few minutes) < p <= e.
      
	  @param[in] index_handle The handle to the index.
	  @param[in] data_length The length of the data in bytes.
	  @param[in] pData Pointer to the data to store.
	  {SIZEPARAM(data_length) SIZECONST(UNDEFINED)}
	  @param[in] position_by_packet The position, expressed in units of packet
	             number, from the beginning of the recording.
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful

      @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid.
	  @retval    #MSM_INDEXER_STATUS_RECORDING_IS_NOT_ACTIVE If the index_handle was not
	             generated for recording so it is not possible to set
				 an assignment with it.
	  @retval    #MSM_INDEXER_STATUS_DATA_ALREADY_EXIST If assignment at or
				 before the specified packet for that index already exists.	  
	  @retval    #MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @retval	 #MSM_INDEXER_STATUS_POSITION_IS_INVALID If the position is not at or
				 near the current end of the recording.
	  @retval    #MSM_INDEXER_STATUS_DISK_WRITE_FAILURE If there was a 
				 hardware failure when writing to the disk
	  @retval    #MSM_INDEXER_STATUS_DISK_OUT_OF_SPACE If there is no more 
				 room on the disk 
	  @retval	 #MSM_INDEXER_STATUS_INDEX_TYPE_NOT_ALLOWED The operation is not
				 allowed for this index type
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
	  
	  @pre		 The specified packet was already recorded.
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_SetNewAssignmentByPacket (MSM_INDEXER_HANDLE	index_handle,
													uint32_t			data_length,
													const uint8_t	   *pData,
													xint64_t			position_by_packet);

/*===========================================================================*/
/**   @brief Gets an index assignment corresponding to the current playback
	  @brief position.
			 
	  This function must not be called if the index handle is for non-active
	  contents or for recording.
	  The caller should allocate the buffer for the assignment's data (the
	  pData field) and set its size (the data_length field).

	  Note: If the content referred by the index handle is open for both recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation, but executed
	  before the set operation, because of task priority. It is
	  client's responsibility to synchronize the set and get activities.

      
	  @param[in] index_handle The handle to the index.
      @param[out] pAssignment The current assignment of the specified index
				  handle
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful
	  @retval	 #MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT There is no assignment
				 in effect in the current position

      @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval	 #MSM_INDEXER_STATUS_PLAYBACK_IS_NOT_ACTIVE If the index_handle
				 was not generated for playback so there is no current
				 assignment.
	  @retval    #MSM_INDEXER_STATUS_DATA_DOES_NOT_EXIST If there is no current
	             assignment for this index
	  @retval    #MSM_INDEXER_STATUS_BUFFER_TOO_SMALL if the given buffer is too
				 small. The value of the data_length field will be set with the 
				 needed length.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
	  
	  @pre		 The content is open for playback.
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetCurrentAssignment (MSM_INDEXER_HANDLE			index_handle,
		 										MSM_INDEXER_ASSIGNMENT	   *pAssignment);

/*===========================================================================*/
/**   @brief Gets the index assignment that is in effect at the given time
	  
	  This function may be used in record/play/read mode.
	  The caller should allocate the buffer for the assignment's data (the
	  pData field) and set its size (the data_length field).

	  Note: If the content referred by the index handle is open for both recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation, but executed
	  before the set operation, because of task priority. It is
	  client's responsibility to synchronize the set and get activities.
	  
	  @param[in] index_handle The handle to the index 
      @param[in] position_by_time The time from the beginning of the recording
	             (in milliseconds) from which to start searching for the new
				 assignment. The time of the assignment (if exists) will
				 always be smaller or equal to this time.
      @param[out] pAssignment The assignment of the specified index handle that
				  is in effect in the specified time.
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful
	  @retval	 #MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT There is no assignment
				 in effect in the given time

      @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval    #MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is
				 out of the recording boundary.
	  @retval    #MSM_INDEXER_STATUS_BUFFER_TOO_SMALL if the given buffer is too
				 small. The value of the data_length field will be set with the 
				 needed length.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetAssignmentByTime (MSM_INDEXER_HANDLE			index_handle,
											   xint64_t						position_by_time,
	   										   MSM_INDEXER_ASSIGNMENT	   *pAssignment);

/*===========================================================================*/
/**   @brief Gets the index assignment that is in effect at the given packet
      @brief number. 
	  
	  This function may be used in record/play/read mode.
	  The caller should allocate the buffer for the assignment's data (the
	  pData field) and set its size (the data_length field).

	  Note: If the content referred by the index handle is open for both recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation, but executed
	  before the set operation, because of task priority. It is
	  client's responsibility to synchronize the set and get activities.
	  
	  @param[in] index_handle The handle to the index
      @param[in] position_by_packet The packet number from beginning of the
	             recording from which to start searching for the new 
				 assignment. The packet of the assignment (if exists) will
				 always be smaller or equal to this packet.
	  @param[out] pAssignment The assignment of the specified index handle that
				  is in effect in the specified packet.
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful
	  @retval	 #MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT There is no assignment
				 in effect in the given packet

      @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval    #MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is
				 out of the recording boundary.
	  @retval    #MSM_INDEXER_STATUS_BUFFER_TOO_SMALL if the given buffer is too
				 small. The value of the data_length field will be set with the 
				 needed length.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetAssignmentByPacket (MSM_INDEXER_HANDLE			index_handle,
												 xint64_t					position_by_packet,
	   											 MSM_INDEXER_ASSIGNMENT	   *pAssignment);

/*===========================================================================*/
/**   @brief Gets the index assignment that is in effect at the given packet, even if the requested packet is outside the boundary
      @brief outside the boundary, this function assumes that requested packet is legitimate. 
	  
	  This function may be used in play mode.
	  The caller should allocate the buffer for the assignment's data (the
	  pData field) and set its size (the data_length field).

	  Note: If the content referred by the index handle is open for both recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation, but executed
	  before the set operation, because of task priority. It is
	  client's responsibility to synchronize the set and get activities.
	  
	  @param[in] index_handle The handle to the index
      @param[in] position_by_packet The packet number from beginning of the
	             recording from which to start searching for the new 
				 assignment. The packet of the assignment (if exists) will
				 always be smaller or equal to this packet.
	  @param[out] pAssignment The assignment of the specified index handle that
				  is in effect in the specified packet, position_by_time set to invalid .
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful
	  @retval	 #MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT There is no assignment
				 in effect in the given packet

	  @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval    #MSM_INDEXER_STATUS_BUFFER_TOO_SMALL if the given buffer is too
				 small. The value of the data_length field will be set with the 
				 needed length.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetAssignmentAndTimeByPacketIgnoreBoundary (
	MSM_INDEXER_HANDLE			index_handle,
	xint64_t					position_by_packet,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment);

/*===========================================================================*/
/**   @brief Gets the index assignment that is in effect at the given packet, even if the requested packet is outside the boundary
      @brief outside the boundary, this function assumes that requested packet is legitimate. 
	  
	  This function may be used in play mode.
	  The caller should allocate the buffer for the assignment's data (the
	  pData field) and set its size (the data_length field).

	  Note: If the content referred by the index handle is open for both recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation, but executed
	  before the set operation, because of task priority. It is
	  client's responsibility to synchronize the set and get activities.
	  
	  @param[in] index_handle The handle to the index
      @param[in] position_by_packet The packet number from beginning of the
	             recording from which to start searching for the new 
				 assignment. The packet of the assignment (if exists) will
				 always be smaller or equal to this packet.
	  @param[out] pAssignment The assignment of the specified index handle that
				  is in effect in the specified packet, position_by_time set to invalid .
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful
	  @retval	 #MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT There is no assignment
				 in effect in the given packet

	  @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval    #MSM_INDEXER_STATUS_BUFFER_TOO_SMALL if the given buffer is too
				 small. The value of the data_length field will be set with the 
				 needed length.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetAssignmentByPacketIgnoreBoundary (
	MSM_INDEXER_HANDLE			index_handle,
	xint64_t					position_by_packet,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment);

/*===========================================================================*/
/**   @brief Gets the next assignment of the given assignment handle
	  
	  This function should be used only during playback.
	It's the caller responsibility to:
		- allocate the buffer for the assignment's data (pData field in pAssignment_data)
		- set its size (data_length field).
	  If bReading_from_disk_allowed is set to false, the function will read the assignment only if
	  it is cached (will not read from disk)

	only data that within/at the vfile boundaries will be retrieved.
	  
	  Note: If the content referred by the index handle is open for both recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation, but executed
	  before the set operation, because of task priority. It is
	  client's responsibility  to synchronize the set and get activities.
	   
	If bReading_from_disk_allowed is false, the next assignment that will be returned is the next from the cache. i.e. if there are 3 assignments A, B & C, 
	but only C is cached, when the next of A is requested C will be returned. We assume that this situation won't be occurred.

	The next of the last (real) assignment in a segment is a dummy (boundary) handle that contian the segment end.
	if pAssign_handle is a dummy handle (i.e. a handle to the boundary but not to a real assignment), pAssignment_data may contain data about the same packet number (a real assignment handle).

	e.g.    ____A____B		  ___C__D___		  (B is at the last packet of the first segment) 

	the next of A is B.
	the next of B is a dummy handle on the same packet that represent a boundary, the status is END_OF_SEGMENT.
	the next of dummy handle (boundary handle) that on the same pacekt as B, is the same dummy (boundary) handle itself,
		the status is END_OF_SEGMENT.
	the next of the dummy (boundary) handle that at the beginning of the second segment, is C.
	the next D , is a dummy handle (boundary handle) for EOF, the status is END_OF_FILE.

	@param[in]	index_handle		The handle to the index
	@param[in]	bReading_from_disk_allowed	True if the function is allowed to read from the disk
	@param[in]	pAssign_handle		A handle to the assignment to look from, the handle should be in the current played segment.
	@param[out] pAssignment_data	The next data of pAssign_handle (from the same index type),
									or boundary data.
									If there is no data to retrieve the data_length will be zero, 
										and position_by_packet will be invalid.
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful
	  @retval    #MSM_INDEXER_STATUS_DATA_NOT_CACHED 
					returns only if bReading_from_disk_allowed==false, and there is no buffered assignment from this type.
	@retval	#MSM_INDEXER_STATUS_END_OF_FILE - no more data in the vfile.
					pAssignment_data contains data of the vfile end (dummy handle and packet number).
	@retval	#MSM_INDEXER_STATUS_END_OF_SEGMENT - there is no data stored between the given handle and the current played
					segment end. The pAssignment_data will contain data of the segment end (dummy handle and packet number).

	  @retval    Returns an error in the following cases: 
	@retval	 #MSM_INDEXER_STATUS_REQUEST_NOT_IN_BOUNDARIES the in parameter (pAssign_handle) is not in the played segement, no data will be returned.
	@retval	 #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid
	@retval	 #MSM_INDEXER_STATUS_DATA_DOES_NOT_EXIST - pAssign_handle is invalid, there is no data for it.
	@retval	 #MSM_INDEXER_STATUS_BUFFER_TOO_SMALL if the given buffer is too small. 
					The value of the data_length field will be set with the needed length.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk - relevant only if bReading_from_disk_allowed is true
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_CACHE_GetNextAssignDataByHandle (
	const MSM_INDEXER_HANDLE 			index_handle,
	const bool							bReading_from_disk_allowed,
	const MSM_INDEXER_ASSIGN_HANDLE		*pAssign_handle,
	MSM_INDEXER_LINKED_ASSIGNMENT		*pAssignment_data);

/*===========================================================================*/
/**   @brief Gets the previous assignment of the given assignment handle
	  
	  This function should be used only during playback.
	It's the caller responsibility to:
		- allocate the buffer for the assignment's data (pData field in pAssignment_data)
		- set its size (data_length field).
	  If bReading_from_disk_allowed is set to false, the function will read the assignment only if
	  it is cached (will not read from disk)

	  only data that within the vfile boundaries will be retrieved.
	  
	  Note: If the content referred by the index handle is open for both recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation, but executed
	  before the set operation, because of task priority. It is
	  client's responsibility  to synchronize the set and get activities.
	  
	If bReading_from_disk_allowed is false, the previous assignment that will be returned is the previous from the cache. i.e. if there are 3 assignments A, B & C,
	but only A is cached, when the prev of C is requested A will be returned. We assume that this situation won't be occurred.	
	 
	The previous of the last (real) assignment in a segment is a dummy (boundary) handle that contain the segment start.
	if pAssign_handle is a dummy handle (i.e. a handle to the boundary but not to a real assignment), pAssignment_data may contain data about the same packet number (a real assignment handle).

	e.g.	____A____B         ___C__D___          (B is at the last packet of the first segment) 

	the prev of D is C.
	the prev of C is a dummy handle on first packet of its segments, that represent a boundary, 
		the status is BEGINNING_OF_SEGMENT.
	the prev of dummy handle (boundary handle) that on the first packet of the second segment is the same dummy (boundary)
		handle itself, the status is END_OF_SEGMENT.
	the prev of the dummy (boundary) handle that at the beginning of the first segment, is B (both have the same packet number).
	the prev A, is a dummy handle (boundary handle) for BOF, the status is BEGINNING_OF_FILE.

	@param[in]	index_handle		The handle to the index
	@param[in]	bReading_from_disk_allowed	True if the function is allowed to read from the disk
	@param[in]	pAssign_handle		A handle to the assignment to look from, the handle should be in the current played segment.
	@param[out]	pAssignment_data	The previous data of pAssign_handle (from the same index type),
									or boundary data.
									If there is no data to retrieve the data_length will be zero, 
										and position_by_packet will be invalid.
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful
	  @retval    #MSM_INDEXER_STATUS_DATA_NOT_CACHED 
					returns only if bReading_from_disk_allowed==false, and there is no buffered assignment from this type.
	@retval	#MSM_INDEXER_STATUS_BEGINNING_OF_FILE - no more assignment in the vfile.
					pAssignment_data contains data of the file begin (dummy handle and packet number).
	@retval	#MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT - there is no data stored between the given handle and the current played
					segment start. The pAssignment_data will contain data of the segment start (dummy handle and packet number).

	  @retval    Returns an error in the following cases: 
	@retval	 #MSM_INDEXER_STATUS_REQUEST_NOT_IN_BOUNDARIES the in parameter (pAssign_handle) is not in the played segement, no data will be returned.
	@retval	 #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid
	@retval	 #MSM_INDEXER_STATUS_DATA_DOES_NOT_EXIST - pAssign_handle is invalid, there is no data for it.
	@retval	 #MSM_INDEXER_STATUS_BUFFER_TOO_SMALL if the given buffer is too small. 
					The value of the data_length field will be set with the needed length.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk - relevant only if bReading_from_disk_allowed is true
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_CACHE_GetPrevAssignDataByHandle (
	const MSM_INDEXER_HANDLE 			index_handle,
	const bool							bReading_from_disk_allowed,
	const MSM_INDEXER_ASSIGN_HANDLE		*pAssign_handle,
	MSM_INDEXER_LINKED_ASSIGNMENT		*pAssignment_data);

/*===========================================================================*/
/**   @brief Gets the assignment of the given assignment handle
	  
	  This function should be used only during playback.
	It's the caller responsibility to:
		- allocate the buffer for the assignment's data (pData field in pAssignment_data)
		- set its size (data_length field).
	  If bReading_from_disk_allowed is set to false, the function will read the assignment only if
	  it is cached (will not read from disk)

	only data that within/at the vfile boundaries will be retrieved.
	  
	  Note: If the content referred by the index handle is open for both recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation, but executed
	  before the set operation, because of task priority. It is
	  client's responsibility  to synchronize the set and get activities.
	  
	@param[in]	index_handle		The handle to the index, this handle must not be a dummy handle
	  @param[in]	bReading_from_disk_allowed		True is the function allow to read from the disk
	@param[in]	pAssign_handle		A handle to the assignment, to look from, must be real handle
	  @param[out] pAssignment_data	The assignment data of assign_handle.
									if There is no data to retrieve the data_length will be zero, and 
									position_by_packet will be invalid.
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful
	  @retval    #MSM_INDEXER_STATUS_DATA_NOT_CACHED 
				returns only if bReading_from_disk_allowed==false, and the assignment isn't buffered.

	  @retval    Returns an error in the following cases: 
	@retval	#MSM_INDEXER_STATUS_REQUEST_NOT_IN_BOUNDARIES the in parameter (pAssign_handle) is not in the played segement, no data will be returned.
	@retval	#MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is invalid
	@retval	#MSM_INDEXER_STATUS_BUFFER_TOO_SMALL if the given buffer is too small.
				The value of the data_length field will be set with the needed length.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk - relevant only if bReading_from_disk_allowed is true
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_CACHE_GetAssignDataByHandle (
	const MSM_INDEXER_HANDLE 			index_handle,
	const bool							bReading_from_disk_allowed,
	const MSM_INDEXER_ASSIGN_HANDLE		*pAssign_handle,
	MSM_INDEXER_LINKED_ASSIGNMENT		*pAssignment_data);

/*===========================================================================*/
/**   @brief Gets the index assignment that is in effect at the given time
	  
	  This function should be used only during playback.
	It's the caller reasponsibility to:
		- allocate the buffer for the assignment's data (pData field in pAssignment_data)
		- set its size (data_length field).

	 only data that within the vfile boundaries will be retrieved.

	  Note: If the content referred by the index handle is open for both recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation, but executed
	  before the set operation, because of task priority. It is
	  client's responsibility  to synchronize the set and get activities.
	  
	  @param[in] index_handle		The handle to the index
	  @param[in] bReading_from_disk_allowed		True is the function allow to read from the disk, currtly only true is supported
  	  @param[in] position_by_time	The time from the beginning of the shrec
									(in milliseconds) at which the assignment should be in effect
	@param[out] pAssignment_data	The assignment of the specified index handle, that in in effect and stored
									at the current segment (data that was stored at previous segment
									or at gc hole, won't be retrieved by this API).
			 						If there is no assignment in effect (that stored in the current segment),
			 						the segment start (dummy handle with the appropriate packet number) 
			 						will be returned with appropriate status.

	  @retval    #MSM_INDEXER_STATUS_OK If successful
	@retval#MSM_INDEXER_STATUS_BEGINNING_OF_FILE - There is no assignment stored from segment start till
						the requested packet, and this is the first segment.
	@retval#MSM_INDEXER_STATUS_BEGINNING_OF_SEGMENT - There is no assignment stored from segment start till
						the requested packet, and this is NOT the first segment. 
	@retval#MSM_INDEXER_STATUS_DATA_NOT_CACHED -If the data was not cached while the bReading_from_disk_allowed 
						flag is set to false (currently it not supported)

      @retval    Returns an error in the following cases: 
	@retval	 #MSM_INDEXER_STATUS_REQUEST_NOT_IN_BOUNDARIES the in parameter (pAssign_handle) is not in the played segement, no data will be returned.
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval    #MSM_INDEXER_STATUS_BUFFER_TOO_SMALL if the given buffer is too
				 small. The value of the data_length field will be set with the 
				 needed length.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_CACHE_GetAssignDataAtTime (
	   const MSM_INDEXER_HANDLE 	   index_handle,
	   const bool					   bReading_from_disk_allowed,
	   const xint64_t				   position_by_time,
	   MSM_INDEXER_LINKED_ASSIGNMENT   *pAssignment_data);

/*===========================================================================*/
/** @brief Gets segment start handle, and return data about the given position and the end of the previous segment

	This function should be used only during playback.
	The function receives a dummy handle that contain a segment start, the function return the boundary information about 
	the given position and the previous segment end, i.e. the points before and after the previous GC hole.
	The given handle should not be the vfile start, since there is no boundary before the vfile start (the vfile start is the
	first boundary).
	(pEnd_boundary < pStart_boundary)

	e.g.	________A         B________          A & B are segment boundaries.	The functions received B and return A & B.

	The functions received B and return A.

	@param[in]	index_handle		The (dummy) handle to the index
	@param[in]	pAssign_handle	A handle to the assignment, to look from, must be non-real handle
	@param[out]	pEnd_boundary	The end boundary of the previous segment
	@param[out]	pStart_boundary	The start boundary of the current segment (the same position that pointed by the in parameter - index_handle)

	@retval#MSM_INDEXER_STATUS_OK If successful

	@retvalReturns an error in the following cases: 
	@retval#MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetBoundariesBeforeHandle(const MSM_INDEXER_HANDLE		index_handle,
													const MSM_INDEXER_ASSIGN_HANDLE	*pAssign_handle,
													MSM_INDEXER_BOUNDARY			*pEnd_boundary,
													MSM_INDEXER_BOUNDARY			*pStart_boundary);
													
/*===========================================================================*/
/** @brief Gets segment end handle, and return data about the given position and the beginning ofnext segment

	This function should be used only during playback.
	The function receives a dummy handle that contain a segment end, the function return the boundary information about 
	the given position and the next segment start, i.e. the points before and after the next GC hole.
	The given handle should not be the vfile end, since there is no boundary after the vfile end (the vfile end is the
	last boundary).
	(pStart_boundary > pEnd_boundary)

	e.g.	________A         B________          A & B are segment boundaries.	The functions received A and return A & B.
	
	@param[in]	index_handle		The (dummy) handle to the index
	@param[in]	pAssign_handle	A handle to the assignment, to look from, must be non-real handle
	@param[out]	pEnd_boundary 	The end boundary of the current segment (the same position that pointed by the in parameter - index_handle)
	@param[out]	pStart_boundary	The start boundary of the next segment 

	@retval	 #MSM_INDEXER_STATUS_OK If successful

	@retval	 Returns an error in the following cases: 
	@retval	 #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetBoundariesAfterHandle(	const MSM_INDEXER_HANDLE		index_handle,
													const MSM_INDEXER_ASSIGN_HANDLE	*pAssign_handle,
													MSM_INDEXER_BOUNDARY			*pStart_boundary,
													MSM_INDEXER_BOUNDARY			*pEnd_boundary);

/*===========================================================================*/
/**   @brief Gets the index assignments that are in effect immediately after the
      @brief given time. 
	  
	  This function may be used in record/play/read mode.
	  See an example at the beginning of the file.
	  The caller should allocate the buffers for the assignment data (the
	  pData field) and set their sizes (the data_length field).

	  Note: If the content referred by the index handle is open for both recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation, but executed
	  before the set operation, because of task priority. It is
	  client's responsibility to synchronize the set and get activities.

	  @param[in] index_handle The handle to the index 
      @param[in] position_by_time The time from the beginning of the recording
	             (in milliseconds) from which to start searching for the new
				 assignment. The time of a next assignment (if exists) will
				 always be greater than this time.
	  @param[in] requested_assignments_count The requested number of assignments
      @param[out] pAssignment_array An array, allocated by the caller, of 
				  assignments of the specified index handle. The order of the 
				  assignments in the array is the same as the order in the recording.  
				  the assignment with the smallest packet number will be the
				  first in the array, and the assignment with the biggest packet
				  number will be the last in the array.
				  {SIZEPARAM(pReturned_assignments_count) SIZECONST(MSM_INDEXER_MAX_REQ_ASSIGNS)}
	  @param[out] pReturned_assignments_count The actual returned number of 
				  assignments, or 0 if no assignments were found
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful

      @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval    #MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is
	             out of the recording boundary.
	  @retval	 #MSM_INDEXER_STATUS_MAX_REQ_ASSIGNS_EXCEEDED 
				 requested_assignments_count exceeds #MSM_INDEXER_MAX_REQ_ASSIGNS.
	  @retval    #MSM_INDEXER_STATUS_BUFFER_TOO_SMALL if one of the given buffers
				 is too small. The value of the data_length field will be set
				 with the needed length. pReturned_assignments_count will be set
				 with the number of initialized assignments, including the
				 assignment for which the buffer is too small.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetNextAssignmentsAfterTime (MSM_INDEXER_HANDLE		index_handle,
													   xint64_t					position_by_time,
	   												   uint16_t					requested_assignments_count,
	   												   MSM_INDEXER_ASSIGNMENT  *pAssignment_array,
													   uint16_t				   *pReturned_assignments_count);

/*===========================================================================*/
/**   @brief Gets the index assignments that are in effect immediately after
      @brief the given packet number. 
	  
	  This function may be used in record/play/read mode.
	  See an example at the beginning of the file.
	  The caller should allocate the buffers for the assignment data (the
	  pData field) and set their sizes (the data_length field).

	  Note: If the content referred by the index handle is open for both recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation, but executed
	  before the set operation, because of task priority. It is
	  client's responsibility to synchronize the set and get activities.

	  @param[in] index_handle The handle to the index
      @param[in] position_by_packet The packet number from beginning of the 
	             recording from which to start searching for the new
				 assignment. The packet of a next assignment (if exists) will
				 always be greater than this packet.
      @param[in] requested_assignments_count The requested number of assignments
	  @param[out] pAssignment_array An array, allocated by the caller, of
				  assignments of the specified index handle. The order of the 
				  assignments in the array is the same as the order in the recording. 
				  the assignment with the smallest packet number will be the
				  first in the array, and the assignment with the biggest packet
				  number will be the last in the array.
				  {SIZEPARAM(pReturned_assignments_count) SIZECONST(MSM_INDEXER_MAX_REQ_ASSIGNS)}
	  @param[out] pReturned_assignments_count The actual returned number of 
				  assignments, or 0 if no assignments were found
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful

      @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval    #MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @retval	 #MSM_INDEXER_STATUS_MAX_REQ_ASSIGNS_EXCEEDED 
				 requested_assignments_count exceeds MSM_INDEXER_MAX_REQ_ASSIGNS.
	  @retval    #MSM_INDEXER_STATUS_BUFFER_TOO_SMALL if one of the given buffers
				 is too small. The value of the data_length field will be set
				 with the needed length. pReturned_assignments_count will be set
				 with the number of initialized assignments, including the
				 assignment for which the buffer is too small.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk
	  @retval    MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetNextAssignmentsAfterPacket (MSM_INDEXER_HANDLE			index_handle,
													     xint64_t					position_by_packet,
													     uint16_t					requested_assignments_count,
	   												     MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
													     uint16_t				   *pReturned_assignments_count);

/*===========================================================================*/
/**   @brief Gets the index assignments that are in effect at or after the
      @brief given time. 
	  
	  This function is equal to calling MSM_INDEXER_GetAssignmentByTime and 
	  #MSM_INDEXER_GetNextAssignmentsAfterTime.
	  This function may be used in record/play/read mode.
	  See an example at the beginning of the file.
	  The caller should allocate the buffers for the assignment data (the
	  pData field) and set their sizes (the data_length field).

	  Note: If the content referred by the index handle is open for both recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation, but executed
	  before the set operation, because of task priority. It is
	  client's responsibility to synchronize the set and get activities.

	  @param[in] index_handle The handle to the index 
      @param[in] position_by_time The time from the beginning of the recording
	             (in milliseconds) from which the returned assignments must be
				 in effect.
	  @param[in] requested_assignments_count The requested number of assignments
      @param[out] pAssignment_array An array, allocated by the caller, of 
				  assignments of the specified index handle. The order of the 
				  assignments in the array is the same as the order in the recording.
				  the assignment with the smallest packet number will be the
				  first in the array, and the assignment with the biggest packet
				  number will be the last in the array.
				  {SIZEPARAM(pReturned_assignments_count) SIZECONST(MSM_INDEXER_MAX_REQ_ASSIGNS)}
	  @param[out] pReturned_assignments_count The actual returned number of 
				  assignments, or 0 if no assignments were found
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful

      @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval    #MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @retval	 #MSM_INDEXER_STATUS_MAX_REQ_ASSIGNS_EXCEEDED 
				 requested_assignments_count exceeds #MSM_INDEXER_MAX_REQ_ASSIGNS.
	  @retval    #MSM_INDEXER_STATUS_BUFFER_TOO_SMALL if one of the given buffers
				 is too small. The value of the data_length field will be set
				 with the needed length. pReturned_assignments_count will be set
				 with the number of initialized assignments, including the
				 assignment for which the buffer is too small.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetNextAssignmentsFromTime (MSM_INDEXER_HANDLE		index_handle,
													  xint64_t					position_by_time,
	   												  uint16_t					requested_assignments_count,
	   												  MSM_INDEXER_ASSIGNMENT   *pAssignment_array,
													  uint16_t				   *pReturned_assignments_count);

/*===========================================================================*/
/**   @brief Gets the index assignments that are in effect at or after
      @brief the given packet number. 
	  
	  This function is equal to calling #MSM_INDEXER_GetAssignmentByPacket and 
	  #MSM_INDEXER_GetNextAssignmentsAfterPacket.
	  This function may be used in record/play/read mode.
	  See an example at the beginning of the file.
	  The caller should allocate the buffers for the assignment data (the
	  pData field) and set their sizes (the data_length field).

	  Note: If the content referred by the index handle is open for both recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation, but executed
	  before the set operation, because of task priority. It is
	  client's responsibility to synchronize the set and get activities.

	  @param[in] index_handle The handle to the index
      @param[in] position_by_packet The packet number from beginning of the 
	             recording from which the returned assignments must be
				 in effect.
      @param[in] requested_assignments_count The requested number of assignments
	  @param[out] pAssignment_array An array, allocated by the caller, of
				  assignments of the specified index handle. The order of the 
				  assignments in the array is the same as the order in the recording.
				  the assignment with the smallest packet number will be the
				  first in the array, and the assignment with the biggest packet
				  number will be the last in the array.
				  {SIZEPARAM(pReturned_assignments_count) SIZECONST(MSM_INDEXER_MAX_REQ_ASSIGNS)}
	  @param[out] pReturned_assignments_count The actual returned number of 
				  assignments, or 0 if no assignments were found
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful

      @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval    #MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @retval	 #MSM_INDEXER_STATUS_MAX_REQ_ASSIGNS_EXCEEDED 
				 requested_assignments_count exceeds #MSM_INDEXER_MAX_REQ_ASSIGNS.
	  @retval    #MSM_INDEXER_STATUS_BUFFER_TOO_SMALL if one of the given buffers
				 is too small. The value of the data_length field will be set
				 with the needed length. pReturned_assignments_count will be set
				 with the number of initialized assignments, including the
				 assignment for which the buffer is too small.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetNextAssignmentsFromPacket (MSM_INDEXER_HANDLE			index_handle,
													    xint64_t					position_by_packet,
													    uint16_t					requested_assignments_count,
	   												    MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
													    uint16_t				   *pReturned_assignments_count);

/*===========================================================================*/
/**   @brief Gets the index assignments that are in effect at or after
      @brief the given packet number. 

	 this function has the same behavior as MSM_INDEXER_GetNextAssignmentsFromPacket 
	 except bRetrive_assignments_time.
       the position_by_time at pAssignment_array sets only if bRetrive_assignments_time is true.
       If the time is not needed bRetrive_assignments_time should be set to false, since 
       converting the packet number of the assignments to data, may cause more disk access,
       and affect the performance.
	  
	  This function is equal to calling #MSM_INDEXER_GetAssignmentByPacket and 
	  #MSM_INDEXER_GetPreviousAssignmentsBeforePacket.
	  This function may be used in record/play/read mode.
	  See an example at the beginning of the file.
	  The caller should allocate the buffers for the assignment data (the
	  pData field) and set their sizes (the data_length field).

	  Note: If the content referred by the index handle is open for both recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation, but executed
	  before the set operation, because of task priority. It is
	  client's responsibility to synchronize the set and get activities.

	  @param[in] index_handle The handle to the index
      @param[in] position_by_packet The packet number from beginning of the 
	             recording from which the returned assignments must be
				 in effect.
      @param[in] requested_assignments_count The requested number of assignments
      @param[in] bRetrive_assignments_time true if time of the data at pAssignment_array is needed
      										if the time is not needed, it should be false due to performance consideration,
      										if it is false the time set to be invalid
	  @param[out] pAssignment_array An array, allocated by the caller, of
				  assignments of the specified index handle. The order of the 
				  assignments in the array is the same as the order in the recording.
				  the assignment with the smallest packet number will be the
				  first in the array, and the assignment with the biggest packet
				  number will be the last in the array.
				  {SIZEPARAM(pReturned_assignments_count) SIZECONST(MSM_INDEXER_MAX_REQ_ASSIGNS)}
	  @param[out] pReturned_assignments_count The actual returned number of 
				  assignments, or 0 if no assignments were found
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful

      @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval    #MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @retval	 #MSM_INDEXER_STATUS_MAX_REQ_ASSIGNS_EXCEEDED 
				 requested_assignments_count exceeds #MSM_INDEXER_MAX_REQ_ASSIGNS.
	  @retval    #MSM_INDEXER_STATUS_BUFFER_TOO_SMALL if one of the given buffers
				 is too small. The value of the data_length field will be set
				 with the needed length. pReturned_assignments_count will be set
				 with the number of initialized assignments, including the
				 assignment for which the buffer is too small.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetNextAssigFromPktOptTime(
															MSM_INDEXER_HANDLE			index_handle,
															xint64_t					position_by_packet,
															uint16_t					requested_assignments_count,
															bool						bRetrive_assignments_time,
															MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
															uint16_t				   *pReturned_assignments_count);

/*===========================================================================*/
/**   @brief Gets the index assignments after the the assignment that is effect at the given packet number. 

	 this function has the same behavior as MSM_INDEXER_GetNextAssignmentsAfterPacket 
	 except bRetrive_assignments_time.
       the position_by_time at pAssignment_array sets only if bRetrive_assignments_time is true.
       If the time is not needed bRetrive_assignments_time should be set to false, since 
       converting the packet number of the assignments to data, may cause more disk access,
       and affect the performance.
	  
	  This function is equal to calling #MSM_INDEXER_GetAssignmentByPacket and 
	  #MSM_INDEXER_GetPreviousAssignmentsBeforePacket.
	  This function may be used in record/play/read mode.
	  See an example at the beginning of the file.
	  The caller should allocate the buffers for the assignment data (the
	  pData field) and set their sizes (the data_length field).

	  Note: If the content referred by the index handle is open for both recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation, but executed
	  before the set operation, because of task priority. It is
	  client's responsibility to synchronize the set and get activities.

	  @param[in] index_handle The handle to the index
      @param[in] position_by_packet The packet number from beginning of the 
	             recording from which the returned assignments must be
				 in effect.
      @param[in] requested_assignments_count The requested number of assignments
      @param[in] bRetrive_assignments_time true if time of the data at pAssignment_array is needed
      										if the time is not needed, it should be false due to performance consideration,
      										if it is false the time set to be invalid
	  @param[out] pAssignment_array An array, allocated by the caller, of
				  assignments of the specified index handle. The order of the 
				  assignments in the array is the same as the order in the recording.
				  the assignment with the smallest packet number will be the
				  first in the array, and the assignment with the biggest packet
				  number will be the last in the array.
				  {SIZEPARAM(pReturned_assignments_count) SIZECONST(MSM_INDEXER_MAX_REQ_ASSIGNS)}
	  @param[out] pReturned_assignments_count The actual returned number of 
				  assignments, or 0 if no assignments were found
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful

      @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval    #MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @retval	 #MSM_INDEXER_STATUS_MAX_REQ_ASSIGNS_EXCEEDED 
				 requested_assignments_count exceeds #MSM_INDEXER_MAX_REQ_ASSIGNS.
	  @retval    #MSM_INDEXER_STATUS_BUFFER_TOO_SMALL if one of the given buffers
				 is too small. The value of the data_length field will be set
				 with the needed length. pReturned_assignments_count will be set
				 with the number of initialized assignments, including the
				 assignment for which the buffer is too small.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetNextAssigAfterPktOptTime(
															MSM_INDEXER_HANDLE			index_handle,
															xint64_t					position_by_packet,
															uint16_t					requested_assignments_count,
															bool						bRetrive_assignments_time,
															MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
															uint16_t				   *pReturned_assignments_count);

/*===========================================================================*/
/**   @brief Gets the index assignments that are in effect immediately before
      @brief the assignment corresponding to the given time. 
	  
	  This function may be used in record/play/read mode.
	  See an example at the beginning of the file.
	  The caller should allocate the buffers for the assignment data (the
	  pData field) and set their sizes (the data_length field).

	  Note: If the content referred by the index handle is open for both recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation, but executed
	  before the set operation, because of task priority. It is
	  client's responsibility to synchronize the set and get activities.

	  @param[in] index_handle The handle to the index
      @param[in] position_by_time The time (in milliseconds) in the content from
	             which to start searching for the new assignment. The time of
				 a previous assignment (if exists) will always be less than
				 this time.
      @param[in] requested_assignments_count The requested number of assignments
      @param[out] pAssignment_array An array, allocated by the caller, of 
				  assignments of the specified index handle. The order of the 
				  assignments in the array is the same as the order in the recording.
				  the assignment with the biggest packet number will be the
				  first in the array, and the assignment with the smallest packet
				  number will be the last in the array.
				  {SIZEPARAM(pReturned_assignments_count) SIZECONST(MSM_INDEXER_MAX_REQ_ASSIGNS)}
	  @param[out] pReturned_assignments_count The actual returned number of 
				  assignments, or 0 if no assignments were found
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful

      @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval    #MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @retval	 #MSM_INDEXER_STATUS_MAX_REQ_ASSIGNS_EXCEEDED 
				 requested_assignments_count exceeds #MSM_INDEXER_MAX_REQ_ASSIGNS.
	  @retval    #MSM_INDEXER_STATUS_BUFFER_TOO_SMALL if one of the given buffers
				 is too small. The value of the data_length field will be set
				 with the needed length. pReturned_assignments_count will be set
				 with the number of initialized assignments, including the
				 assignment for which the buffer is too small.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetPreviousAssignmentsBeforeTime (MSM_INDEXER_HANDLE			index_handle,
															xint64_t					position_by_time,
	   														uint16_t					requested_assignments_count,
	   														MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
															uint16_t				   *pReturned_assignments_count);

/*===========================================================================*/
/**   @brief Gets the index assignments that are in effect immediately before
      @brief the assignment corresponding to the given packet. 
	  
	  This function may be used in record/play/read mode.
	  See an example at the beginning of the file.
	  The caller should allocate the buffers for the assignment data (the
	  pData field) and set their sizes (the data_length field).

      Note: If the content referred by the index handle is open for both recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation, but executed
	  before the set operation, because of task priority. It is
	  client's responsibility to synchronize the set and get activities.

      @param[in] index_handle The handle to the index.
      @param[in] position_by_packet The packet number in the content from which
	             to start searching for the new assignment. The packet of
				 a previous assignment (if exists) will always be less than
				 this packet.
	  @param[in] requested_assignments_count The requested number of assignments
      @param[out] pAssignment_array An array, allocated by the caller, of
				  assignments of the specified index handle. The order of the 
				  assignments in the array is the same as the order in the recording.
				  the assignment with the biggest packet number will be the
				  first in the array, and the assignment with the smallest packet
				  number will be the last in the array.
				  {SIZEPARAM(pReturned_assignments_count) SIZECONST(MSM_INDEXER_MAX_REQ_ASSIGNS)}
	  @param[out] pReturned_assignments_count The actual returned number of 
				  assignments or 0 if no assignmnets were found
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful

      @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval    #MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @retval	 #MSM_INDEXER_STATUS_MAX_REQ_ASSIGNS_EXCEEDED 
				 requested_assignments_count exceeds #MSM_INDEXER_MAX_REQ_ASSIGNS.
	  @retval    #MSM_INDEXER_STATUS_BUFFER_TOO_SMALL if one of the given buffers
				 is too small. The value of the data_length field will be set
				 with the needed length. pReturned_assignments_count will be set
				 with the number of initialized assignments, including the
				 assignment for which the buffer is too small.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetPreviousAssignmentsBeforePacket (MSM_INDEXER_HANDLE		index_handle,
															  xint64_t					position_by_packet,
	   														  uint16_t					requested_assignments_count,
	   														  MSM_INDEXER_ASSIGNMENT   *pAssignment_array,
															  uint16_t				   *pReturned_assignments_count);


/*===========================================================================*/
/**   @brief Gets the index assignments that are in effect at or before the
      @brief given time. 
	  
	  This function is equal to calling #MSM_INDEXER_GetAssignmentByTime and 
	  #MSM_INDEXER_GetPreviousAssignmentsBeforeTime.
	  This function may be used in record/play/read mode.
	  See an example at the beginning of the file.
	  The caller should allocate the buffers for the assignment data (the
	  pData field) and set their sizes (the data_length field).

	  Note: If the content referred by the index handle is open for both recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation, but executed
	  before the set operation, because of task priority. It is
	  client's responsibility to synchronize the set and get activities.

	  @param[in] index_handle The handle to the index 
      @param[in] position_by_time The time from the beginning of the recording
	             (in milliseconds) from which the returned assignments must be
				 in effect.
	  @param[in] requested_assignments_count The requested number of assignments
      @param[out] pAssignment_array An array, allocated by the caller, of 
				  assignments of the specified index handle. The order of the 
				  assignments in the array is the same as the order in the recording.
				  the assignment with the smallest packet number will be the
				  first in the array, and the assignment with the biggest packet
				  number will be the last in the array.
				  {SIZEPARAM(pReturned_assignments_count) SIZECONST(MSM_INDEXER_MAX_REQ_ASSIGNS)}
	  @param[out] pReturned_assignments_count The actual returned number of 
				  assignments, or 0 if no assignments were found
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful

      @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval    #MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @retval	 #MSM_INDEXER_STATUS_MAX_REQ_ASSIGNS_EXCEEDED 
				 requested_assignments_count exceeds #MSM_INDEXER_MAX_REQ_ASSIGNS.
	  @retval    #MSM_INDEXER_STATUS_BUFFER_TOO_SMALL if one of the given buffers
				 is too small. The value of the data_length field will be set
				 with the needed length. pReturned_assignments_count will be set
				 with the number of initialized assignments, including the
				 assignment for which the buffer is too small.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetPreviousAssignmentsFromTime (MSM_INDEXER_HANDLE		index_handle,
														  xint64_t					position_by_time,
	   													  uint16_t					requested_assignments_count,
	   													  MSM_INDEXER_ASSIGNMENT   *pAssignment_array,
														  uint16_t				   *pReturned_assignments_count);

/*===========================================================================*/
/**   @brief Gets the index assignments that are in effect at or before
      @brief the given packet number. 
	  
	  This function is equal to calling #MSM_INDEXER_GetAssignmentByPacket and 
	  #MSM_INDEXER_GetPreviousAssignmentsBeforePacket.
	  This function may be used in record/play/read mode.
	  See an example at the beginning of the file.
	  The caller should allocate the buffers for the assignment data (the
	  pData field) and set their sizes (the data_length field).

	  Note: If the content referred by the index handle is open for both recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation, but executed
	  before the set operation, because of task priority. It is
	  client's responsibility to synchronize the set and get activities.

	  @param[in] index_handle The handle to the index
      @param[in] position_by_packet The packet number from beginning of the 
	             recording from which the returned assignments must be
				 in effect.
      @param[in] requested_assignments_count The requested number of assignments
	  @param[out] pAssignment_array An array, allocated by the caller, of
				  assignments of the specified index handle. The order of the 
				  assignments in the array is the same as the order in the recording.
				  the assignment with the smallest packet number will be the
				  first in the array, and the assignment with the biggest packet
				  number will be the last in the array.
				  {SIZEPARAM(pReturned_assignments_count) SIZECONST(MSM_INDEXER_MAX_REQ_ASSIGNS)}
	  @param[out] pReturned_assignments_count The actual returned number of 
				  assignments, or 0 if no assignments were found
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful

      @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval    #MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @retval	 #MSM_INDEXER_STATUS_MAX_REQ_ASSIGNS_EXCEEDED 
				 requested_assignments_count exceeds #MSM_INDEXER_MAX_REQ_ASSIGNS.
	  @retval    #MSM_INDEXER_STATUS_BUFFER_TOO_SMALL if one of the given buffers
				 is too small. The value of the data_length field will be set
				 with the needed length. pReturned_assignments_count will be set
				 with the number of initialized assignments, including the
				 assignment for which the buffer is too small.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetPreviousAssignmentsFromPacket (MSM_INDEXER_HANDLE			index_handle,
															xint64_t					position_by_packet,
															uint16_t					requested_assignments_count,
	   														MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
															uint16_t				   *pReturned_assignments_count);

/*===========================================================================*/
/**   @brief Gets the index assignments that are in effect at or before
      @brief the given packet number. 

	  this function has the same behavior as MSM_INDEXER_GetPreviousAssignmentsFromPacket 
	  except bRetrive_assignments_time.
        the position_by_time at pAssignment_array sets only if bRetrive_assignments_time is true.
	  If the time is not needed bRetrive_assignments_time should be set to false, since 
	  converting the packet number of the assignments to data, may cause more disk access,
	  and affect the performance.
	  
	  This function is equal to calling #MSM_INDEXER_GetAssignmentByPacket and 
	  #MSM_INDEXER_GetPreviousAssignmentsBeforePacket.
	  This function may be used in record/play/read mode.
	  See an example at the beginning of the file.
	  The caller should allocate the buffers for the assignment data (the
	  pData field) and set their sizes (the data_length field).

	  Note: If the content referred by the index handle is open for both recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation, but executed
	  before the set operation, because of task priority. It is
	  client's responsibility to synchronize the set and get activities.

	  @param[in] index_handle The handle to the index
      @param[in] position_by_packet The packet number from beginning of the 
	             recording from which the returned assignments must be
				 in effect.
      @param[in] requested_assignments_count The requested number of assignments
      @param[in] bRetrive_assignments_time true if time of the data at pAssignment_array is needed
      										if the time is not needed, it should be false due to performance consideration,
      										if it is false the time set to be invalid
	  @param[out] pAssignment_array An array, allocated by the caller, of
				  assignments of the specified index handle. The order of the 
				  assignments in the array is the same as the order in the recording.
				  the assignment with the smallest packet number will be the
				  first in the array, and the assignment with the biggest packet
				  number will be the last in the array.
				  {SIZEPARAM(pReturned_assignments_count) SIZECONST(MSM_INDEXER_MAX_REQ_ASSIGNS)}
	  @param[out] pReturned_assignments_count The actual returned number of 
				  assignments, or 0 if no assignments were found
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful

      @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval    #MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @retval	 #MSM_INDEXER_STATUS_MAX_REQ_ASSIGNS_EXCEEDED 
				 requested_assignments_count exceeds #MSM_INDEXER_MAX_REQ_ASSIGNS.
	  @retval    #MSM_INDEXER_STATUS_BUFFER_TOO_SMALL if one of the given buffers
				 is too small. The value of the data_length field will be set
				 with the needed length. pReturned_assignments_count will be set
				 with the number of initialized assignments, including the
				 assignment for which the buffer is too small.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetPrevAssigFromPktOptTime(
															MSM_INDEXER_HANDLE			index_handle,
															xint64_t					position_by_packet,
															uint16_t					requested_assignments_count,
															bool						bRetrive_assignments_time,
															MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
															uint16_t				   *pReturned_assignments_count);

/*===========================================================================*/
/**   @brief Gets the index assignments that are in effect before the given packet number. 

	  this function has the same behavior as MSM_INDEXER_GetPreviousAssignmentsBeforePacket 
	  except bRetrive_assignments_time.
        the position_by_time at pAssignment_array sets only if bRetrive_assignments_time is true.
	  If the time is not needed bRetrive_assignments_time should be set to false, since 
	  converting the packet number of the assignments to data, may cause more disk access,
	  and affect the performance.
	  
	  This function is equal to calling #MSM_INDEXER_GetAssignmentByPacket and 
	  #MSM_INDEXER_GetPreviousAssignmentsBeforePacket.
	  This function may be used in record/play/read mode.
	  See an example at the beginning of the file.
	  The caller should allocate the buffers for the assignment data (the
	  pData field) and set their sizes (the data_length field).

	  Note: If the content referred by the index handle is open for both recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation, but executed
	  before the set operation, because of task priority. It is
	  client's responsibility to synchronize the set and get activities.

	  @param[in] index_handle The handle to the index
      @param[in] position_by_packet The packet number from beginning of the 
	             recording from which the returned assignments must be
				 in effect.
      @param[in] requested_assignments_count The requested number of assignments
      @param[in] bRetrive_assignments_time true if time of the data at pAssignment_array is needed
      										if the time is not needed, it should be false due to performance consideration,
      										if it is false the time set to be invalid
	  @param[out] pAssignment_array An array, allocated by the caller, of
				  assignments of the specified index handle. The order of the 
				  assignments in the array is the same as the order in the recording.
				  the assignment with the smallest packet number will be the
				  first in the array, and the assignment with the biggest packet
				  number will be the last in the array.
				  {SIZEPARAM(pReturned_assignments_count) SIZECONST(MSM_INDEXER_MAX_REQ_ASSIGNS)}
	  @param[out] pReturned_assignments_count The actual returned number of 
				  assignments, or 0 if no assignments were found
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful

      @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval    #MSM_INDEXER_STATUS_POSITION_OUT_OF_BOUNDS If the position is out of
	             the recording boundary.
	  @retval	 #MSM_INDEXER_STATUS_MAX_REQ_ASSIGNS_EXCEEDED 
				 requested_assignments_count exceeds #MSM_INDEXER_MAX_REQ_ASSIGNS.
	  @retval    #MSM_INDEXER_STATUS_BUFFER_TOO_SMALL if one of the given buffers
				 is too small. The value of the data_length field will be set
				 with the needed length. pReturned_assignments_count will be set
				 with the number of initialized assignments, including the
				 assignment for which the buffer is too small.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetPrevAssigBeforePktOptTime(
															MSM_INDEXER_HANDLE			index_handle,
															xint64_t					position_by_packet,
															uint16_t					requested_assignments_count,
															bool						bRetrive_assignments_time,
															MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
															uint16_t				   *pReturned_assignments_count);

/*===========================================================================*/
/**   @brief Gets the first index assignment in the content.
	  
	  This function may be used in record/play/read mode.
	  The caller should allocate the buffer for the assignment's data (the
	  pData field) and set its size (the data_length field).
      
	  Note: If the content referred by the index handle is open for both recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation, but executed
	  before the set operation, because of task priority. It is
	  client's responsibility to synchronize the set and get activities.
      
	  @param[in]  index_handle The handle to the index.
      @param[out] pAssignment The first assignment of the specified index handle
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful
 	  @retval    #MSM_INDEXER_STATUS_DATA_DOES_NOT_EXIST If there are no 
				 assignments for this index

      @retval    Returns an error in the following case: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid.
	  @retval    #MSM_INDEXER_STATUS_BUFFER_TOO_SMALL if the given buffer is too
				 small. The value of the data_length field will be set with the 
				 needed length.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetFirstAssignment (MSM_INDEXER_HANDLE			index_handle,
	   										  MSM_INDEXER_ASSIGNMENT	   *pAssignment);

/*===========================================================================*/
/**   @brief Gets the last index assignment in the content.
	  
	  This function may be used in record mode.
	  The caller should allocate the buffer for the assignment's data (the
	  pData field) and set its size (the data_length field).
	  Note: there is no prevention from calling this function also at playback, but 
	  currently, it wasn't implemented.
      
	  Note: If the content referred by the index handle is open for both recording
	  and playback, the client may be getting data in parallel to setting
	  data. In such a case there will be one handle for the recording and one
	  for the playback for the same index. This situation can cause 
	  an inconsistency in the data that is returned from this function, i.e.
	  the get operation may be called after the set operation, but executed
	  before the set operation, because of task priority. It is
	  client's responsibility to synchronize the set and get activities.
      
	  @param[in]  index_handle The handle to the index.
      @param[out] pAssignment The first assignment of the specified index handle
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful
 	  @retval    #MSM_INDEXER_STATUS_DATA_DOES_NOT_EXIST If there are no 
				 assignments for this index

      @retval    Returns an error in the following case: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid.
	  @retval    #MSM_INDEXER_STATUS_BUFFER_TOO_SMALL if the given buffer is too
				 small. The value of the data_length field will be set with the 
				 needed length.
	  @retval    #MSM_INDEXER_STATUS_DISK_READ_FAILURE If there was a 
				 hardware failure when reading from the disk
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetLastAssignment (MSM_INDEXER_HANDLE			index_handle,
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
	  @param[in] cookie The cookie that will be sent with the listener
      
	  @retval	 #MSM_INDEXER_STATUS_OK If successful

	  @retval    Returns an error in the following cases: 
	  @retval	 #MSM_INDEXER_STATUS_PLAYBACK_IS_NOT_ACTIVE If the index_handle was not
				 generated for playback so it is not possible to register 
				 a listener.
	  @retval    #MSM_INDEXER_STATUS_LISTENER_ALREADY_REGISTERED A listener
                 is already registered for this index handle
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval	 #MSM_INDEXER_STATUS_INVALID_LISTENER If the given listener is NULL
	  @retval	 #MSM_INDEXER_STATUS_ERROR otherwise

	  @sa #MSM_INDEXER_ASSIGNMENT_LISTENER
*/
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_RegisterAssignmentListener(MSM_INDEXER_HANDLE					index_handle,
												     MSM_INDEXER_ASSIGNMENT_LISTENER	assign_listener,
													 MSM_INDEXER_USER_COOKIE            cookie);

/*===========================================================================*/
/**   @brief Un-registers an assignment listener for the client
      
	  @param[in] index_handle The handle to the index.
      
	  @retval	 #MSM_INDEXER_STATUS_OK If successful

	  @retval    Returns an error in the following cases: 
	  @retval	 MSM_INDEXER_STATUS_PLAYBACK_IS_NOT_ACTIVE If the index_handle was not
				 generated for playback so it is not possible to set 
				 a listener.
	  @retval    #MSM_INDEXER_STATUS_LISTENER_NOT_REGISTERED A listener
                 is not already registered for this index handle
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval	 #MSM_INDEXER_STATUS_ERROR otherwise

      @pre A listener was already registered for the given index handle

	  @sa #MSM_INDEXER_ASSIGNMENT_LISTENER
	  @sa #MSM_INDEXER_RegisterAssignmentListener
*/
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_UnRegisterAssignmentListener(MSM_INDEXER_HANDLE		index_handle);

/*===========================================================================*/
/**   @brief Registers a listener for the client to be notified during
      @brief playback when a new assignment for the index has been stored.
	  
	  In case of playback of active record, this notification will be called on the playback 
	  in order to notify that new assignment was stored at the record.
	  the notification will be called only if the new assignment that was stored is in the 
	  boundaries of the playback.
	  
	  This function must not be called if the index handle is for non-active
	  contents or for recording. When the index handle is released, the 
	  MSM_INDEXER also un-registers this listener if it wasn't 
	  already un-registered.
      
	  @param[in] index_handle The handle to the index.
      @param[in] assign_listener The listener to be called when a new assignment
				 for the index has become current
	  @param[in] cookie The cookie that will be sent with the listener
      
	  @retval	 #MSM_INDEXER_STATUS_OK If successful

	  @retval    Returns an error in the following cases: 
	  @retval	 #MSM_INDEXER_STATUS_PLAYBACK_IS_NOT_ACTIVE If the index_handle was not
				 generated for playback so it is not possible to register 
				 a listener.
	  @retval    #MSM_INDEXER_STATUS_LISTENER_ALREADY_REGISTERED A listener
                 is already registered for this index handle
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval	 #MSM_INDEXER_STATUS_INVALID_LISTENER If the given listener is NULL
	  @retval	 #MSM_INDEXER_STATUS_ERROR otherwise

	  @sa #MSM_INDEXER_ASSIGNMENT_LISTENER
*/
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_RegisterNewAssignmentStoredListener(
													MSM_INDEXER_HANDLE					index_handle,
													MSM_INDEXER_ASSIGNMENT_LISTENER		assign_listener,
													MSM_INDEXER_USER_COOKIE				cookie);

/*===========================================================================*/
/**   @brief Un-Registers a listener for the client to be notified during
      @brief playback when a new assignment for the index has been stored.

	  @param[in] index_handle The handle to the index.
      
	  @retval	 #MSM_INDEXER_STATUS_OK If successful

	  @retval    Returns an error in the following cases: 
	  @retval	 MSM_INDEXER_STATUS_PLAYBACK_IS_NOT_ACTIVE If the index_handle was not
				 generated for playback so it is not possible to set 
				 a listener.
	  @retval    #MSM_INDEXER_STATUS_LISTENER_NOT_REGISTERED A listener
                 is not already registered for this index handle
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval	 #MSM_INDEXER_STATUS_ERROR otherwise

      @pre A listener was already registered for the given index handle

	  @sa #MSM_INDEXER_ASSIGNMENT_LISTENER
	  @sa #MSM_INDEXER_RegisterAssignmentListener
*/
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_UnRegisterNewAssignmentStoredListener(MSM_INDEXER_HANDLE		index_handle);

/*===========================================================================*/
/**   @brief Registers a listener for the client to be notified when an index
			 is no longer valid.
	  
	  This API should be called only for indexes of type 
	  #MSM_INDEXER_INDEX_TYPE_GENERAL. 
	  When the index handle is closed by calling #MSM_INDEXER_CloseIndex, the 
	  MSM_INDEXER also un-registers this listener if it wasn't 
	  already un-registered.
      
	  @param[in] index_handle The handle to the index.
      @param[in] close_listener The listener to be called when an index is closed
	  @param[in] cookie The cookie that will be sent with the listener
      
	  @retval	 #MSM_INDEXER_STATUS_OK If successful

	  @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_LISTENER_ALREADY_REGISTERED A close listener
                 is already registered for this index handle
	  @retval	 #MSM_INDEXER_STATUS_INDEX_TYPE_NOT_ALLOWED The operation is not
				 allowed for this index type
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval	 #MSM_INDEXER_STATUS_INVALID_LISTENER If the given listener is NULL
	  @retval	 #MSM_INDEXER_STATUS_ERROR otherwise

	  @sa #MSM_INDEXER_CLOSE_LISTENER
*/
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_RegisterAssignCloseListener(
								 MSM_INDEXER_HANDLE				index_handle,
								 MSM_INDEXER_CLOSE_LISTENER		close_listener,
								 MSM_INDEXER_USER_COOKIE        cookie);

/*===========================================================================*/
/**   @brief Un-registers a close listener for the client
      
	  @param[in] index_handle The handle to the index.
      
	  @retval	 #MSM_INDEXER_STATUS_OK If successful

	  @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_LISTENER_NOT_REGISTERED A listener
                 is not already registered for this index handle
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval	 #MSM_INDEXER_STATUS_ERROR otherwise

      @pre A close listener was already registered for the given index handle

	  @sa #MSM_INDEXER_CLOSE_LISTENER
	  @sa #MSM_INDEXER_RegisterAssignCloseListener
*/
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_UnRegisterAssignCloseListener(
										MSM_INDEXER_HANDLE		index_handle);

/*===========================================================================*/
/**   @brief Registers a listener for the client to be notified when the window
			 cache moved and new assignemnt is in the cache. 
			 Register once during playback.
			 During playback, the callback will be called when it has detected that
			 there is a new assignment in the window cache 
      
	  This function should be used only during playback.

	  only data that within the vfile boundaries will be retrieved.

	  @param[in] index_handle			The handle to the index.
	  @param[in] cache_window_listener The listener to be called when the window cache moves
	  @param[in] cookie					The cookie that will be sent with the listener
      
	  @retval	 #MSM_INDEXER_STATUS_OK If successful

	  @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_MSM_NOT_READY MSM Indexer not ready
	  @retval    #MSM_INDEXER_STATUS_LISTENER_ALREADY_REGISTERED A cache window listener
                 is already registered for this connection handle
	  @retval    #MSM_INDEXER_STATUS_INVALID_MCM_HANDLE If the connection handle is
				 invalid
	  @retval	 #MSM_INDEXER_STATUS_INVALID_LISTENER If the given listener is NULL
	  @retval	 #MSM_INDEXER_STATUS_ERROR otherwise

      @pre The connection has an active playback

	  @sa #MSM_INDEXER_CACHE_WINDOW_LISTENER
*/
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_RegisterCacheWindowListener(
								MSM_INDEXER_HANDLE					index_handle,
								MSM_INDEXER_CACHE_WINDOW_LISTENER	cache_window_listener,
								MSM_INDEXER_USER_COOKIE				cookie);

/*===========================================================================*/
/**   @brief Un-registers a window cache moved listener
      
	  @param[in] index_handle The handle to the index.
      
	  @retval	 #MSM_INDEXER_STATUS_OK If successful

	  @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_LISTENER_NOT_REGISTERED A listener
                 is not already registered for this index handle
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval	 #MSM_INDEXER_STATUS_ERROR otherwise

      @pre A CacheWindow listener was already registered for the given index handle

	  @sa #MSM_INDEXER_CACHE_WINDOW_LISTENER
	  @sa #MSM_INDEXER_RegisterCacheWindowListener
*/
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_UnRegisterCacheWindowListener(
								MSM_INDEXER_HANDLE		index_handle);

/*===========================================================================*/
/**   @brief Returns the MCM handle that corresponds to the given index handle

      The index handle must be an index handle of a recording or of a playback.
      
	  @param[in] index_handle The handle to the index.
	  @param[out] pMCM_handle The MCM handle that corresponds to the given index.
      
	  @retval	#MSM_INDEXER_STATUS_OK If successful

	  @retval    Returns an error in the following cases: 
	  @retval    #MSM_INDEXER_STATUS_INVALID_INDEX_HANDLE If the index handle is
				 invalid
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
*/
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetMCMHandleFromIndexHandle (MSM_INDEXER_HANDLE     index_handle,
                                                       MCM_MEDIACONN_HANDLE  *pMCM_handle);


/*===========================================================================*/
/**   @brief Returns a boolean indicates wheater the recording is legacy or not


@param[in]  MCM_handle MCM handle of playback.
@param[out] pIs_legacy is the recording legacy.

@retval	#MSM_INDEXER_STATUS_OK If successful

@retval    Returns an error in the following cases: 
@retval    #MSM_INDEXER_STATUS_INVALID_MCM_HANDLE If the index handle is
invalid
@retval    #MSM_INDEXER_STATUS_ERROR otherwise
*/
/*===========================================================================*/


SYSTEM_STATUS MSM_INDEXER_IsLegacyRecording (MCM_MEDIACONN_HANDLE MCM_handle,
									bool *pIs_legacy);

/*===========================================================================*/
/**   @brief Gets two assignment's handles and checks if both are handling the same assignment
	  
	  @param[in] pHandle1		The first assignment handle
	  @param[in] pHandle2		The second assignment handle
	  @param[out] pbIs_same	true if both handle the same assignment, false if not
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_CACHE_IsSameHandle (
	const MSM_INDEXER_ASSIGN_HANDLE			*pHandle1,
	const MSM_INDEXER_ASSIGN_HANDLE 		*pHandle2,
	bool									*pbIs_same);

/*===========================================================================*/
/**   @brief Get the invalid value of xint64_t (time or packet of assignment)

	  @param[out] pData64		The data that need to be set
 */
/*===========================================================================*/
void MSM_INDEXER_GetInvalid64 (xint64_t 		*pData64);

/*===========================================================================*/
/**   @brief Gets data (time or packet of assignment) and check if it is invalid or not

	  @param[in] pData64		The data that need to be tested
	  
	  @retval	 true If invalid
	  @retval	 false otherwise
 */
/*===========================================================================*/
bool MSM_INDEXER_IsInvalid64 (const xint64_t 		*pData64);

/*===========================================================================*/
/**   @brief Get the last start position of the recording.
      
	  The last start position is the initial start position (packet=0, time=0), if this recording is not in append mode.
	  The last start position is the last append start position, If this recording is in append mode.

	  NOTE: It is assumed that this is called after the deviceman run of metadata.
			since the append packet may be update (add null padding) during the prepare.
      
	  @param[in] MCM_handle 		The handle of the connection that registered to this callback.
	  @param[out] pLastStartPosition	last start position (time and packet)
	  
	  @retval    #MSM_INDEXER_STATUS_OK If successful
	  @retval    #MSM_INDEXER_STATUS_ERROR otherwise
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetLastStartPosition(
					MCM_MEDIACONN_HANDLE				MCM_handle,
					MSM_INDEXER_ASSIGNMENT_POSITION		*pLastStartPosition);

/** @} 
    * End of group belonging
    */

#endif /* MSM_INDEXER_H_ */

