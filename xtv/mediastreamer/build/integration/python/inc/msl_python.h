/*
    Copyright (c) NDS Limited 2010
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
    * 
 */

/**
 *
 * MSL python Main  - a thread running python and calling startup.py
 *
 *
 * @author Israel Fruchter
 * @version 1.0.0 Draft A
 * @date 27/02/2011
 *
 *
 */

/******************************************************************************\
  \Include files
\******************************************************************************/
#include "system_common.h"
#include "msl_srv_python.h"

/*****************************************************************************\
Definition
\*****************************************************************************/
#define MSL_PYTHON_COMP_ID		(452)
#define MSL_PYTHON_IF_COMMON	(1)

/** @brief MSL SRV return statuses */
#define MSL_PY_STATUS_OK			  (SYSTEM_MAKE_COMPONENT_STATUS(MSL_PYTHON_COMP_ID, MSL_PYTHON_IF_COMMON, SEVERITY_NONE, 0))	/*!< @brief Success */
#define MSL_PY_STATUS_FAILED		  (SYSTEM_MAKE_COMPONENT_STATUS(MSL_PYTHON_COMP_ID, MSL_PYTHON_IF_COMMON, SEVERITY_SEVERE, 1))	/*!< @brief fail */

/*===========================================================================*/
/**  @brief Initialize the service.
*
*
*  @return MSL_PY_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS   MSL_SRV_PYTHON_Init (void);

/*===========================================================================*/
/**  @brief Terminate the service.
*  
*
*  @return MSL_PY_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS   MSL_SRV_PYTHON_Terminate (void);

/*===========================================================================*/
