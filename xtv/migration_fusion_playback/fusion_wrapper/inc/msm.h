/*
Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef MSM_H_
#define MSM_H_


#include "system_common.h"
#include "sysinit_common.h"
#include "sysinit_api.h"
#include "msm_common.h"


/**
@if STANDALONE_ICD
@mainpage MSM_API ICD Main Page
- @ref MSM_API
@endif
*/


/**
 * @defgroup MSM_API  MSM_API : Media Streaming Management component interface
 * @addtogroup MSM_API
 * @{
 * The Media Streaming Management component is responsible for streaming media
 * to, from, and within the STB. In general, it handles the streaming aspects 
 * of the record and playback processes, including trick modes and network 
 * streaming (IP). For clarification, MSM deals with the low level streaming 
 * of the streams and not with the SI events. 
 * The streaming includes segmentation, synchronization and CA synchronization.
 * 
 *
 *  @defgroup MSM_DEVICEMAN MSM_DEVICEMAN : Media Streaming Connection Control Interface
 *  @defgroup MSM_INDEXER MSM_INDEXER : Media Streaming Indexer Interface
 *  @defgroup MSM_MFS MSM_MFS : Media Streaming File System Interface
 *  @defgroup MSM_RANGE MSM_RANGE : Media Streaming Range Interface
 *  @defgroup MSM_QUERY MSM_QUERY : Media Streaming Query Interface
 *  @defgroup MSM_RASP MSM_RASP : Media Streaming RASP Interface
 *  @defgroup MSM_SP MSM_SP : Media Streaming Set Speed Position Interface
 *  @defgroup MSM_REC MSM_REC: Media Streaming Interface for storing data which is not received as a regular recording. 
 *  @defgroup MSM_SERVICES MSM_SERVICES: Media Streaming Interface for converting data which is not received as a regular recording to the regular format.
  *  @defgroup MSM_IMPORT MSM_IMPORT: Media Streaming Interface for importing NFF files
 *  @ingroup MPM_API
 * @}
 * @ingroup MediaServices
 *
 */


/** @cond PRIVATE_API */

/**
 * @addtogroup MSM_API
 * @{
 *
 * @brief These are the methods on the MSM component and not realised by an interface. They are called by SYS init.
 *
 *
*/

/**  @brief MSM Component Run Level Change call back
  *  @param[in] newstate The run level state that MSM should change to
  *  @param[in] handle An identifier unique to the component being addressed by sysinit
  *  @return returns SYSINIT_STATUS_OK, SYSINIT_STATUS_NOT_OK or 	SYSINIT_STATUS_IPC_PROBLEM
  *  @see SYSINIT::SYSINIT_RequestRunLevelChange
  *  @see SYSINIT::SYSINIT_ComponentRunLevelStruct
  *  @see SYSINIT::SYSINIT_StartComponents
  *
  *  Request the MSM component to enter the specified run level.
  */
SYSTEM_STATUS MSM_RunLevelRequest(SYSINIT_RunLevelRequest newstate, 
				  SYSINIT_ComponentHandle handle);



/**  @brief Returns component version string
  *  @param[out] pStaticVersionString null terminated version string
  *                                   {SIZENULL SIZECONST(COMPONENT_MAX_VERSION_STRING_LENGTH)}
  *  @return returns MSM_STATUS_OK if successful, else MSM_STATUS_NOT_OK
  *
  *  Retrieves the standard component's version string, whose length cannot
  *  exceed COMPONENT_MAX_VERSION_STRING_LENGTH
  */
SYSTEM_STATUS MSM_GetVersionString(char* pStaticVersionString);


/** @} defgroup MSM_METHODS */


/** @endcond */



#endif
