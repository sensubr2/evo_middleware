/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  VOD
*  Task/Module Name    :  Database Manager
*  File Name           :  servgrp.h
*  Author              :  Dilip Kumar
*  Originated          :  12/Apr/2010
*
*  Description         :  Contains service group discovery related function 
*                         prototypes.
*
******************************************************************************/

#ifndef SERVGRP_HEADER
#define SERVGRP_HEADER

STATUS UpdateServiceGroupServiceReference(SERVICE_REF *serv_ref);
STATUS CheckIfSerRefereciIsVODRef(SERVICE_REF *serv_ref,BOOLEAN *ret_value);
void UpdateServiceGroupID(USHORT pat_status, XCONNECTION xconn,ULONG vod_barker_ts_id);
void ServiceGroupDiscvryTuneFailed(void);

#endif /* SERVGRP_HEADER */

