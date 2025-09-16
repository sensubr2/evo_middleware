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

#ifndef MFS_CONTROL_H_
#define MFS_CONTROL_H_


/** @addtogroup MSM_MFS_DESCRIPTION
  * The following is the high level description of the functionality of the MSM_MFS module.
  *  @{
    The MSM_MFS_H module defines the objects:
    1. shrec object (SHared RECoring) - defines the recording to a physical media file, Metadata files, and
    the vfiles related to this recording
    2. vfiles (virtual files) - defines the virtual files on top of the MSM physical media file and the Metadata files.


    The main power of using the vfile abstraction is that it allows multiple business entities to overlap each
    other in their use of the media stream, while at the same time being totally independent.
*/
/** @}
  * End of group belonging
  */

/* ICD Rule - comp_common.h file always includes comp_common.h */
#include "msm_common.h"
#include "systemlocator.h"
#include "msm_mfs.h"


/** @addtogroup MFS_CONTROL_DATATYPES
  * The following typedefs and definitions belong to group MFS_CONTROL
  *  @{
  */


/** @}
  * End of group belonging
  */

/** @addtogroup MFS_CONTROL_INTERFACE
  * The following component interface belongs to the MFS_CONTROL group.
  *  @{
  */



/**   @brief Return the end of the content (p-file).

      @param[in] shrec_locator -  the locator of the shrec.
      @param[in] pShrec_changed - boolean which says if the the shrec has changed since it was closed.
                 XTRUE - means that the shrec changed since shrec close.
                 XFALSE - means that the shrec didn't change since shrec close.
      @param[out] pTime - the time of the end of content.
      @param[out] pOffset - the offset (in bytes) of the end of content.

      @return #MSM_MFS_STATUS_OK on success,
      @return #MSM_MFS_STATUS_INVALID_LOCATOR if the shrec locator is wrong.
      @return other error status when another error occurs.
*/
SYSTEM_STATUS  MFS_CONTROL_GetEndContent (SYSTEMLOCATOR_Handle      shrec_locator,
                                          bool                       *pShrec_changed,
                                          xint64_t                   *pTime,
                                          xint64_t                   *pOffset);


/**   @brief Gets the point where to perform the trucation.

      @param[in] shrec_locator -  the locator of the shrec.
      @param[in] time - the time of the truncation point.
      @param[in] offset - the offset (in bytes) of the truncation point.

      @return #MSM_MFS_STATUS_OK on success,
      @return #MSM_MFS_STATUS_TRUNCATION_ABORT if the truncation causes the truncation
              of the entire shrec.
      @return #MSM_MFS_STATUS_INVALID_LOCATOR if the shrec locator is wrong.
      @return other error status when another error occurs.

      @note If the truncation causes the truncation of the entire shrec, nothing will be done
            and the status MSM_MFS_STATUS_TRUNCATION_ABORT will be returned.
*/
SYSTEM_STATUS  MFS_CONTROL_SetTruncatePoint (SYSTEMLOCATOR_Handle       shrec_locator,
                                             xint64_t                   time,
                                             xint64_t                   offset);

/**   @brief Gets report from MFS_CTRL that the recording really begins (MSM is running).

      @param[in] shrec_locator -  the locator of the shrec.

      @return #MSM_MFS_STATUS_OK on success,
      @return #MSM_MFS_STATUS_INVALID_LOCATOR if the shrec locator is wrong.
      @return other error status when another error occurs.

*/
SYSTEM_STATUS  MFS_CONTROL_ShrecReportStartRecording (SYSTEMLOCATOR_Handle      shrec_locator);

/**   @brief Gets report from MFS_CTRL that the recording is finished (MSM is in free state).

      @param[in] shrec_locator -  the locator of the shrec.
      @param[in] time - the time of the pfile end.
      @param[in] offset - the offset (in bytes) of the pfile end.

      @return #MSM_MFS_STATUS_OK on success,
      @return #MSM_MFS_STATUS_INVALID_LOCATOR if the shrec locator is wrong.
      @return other error status when another error occurs.

*/
SYSTEM_STATUS  MFS_CONTROL_ShrecReportFinishRecording (SYSTEMLOCATOR_Handle         shrec_locator,
                                                      xint64_t                   time,
                                                      xint64_t                   offset);

/**   @brief Returns if the specified vfile is in append mode.

      @param[in] vfile_locator -  the locator of the vfile.
      @param[in] pIsAppend - XTRUE if the vfile is in append mode
                             XFALSE otherwise.

      @return #MSM_MFS_STATUS_OK on success,
      @return #MSM_MFS_STATUS_INVALID_LOCATOR if the vfile locator is wrong.
      @return other error status when another error occurs.

*/
SYSTEM_STATUS  MFS_CONTROL_Vfile_IsAppend (SYSTEMLOCATOR_Handle         vfile_locator,
                                           bool                         *pIsAppend);

/**   @brief Returns if the specified shrec is in append mode.

      @param[in] shrec_locator -  the locator of the shrec.

      @return #MSM_MFS_STATUS_OK on success,
      @return #MSM_MFS_STATUS_INVALID_LOCATOR if the vfile locator is wrong.
      @return other error status when another error occurs.

*/
SYSTEM_STATUS  MFS_CONTROL_Shrec_IsAppend (SYSTEMLOCATOR_Handle         shrec_locator,
                                           bool                         *pIsAppend);


/** @}
  * End of group belonging
  */
