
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
*  File Name            : favorite_query.h
*  Author               : Devendhiran S
*  Originated           : 05-May-2015
*
*  Description          : Interfaces to the EMD Module to provide
*                           Favorite Service interfaces.
*
******************************************************************************/
#ifndef _FAVORITE_QUERY_H_
#define _FAVORITE_QUERY_H_

STATUS FAVORITEQUERY_IsFavourite(_in_ USHORT pseudo_ch, _in_ USHORT user_id,
        _out_ BOOLEAN *is_favourite);

STATUS FAVORITEQUERY_SetFavouriteServiceList(_in_ USHORT user_id,
        _in_ FAV_SERVICE *fav_service_array, _in_ USHORT length);

STATUS FAVORITEQUERY_GetFavouriteServiceList(_in_ USHORT user_id,
        _out_ FAV_SERVICE *fav_services);

STATUS FAVORITEQUERY_GetUserIdofFavCh(_in_ USHORT pseudo_ch, _out_ USHORT *user_id);

STATUS FAVORITEQUERY_GetUserListCache(_in_ SERVICE_CHANNEL_NUM ch_num,
        _out_ USHORT *user_list, _out_ USHORT *user_list_size);

STATUS FAVORITEQUERY_GetServiceListCache(_in_ USHORT user_id,
        _out_ DVB_SERVICE_LIST *srv_list, _in_ USHORT max_fav);

STATUS FAVORITEQUERY_AddServiceToFavourite(_in_ LOCATOR *loc, _in_ UBYTE user_id);

STATUS FAVORITEQUERY_GetNumOfFavCh(_in_ USHORT user_id,_in_ USHORT filter_type,
        _out_ USHORT* num_fav_ch);

STATUS FAVORITEQUERY_GetFavouriteActualChannelNumber(_in_ USHORT service_index,
        _out_ SERVICE_CHANNEL_NUM *actual_chan_num);

STATUS FAVORITEQUERY_RefreshFavouriteOnFTAUpdate(void);

STATUS FAVORITEQUERY_RefreshFavouriteOnBatUpdate(void);

STATUS FAVORITEQUERY_RemoveUser(USHORT user_id);

STATUS FAVORITEQUERY_RefreshListBeforeFTAUpdate(_in_ UBYTE list_id, _out_ NVRAM_FAVORITE_CHANNEL *favourite_list,
        _out_ BOOLEAN *is_refreshed);

STATUS FAVORITEQUERY_UpdateFavouriteIntoDB(_in_ NVRAM_FAVORITE_CHANNEL *fav_list);

STATUS FAVORITEQUERY_RebuildONSFavListForNVRAM(_in_ NVRAM_FAVORITE_CHANNEL *nvram_fav_list, _in_ NVRAM_FAVORITE_CHANNEL *mod_fav_list,
        _in_ USHORT old_pcn, _in_ USHORT new_pcn, _out_ BOOLEAN *is_rebuilt);

#endif /* _FAVORITE_QUERY_H_ */

