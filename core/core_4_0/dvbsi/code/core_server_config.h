/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : nPVR
*  File Name         : core_server_config.h
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#define CORE_MAX_SERVER_URL_LEN  (512) /*Maximum length of the server location */

STATUS CreateServerRootURL(PROV_INFO_TYPE prov_info_type,OCT_SERVER_INFORMATION_EX *oct_server_info_ex,UBYTE *url);

STATUS DUPMGetProvisionInfo(PRIV_PROV_INFO_TYPE priv_prov_info_type, void * priv_prov_info);

