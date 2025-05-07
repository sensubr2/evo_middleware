/*****************************************************************************
*  Copyright (c) 2018  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  SW UPGRADE SERVICE
*  Task/Module Name    :
*  File Name           :  SWUpgradeService.hpp
*  Author              :  apradiph
*  Originated          :
*
*  Description         :  Declares the APIs common in SWUpgradeService module
*
*                      :
*
******************************************************************************/
#ifndef __SWUPGRADESERVICE__
#define __SWUPGRADESERVICE__

#define VERSION_STRING_MAX_LENGTH 30

#ifdef __cplusplus
extern "C"{
#endif

SW_UPGRADE_API_STATUS SWUpgradeServiceRFRemoteSetParams(UBYTE *device_id, USHORT dev_id_length, SW_UPGRADE_PARAMS *sw_upgrade_params);

SW_UPGRADE_API_STATUS SWUpgradeServiceRFRemoteTriggerUpgrade(UBYTE *device_id, USHORT dev_id_length);

SW_UPGRADE_API_STATUS SWUpgradeServiceGetRFRemoteSwVersion(UBYTE *device_id, USHORT dev_id_length, UBYTE *sw_version);

SW_UPGRADE_API_STATUS SWUpgradeServiceRFRemoteCheckUpgrade(UBYTE *device_id, USHORT dev_id_length,SW_UPGRADE_PARAMS *sw_upgrade_params,SW_UPGRADABILTY_INFO *upradability_info);

SW_UPGRADE_API_STATUS SWUpgradeServiceRFRemoteGetStatus(UBYTE *device_id, USHORT dev_id_length,SW_UPGRADE_STATUS_INFO *status_info);

SW_UPGRADE_API_STATUS SWUpgradeServiceRFRemoteCancelUpgrade(UBYTE *device_id, USHORT dev_id_length);

uint32_t MapRf4ceAppStatusToSwupgradeStatus(ULONG rf4ce_status);

/******************************************************************************************
 * Function: SWUpgradeServiceInit
 ******************************************************************************************/
/*!
 *
 * \brief      This API gets the dbus connection
 *             Instantiates SWUpgradeServiceProxy class
 *
 * \param[in]  None
 * \param[out] None
 *
 *
 * \return     STATUS
******************************************************************************************/
STATUS SWUpgradeServiceInit(void);

#ifdef __cplusplus
}
#endif


#endif /*__SWUPGRADESERVICE__*/
