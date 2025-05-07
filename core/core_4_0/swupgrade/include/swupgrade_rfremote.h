/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    CORE
*  Task/Module Name    :    SWUPGRADE
*  File Name           :    swupgrade_rfremote.h
*  Author              :    Anto Pradiph
*  Originated          :    27/04/2018 11:50:00
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   apradiph  $$Date:   apr 27 2018 11:50:00  $
*
******************************************************************************/
#ifndef __SWUPGRADE_RFREMOTE__
#define __SWUPGRADE_RFREMOTE__

SW_UPGRADE_API_STATUS SwupgradeRFRemoteSetParams(UBYTE *device_id, USHORT dev_id_length, SW_UPGRADE_PARAMS *upgrade_params);

SW_UPGRADE_API_STATUS SwupgradeRFRemoteUpgrade(UBYTE *device_id, USHORT dev_id_length);

SW_UPGRADE_API_STATUS SwupgradeRFRemoteCheckUpgrade(UBYTE *device_id, USHORT dev_id_length,
                                                    SW_UPGRADE_PARAMS *sw_upgrade_params,
                                                    SW_UPGRADABILTY_INFO *upradability_info);
SW_UPGRADE_API_STATUS SwupgradeRFRemoteGetDevSWVersion(UBYTE *device_id, USHORT dev_id_length, UBYTE * sw_version);
SW_UPGRADE_API_STATUS SwupgradeRFRemoteGetStatus(UBYTE *device_id, USHORT dev_id_length,
                                                 SW_UPGRADE_STATUS_INFO *status_info);
SW_UPGRADE_API_STATUS SwupgradeRFRemoteUpgradeCancel(UBYTE *device_id, USHORT dev_id_length);
#endif /* __SWUPGRADE_RFREMOTE__ */