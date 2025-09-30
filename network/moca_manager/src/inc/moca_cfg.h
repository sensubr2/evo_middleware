/*****************************************************************************
*  Copyright (c) 2017  : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : MOCA Helper
*  File Name         : moca_cfg.h
*  Author            : Kishan Godugu
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _MOCA_CFG_H
#define _MOCA_CFG_H


/*******************************************************************************
 *  Function Name : MOCAReadConfigValues
 *  Description   : This function reads moca configuration and moca task parameters from moca.cfg.
 *  Parameters    :moca_config:global strcture to hold MOCA configuration
 *  Returns       :MOCA_STATUS_OK: If  moca.cfg read is success
                   MOCA_STATUS_NOT_OK:If  moca.cfg read is failed or file does not exist
 ******************************************************************************/
MOCA_STATUS MOCA_ReadConfigValues(void);
MOCA_STATUS MOCA_GetMocaConfig(MOCA_CONFIGURATION *moca_config);
MOCA_STATUS MOCA_SetMocaConfig(MOCA_CONFIGURATION *moca_config);
MOCA_STATUS MOCA_GetMocaThreadParams(MOCA_THREAD_PARAMS *moca_thread_params);
MOCA_STATUS MOCA_CopyEPGConfig2MOCAConfig(MOCA_CONFIG_PARAMS *moca_config);
void        MOCA_NotifyUpdateMOCAParams(uint32_t currentFrequency);
void        MOCA_NotifyUpdateMOCAConfigParams(uint32_t currentFrequency);
MOCA_STATUS MOCA_ValidateConfigParams(MOCA_CONFIG_PARAMS *moca_config);
MOCA_STATUS MOCA_GetMocaDefaultConfig(MOCA_CONFIG_PARAMS *moca_default_config);
BOOLEAN     MOCA_IsValidChannelFrequency(uint32_t channelFrequency);


#endif /* !_MOCA_CFG_H */

