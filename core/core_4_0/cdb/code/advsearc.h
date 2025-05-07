/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Compact Database
*  Task/Module Name    : CDB
*  File Name           : advsearc.h
*  Author              :
*  Creation Date       :
*
*  Description         :
*
******************************************************************************/
#ifndef _CDB_ADV_SEARCH_H_INCLUDED
#define _CDB_ADV_SEARCH_H_INCLUDED

void CDBAdvGetSchemaMethods(CDB_SCHEMA_CLASS** methods);

STATUS CDB_ADV_StoreEvent(UBYTE event_day, CDB_EVENT_TABLE_DATA *p_event_info);

#endif  /* !_CDB_ADV_SEARCH_H_INCLUDED */


