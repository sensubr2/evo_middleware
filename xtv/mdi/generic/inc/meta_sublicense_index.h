/*===========================================================================*/
/** @mainpage  meta_sublicense_index -- XTV Services (Metadata) general include file
 *
 *   This file contains definitions for access to various functions provided by
 * the XTV Services (Metadata) component, for use within XTV Services.
 *
 * Copyright (C) 2001 NDS.  All rights reserved.
 *
 * @author ashok jain
 *
 * @date 13-01-14
 *
 * @image
 *
 */
/*===========================================================================*/
#ifndef _INC_META_SUBLICENSE_INDEX
#define _INC_META_SUBLICENSE_INDEX

#include "meta_def.h"
#include "stdint.h"

/* Define it as project config for no of local playback, IP clients & CD devices */
#ifndef DRM_MAX_PLAY_CONTEXTS
#define DRM_MAX_PLAY_CONTEXTS  		3 /*2 IPC + 1 Local play*/
#endif

#ifdef XTVSER_FEATURE_NSR
#define DRM_MAX_RECORD_CONTEXTS	XTVSER_FEATURE_NSR
#else
#define DRM_MAX_RECORD_CONTEXTS     4 /*4 tuner STB*/
#endif



/** @brief An index assignment */
typedef struct SUBLICENSE_ASSIGNMENT_TAG
{
	uint32_t	data_length;	    /*!< @brief The length of the data in bytes */
	uint8_t		*pData;			    /*!< @brief Pointer to the data {SIZEPARAM(data_length) SIZECONST(UNDEFINED)} */
	XI64		position_by_time;   /*!< @brief The position (in milliseconds) from the beginning of the recording */
	XI64		position_by_packet; /*!< @brief The position (in packet number) from the beginning of the recording */
} SUBLICENSE_ASSIGNMENT;

/** @brief SUBLICENSE_USER_COOKIE User Context parameter (aka user cookie) */
#ifdef ENABLE_LP64_SUPPORT
    typedef uintptr_t SUBLICENSE_USER_COOKIE;
#else
    typedef uint32_t SUBLICENSE_USER_COOKIE;
#endif /*ENABLE_LP64_SUPPORT*/

/*===========================================================================*/
/**   @brief Notifies that a new assignment of the specified index has become current, or new assignmetn was stored {ASYNC}
      This notification is sent from the sublicense indexer when it has detected that
      an assignment of a requested index has gone into effect, based on the current playback position,
      or new assignment was stored (in case of playback of active recording).

      @param[in] playcontexthandle
      @param[in] assignment The current assignment of the specified index handle
      @param[in] cookie The cookie sent with the call to
      #MetaSubLicense_RegisterNewAssignmentStoredListener

      @sa MetaSubLilense_RegisterNewAssignmentStoredListener
*/
/*===========================================================================*/
typedef void (*SUBLICENSE_ASSIGNMENT_LISTENER) (META_CONTEXT		playConHandle,
						SUBLICENSE_ASSIGNMENT   assignment,
						SUBLICENSE_USER_COOKIE	cookie);

typedef void (*SUBLICENSE_CLOSE_LISTENER)(META_CONTEXT mstcontextHandle,
					  SUBLICENSE_USER_COOKIE	cookie);

/*===========================================================================*/
/**   @brief Initialises the MetaSubLicense_INDEX interface
      @retval    #META_SUCCESS ,
*/
/*===========================================================================*/
META_STATUS MetaSubLicense_Index_Init(void);

/*===========================================================================*/
/**   @brief Creates a new index in the active recording
      The created index handle will be used to store data for that index in
      a different time position in the recording.

      @param[in] mstcontextHandle The metacontext handle of the active recoding.

      @retval    #META_SUCCESS If successful,
      failure status if not

      @pre       The mstcontextHandle exists in the system.
*/
/*===========================================================================*/
META_STATUS MetaSubLicense_CreateIndex(META_CONTEXT mstcontextHandle);

/*===========================================================================*/
/**   @brief open a index in the active playback
      The index handle is opened in order to get existing data

      @param[in] playConHandle The metacontext handle of the playback.

      @retval    #META_SUCCESS If successful,
      failure status if not

      @pre       The playConHandle exists in the system.
*/
/*===========================================================================*/
META_STATUS MetaSubLicense_OpenIndex(META_CONTEXT playConHandle);

/*===========================================================================*/
/**   @brief Releases the index handle when the client is finished using it.
      It is the client's responsibility to release the index handle when it will
      not be in use anymore. The Sublicense index releases all resources related to
      this handle.

      @param[in] contextHandle The metacontext handle of the ative playback or recording.

      @retval    #META_SUCCESS If successful,
      failure status if not

      @pre       The contextHandle exists in the system.
*/
/*===========================================================================*/
META_STATUS MetaSubLicense_CloseIndex(META_CONTEXT contextHandle);

