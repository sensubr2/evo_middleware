#ifndef MSM_INDEXER_STUB
#define MSM_INDEXER_STUB

/* NOTE: Conditions in which this file has to define "xint64_t": 
   1. #include "nds/xstd.h" Doesn't work for older evolution targets as this file is not present in the build tree. So we don't   want to depend upon this file being present in the build-tree and we define this type ourselves. Example target: enppb6 and enpbb7. 
   2. We can't always define xint64_t because some external headers may have already included nds/xstd.h and we get re-definition error. 
   3. In enpbb5 buildtree, the xstd.h file defines __nds_xstd_h__   
   4. In biphb1 and aophysb1, the xstd.h file defines __NDS_OSI_XSTD_H__. The below condition check is for all of these:
*/

#if !defined ( __nds_xstd_h__) && !defined ( __NDS_OSI_XSTD_H__ )
typedef int64_t xint64_t;
typedef uint64_t xuint64_t;
#endif 

#define MSM_INDEXER_MAX_NAME_SIZE 256U
typedef void * MSM_INDEXER_HANDLE;

/* NOTE: The following definitions are COPIED from msm_indexer.h. 
These definitions are needed so that clients of this API can be compiled in all builds, even when there's no MSM_INDEXER module available ( as in evolution). */

/** @brief MSM_INDEXER_USER_COOKIE User Context parameter (aka user cookie) */
typedef uint32_t MSM_INDEXER_USER_COOKIE;

/** @brief An index assignment */
typedef struct MSM_INDEXER_ASSIGNMENT_TAG
{
  uint32_t data_length;    /*!< @brief The length of the data in bytes */
  uint8_t   *pData;    /*!< @brief Pointer to the data {SIZEPARAM(data_length) SIZECONST(UNDEFINED)} */
  xint64_t position_by_time;   /*!< @brief The position (in milliseconds) from the beginning of the recording */
  xint64_t position_by_packet; /*!< @brief The position (in packet number) from the beginning of the recording */
} MSM_INDEXER_ASSIGNMENT;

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
typedef void (*MSM_INDEXER_ASSIGNMENT_LISTENER) (MSM_INDEXER_HANDLE index_handle,
						 MSM_INDEXER_ASSIGNMENT assignment,
						 MSM_INDEXER_USER_COOKIE cookie);

#endif /* MSM_INDEXER_STUB */
