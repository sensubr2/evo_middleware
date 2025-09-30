#include "db_mock_internal.h"

STATUS STORAGE_API_GetGeneralSettings(NVRAM_GENERAL_SETTINGS * nvram_data)
{
    return (OK);
}

STATUS STORAGE_API_GetBlockedChannelList(NVRAM_BLOCKED_CHANNEL * blocked_channels)
{
    return (OK);
}

STATUS STORAGE_API_PutBlockedChannelList(NVRAM_BLOCKED_CHANNEL * blk_list)
{
    return (OK);
}

STATUS STORAGE_API_GetFavoriteList(NVRAM_FAVORITE_CHANNEL * fav_channels)
{
    return (OK);
}

STATUS STORAGE_API_PutFavoriteList(NVRAM_FAVORITE_CHANNEL * fav_list)
{
    return (OK);
}

STATUS STORAGE_API_GetWishListEx(NVRAM_WISH_LIST_EX_ITEM *wish_list_item)
{
    return OK;
}


