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

#ifndef PANORAMA_AGENT_API_H
#define PANORAMA_AGENT_API_H

#include <stdint.h>
#include "panorama_agent.h" 

/** 
* @addtogroup  PANORAM_AGENT_API
*  @{
*/

/************************************************************************/
/*  Panorama failure types                                              */
/************************************************************************/

/** @brief Types of failures to be reported to panorama
*/
typedef enum PAN_API_FailureTypeTag
{
    PAN_API_FailureType_UNDEF=0,
    PAN_API_FailureType_ImageServer,       /*!< @brief image server. Associated FailureData should be NULL*/
    PAN_API_FailureType_AppStore,          /*!< @brief application store. Associated FailureData should be NULL*/
    PAN_API_FailureType_CMDC,
    PAN_API_FailureType_HEP,
    PAN_API_FailureType_LastValue 
} PAN_API_FailureType; 

/** @brief For future use to send data along with failure
*/
typedef union PAN_API_FailureDataTag
{
    uint32_t stub; /*!< @brief place holder, do not use. */
} PAN_API_FailureData; 

/** API init function - may be called multiple times managed as reference count 
    @retval PANORAMA_AGENT_STATUS_OK on success 
    @retval PANORAMA_AGENT_STATUS_FAILURE on failure
*/
SYSTEM_STATUS PAN_API_Init(void);

/** API term function. This is a clean-up function no return status is given. 
    @retval PANORAMA_AGENT_STATUS_OK on success 
    @retval PANORAMA_AGENT_STATUS_FAILURE on failure
*/
SYSTEM_STATUS PAN_API_Term(void);

/** report EPG version
    @param[in] epgVer - null terminated string
    @retval PANORAMA_AGENT_STATUS_OK on success 
    @retval PANORAMA_AGENT_STATUS_INVALID_PARAMETERS for null epgVer 
    @retval PANORAMA_AGENT_STATUS_FAILURE on other failure
*/
SYSTEM_STATUS PAN_API_ReportEpgVersion(const char *epgVer);

/** report a failure
    @param[in] failureType - the type of failure
    @param[in] pFailureData - data related to the failure, or NULL if there is no data associated with the failure
    @retval PANORAMA_AGENT_STATUS_OK on success 
    @retval PANORAMA_AGENT_STATUS_INVALID_PARAMETERS for illegal failureType 
    @retval PANORAMA_AGENT_STATUS_FAILURE on other failure
*/
SYSTEM_STATUS PAN_API_ReportFailure(PAN_API_FailureType failureType, PAN_API_FailureData * pFailureData);

/* @} */

#endif /* ifndef PANORAMA_AGENT_API_H */

