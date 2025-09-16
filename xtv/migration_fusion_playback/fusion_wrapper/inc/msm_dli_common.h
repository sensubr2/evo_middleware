/*
Copyright (c) NDS Limited 2013

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef MSM_DLI_COMMON_H
#define MSM_DLI_COMMON_H

/******************************************************************************\
\Include files
\******************************************************************************/
#include "msm_common.h"

/** @brief MSM_DLI_STATUS different values */
enum MSM_DLI_STAT_VAL
{
	MSM_DLI_STAT_VAL_OK = 0,						
	MSM_DLI_STAT_VAL_ERROR,
	MSM_DLI_STAT_VAL_DATA_NOT_READY,
	MSM_DLI_STAT_VAL_NOT_SUPPORTED,
	MSM_DLI_STAT_VAL_NOT_FOUND,
	MSM_DLI_STAT_VAL_LAST

};

/* @brief return status for MSM_DLI */
#define MSM_DLI_STATUS_OK						(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_DLI_IF_ID,		SEVERITY_NONE,		MSM_DLI_STAT_VAL_OK))						/*!< @brief Success status */
#define MSM_DLI_STATUS_ERROR					(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_DLI_IF_ID,		SEVERITY_SEVERE,	MSM_DLI_STAT_VAL_ERROR))					/*!< @brief general error status */
#define MSM_DLI_STATUS_DATA_NOT_READY			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_DLI_IF_ID,		SEVERITY_SEVERE,	MSM_DLI_STAT_VAL_DATA_NOT_READY))		/*!< @brief data not ready yet */
#define MSM_DLI_STATUS_NOT_SUPPORTED 			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_DLI_IF_ID,		SEVERITY_SEVERE,	MSM_DLI_STAT_VAL_NOT_SUPPORTED)) /*!< @brief Functionality not supported */
#define MSM_DLI_STATUS_NOT_FOUND	 			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_DLI_IF_ID,		SEVERITY_SEVERE,	MSM_DLI_STAT_VAL_NOT_FOUND)) /*!< @brief Functionality not found */

#endif
