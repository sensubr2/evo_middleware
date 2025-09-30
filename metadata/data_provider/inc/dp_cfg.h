/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :Data Provider
*  Task/Module Name    :Configuration
*  File Name           :dp_cfg.h
*  Author              :Gururaj Kheni
*  Originated          :07/05/2014
*
*  Description         :Configurations for DP Component.
*
******************************************************************************/
#ifndef __INC_DP_CFG__
#define __INC_DP_CFG__

#include "apitype.h"
#include "system_common.h"

#define DP_CONFIG_FILE              "dp_common.cfg"
#define DP_ENC_CONFIG_FILE          "enc.cfg"

/******************************************************************************
 *  Function Name : DP_CFG_InitConfigValues
 *****************************************************************************/
 /*!
 *  \brief           This function initializes the configuration
 *                   parameters of from dp_common.cfg file.
 *
 *  \param[in]       void
 *
 *  \return          Returns the status of the request as STATUS.
 *                   Possible values are
 *                   STATUS_OK - Request executed successfully.
 *                   STATUS_NOT_OK - Unknown error occurred.
 *
*****************************************************************************/
SYSTEM_STATUS DP_CFG_InitConfigValues(void);

/******************************************************************************
 *  Function Name : DP_CFG_InitEncConfigValues
 *****************************************************************************/
 /*!
 *  \brief           This function initializes the configuration
 *                   parameters of from enc.cfg file.
 *
 *  \param[in]       void
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    STATUS_OK - Request executed successfully.
 *                    STATUS_NOT_OK - Unknown error occurred.
 *
*****************************************************************************/
#ifdef ENABLE_FEATURE_ENC
SYSTEM_STATUS DP_CFG_InitEncConfigValues();
#endif

#endif /* __INC_DP_CFG__ */

