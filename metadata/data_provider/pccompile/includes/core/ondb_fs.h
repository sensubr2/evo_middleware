/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : Other Network DB
*  File Name         : ondb_fs.h
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This containes the decalarations of the functions related to
*                      other networks with the file systems required.
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#define ON_SERVICE_COMP_DATABASE_NAME           ((UBYTE *)"on_serv.dbc")
#define ON_SERVICE_COMP_BFS_DATABASE_NAME       "d:on_serv.dbc"
#define ON_SERVICE_DECOMP_BFS_DATABASE_NAME     "d:on_serv.db"

void InitializeONDB(void);

STATUS ONDB_StoreInFlash(void);