/*===========================================================================*/
/**   @brief Sets the data of an index that is in effect from a specific packet
      @brief number.

      This function adds a new assignment for an index of an active recording
      at a specific packet. The packet should be at or near the current end of the
      active recording, i.e. let e be the current end of the active recording
      and let p be the specified packet then:
      e - (a few minutes) < p <= e.

      @param[in] contextHandle The metacontext handle of the active recoding.
      @param[in] data_length The length of the data in bytes.
      @param[in] pData Pointer to the data to store.
      {SIZEPARAM(data_length) SIZECONST(UNDEFINED)}
      @param[in] position_by_packet The position, expressed in units of packet
      number, from the beginning of the recording.
      @retval    #META_SUCCESS If successful,
      failure status if not

      @pre       The contextHandle exists in the system.
*/
/*===========================================================================*/
META_STATUS MetaSubLicense_SetNewAssignmentByPacket(META_CONTEXT mstcontextHandle,
						    uint32_t data_length,
						    const uint8_t *pData,
						    XI64 position_by_packet);

/*===========================================================================*/
/**   @brief Sets the data of an index that is in effect from the current end of
      @brief the recording.

      This function adds a new assignment for an index of an active recording
      at the current end of the recording.

      @param[in] contextHandle The metacontext handle of the active recoding.
      @param[in] data_length The length of the data in bytes.
      @param[in] pData Pointer to the data to store.
      {SIZEPARAM(data_length) SIZECONST(UNDEFINED)}

      @retval    #META_SUCCESS If successful,
      failure status if not

      @pre       The contextHandle exists in the system.
*/
/*===========================================================================*/
META_STATUS MetaSubLicense_SetCurrentAssignment(META_CONTEXT contextHandle,
						uint32_t data_length,const uint8_t *pData);
/*===========================================================================*/
/**   @brief Gets the first index assignment in the content.
      The caller should allocate the buffer for the assignment's data (the
      pData field) and set its size (the data_length field).

      @param[in] playConHandle The metacontext handle of the active playback.
      @param[out] pAssignment The current assignment of the specified index
      handle

      @retval    #META_SUCCESS If successful,
      failure status if not

      @pre       The contextHandle exists in the system.
*/
/*===========================================================================*/
META_STATUS MetaSubLicense_GetFirstAssignment(META_CONTEXT playConHandle,
					      SUBLICENSE_ASSIGNMENT *pAssignment);
/*===========================================================================*/
/**   @brief Gets an index assignment corresponding to the current playback
      @brief position.

      The caller should allocate the buffer for the assignment's data (the
      pData field) and set its size (the data_length field).

      @param[in] playConHandle The metacontext handle of the active playback.
      @param[out] pAssignment The current assignment of the specified index
      handle
      @retval    #META_SUCCESS If successful,
      failure status if not

      @pre       The contextHandle exists in the system.
*/
/*===========================================================================*/
META_STATUS MetaSubLicense_GetCurrentAssignment(META_CONTEXT playConHandle,
						SUBLICENSE_ASSIGNMENT *pAssignment);
/*===========================================================================*/
/**   @brief Gets the index assignment that is in effect at the given packet
      @brief number.

      The caller should allocate the buffer for the assignment's data (the
      pData field) and set its size (the data_length field).

      @param[in] playConHandle The metacontext handle of the active playback.
      @param[in] position_by_packet The packet number from beginning of the
      recording from which to start searching for the new
      assignment. The packet of the assignment (if exists) will
      always be smaller or equal to this packet.
      @param[out] pAssignment The current assignment of the specified index
      handle

      @retval    #META_SUCCESS If successful,
      failure status if not

      @pre       The contextHandle exists in the system.
*/
/*===========================================================================*/
META_STATUS MetaSubLicense_GetAssignmentByPacket(META_CONTEXT playConHandle,
						 XI64 position_by_packet,
						 SUBLICENSE_ASSIGNMENT *pAssignment);

/*===========================================================================*/
/**   @brief Gets the index assignments that are in effect at or after
      @brief the given packet number.

      the position_by_time at pAssignment_array sets only if bRetrive_assignments_time is true.
      If the time is not needed bRetrive_assignments_time should be set to false, since
      converting the packet number of the assignments to data, may cause more disk access,
      and affect the performance.
      The caller should allocate the buffer for the assignment's data (the
      pData field) and set its size (the data_length field).

      @param[in] playConHandle The metacontext handle of the active playback.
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
      @param[out] pReturned_assignments_count The actual returned number of
      assignments, or 0 if no assignments were found

      @retval    #META_SUCCESS If successful,
      failure status if not

      @pre       The contextHandle exists in the system.
*/
/*===========================================================================*/
META_STATUS MetaSubLicense_GetNextAssigFromPktOptTime(META_CONTEXT	playConHandle,
						      XI64		position_by_packet,
						      uint16_t		requested_assignments_count,
						      XBOOL		bRetrive_assignments_time,
						      SUBLICENSE_ASSIGNMENT	*pAssignment_array,
						      uint16_t		*pReturned_assignments_count);

