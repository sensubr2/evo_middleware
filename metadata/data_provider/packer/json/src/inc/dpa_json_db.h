/*****************************************************************************
*  Copyright(c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :
*  File Name           : dpa_json_db.h
*  Author              : muralim
*
*  Description         :
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef DPA_JSON_DB_H_
#define DPA_JSON_DB_H_

#include "db_client_api.h"

SYSTEM_STATUS DPA_JSON_DB_Init(void);
SYSTEM_STATUS DPA_JSON_DB_Term( void );

SYSTEM_STATUS DPA_JSON_RegisterWithEMD(void);
SYSTEM_STATUS DPA_JSON_DeRegisterWithEMD(void);

/* ENABLE_RCE_SUPPORT*/
sqlite3 * DPA_JSON_DB_GetBookmarkDBHandle( void );
/* ENABLE_RCE_SUPPORT*/

DBC_CLIENT_HANDLE DPA_JSON_GetDBClientHandle(void);

#endif /* !DPA_JSON_DB_H_ */

