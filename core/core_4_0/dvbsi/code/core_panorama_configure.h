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
*  Task/Module Name  : Panorama
*  File Name         : core_panorama_configure.h
*  Author            : Avinash Monoppa
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#define CORE_MAX_PAN_SERVER_INFO_LEN  (256) /*Maximum length of the server location */

STATUS CreateServerLocationInfo(PROV_INFO_TYPE prov_info_type,OCT_SERVER_INFORMATION_EX *oct_server_info_ex,UBYTE *url);


