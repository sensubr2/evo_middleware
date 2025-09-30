
/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : Service
*  File Name            : blocked_query.h
*  Author               : Devendhiran S
*  Originated           : 05-May-2015
*
*  Description          : Interfaces to the EMD Module to provide
*                           Blocked Service interfaces.
*
******************************************************************************/
#ifndef _BLOCKED_QUERY_H_
#define _BLOCKED_QUERY_H_

STATUS BLOCKEDQUERY_GetBlockedServiceList(_out_ LONG *channel_list,
            _in_ USHORT filter, _in_ USHORT size);

STATUS BLOCKEDQUERY_SetBlockedServiceList(_in_ LONG *channel_list,
            _in_ USHORT size);

STATUS BLOCKEDQUERY_GetBlockedListSize(_out_ USHORT *size);

STATUS BLOCKEDQUERY_RemoveAllBlockedChannels(void);

STATUS BLOCKEDQUERY_RemoveBlockedChannelAtIndex(_in_ USHORT blocked_index);

STATUS BLOCKEDQUERY_IsBlocked(_in_ USHORT pseudo_ch, _out_ BOOLEAN *is_blocked);

STATUS BLOCKEDQUERY_RefreshBlockedOnBatUpdate(void);

STATUS BLOCKEDQUERY_RefreshBlockedOnFtaUpdate(void);

STATUS BLOCKEDQUERY_RefreshListBeforeFTAUpdate(_in_ UBYTE list_id, _out_ NVRAM_BLOCKED_CHANNEL *list, _out_ BOOLEAN *is_refreshed);

STATUS BLOCKEDQUERY_RebuildONSBlockedListForNVRAM(_in_ NVRAM_BLOCKED_CHANNEL *nvram_blocked_list,
    _in_ NVRAM_BLOCKED_CHANNEL *mod_blocked_list, _in_ USHORT old_pcn, _in_ USHORT new_pcn, _out_ BOOLEAN *is_rebuilt);
#endif /* _BLOCKED_QUERY_H_ */

