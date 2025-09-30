/*****************************************************************************
*  Copyright(c) 2018  : Cisco Video Technologies Pvt :Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DBS
*  Task/Module Name    :  RF4CE/SWUpgrade
*  File Name           :  SWUpgradeFileParams.cpp
*  Author              :  apradiph
*
*  Description         :  Handles File related Upgrade Parameter configuration - Get set interfaces
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include <cstring>
#include <stdio.h>
#include <stdint.h>
#include <iostream>
#include <string>
#include <vector>

/*Module includes */
#include "rf4ceapp_common.h"
#include "SWUpgradeFileParams.hpp"
#include "rf4ceapp_utils.h"


SWUpgradeFileParams :: SWUpgradeFileParams()
{
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));

    this->sourceType = SWUPGRADE_SOURCE_TYPE_FILE;

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
}

SWUpgradeFileParams :: ~SWUpgradeFileParams()
{
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
}

/***********************************************************************************************
 * Function: SetSWUpgradeParams
 **********************************************************************************************/
/*!
 *
 * \brief      This API is to set the file specific upgrade params of the device
 *
 * \param[in]   upgradeSrc            -  Upgrade source parameter

 * \param[out]  None
 *
 *
 * \return      None
 ***********************************************************************************************/
 RF4CE_STATUS SWUpgradeFileParams :: SetUpgradeParams(const std::vector< uint8_t >& upgradeSrc)
 {
    RF4CE_STATUS status = RF4CEAPP_STATUS_FAILED;
    char filepath[MAX_FILE_PATH_STRING_LEN] = {0};
    char absFilePath[MAX_ABS_FILE_PATH_STRING_LEN] = {0};
    RF4CEAPP_STATUS fileStat = RF4CEAPP_STATUS_FAILED;
    int len=0, i=0, upgradeSrcLen=0;

    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));

    upgradeSrcLen = upgradeSrc.size();
    if((upgradeSrcLen <= MAX_FILE_PATH_STRING_LEN) && (upgradeSrcLen > 0))
    {
        strncpy(filepath,(const char*)&upgradeSrc[0],upgradeSrcLen);
        fileStat = RF4CEAPPUtil_GetOtaFilename(filepath,absFilePath);

        if(fileStat == RF4CEAPP_STATUS_SUCCESS)
        {
            len = strlen((const char *)filepath);
            for(i=0; i<len; i++)
                this->metaData.push_back(filepath[i]);
            len = strlen((const char *)absFilePath);
            if( (len > 0) && (len < MAX_ABS_FILE_PATH_STRING_LEN))
            {
                for(i=0; i<(len+1); i++)
                    this->metaData.push_back(absFilePath[i]);
                status = RF4CEAPP_STATUS_SUCCESS;
            }
        }
    }

    RF4CEAPP_PROC_DBG(("status = %X", status));
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
    return status;
 }

 /***********************************************************************************************
 * Function: GetUpgradeParams
 **********************************************************************************************/
 /*!
 *
 * \brief       This API is to get the file related SWUpgrade params
 *
 * \param[in]   None


 * \param[out]  None
 *
 *
 * \return      void * - file path string
 ***********************************************************************************************/
 void * SWUpgradeFileParams :: GetUpgradeParams()
 {
    static char filePath[MAX_FILE_PATH_STRING_LEN] = {0};
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Entry"));

    if(this->metaData.size() < MAX_FILE_PATH_STRING_LEN)
    {
        std::copy(this->metaData.begin(), this->metaData.end(), filePath);
    }

    RF4CEAPP_PROC_DBG(("filePath = %s", filePath));
    RF4CEAPP_PROC_ENTRY_EXIT_DBG(("Exit"));
    return filePath;
 }

 /***********************************************************************************************
  * Function: GetUpgradeSourceType
  **********************************************************************************************/
 /*!
  *
  * \brief       This API is to get  the upgrade source type
  *
  * \param[in]   None


  * \param[out]  None
  *
  *
  * \return      sourceType - refer enum SWUPGRADE_SOURCE_TYPE
  ***********************************************************************************************/
 SWUPGRADE_SOURCE_TYPE SWUpgradeFileParams::GetUpgradeSourceType()
 {
    return this->sourceType;
 }