/*===========================================================================*/
/**   @brief Gets the index assignments after the the assignment that is effect at the given packet number.
      the position_by_time at pAssignment_array sets only if bRetrive_assignments_time is true.
      If the time is not needed bRetrive_assignments_time should be set to false, since
      converting the packet number of the assignments to data, may cause more disk access,
      and affect the performance.
      The caller should allocate the buffer for the assignment's data (the
      pData field) and set its size (the data_length field).

      @param[in] playConHandle The metacontext handle of the active playback.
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
      @param[out] pReturned_assignments_count The actual returned number of
      assignments, or 0 if no assignments were found

      @retval    #META_SUCCESS If successful,
      failure status if not

      @pre       The contextHandle exists in the system.
*/
/*===========================================================================*/
META_STATUS MetaSubLicense_GetNextAssigAfterPktOptTime(META_CONTEXT     playConHandle,
						       XI64		position_by_packet,
						       uint16_t		requested_assignments_count,
						       XBOOL		bRetrive_assignments_time,
						       SUBLICENSE_ASSIGNMENT	*pAssignment_array,
						       uint16_t		*pReturned_assignments_count);

/*===========================================================================*/
/**   @brief Gets the index assignments that are in effect at or before
      @brief the given packet number.

      the position_by_time at pAssignment_array sets only if bRetrive_assignments_time is true.
      If the time is not needed bRetrive_assignments_time should be set to false, since
      converting the packet number of the assignments to data, may cause more disk access,
      and affect the performance.
      The caller should allocate the buffer for the assignment's data (the
      pData field) and set its size (the data_length field).

      @param[in] playConHandle The metacontext handle of the active playback.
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
      @param[out] pReturned_assignments_count The actual returned number of
      assignments, or 0 if no assignments were found

      @retval    #META_SUCCESS If successful,
      failure status if not

      @pre       The contextHandle exists in the system.
*/
/*===========================================================================*/
META_STATUS MetaSubLicense_GetPrevAssigFromPktOptTime(META_CONTEXT      playConHandle,
						      XI64		position_by_packet,
						      uint16_t		requested_assignments_count,
						      XBOOL		bRetrive_assignments_time,
						      SUBLICENSE_ASSIGNMENT	*pAssignment_array,
						      uint16_t		*pReturned_assignments_count);

/*===========================================================================*/
/**   @brief Gets the index assignments that are in effect before the given packet number.
      the position_by_time at pAssignment_array sets only if bRetrive_assignments_time is true.
      If the time is not needed bRetrive_assignments_time should be set to false, since
      converting the packet number of the assignments to data, may cause more disk access,
      and affect the performance.
      The caller should allocate the buffer for the assignment's data (the
      pData field) and set its size (the data_length field).

      @param[in] playConHandle The metacontext handle of the active playback.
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
      number will be the last in the array.aaaa
      @param[out] pReturned_assignments_count The actual returned number of
      assignments, or 0 if no assignments were found

      @retval    #META_SUCCESS If successful,
      failure status if not

      @pre       The contextHandle exists in the system.
*/
/*===========================================================================*/
META_STATUS MetaSubLicense_GetPrevAssigBeforePktOptTime(META_CONTEXT	playConHandle,
							XI64		position_by_packet,
							uint16_t	requested_assignments_count,
							XBOOL		bRetrive_assignments_time,
							SUBLICENSE_ASSIGNMENT	*pAssignment_array,
							uint16_t	*pReturned_assignments_count);
/*===========================================================================*/
/**   @brief Registers a listener for the client to be notified during
      @brief playback when a new assignment for the index has been stored.

      In case of playback of active record, this notification will be called on the playback
      in order to notify that new assignment was stored at the record.
      the notification will be called only if the new assignment that was stored is in the
      boundaries of the playback.

      @param[in] playConHandle The metacontext handle of the active playback.
      @param[in] assign_listener The listener to be called when a new assignment
      for the index has become current
      @param[in] cookie The cookie that will be sent with the listener

      @retval    #META_SUCCESS If successful,
      failure status if not

      @pre       The contextHandle exists in the system.
*/
/*===========================================================================*/
META_STATUS MetaSubLicense_RegisterNewAssignmentStoredListener(META_CONTEXT playConHandle,
							       SUBLICENSE_ASSIGNMENT_LISTENER assign_listener,
							       SUBLICENSE_USER_COOKIE cookie);
/*===========================================================================*/
/**   @brief Un-Registers a listener for the client to be notified during
      @brief playback when a new assignment for the index has been stored.

      @param[in] playConHandle The metacontext handle of the active playback.

      @retval    #META_SUCCESS If successful,
      failure status if not
      @pre A listener was already registered for the given index handle

*/
/*===========================================================================*/
META_STATUS MetaSubLicense_UnRegisterNewAssignmentStoredListener(META_CONTEXT playConHandle);

#endif  /* _INC_META_SUBLICENSE_INDEX */
