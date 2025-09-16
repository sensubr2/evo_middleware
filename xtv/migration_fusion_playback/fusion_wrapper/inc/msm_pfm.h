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

#ifndef MSM_PFM_H_
#define MSM_PFM_H_

#include "system_common.h"
#include "systemlocator.h"
#include "xtvtypes.h"


/** @brief garbage collection session data
*/
typedef struct _PFM_GC_SESSION_INFO
{

 const XCHAR    *p_file_name; /*!< full path to the file; including .str extension in the file name. */
 const XCHAR    *p_dir_path;
 XBOOL			pfrgc;        /*!< True if GC request is part of GC recovery process after power failure. */

}PFM_GC_SESSION_INFO; 

/** @brief garbage collection request data
*/
typedef struct _PFM_GCR_INFO
{
 
 XI64			curOffset ;
 XI64			curNumbytes ;
 XI64			totalOffset ;
 XI64			totalNumbytes;
 
}PFM_GCR_INFO; 

/** @brief truncation result
*/

#define E_PFM_TRUNCATION_FULL     0U /*!< files have to be deleted, files were not cut. */
#define E_PFM_TRUNCATION_PARTIAL  1U/*!< files were  partually truncated.  */

typedef uint32_t PFM_TRUNCATION_RESULT;

/**   GC sequence on a shrec:
		1. Open GC session for the shrec.
		2. Perform all GC requests related to the shrec 
		3. Close the GC session.
		
		Note: 
		1. Only one GC session can be opened at a time !!
		2. It is assumed that only MFS uses this functionality and it will take care of serializing the GCs 
		   (i.e. there is no protection for multiple accesses from different threads)
*/

/**   @brief Opens Garbage Collection Session For a Shrec
        Note that in case of error, PFM_GarbageCollect() and PFM_CloseGCSession() still can be called.
      
	  @param[in] pGC_session_info - Locator of the shrec

	  @return #MSM_STATUS_OK on success,
        @return #MSM_STATUS_NOT_OK in case of error
	  @return other error status when another error occurs.
 */
SYSTEM_STATUS  PFM_OpenGCSession (const PFM_GC_SESSION_INFO *pGC_session_info); 

/**   @brief Closes Garbage Collection Session
      
	  @param[in] None

	  @return #MSM_STATUS_OK on success,
        @return #MSM_STATUS_NOT_OK in case of error
	  @return other error status when another error occurs.
 */
SYSTEM_STATUS  PFM_CloseGCSession (void); 
 
/**   @brief Performs Garbage Collection
       GC is performed on the shrec which a GC session was opened for with PFM_OpenGCSession().
      
	  @param[in] pGC_info - data required to perform the GC

	  @return #MSM_STATUS_OK on success,
        @return #MSM_STATUS_NOT_OK in case of error
	  @return other error status when another error occurs.
 */
SYSTEM_STATUS PFM_GarbageCollect(const PFM_GCR_INFO *pGC_info);

/**   @brief Truncates shrec to prepare it for append
      
	  @param[in] shrec_locator - Locator of shrec to be truncated
	  @param[in/out] truncate_pos - the truncation point in bytes
	  
	  @return #MSM_STATUS_OK on success,
        @return #MSM_STATUS_NOT_OK in case of error
	  @return other error status when another error occurs.
 */
SYSTEM_STATUS PFM_Shrec_Truncate(SYSTEMLOCATOR_Handle shrec_locator, XI64 * truncate_pos);

/**   @brief Repairs the irregular files after reboot
      
	  @param[in] shrec_locator - Locator of shrec to be truncated
	  @param[in] pSafetyFactorTime - the safety factor time in milliseconds
	  @param[in] pEndBytes - the pfile end in bytes
  	  @param[out] pTrunc_result - the truncate result which is fully or partually truncated
	  
	  @return #MSM_STATUS_OK on success,
        @return #MSM_STATUS_NOT_OK in case of error
	  @return other error status when another error occurs.
 */
SYSTEM_STATUS PFM_RebootCleanup( SYSTEMLOCATOR_Handle  shrec_locator, XI64 const*pSafetyFactorTime, XI64 const*pEndBytes, XUCHAR *pTrunc_result);

#endif
