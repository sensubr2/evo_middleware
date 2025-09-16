/*===========================================================================*/
/** @mainpage  meta_tst.h -- XTV Services (Metadata) testing include file
* 
* This file contains definitions for access to various functions for testing
* provided by the XTV Services (Metadata) component, for use within XTV Services.
*
* Copyright (C) 2009 NDS.  All rights reserved.
* 
* @author Yoav Reshef
*
* @date 21-05-09
*
*/
/*===========================================================================*/


#ifndef _INC_META_TST
#define _INC_META_TST

/*===========================================================================*/
/** @brief Get playback context handle according to directoryHandle
*
*  The function is used for test purposes.
*
*  @param[in]  directoryHandle  Directory handle
*
*  @param[out] pPlayConHandle   Playback context handle
*
*  @return META_SUCCESS if successful, failure status otherwise
*
*/
/*===========================================================================*/
META_STATUS MetaTstGetPlaybackContext(META_FILE_DIR		directoryHandle,
									  META_CONTEXT		*pPlayConHandle);

/*===========================================================================*/
/** @brief Creates MDI files for recording of the given length
* 
*   The MDI files will be created in the given directory and can ONLY be used
*   later for MetaSrvGetDuration
*  
*	 @param[in] directoryHandle		directory specification
*
*	 @param[in] duration			duration of the recording in milliseconds
*
*   @return META_SUCCESS if successful, failure status otherwise
*
*/
/*===========================================================================*/
META_STATUS MetaTstCreateRecForGetDuration (META_FILE_DIR   directoryHandle,
											META_TIME       duration);

#endif