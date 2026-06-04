/*******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
******************************************************************************/

/*! \file storage_api.c
*   \brief implementation for apistorage interface to cater companion device as well
*     as appengine requests for handling of nvram/flash storage related functionality
*
*  \author RavichandranR
*  \see storage_api.h
*
*/

/*******************************************************************************
*                            File Header includes
******************************************************************************/
#include <string.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"

#include "locator.h"
#include "memcfg.h"
#include "psclite_nvram.h"

#include "storage_debug.h"
#include "storage_api.h"
#include "nvram.h"
#include "nvreset.h"
#include "nvrecover.h"
#include "nvutil.h"
#include "storage_ffs.h"
#include "storage_config.h"
#include "client_cfg.h"
#include "nvmap.h"
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */


/*******************************************************************************
*                          Public Function Definitions
******************************************************************************/
STATUS  STORAGE_API_GetVersionInfo(_out_ NVRAM_HEADER_INFO *prev_nv_hdr,
                                     _out_ NVRAM_HEADER_INFO *current_nv_hdr)
{
    STATUS status = ERROR;

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_VERSION current_nvram_version;
#endif

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,INS_FILE_LINE,
        " STORAGE_API_GetVersionInfo", "Entry"));

    if (!prev_nv_hdr || !current_nv_hdr)
        return ILLEGAL_PARAMETER;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    status = NVRAM_GetNvHeaderInfo(current_nv_hdr);
    /*TODO: Please fill proper data */
    *prev_nv_hdr= *current_nv_hdr;
#else
    status = NVRAM_GetVersion(&current_nvram_version);

    current_nv_hdr->format_version = current_nvram_version.format_version;
    current_nv_hdr->update_version = current_nvram_version.update_version;
#endif

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_GetVersionInfo","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_GetVersionInfo", "Exit"));

    return status;
}

STATUS  STORAGE_API_ResetSettings(_in_ NVRAM_RESET_SETTINGS *reset_item_list)
{
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT itemCount = 0;
    ULONG item_id = 0;
#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_ResetSettings", "Entry"));

    if (!reset_item_list)
    {
        return ILLEGAL_PARAMETER;
    }

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    for (itemCount = 0; itemCount < E_NV_MAX_ITEM; itemCount++)
    {
        item_id = reset_item_list[itemCount].reset_item_id;
        reset_item_list[itemCount].reset_item_id = NvUtil_GetTLVItemIdFromNonTLVItemId(item_id);
    }
#endif

    NvReset_ResetSettings(reset_item_list);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_ResetSettings", "Exit"));

    return OK;
}

STATUS  STORAGE_API_GetResetItemList(_out_ APPLICATION_NV_RESET_LIST** nv_reset_item_list )
{
    STATUS status = OK;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetResetItemList", "Entry"));

    if (!nv_reset_item_list)
    {
        return ILLEGAL_PARAMETER;
    }
    *nv_reset_item_list = NvReset_GetResetItemList();

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_GetResetItemList","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_GetResetItemList", "Exit"));

    return status;
}


STATUS  STORAGE_API_GetDisasterRecoveryItemList(_out_ LONG* recovery_item ,_in_ USHORT length)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetDisasterRecoveryItemList", "Entry"));

    if (!recovery_item)
    {
        return ILLEGAL_PARAMETER;
    }
    status =  NvRecover_GetDisasterRecoveryItemList(recovery_item, length);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_GetDisasterRecoveryItemList","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_GetDisasterRecoveryItemList", "Exit"));

    return status;
}


STATUS STORAGE_API_GetEEDIDConfig(_out_  STORAGE_EDID_CONFIG *edid_settings)
{
    STATUS status = ERROR;

    NVRAM_EDID_CONFIG nv_edid_cfg = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetEEDIDConfig", "Entry"));
#ifdef FEATURE_HDSUPPORT
    if (NULL == edid_settings)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetEDIDConfig(&nv_edid_cfg);

    edid_settings->mode = nv_edid_cfg.mode;

#endif
    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_GetEEDIDConfig","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_GetEEDIDConfig", "Exit"));

    return status;
}



STATUS  STORAGE_API_PutEEDIDConfig(_in_ STORAGE_EDID_CONFIG *edid_settings)
{
    STATUS status = ERROR;
    NVRAM_EDID_CONFIG nv_edid_cfg;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutEEDIDConfig", "Entry"));
#ifdef FEATURE_HDSUPPORT
    if (NULL == edid_settings)
    {
        return ILLEGAL_PARAMETER;
    }
    nv_edid_cfg.mode =  edid_settings->mode;


    status = NVRAM_PutEDIDConfig(&nv_edid_cfg);
#endif
    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_PutEEDIDConfig","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_PutEEDIDConfig", "Exit"));

    return status;
}


STATUS  STORAGE_API_GetGeneralSettings(_out_ NVRAM_GENERAL_SETTINGS* general_settings)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetGeneralSettings", "Entry"));

    if (!general_settings)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetGeneralSettings(general_settings);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_GetGeneralSettings","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_GetGeneralSettings", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutGeneralSettings(_in_ NVRAM_GENERAL_SETTINGS* general_settings)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutGeneralSettings", "Entry"));

    if (!general_settings)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutGeneralSettings(general_settings);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_PutGeneralSettings","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_PutGeneralSettings", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetGeneralSettingsEx(_out_ NVRAM_GENERAL_SETTINGS_EX *general_settings)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetGeneralSettingsEx", "Entry"));

    if (!general_settings)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetGeneralSettingsEx(general_settings);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_GetGeneralSettingsEx","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_GetGeneralSettingsEx", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutGeneralSettingsEx(_in_ NVRAM_GENERAL_SETTINGS_EX *general_settings)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutGeneralSettingsEx", "Entry"));

    if (!general_settings)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutGeneralSettingsEx(general_settings);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_PutGeneralSettingsEx","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_PutGeneralSettingsEx", "Exit"));

    return status;
}

STATUS  STORAGE_API_UpdateGeneralSettingsExSyncFlag(USHORT mask, BOOLEAN reset)
{
    STATUS status = OK;
    NVRAM_GENERAL_SETTINGS_EX general_settings = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_UpdateGeneralSettingsExSyncFlag", "Entry"));

    if(OK != (status = NVRAM_GetGeneralSettingsEx(&general_settings)))
    {
        STORAGE_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,\
            " STORAGE_API_UpdateGeneralSettingsExSyncFlag", "NVRAM_GetGeneralSettingsEx failed"));
    }
    else
    {
        STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            " STORAGE_API_UpdateGeneralSettingsExSyncFlag","cloud_sync_flag  0x%x", general_settings.cloud_sync_flag));
        if(reset)
        {
            general_settings.cloud_sync_flag = general_settings.cloud_sync_flag ^ mask;
        }
        else
        {
            general_settings.cloud_sync_flag = general_settings.cloud_sync_flag | mask;
        }

        STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            " STORAGE_API_UpdateGeneralSettingsExSyncFlag","attempting to update cloud_sync_flag  to 0x%x", general_settings.cloud_sync_flag));
        if(OK != (status = NVRAM_PutGeneralSettingsEx(&general_settings)))
        {
            STORAGE_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,\
                " STORAGE_API_UpdateGeneralSettingsExSyncFlag", "NVRAM_PutGeneralSettingsEx failed"));
        }
    }

    return status;
}

STATUS  STORAGE_API_UpdateGeneralSettingsExGeneralPurposeFlag(USHORT mask, BOOLEAN reset)
{
    STATUS status = OK;
    NVRAM_GENERAL_SETTINGS_EX general_settings = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_UpdateGeneralSettingsExGeneralPurposeFlag", "Entry"));

    if(OK != (status = NVRAM_GetGeneralSettingsEx(&general_settings)))
    {
        STORAGE_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,\
            " STORAGE_API_UpdateGeneralSettingsExGeneralPurposeFlag", "NVRAM_GetGeneralSettingsEx failed"));
    }
    else
    {
        STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            " STORAGE_API_UpdateGeneralSettingsExGeneralPurposeFlag","gen_purpose_flags  0x%x", general_settings.gen_purpose_flags));
        if(reset)
        {
            general_settings.gen_purpose_flags = general_settings.gen_purpose_flags ^ mask;
        }
        else
        {
            general_settings.gen_purpose_flags = general_settings.gen_purpose_flags | mask;
        }

        STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            " STORAGE_API_UpdateGeneralSettingsExGeneralPurposeFlag","attempting to update gen_purpose_flags  to 0x%x", general_settings.gen_purpose_flags));
        if(OK != (status = NVRAM_PutGeneralSettingsEx(&general_settings)))
        {
            STORAGE_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,\
                " STORAGE_API_UpdateGeneralSettingsExGeneralPurposeFlag", "NVRAM_PutGeneralSettingsEx failed"));
        }
    }

    return status;
}

STATUS  STORAGE_API_GetHDSettings(_out_ NVRAM_HD_SETTINGS *nvram_hd_settings)
{
    STATUS status = ERROR;

#if FEATURE_HDSUPPORT
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetHDSettings", "Entry"));

    if (!nvram_hd_settings)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetHDSettings(nvram_hd_settings);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_GetHDSettings","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_GetHDSettings", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif /* FEATURE_HDSUPPORT */
    return status;

}

STATUS  STORAGE_API_PutHDSettings(_in_ NVRAM_HD_SETTINGS *nvram_hd_settings)
{
    STATUS status = ERROR;

#ifdef FEATURE_HDSUPPORT

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutHDSettings", "Entry"));

    if (!nvram_hd_settings)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutHDSettings(nvram_hd_settings);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_PutHDSettings","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_PutHDSettings", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif /* FEATURE_HDSUPPORT */

    return status;
}

STATUS  STORAGE_API_GetActiveUser(_out_ NVRAM_ACTIVE_USER* activeUser)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetActiveUser", "Entry"));

    if (!activeUser)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetActiveUser(activeUser);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_GetActiveUser","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_GetActiveUser", "Exit"));

    return status;
}


STATUS  STORAGE_API_PutActiveUser(_in_ NVRAM_ACTIVE_USER* activeUser)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutActiveUser", "Entry"));

    if (!activeUser)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutActiveUser(activeUser);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_PutActiveUser","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_PutActiveUser", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetXtvGeneralSettings(_out_ NVRAM_XTV_GENERAL_SETTINGS* xtv_settings)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetXtvGeneralSettings", "Entry"));

    if (!xtv_settings)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetXtvGeneralSettings(xtv_settings);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_GetXtvGeneralSettings","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_GetXtvGeneralSettings", "Exit"));

    return status;

}

STATUS  STORAGE_API_PutXtvGeneralSettings(_in_ NVRAM_XTV_GENERAL_SETTINGS* xtv_settings)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutXtvGeneralSettings", "Entry"));

    if (!xtv_settings)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutXtvGeneralSettings(xtv_settings);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_PutXtvGeneralSettings","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_PutXtvGeneralSettings", "Exit"));

    return status;

}

STATUS  STORAGE_API_GetBlockedChannelList(_out_ NVRAM_BLOCKED_CHANNEL *blocked)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetBlockedChannelList", "Entry"));

    if (!blocked)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetBlockedChannelList(blocked);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_GetBlockedChannelList","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_GetBlockedChannelList", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutBlockedChannelList(_in_ NVRAM_BLOCKED_CHANNEL *blocked)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutBlockedChannelList", "Entry"));

    if (!blocked)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutBlockedChannelList(blocked);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_PutBlockedChannelList","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_PutBlockedChannelList", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetBlockedServiceCategoryList(_out_ NVRAM_SERVICE_CATEGORY *blocked)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetBlockedServiceCategoryList", "Entry"));

    if (!blocked)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetBlockedServiceCategoryList(blocked);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_GetBlockedServiceCategoryList","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_GetBlockedServiceCategoryList", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutBlockedServiceCategoryList(_in_ NVRAM_SERVICE_CATEGORY *blocked)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutBlockedServiceCategoryList", "Entry"));

    if (!blocked)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutBlockedServiceCategoryList(blocked);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_PutBlockedServiceCategoryList","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_PutBlockedServiceCategoryList", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetFavoriteList(_out_ NVRAM_FAVORITE_CHANNEL *fav_chanl)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_FavoriteList", "Entry"));

    if (!fav_chanl)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetFavoriteList(fav_chanl);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_FavoriteList","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_FavoriteList", "Exit"));

    return status;

}

STATUS  STORAGE_API_PutFavoriteList(_in_ NVRAM_FAVORITE_CHANNEL *fav_chanl)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutFavoriteList", "Entry"));

    if (!fav_chanl)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutFavoriteList(fav_chanl);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_PutFavoriteList","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_PutFavoriteList", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutUser(_in_ NVRAM_USER *user, _in_ USHORT user_idx)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutUser", "Entry"));

    if (!user)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutUser(user, user_idx);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_PutUser","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_PutUser", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetUser(_in_ NVRAM_USER *user, _in_ USHORT user_idx)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetUser", "Entry"));

    if (!user)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetUser(user, user_idx);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_GetUser","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_GetUser", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutBookedProgram(NVRAM_BOOKED_PROGRAM *booked, USHORT nv_idx)
{
    STATUS status = ERROR;

#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutBookedProgram", "Entry"));

    if (!booked)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutBookedProgram(booked, nv_idx);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_PutBookedProgram","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_PutBookedProgram", "Exit"));
#endif /* FEATURE_BOOKED_PROGRAMS_IN_NVRAM */

    return status;
}

STATUS  STORAGE_API_GetBookedProgram(NVRAM_BOOKED_PROGRAM *booked, USHORT nv_idx)
{
    STATUS status = ERROR;

#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetBookedProgram", "Entry"));

    if (!booked)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetBookedProgram(booked, nv_idx);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_GetBookedProgram","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_GetBookedProgram", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif /* FEATURE_BOOKED_PROGRAMS_IN_NVRAM */

    return status;
}


STATUS  STORAGE_API_GetCurrencyFormat(_out_ NVRAM_CURRENCY_FORMAT *currency_format, _in_ UBYTE nv_idx)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetCurrencyFormat", "Entry"));

    if (!currency_format)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetCurrencyFormat(currency_format, nv_idx);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_GetCurrencyFormat","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_GetCurrencyFormat", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutCurrencyFormat( _in_ NVRAM_CURRENCY_FORMAT *currency_format, _in_ UBYTE nv_idx)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutCurrencyFormat", "Entry"));

    if (!currency_format)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutCurrencyFormat(currency_format, nv_idx);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_PutCurrencyFormat","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_PutCurrencyFormat", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetNetworkInfo(_out_ NVRAM_NETWORK_INFO* entry, USHORT nvram_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetNetworkInfo", "Entry"));

    if (!entry)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetNetworkInfo(entry, nvram_index);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_GetNetworkInfo","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_GetNetworkInfo", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetOtherNetworkServiceInfo(_out_ NVRAM_OTHER_NETWORK_SERVICE_INFO* serv_info)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetOtherNetworkServiceInfo", "Entry"));

    if (!serv_info)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetOtherNetworkServiceInfo(serv_info);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_GetOtherNetworkServiceInfo","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_GetOtherNetworkServiceInfo", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutOtherNetworkServiceInfo(_in_ NVRAM_OTHER_NETWORK_SERVICE_INFO* serv_info)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutOtherNetworkServiceInfo", "Entry"));

    if (!serv_info)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutOtherNetworkServiceInfo(serv_info);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_PutOtherNetworkServiceInfo","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_PutOtherNetworkServiceInfo", "Exit"));

    return status;
}

STATUS STORAGE_API_ApplicationNVRAMRequest(void)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "STORAGE_API_ApplicationNVRAMRequest", "Entry"));

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
    status = NVRAM_ApplicationNVRAMRequest();

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "STORAGE_API_ApplicationNVRAMRequest","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "STORAGE_API_ApplicationNVRAMRequest", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */

    return status;
}

void STORAGE_API_InitGlobal(void)
{
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "STORAGE_API_InitGlobal", "Entry"));

    NvRecover_InitGlobal();
    NvReset_InitGlobal();
    STORAGECONFIG_InitGlobals();
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_InitGlobal();
#endif

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "STORAGE_API_InitGlobal", "Exit"));

}

void  STORAGE_API_ClearApplicationResetList(void)
{
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_ClearApplicationResetList", "Entry"));

    NvReset_InitGlobal();

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_ClearApplicationResetList", "Exit"));
}

STATUS  STORAGE_API_Init(NVRAM_VERSION *prev_version)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_Init", "Entry"));

    if (!prev_version)
    {
        return ILLEGAL_PARAMETER;
    }
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    status = NVRAM_NvRamInit();
#else
    status = NVRAM_NvRamInit(prev_version);
#endif

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_Init","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_Init", "Exit"));

    return status;
}

void  STORAGE_API_Recover(void)
{
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_Recover", "Entry"));

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NvRecover_Run();
#else
    /* Run the Disaster recovery for validating Item data and reset to default
        if the checksum is not valid*/
    if (FALSE == NVRAM_IsFirstTimeBoot())
    {
        NvRecover_Run();
    }
#endif

    STORAGE_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "NVRAM_NvRamInit: NvRecover_Run() done"," "));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_Recover", "Exit"));

}

void  STORAGE_API_CompleteNvramBootupProcess(void)
{

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_CompleteNvramBootupProcess", "Entry"));

    NVRAM_CompleteNvramBootupProcess();

    STORAGE_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_CompleteNvramBootupProcess: done",""));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_CompleteNvramBootupProcess", "Exit"));
}

STATUS STORAGE_API_InitReturnPathConfiguration(void)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "STORAGE_API_InitReturnPathConfiguration", "Entry"));
#if defined (FEATURE_SELECT_NETWORK_INTERFACE)  || defined (FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
    status = NvUtil_InitReturnPathConfiguration();

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "STORAGE_API_InitReturnPathConfiguration","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "STORAGE_API_InitReturnPathConfiguration", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif /* FEATURE_SELECT_NETWORK_INTERFACE  || FEATURE_NW_USER_PREF_WITHOUT_REBOOT */

    return status;
}

STATUS  STORAGE_API_GetDolbyDigitalSettings(
    NVRAM_DOLBY_DIGITAL_SETTINGS *dolby_digital_settings,USHORT nvram_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetDolbyDigitalSettings", "Entry"));

    if (!dolby_digital_settings)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetDolbyDigitalSettings(dolby_digital_settings,nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetDolbyDigitalSettings", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutDolbyDigitalSettings(
    NVRAM_DOLBY_DIGITAL_SETTINGS *dolby_digital_settings, USHORT nvram_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutDolbyDigitalSettings", "Entry"));

    if (!dolby_digital_settings)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutDolbyDigitalSettings(dolby_digital_settings,nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutDolbyDigitalSettings", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutLastTunedChannel(
    NVRAM_LAST_TUNED_CHANNEL *last_tuned_channel)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutLastTunedChannel", "Entry"));

    if (!last_tuned_channel)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutLastTunedChannel(last_tuned_channel);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutLastTunedChannel", "Exit"));

    return status;

}

STATUS  STORAGE_API_GetLastTunedChannel(
    NVRAM_LAST_TUNED_CHANNEL *last_tuned_channel)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetLastTunedChannel", "Entry"));

    if (!last_tuned_channel)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetLastTunedChannel(last_tuned_channel);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetLastTunedChannel", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutEPGBuffer(NVRAM_EPG_BUFFER *epg_buffer,
                                   USHORT epg_buffer_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutEPGBuffer", "Entry"));

    if (epg_buffer == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutEPGBuffer(epg_buffer, epg_buffer_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutEPGBuffer", "Exit"));

    return status;

}

STATUS  STORAGE_API_GetEPGBuffer(NVRAM_EPG_BUFFER *epg_buffer,
                                   USHORT epg_buffer_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetEPGBuffer", "Entry"));

    if (epg_buffer == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetEPGBuffer(epg_buffer, epg_buffer_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetEPGBuffer", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutLNBConfig(NVRAM_LNB_CONFIG* entry, USHORT lnb_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutLNBConfig", "Entry"));

    if (entry == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutLNBConfig(entry, lnb_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutLNBConfig", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetLNBConfig(NVRAM_LNB_CONFIG* entry, USHORT lnb_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetLNBConfig", "Entry"));

    if (entry == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetLNBConfig(entry, lnb_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetLNBConfig", "Exit"));

    return status;
}

STATUS STORAGE_API_GetLNBConnectionConfig(_out_ NVRAM_LNB_CONNECTION_CONFIG *conn_config)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetLNBConnectionConfig", "Entry"));

    if (NULL == conn_config)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetLNBConnectionConfig(conn_config);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetLNBConnectionConfig", "Exit"));

    return status;
}

STATUS STORAGE_API_PutLNBConnectionConfig(_in_ NVRAM_LNB_CONNECTION_CONFIG *conn_config)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutLNBConnectionConfig", "Entry"));

    if (NULL == conn_config)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutLNBConnectionConfig(conn_config);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutLNBConnectionConfig", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutNetworkConfig(NVRAM_NETWORK_CONFIG* entry,
                                       USHORT network_cfg_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutNetworkConfig", "Entry"));

    if (entry == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutNetworkConfig(entry, network_cfg_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutNetworkConfig", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetNetworkConfig(NVRAM_NETWORK_CONFIG* entry,
                                       USHORT network_cfg_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetNetworkConfig", "Entry"));

    if (entry == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetNetworkConfig(entry, network_cfg_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetNetworkConfig", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutNetworkInfo(NVRAM_NETWORK_INFO* entry,
                                     USHORT network_info_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutNetworkInfo", "Entry"));

    if (entry == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutNetworkInfo(entry, network_info_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutNetworkInfo", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutOtherNetworkService(
    _in_ NVRAM_OTHER_NETWORK_SERVICE_INFO *serv_info, _in_ USHORT nv_idx)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutOtherNetworkService", "Entry"));

    if (serv_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutOtherNetworkService(serv_info, nv_idx);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutOtherNetworkService", "Exit"));

#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS  STORAGE_API_GetOtherNetworkService(
    _out_ NVRAM_OTHER_NETWORK_SERVICE_INFO *serv_info, _in_ USHORT nv_idx)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetOtherNetworkService", "Entry"));

    if (serv_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetOtherNetworkService(serv_info, nv_idx);
#else
    status = ILLEGAL_FEATURE;
#endif

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetOtherNetworkService", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutScartSettings(NVRAM_SCART_SETTINGS *scart_settings)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutScartSettings", "Entry"));

    if (scart_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutScartSettings(scart_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutScartSettings", "Exit"));

    return status;
}


STATUS  STORAGE_API_GetScartSettings(NVRAM_SCART_SETTINGS *scart_settings)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetScartSettings", "Entry"));

    if (scart_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetScartSettings(scart_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetScartSettings", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutSATCRConfig(NVRAM_SATCR_CONFIG* entry, _in_ USHORT nv_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutSATCRConfig", "Entry"));

    if (entry == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutSATCRConfig(entry, nv_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutSATCRConfig", "Exit"));

    return status;
}

STATUS  STORAGE_API_SetAudioControl(
                                      _in_ NVRAM_AUDIO_CONTROL *nvram_audio_control,_in_ USHORT nvram_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_SetAudioControl", "Entry"));

    if (nvram_audio_control == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_SetAudioControl(nvram_audio_control, nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_SetAudioControl", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetSATCRConfig(NVRAM_SATCR_CONFIG* entry, _in_ USHORT nv_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetSATCRConfig", "Entry"));

    if (entry == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetSATCRConfig(entry, nv_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetSATCRConfig", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutAudioControl(
                                      _in_ NVRAM_AUDIO_CONTROL *nvram_audio_control,_in_ USHORT nvram_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutAudioControl", "Entry"));

    if (nvram_audio_control == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_SetAudioControl(nvram_audio_control, nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutAudioControl", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetAudioControl(
                                    _out_ NVRAM_AUDIO_CONTROL *nvram_audio_control,_in_ USHORT nvram_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "STORAGE_API_InitReturnPathConfiguration", "Entry"));

    if (nvram_audio_control == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetAudioControl(nvram_audio_control, nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetAudioControl", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutIPConfigControl(_in_ NVRAM_IPCONFIG_CONTROL *nvram_ip_config, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutIPConfigControl", "Entry"));

    if (nvram_ip_config == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutIPConfigControl(nvram_ip_config,nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutIPConfigControl", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetIPConfigControl(_out_ NVRAM_IPCONFIG_CONTROL *nvram_ip_config, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetIPConfigControl", "Entry"));

    if (nvram_ip_config == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetIPConfigControl(nvram_ip_config, nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetIPConfigControl", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutAutoStandbySettings(
    _in_ NVRAM_AUTO_STANDBY_SETTINGS *nvram_auto_standby_settings)
{
    STATUS status = ERROR;

#ifdef FEATURE_AUTO_STANDBY

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutAutoStandbySettings", "Entry"));

    if (nvram_auto_standby_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutAutoStandbySettings(nvram_auto_standby_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutAutoStandbySettings", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS  STORAGE_API_GetAutoStandbySettings(
    _out_ NVRAM_AUTO_STANDBY_SETTINGS *nvram_auto_standby_settings)
{
    STATUS status = ERROR;

#ifdef FEATURE_AUTO_STANDBY
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetAutoStandbySettings", "Entry"));

    if (nvram_auto_standby_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetAutoStandbySettings(nvram_auto_standby_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetAutoStandbySettings", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS  STORAGE_API_PutRemoteConfig(
                                      _in_ NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config ,_in_ USHORT nv_idx)
{
    STATUS status = ERROR;

#if defined(FEATURE_EPGE_NVRAM_TLV_FORMAT) && defined(FEATURE_REMOTE_BOOKING)

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutRemoteConfig", "Entry"));

    if (nv_remote_config == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutRemoteConfig(nv_remote_config ,nv_idx);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutRemoteConfig", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS  STORAGE_API_GetRemoteConfig(
                                      _out_ NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config, _in_ USHORT nv_idx)
{
    STATUS status = ERROR;

#if defined(FEATURE_EPGE_NVRAM_TLV_FORMAT) && defined(FEATURE_REMOTE_BOOKING)

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetRemoteConfig", "Entry"));

    if (nv_remote_config == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetRemoteConfig(nv_remote_config, nv_idx);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetRemoteConfig", "Exit"));
#else
    status = ILLEGAL_FEATURE;

#endif

    return status;
}

STATUS  STORAGE_API_PutRemoteBookConfigList(
    _in_ NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config)
{
    STATUS status = ERROR;

#ifdef FEATURE_REMOTE_BOOKING

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutRemoteBookConfigList", "Entry"));

    if (nv_remote_config == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutRemoteBookConfigList(nv_remote_config);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutRemoteBookConfigList", "Exit"));

#else
    status = ILLEGAL_FEATURE;

#endif

    return status;
}

STATUS  STORAGE_API_GetRemoteBookConfigList(
    _out_ NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config)
{
    STATUS status = ERROR;

#ifdef FEATURE_REMOTE_BOOKING

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetRemoteBookConfigList", "Entry"));

    if (nv_remote_config == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetRemoteBookConfigList(nv_remote_config);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetRemoteBookConfigList", "Exit"));

#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS  STORAGE_API_PutPPCConfigParams(
                                       _in_ NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutPPCConfigParams", "Entry"));

    if (nvram_ppc_config_params == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutPPCConfigParams(nvram_ppc_config_params);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutPPCConfigParams", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetPPCConfigParams(
                                       _out_ NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetPPCConfigParams", "Entry"));

    if (nvram_ppc_config_params == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetPPCConfigParams(nvram_ppc_config_params);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetPPCConfigParams", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutBookedProgramHistory(
    _in_ NVRAM_BOOKED_PROGRAM_HISTORY *booked, USHORT ppv_history_index,
    _in_ DVB_EVENT_REF *dvb_event_ref)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutBookedProgramHistory", "Entry"));

    if (booked == NULL || dvb_event_ref == NULL )
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutBookedProgramHistory(booked, ppv_history_index, dvb_event_ref);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutBookedProgramHistory", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetBookedProgramHistory(
    _out_ NVRAM_BOOKED_PROGRAM_HISTORY *booked,_in_ USHORT ppv_history_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetBookedProgramHistory", "Entry"));

    if (booked == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetBookedProgramHistory(booked,ppv_history_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetBookedProgramHistory", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutBissConfig(_in_ NVRAM_BISS_CONFIG *nvram_biss_config,
                                    _in_ USHORT nv_idx)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutBissConfig", "Entry"));

    if (nvram_biss_config == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutBissConfig(nvram_biss_config, nv_idx);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutBissConfig", "Exit"));

#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS  STORAGE_API_GetBissConfig(_out_ NVRAM_BISS_CONFIG *nvram_biss_config,
                                    _in_ USHORT nv_idx)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetBissConfig", "Entry"));

    if (nvram_biss_config == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetBissConfig(nvram_biss_config, nv_idx);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetBissConfig", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif


    return status;
}

STATUS  STORAGE_API_PutBissConfigList(_in_ NVRAM_BISS_CONFIG *nvram_biss_config)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutBissConfigList", "Entry"));

    if (nvram_biss_config == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutBissConfigList(nvram_biss_config);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutBissConfigList", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetBissConfigList(_out_ NVRAM_BISS_CONFIG *nvram_biss_config)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetBissConfigList", "Entry"));

    if (nvram_biss_config == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetBissConfigList(nvram_biss_config);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetBissConfigList", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutDUCfg(_in_ NVRAM_DU_CFG *nvram_du_cfg)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutDUCfg", "Entry"));

    if (nvram_du_cfg == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutDUCfg(nvram_du_cfg);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutDUCfg", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetDUCfg(_out_ NVRAM_DU_CFG *nvram_du_cfg)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetDUCfg", "Entry"));

    if (nvram_du_cfg == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetDUCfg(nvram_du_cfg);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetDUCfg", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutCallerIDSettings(
    _in_ NVRAM_CALLER_ID_SETTINGS *nvram_caller_id_settings)
{
    STATUS status = ERROR;

#ifdef FEATURE_CALLER_ID_SUPPORT

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutCallerIDSettings", "Entry"));

    if (nvram_caller_id_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutCallerIDSettings(nvram_caller_id_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutCallerIDSettings", "Exit"));

#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS  STORAGE_API_GetCallerIDSettings(
    _out_ NVRAM_CALLER_ID_SETTINGS *nvram_caller_id_settings)
{
    STATUS status = ERROR;

#ifdef FEATURE_CALLER_ID_SUPPORT

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutDUDiagnostics", "Entry"));

    if (nvram_caller_id_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetCallerIDSettings(nvram_caller_id_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetCallerIDSettings", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS  STORAGE_API_PutDUDiagnostics(_in_ NVRAM_DU_DIAGNOSTICS *nvram_du_diag)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutDUDiagnostics", "Entry"));

    if (nvram_du_diag == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutDUDiagnostics(nvram_du_diag);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutDUDiagnostics", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetDUDiagnostics(_out_ NVRAM_DU_DIAGNOSTICS *nvram_du_diag)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetDUDiagnostics", "Entry"));

    if (nvram_du_diag == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetDUDiagnostics(nvram_du_diag);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetDUDiagnostics", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutCardPPVData(
                                     _in_ NVRAM_CARD_SLOT_PPVDATA *nvram_card_ppv_data,
                                     _in_ USHORT slot_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutCardPPVData", "Entry"));

    if (nvram_card_ppv_data == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutCardPPVData(nvram_card_ppv_data, slot_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutCardPPVData", "Exit"));

    return status;
}

#if defined (FEATURE_ENABLE_GROUP_HISTORY) || defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY)
STATUS  STORAGE_API_PutUnifiedContentIdentifier(
                                     _in_ NVRAM_UNIFIED_CONTENT_IDENTIFIER *nv_content_id,
                                     _in_ USHORT slot_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutUnifiedContentIdentifier", "Entry"));

    if (nv_content_id == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutUnifiedContentIdentifier(nv_content_id, slot_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutUnifiedContentIdentifier", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetUnifiedContentIdentifier(
                                     _out_ NVRAM_UNIFIED_CONTENT_IDENTIFIER *nv_content_id,
                                     _in_ USHORT slot_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetUnifiedContentIdentifier", "Entry"));

    if (nv_content_id == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetUnifiedContentIdentifier(nv_content_id, slot_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetUnifiedContentIdentifier", "Exit"));

    return status;
}
#endif

STATUS  STORAGE_API_ResetUserMonitoring(void)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_ResetUserMonitoring", "Entry"));

    status = NvReset_UserMonitoring();

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_ResetUserMonitoring", "Exit"));
    return  status;
}

STATUS  STORAGE_API_GetCardPPVData(
                                   _out_ NVRAM_CARD_SLOT_PPVDATA *nvram_card_ppv_data, _in_ USHORT slot_index)
{
    STATUS status = ERROR;

    if (nvram_card_ppv_data == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetCardPPVData", "Entry"));

    status = NVRAM_GetCardPPVData(nvram_card_ppv_data, slot_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetCardPPVData", "Exit"));

    return status;
}


/* 34 Setter & Getter APIs for Card PPV Data */
STATUS  STORAGE_API_PutBoxInfo(_in_ NVRAM_BOX_INFO *box_info)
{
    STATUS status = ERROR;

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutBoxInfo", "Entry"));

    if (box_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutBoxInfo(box_info);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutBoxInfo", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS  STORAGE_API_GetBoxInfo(_out_ NVRAM_BOX_INFO *box_info)
{
    STATUS status = ERROR;

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetBoxInfo", "Entry"));

    if (box_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetBoxInfo(box_info);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetBoxInfo", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif
    return status;
}

STATUS  STORAGE_API_PutVersion(NVRAM_VERSION* version)
{
    STATUS status = ERROR;

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutVersion", "Entry"));

    if (version == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutVersion(version);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutVersion", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS  STORAGE_API_GetVersion(NVRAM_VERSION *version)
{
    STATUS status = ERROR;

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetVersion", "Entry"));

    if (version == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetVersion(version);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetVersion", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}


/* 31 Setter & Getter APIs for User Monitoring */
STATUS  STORAGE_API_PutUserMonitoring(
                                        _in_ NVRAM_USER_MONITORING_DATA* user_monitoring)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutUserMonitoring", "Entry"));

    if (user_monitoring == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutUserMonitoring(user_monitoring);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutUserMonitoring", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetUserMonitoring(
                                        _out_ NVRAM_USER_MONITORING_DATA* user_monitoring)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetUserMonitoring", "Entry"));

    if (user_monitoring == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetUserMonitoring(user_monitoring);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetUserMonitoring", "Exit"));

    return status;
}

/* 32 Setter & Getter APIs for Home TS Ref */
STATUS  STORAGE_API_PutHomeTSRef(_in_ NVRAM_HOME_TS_REF *nvram_ts_ref,
                                   _in_ USHORT nvram_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutHomeTSRef", "Entry"));

    if (nvram_ts_ref == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutHomeTSRef(nvram_ts_ref, nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutHomeTSRef", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetHomeTSRef(_out_ NVRAM_HOME_TS_REF *nvram_ts_ref,
                                   _in_ USHORT nvram_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetHomeTSRef", "Entry"));

    if (nvram_ts_ref == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetHomeTSRef(nvram_ts_ref, nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetHomeTSRef", "Exit"));

    return status;
}

/* 33 Setter & Getter APIs for PIN Control */
STATUS  STORAGE_API_PutPinControl(_in_ USHORT nv_index, _in_ NVRAM_PIN_CONTROL* entry)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutPinControl", "Entry"));

    if (entry == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutPinControl(nv_index, entry);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutPinControl", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetPinControl(_in_ USHORT nv_index, _out_ NVRAM_PIN_CONTROL* entry)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetPinControl", "Entry"));

    if (entry == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetPinControl(nv_index, entry);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetPinControl", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetPinControlNvIndex(_in_ PIN_CONTROL_TYPE pin_item_type,
                                           _out_ USHORT *nv_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetPinControlNvIndex", "Entry"));

    if (nv_index == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NvUtil_GetPinControlNvIndex(pin_item_type, nv_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetPinControlNvIndex", "Exit"));

    return status;
}

/* 34 Setter & Getter APIs for Secondary PIN Control */
STATUS  STORAGE_API_GetSecondaryPinControlNvIndex(
    _in_ PIN_CONTROL_ITEM_ID pin_item_id, _out_ USHORT *nv_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetSecondaryPinControlNvIndex", "Entry"));

    if (nv_index == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetSecondaryPinControlNvIndex( pin_item_id, nv_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetSecondaryPinControlNvIndex", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutSecondaryPinControl(
    _in_ NVRAM_SECONDARY_PIN_CONTROL *nv_secondary_pin_control,
    _in_ USHORT nvram_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutSecondaryPinControl", "Entry"));

    if (nv_secondary_pin_control == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutSecondaryPinControl(nv_secondary_pin_control,nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutSecondaryPinControl", "Exit"));
    return status;
}

STATUS  STORAGE_API_GetSecondaryPinControl(
    _out_ NVRAM_SECONDARY_PIN_CONTROL *nv_secondary_pin_control,
    _in_ USHORT nvram_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetSecondaryPinControl", "Entry"));

    if (nv_secondary_pin_control == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetSecondaryPinControl(nv_secondary_pin_control,nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetSecondaryPinControl", "Exit"));

    return status;
}

/* 35 Setter & Getter APIs for OCT Server Info */

STATUS  STORAGE_API_PutOCTserverInfo(_in_ NVRAM_OCT_SERVER_INFO *serverInfo,
                                       _in_ USHORT nvram_index)
{
    STATUS status = ERROR;

#ifdef FEATURE_IP_SUPPORT
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutOCTserverInfo", "Entry"));

    if (serverInfo == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutOCTserverInfo(serverInfo, nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutOCTserverInfo", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS  STORAGE_API_GetOCTserverInfo(_out_ NVRAM_OCT_SERVER_INFO *serverInfo,
                                       _in_ USHORT nvram_index)
{
    STATUS status = ERROR;

#ifdef FEATURE_IP_SUPPORT
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetOCTserverInfo", "Entry"));

    if (serverInfo == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetOCTserverInfo(serverInfo, nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetOCTserverInfo", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

/* 36 Setter & Getter APIs for Storage Device Info */
STATUS  STORAGE_API_SetStorageDevice(_in_ NVRAM_STORAGE_DEVICE *nv_storage_device,
                                       USHORT idx)
{
    STATUS status = ERROR;

#ifdef FEATURE_PLUGGABLE_DEVICE

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_SetStorageDevice", "Entry"));

    if (nv_storage_device == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_SetStorageDevice(nv_storage_device, idx);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_SetStorageDevice", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS  STORAGE_API_GetStorageDevice(_out_ NVRAM_STORAGE_DEVICE *nv_storage_device,
                                       USHORT idx)
{
    STATUS status = ERROR;

#ifdef FEATURE_PLUGGABLE_DEVICE

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetStorageDevice", "Entry"));

    if (nv_storage_device == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetStorageDevice(nv_storage_device, idx);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetStorageDevice", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS  STORAGE_API_SetStorageDeviceList(_in_ void *nv_storage_device_list)
{
    STATUS status = ERROR;

#ifdef FEATURE_PLUGGABLE_DEVICE

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_SetStorageDeviceList", "Entry"));

    if (nv_storage_device_list == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    status = NVRAM_SetStorageDeviceList((NVRAM_STORAGE_DEVICE*)nv_storage_device_list);
#else
    status = NVRAM_SetStorageDeviceList((NVRAM_STORAGE_DEVICE_LIST*)nv_storage_device_list);
#endif

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_SetStorageDeviceList", "Exit"));
#else /* FEATURE_PLUGGABLE_DEVICE */
    status = ILLEGAL_FEATURE;
#endif /* FEATURE_PLUGGABLE_DEVICE*/

    return status;
}

STATUS  STORAGE_API_GetStorageDeviceList(_out_ void* nv_storage_device_list)
{
    STATUS status = ERROR;

#ifdef FEATURE_PLUGGABLE_DEVICE

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetStorageDeviceList", "Entry"));

    if (nv_storage_device_list == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    status = NVRAM_GetStorageDeviceList((NVRAM_STORAGE_DEVICE*)nv_storage_device_list);
#else
    status = NVRAM_GetStorageDeviceList((NVRAM_STORAGE_DEVICE_LIST*)nv_storage_device_list);
#endif

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetStorageDeviceList", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif /* FEATURE_PLUGGABLE_DEVICE */

    return status;
}

/* 37 Setter & Getter APIs for Theme Info */
STATUS  STORAGE_API_PutThemeInfo(_in_ NVRAM_THEME_INFO *nv_theme_info)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutThemeInfo", "Entry"));

    if (nv_theme_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutThemeInfo(nv_theme_info);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutThemeInfo", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetThemeInfo(_out_ NVRAM_THEME_INFO *nv_theme_info)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetThemeInfo", "Entry"));

    if (nv_theme_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetThemeInfo(nv_theme_info);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetThemeInfo", "Exit"));

    return status;
}

/* 38 Setter & Getter APIs for Screen Saver Settings */
STATUS  STORAGE_API_PutScreenSaverSettings(
    _in_ NVRAM_SCREENSAVER_SETTINGS* nv_scr_saver_settings)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutScreenSaverSettings", "Entry"));

    if (nv_scr_saver_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutScreenSaverSettings(nv_scr_saver_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutScreenSaverSettings", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetScreenSaverSettings(
    _out_ NVRAM_SCREENSAVER_SETTINGS* nv_scr_saver_settings)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetScreenSaverSettings", "Entry"));

    if (nv_scr_saver_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetScreenSaverSettings(nv_scr_saver_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetScreenSaverSettings", "Exit"));

    return status;
}

/* 39 Setter & Getter APIs for Storage Device Control */
STATUS  STORAGE_API_PutStorageDeviceControl(
    _in_ NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_device_control)
{
    STATUS status = ERROR;

#ifdef FEATURE_PLUGGABLE_DEVICE
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutStorageDeviceControl", "Entry"));

    if (nv_storage_device_control == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutStorageDeviceControl(nv_storage_device_control);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutStorageDeviceControl", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS  STORAGE_API_GetStorageDeviceControl(
    _out_ NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_device_control)
{
    STATUS status = ERROR;

#ifdef FEATURE_PLUGGABLE_DEVICE
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetStorageDeviceControl", "Entry"));

    if (nv_storage_device_control == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetStorageDeviceControl(nv_storage_device_control);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetStorageDeviceControl", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

/* 40 Setter & Getter APIs for Front End Type */
STATUS  STORAGE_API_PutFrontEndType(_in_ NVRAM_FRONT_END_TYPE *nv_front_end_type)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutFrontEndType", "Entry"));

    if (nv_front_end_type == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutFrontEndType(nv_front_end_type);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutFrontEndType", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetFrontEndType(_out_ NVRAM_FRONT_END_TYPE *nv_front_end_type)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetFrontEndType", "Entry"));

    if (nv_front_end_type == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetFrontEndType(nv_front_end_type);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetFrontEndType", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetInstallationMode(_out_ NVRAM_INSTALLATION_MODE *installed_mode)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetInstallationMode", "Entry"));

    if (!installed_mode)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetInstallationMode(installed_mode);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_GetInstallationMode","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_GetInstallationMode", "Exit"));

    return status;
}


STATUS  STORAGE_API_PutInstallationMode(_in_ NVRAM_INSTALLATION_MODE *installed_mode)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutInstallationMode", "Entry"));

    if (!installed_mode)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutInstallationMode(installed_mode);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_PutInstallationMode","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_PutInstallationMode", "Exit"));

    return status;
}

/* 41 Setter & Getter APIs for Passive Stand By Settings */
STATUS  STORAGE_API_PutPassiveStandbySettings(_in_ NVRAM_PSB_SETTINGS *psb_settings)
{
    STATUS status = ERROR;

#ifdef FEATURE_PASSIVE_STANDBY

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutPassiveStandbySettings", "Entry"));

    if (psb_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutPassiveStandbySettings(psb_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutPassiveStandbySettings", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS  STORAGE_API_GetPassiveStandbySettings(_out_ NVRAM_PSB_SETTINGS *psb_settings)
{
    STATUS status = ERROR;

#ifdef FEATURE_PASSIVE_STANDBY

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetPassiveStandbySettings", "Entry"));

    if (psb_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetPassiveStandbySettings(psb_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetPassiveStandbySettings", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}


/* 42 Setter & Getter APIs for NIT Passphrase */
STATUS  STORAGE_API_PutNITPassphrase(_in_ NVRAM_PASSPHRASE *nit_passphrase,
                                       _in_ USHORT nvram_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutNITPassphrase", "Entry"));

    if (nit_passphrase == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutNITPassphrase(nit_passphrase, nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutNITPassphrase", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetNITPassphrase(_out_ NVRAM_PASSPHRASE *nit_passphrase,
                                       _in_ USHORT nvram_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetNITPassphrase", "Entry"));

    if (nit_passphrase == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetNITPassphrase(nit_passphrase,nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetNITPassphrase", "Exit"));

    return status;
}


/* 43 Setter & Getter APIs for BAT Passphrase */
STATUS  STORAGE_API_PutBATPassphrase(_in_ NVRAM_PASSPHRASE *bat_passphrase,
                                       _in_ USHORT nvram_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutBATPassphrase", "Entry"));

    if (bat_passphrase == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutBATPassphrase(bat_passphrase, nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutBATPassphrase", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetBATPassphrase(_out_ NVRAM_PASSPHRASE *bat_passphrase,
                                       _in_ USHORT nvram_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutBATPassphrase", "Entry"));

    if (bat_passphrase == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetBATPassphrase(bat_passphrase, nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetBATPassphrase", "Exit"));

    return status;
}

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
/* 44 Setter & Getter APIs for Auto Fav Suppressed Services */
STATUS  STORAGE_API_PutAutoFavServiceSuppressionList(
    _in_ NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc)
{
    STATUS status = ERROR;

#ifdef FEATURE_AUTO_FAVOURITES

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutAutoFavServiceSuppressionList", "Entry"));

    if (suppressed_svc == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status =  STORAGE_API_PutAutoFavServiceSuppressionList(suppressed_svc);
#else
    status = ILLEGAL_FEATURE;
#endif

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutAutoFavServiceSuppressionList", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetAutoFavServiceSuppressionList(
    _out_ NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc)
{
    STATUS status = ERROR;

#ifdef FEATURE_AUTO_FAVOURITES

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetAutoFavServiceSuppressionList", "Entry"));

    if (suppressed_svc == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetAutoFavServiceSuppressionList(suppressed_svc);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetAutoFavServiceSuppressionList", "Exit"));

#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

#else /* FEATURE_EPGE_NVRAM_TLV_FORMAT*/

STATUS  STORAGE_API_PutAutoFavServiceSuppressionList(
    _in_ NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST *suppressed_svc_list)
{
    STATUS status = ERROR;

#ifdef FEATURE_AUTO_FAVOURITES

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutAutoFavServiceSuppressionList", "Entry"));

    if (suppressed_svc_list == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutAutoFavServiceSuppressionList(suppressed_svc_list);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutAutoFavServiceSuppressionList", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS  STORAGE_API_GetAutoFavServiceSuppressionList(
    _out_ NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST *suppressed_svc_list)
{
    STATUS status = ERROR;

#ifdef FEATURE_AUTO_FAVOURITES

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetAutoFavServiceSuppressionList", "Entry"));

    if (suppressed_svc_list == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetAutoFavServiceSuppressionList(suppressed_svc_list);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetAutoFavServiceSuppressionList", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}
#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT*/

STATUS  STORAGE_API_PutAutoFavSuppressService(
    _in_ NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc,_in_ USHORT idx)
{
    STATUS status = ERROR;

#ifdef FEATURE_AUTO_FAVOURITES

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutAutoFavSuppressService", "Entry"));

    if (suppressed_svc == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    status = NVRAM_PutAutoFavSuppressService(suppressed_svc, idx);
#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutAutoFavSuppressService", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS  STORAGE_API_GetAutoFavSuppressService(
    _out_ NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc , _in_ USHORT idx)
{
    STATUS status = ERROR;

#ifdef FEATURE_AUTO_FAVOURITES

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetAutoFavSuppressService", "Entry"));

    if (suppressed_svc == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    status = NVRAM_GetAutoFavSuppressService(suppressed_svc ,idx);
#endif /*FEATURE_EPGE_NVRAM_TLV_FORMAT*/

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetAutoFavSuppressService", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif


    return status;
}

/* 45 Setter & Getter APIs for Auto Fav Suppressed Genre */
STATUS  STORAGE_API_PutAutoFavGenreSuppressionList(
    _in_ NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST *suppressed_genre_list)
{
    STATUS status = ERROR;

#ifdef FEATURE_AUTO_FAVOURITES

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutAutoFavGenreSuppressionList", "Entry"));

    if (suppressed_genre_list == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutAutoFavGenreSuppressionList(suppressed_genre_list);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutAutoFavGenreSuppressionList", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif


    return status;
}

STATUS  STORAGE_API_GetAutoFavGenreSuppressionList(
    _out_ NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST *suppressed_genre_list)
{
    STATUS status = ERROR;

#ifdef FEATURE_AUTO_FAVOURITES

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetAutoFavGenreSuppressionList", "Entry"));

    if (suppressed_genre_list == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetAutoFavGenreSuppressionList(suppressed_genre_list);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetAutoFavGenreSuppressionList", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

/* 46 Setter & Getter APIs for Return Path Config */
STATUS  STORAGE_API_PutReturnPathConfiguration(
    _in_ NVRAM_RETURNPATH_CONFIG *nvram_retpath_config)
{
    STATUS status = ERROR;

#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutReturnPathConfiguration", "Entry"));

    if (nvram_retpath_config == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutReturnPathConfiguration(nvram_retpath_config);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutReturnPathConfiguration", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif/* FEATURE_SELECT_NETWORK_INTERFACE  || FEATURE_NW_USER_PREF_WITHOUT_REBOOT */

    return status;
}

STATUS  STORAGE_API_GetReturnPathConfiguration(
    _out_ NVRAM_RETURNPATH_CONFIG *nvram_retpath_config)
{
    STATUS status = ERROR;

#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetReturnPathConfiguration", "Entry"));

    if (nvram_retpath_config == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetReturnPathConfiguration(nvram_retpath_config);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetReturnPathConfiguration", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif/* FEATURE_SELECT_NETWORK_INTERFACE  || FEATURE_NW_USER_PREF_WITHOUT_REBOOT */

    return status;
}

/* 47 Setter & Getter APIs for Region Info */
STATUS  STORAGE_API_PutRegionInfo(_in_ NVRAM_REGION_INFO *region_info)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutRegionInfo", "Entry"));

    if (region_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutRegionInfo(region_info);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutRegionInfo", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetRegionInfo(_out_ NVRAM_REGION_INFO *region_info)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetRegionInfo", "Entry"));

    if (region_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetRegionInfo(region_info);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetRegionInfo", "Exit"));

    return status;
}

/* 48 Setter & Getter APIs for User Profile */
STATUS  STORAGE_API_PutUserProfileSetting(
    _in_ NVRAM_USER_PROFILE *user_profile, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutUserProfileSetting", "Entry"));

    if (user_profile == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutUserProfileSetting(user_profile,nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutUserProfileSetting", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetUserProfileSetting(
    _out_ NVRAM_USER_PROFILE *user_profile, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetUserProfileSetting", "Entry"));

    if (user_profile == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetUserProfileSetting(user_profile,nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetUserProfileSetting", "Exit"));

    return status;
}

/* 49 Setter & Getter APIs for Startup Service */
STATUS  STORAGE_API_PutStartUpService(_in_ NVRAM_STARTUP_SERVICE *starup_service)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutStartUpService", "Entry"));

    if (starup_service == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutStartUpService(starup_service);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutStartUpService", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetStartUpService(_out_ NVRAM_STARTUP_SERVICE *starup_service)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetStartUpService", "Entry"));

    if (starup_service == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetStartUpService(starup_service);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetStartUpService", "Exit"));

    return status;
}

/* 50 Setter & Getter APIs for Media Control */
STATUS  STORAGE_API_PutMediaControl(_in_ NVRAM_MEDIA_CONTROL *media_control)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutMediaControl", "Entry"));

    if (media_control == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutMediaControl(media_control);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutMediaControl", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetMediaControl(_out_ NVRAM_MEDIA_CONTROL *media_control)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetMediaControl", "Entry"));

    if (media_control == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetMediaControl(media_control);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetMediaControl", "Exit"));

    return status;
}

/* 51 Setter & Getter APIs for EPG Service List Info */
STATUS  STORAGE_API_PutEPGServiceListInfo(
    _in_ NVRAM_EPG_SERVICE_LIST_INFO *entry, _in_ UBYTE nv_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutEPGServiceListInfo", "Entry"));

    if (entry == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutEPGServiceListInfo(entry, nv_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutEPGServiceListInfo", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetEPGServiceListInfo(
    _out_ NVRAM_EPG_SERVICE_LIST_INFO *entry, _in_ UBYTE nv_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetEPGServiceListInfo", "Entry"));

    if (entry == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetEPGServiceListInfo(entry, nv_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetEPGServiceListInfo", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetEntryPoint(
                                    _out_ NVRAM_ENTRY_POINT *entry,_in_ USHORT entry_point_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetEntryPoint", "Entry"));

    if (entry == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetEntryPoint(entry, entry_point_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetEntryPoint", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutEntryPoint(
                                    _in_ NVRAM_ENTRY_POINT *entry,_in_ USHORT entry_point_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutEntryPoint", "Entry"));

    if (entry == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutEntryPoint (entry, entry_point_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutEntryPoint", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetNvHeaderInfo(_out_ NVRAM_HEADER_INFO *hdr)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetNvHeaderInfo", "Entry"));

    if (hdr == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetNvHeaderInfo (hdr);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetNvHeaderInfo", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS  STORAGE_API_PutNvHeaderInfo(_in_ NVRAM_HEADER_INFO *hdr)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutNvHeaderInfo", "Entry"));

    if (hdr == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutNvHeaderInfo (hdr);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutNvHeaderInfo", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

/* 52 Setter & Getter APIs for Global Search History */
STATUS  STORAGE_API_PutSearchHistory(_in_ NVRAM_SEARCH_HISTORY* search_history,
                                       _in_ USHORT nvram_index)
{
    STATUS status = ERROR;

#ifdef FEATURE_GLOBAL_SEARCH

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutSearchHistory", "Entry"));

    if (search_history == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutSearchHistory(search_history, nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutSearchHistory", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS  STORAGE_API_GetSearchHistory(_out_ NVRAM_SEARCH_HISTORY* search_history,
                                       _in_ USHORT nvram_index)
{
    STATUS status = ERROR;

#ifdef FEATURE_GLOBAL_SEARCH

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetSearchHistory", "Entry"));

    if (search_history == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetSearchHistory(search_history, nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetSearchHistory", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

/* 53 Setter & Getter APIs for Subscription Expiration Info */
STATUS  STORAGE_API_PutSubscriptionExpirationInfo(
    _in_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO *exp_info)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutSubscriptionExpirationInfo", "Entry"));

    if (exp_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutSubscriptionExpirationInfo(exp_info);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutSubscriptionExpirationInfo", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetSubscriptionExpirationInfo(
    _out_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO *exp_info)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetSubscriptionExpirationInfo", "Entry"));

    if (exp_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetSubscriptionExpirationInfo(exp_info);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetSubscriptionExpirationInfo", "Exit"));

    return status;
}

#ifdef FEATURE_ACCOUNT_BALANCE
#if     EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
STATUS  STORAGE_API_GetAccountBalanceInfoEx(
    _out_ STORAGE_ACCOUNT_BALANCE_INFO_EX *balance_info)
{
    NVRAM_ACCOUNT_BALANCE_INFO_EX nv_balance_info = {{0}};
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetAccountBalanceInfoEx", "Entry"));

    if (balance_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetAccountBalanceInfoEx(&nv_balance_info);
    if(status==OK)
    {
        memcpy( balance_info->byte0bit7,nv_balance_info.byte0bit7,EPGE_NV_AB_BYTE0BIT7_SIZE);
        memcpy( balance_info->byte0bit6,nv_balance_info.byte0bit6,EPGE_NV_AB_BYTE0BIT6_SIZE);
        memcpy( balance_info->byte0bit5,nv_balance_info.byte0bit5,EPGE_NV_AB_BYTE0BIT5_SIZE);
        memcpy( balance_info->byte0bit4,nv_balance_info.byte0bit4,EPGE_NV_AB_BYTE0BIT4_SIZE);
        memcpy( balance_info->byte0bit3,nv_balance_info.byte0bit3,EPGE_NV_AB_BYTE0BIT3_SIZE);
        memcpy( balance_info->byte0bit2,nv_balance_info.byte0bit2,EPGE_NV_AB_BYTE0BIT2_SIZE);
        memcpy( balance_info->byte0bit1,nv_balance_info.byte0bit1,EPGE_NV_AB_BYTE0BIT1_SIZE);
        memcpy( balance_info->byte0bit0,nv_balance_info.byte0bit0,EPGE_NV_AB_BYTE0BIT0_SIZE);
        memcpy( balance_info->byte1bit7,nv_balance_info.byte1bit7,EPGE_NV_AB_BYTE1BIT7_SIZE);
        memcpy( balance_info->byte1bit6,nv_balance_info.byte1bit6,EPGE_NV_AB_BYTE1BIT6_SIZE);
        memcpy( balance_info->byte1bit5,nv_balance_info.byte1bit5,EPGE_NV_AB_BYTE1BIT5_SIZE);
        memcpy( balance_info->byte1bit4,nv_balance_info.byte1bit4,EPGE_NV_AB_BYTE1BIT4_SIZE);
        memcpy( balance_info->byte1bit3,nv_balance_info.byte1bit3,EPGE_NV_AB_BYTE1BIT3_SIZE);
        memcpy( balance_info->byte1bit2,nv_balance_info.byte1bit2,EPGE_NV_AB_BYTE1BIT2_SIZE);
        memcpy( balance_info->byte1bit1,nv_balance_info.byte1bit1,EPGE_NV_AB_BYTE1BIT1_SIZE);
        memcpy( balance_info->byte1bit0,nv_balance_info.byte1bit0,EPGE_NV_AB_BYTE1BIT0_SIZE);
    }
    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetAccountBalanceInfoEx", "Exit"));
    return status;
}
STATUS  STORAGE_API_PutAccountBalanceInfoEx(
    _in_ STORAGE_ACCOUNT_BALANCE_INFO_EX *balance_info)
{
    STATUS status = ERROR;
    NVRAM_ACCOUNT_BALANCE_INFO_EX nv_balance_info = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutAccountBalanceInfoEx", "Entry"));
    if (balance_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    else
    {
        memcpy(nv_balance_info.byte0bit7, balance_info->byte0bit7,EPGE_NV_AB_BYTE0BIT7_SIZE);
        memcpy(nv_balance_info.byte0bit6, balance_info->byte0bit6,EPGE_NV_AB_BYTE0BIT6_SIZE);
        memcpy(nv_balance_info.byte0bit5, balance_info->byte0bit5,EPGE_NV_AB_BYTE0BIT5_SIZE);
        memcpy(nv_balance_info.byte0bit4, balance_info->byte0bit4,EPGE_NV_AB_BYTE0BIT4_SIZE);
        memcpy(nv_balance_info.byte0bit3, balance_info->byte0bit3,EPGE_NV_AB_BYTE0BIT3_SIZE);
        memcpy(nv_balance_info.byte0bit2, balance_info->byte0bit2,EPGE_NV_AB_BYTE0BIT2_SIZE);
        memcpy(nv_balance_info.byte0bit1, balance_info->byte0bit1,EPGE_NV_AB_BYTE0BIT1_SIZE);
        memcpy(nv_balance_info.byte0bit0, balance_info->byte0bit0,EPGE_NV_AB_BYTE0BIT0_SIZE);
        memcpy(nv_balance_info.byte1bit7, balance_info->byte1bit7,EPGE_NV_AB_BYTE1BIT7_SIZE);
        memcpy(nv_balance_info.byte1bit6, balance_info->byte1bit6,EPGE_NV_AB_BYTE1BIT6_SIZE);
        memcpy(nv_balance_info.byte1bit5, balance_info->byte1bit5,EPGE_NV_AB_BYTE1BIT5_SIZE);
        memcpy(nv_balance_info.byte1bit4, balance_info->byte1bit4,EPGE_NV_AB_BYTE1BIT4_SIZE);
        memcpy(nv_balance_info.byte1bit3, balance_info->byte1bit3,EPGE_NV_AB_BYTE1BIT3_SIZE);
        memcpy(nv_balance_info.byte1bit2, balance_info->byte1bit2,EPGE_NV_AB_BYTE1BIT2_SIZE);
        memcpy(nv_balance_info.byte1bit1, balance_info->byte1bit1,EPGE_NV_AB_BYTE1BIT1_SIZE);
        memcpy(nv_balance_info.byte1bit0, balance_info->byte1bit0,EPGE_NV_AB_BYTE1BIT0_SIZE);
    }
    status = NVRAM_PutAccountBalanceInfoEx(&nv_balance_info);
    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutAccountBalanceInfoEx", "Exit"));
    return status;
}
#endif /*EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX*/

STATUS  STORAGE_API_PutAccountBalanceInfo(
    _in_ NVRAM_ACCOUNT_BALANCE_INFO *balance_info)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutAccountBalanceInfo", "Entry"));

    if (balance_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutAccountBalanceInfo(balance_info);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutAccountBalanceInfo", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetAccountBalanceInfo(
    _out_ NVRAM_ACCOUNT_BALANCE_INFO *balance_info)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetAccountBalanceInfo", "Entry"));

    if (balance_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetAccountBalanceInfo(balance_info);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetAccountBalanceInfo", "Exit"));

    return status;
}
#endif /* FEATURE_ACCOUNT_BALANCE */

STATUS  STORAGE_API_GetLowBalanceInfo(_out_ NVRAM_LOW_BALANCE_INFO *low_balance_info)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetLowBalanceInfo", "Entry"));

    if (low_balance_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetLowBalanceInfo(low_balance_info);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetLowBalanceInfo", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutLowBalanceInfo(_in_ NVRAM_LOW_BALANCE_INFO *low_balance_info)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutLowBalanceInfo", "Entry"));

    if (low_balance_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutLowBalanceInfo(low_balance_info);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutLowBalanceInfo", "Exit"));

    return status;
}

#ifdef ENABLE_ADV_REMIND_SUPPORT
STATUS  STORAGE_API_PutReminderAttributes(
    _in_ STORAGE_NVRAM_REMINDER_ATTRIBUTES *rem_attributes)
{
    STATUS status = ERROR;
    NVRAM_REMINDER_ATTRIBUTES attributes = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutReminderAttributes", "Entry"));

    if (rem_attributes == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    attributes.consider_conflict_interval = rem_attributes->consider_conflict_interval;
    attributes.conflict_interval = rem_attributes->conflict_interval;

    status = NVRAM_PutReminderAttributes(&attributes);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutReminderAttributes", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetReminderAttributes(
    _out_ STORAGE_NVRAM_REMINDER_ATTRIBUTES *rem_attributes)
{
    STATUS status = ERROR;
    NVRAM_REMINDER_ATTRIBUTES attributes = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetReminderAttributes", "Entry"));

    if (rem_attributes == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetReminderAttributes(&attributes);

    if (status == OK)
    {
        rem_attributes->consider_conflict_interval = attributes.consider_conflict_interval;
        rem_attributes->conflict_interval = attributes.conflict_interval;
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetReminderAttributes", "Exit"));

    return status;
}
#endif /* ENABLE_ADV_REMIND_SUPPORT */

/* 54 Setter & Getter APIs for Girgit EMM Config */
STATUS  STORAGE_API_PutGirgitEMM(_in_ NVRAM_GIRGIT_EMM *nvram_girgit_emm,
                                   _in_ USHORT nvram_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutGirgitEMM", "Entry"));

    if (nvram_girgit_emm == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutGirgitEMM(nvram_girgit_emm, nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutGirgitEMM", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetGirgitEMM(_out_ NVRAM_GIRGIT_EMM *nvram_girgit_emm,
                                   _in_ USHORT nvram_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetGirgitEMM", "Entry"));

    if (nvram_girgit_emm == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetGirgitEMM(nvram_girgit_emm, nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetGirgitEMM", "Exit"));

    return status;
}

/* 55 Setter & Getter APIs for Profile Service List */
STATUS  STORAGE_API_PutProfileServiceList(NVRAM_PROFILE_SERVICE_LIST* profile_service_list,
                                            USHORT nvram_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutProfileServiceList", "Entry"));

    if (profile_service_list == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutProfileServiceList(profile_service_list, nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutProfileServiceList", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetProfileServiceList(NVRAM_PROFILE_SERVICE_LIST* profile_service_list,
                                            USHORT nvram_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetProfileServiceList", "Entry"));

    if (profile_service_list == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetProfileServiceList( profile_service_list, nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetProfileServiceList", "Exit"));

    return status;
}

/* 56 Setter & Getter APIs for Auto Fav Config */
STATUS  STORAGE_API_PutAutoFavConfig(_in_ NVRAM_AUTO_FAV_CONFIG *auto_fav_config)
{
    STATUS status = ERROR;

#ifdef FEATURE_AUTO_FAVOURITES
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutAutoFavConfig", "Entry"));

    if (auto_fav_config == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutAutoFavConfig(auto_fav_config);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutAutoFavConfig", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS  STORAGE_API_GetAutoFavConfig(_out_ NVRAM_AUTO_FAV_CONFIG *auto_fav_config)
{
    STATUS status = ERROR;

#ifdef FEATURE_AUTO_FAVOURITES

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetAutoFavConfig", "Entry"));

    if (auto_fav_config == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetAutoFavConfig(auto_fav_config);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetAutoFavConfig", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

/* 58 Setter & Getter APIs for Wifi Related Information*/
STATUS  STORAGE_API_PutWifiInformation(_in_ NVRAM_WIFI_INFO *wifi_info,_in_ USHORT nvram_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutWifiInformation", "Entry"));

    if (wifi_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutWifiInformation(wifi_info,nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutWifiInformation", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetWifiInformation(_out_ NVRAM_WIFI_INFO *wifi_info,_in_ USHORT nvram_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetWifiInformation", "Entry"));

    if (wifi_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetWifiInformation(wifi_info,nvram_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetWifiInformation", "Exit"));

    return status;
}

/* 57 Setter & Getter APIs for Upnp Device Settings */
STATUS  STORAGE_API_PutUpnpDeviceSetings(_in_ NVRAM_UPNP_DEVICE_SETTINGS *nvram_upnp_settings)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutUpnpDeviceSetings", "Entry"));

    if (nvram_upnp_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutUpnpDeviceSetings(nvram_upnp_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutUpnpDeviceSetings", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetUpnpDeviceSetings(
    _out_ NVRAM_UPNP_DEVICE_SETTINGS *nvram_upnp_settings)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetUpnpDeviceSetings", "Entry"));

    if (nvram_upnp_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetUpnpDeviceSetings(nvram_upnp_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetUpnpDeviceSetings", "Exit"));

    return status;
}


/* 57 Setter & Getter APIs for BT Adapter Device Settings */
STATUS  STORAGE_API_PutBTAdapterDeviceSettings(_in_ NVRAM_BT_ADAPTER_DEVICE_SETTINGS *nvram_bt_adapter_device_settings)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutBTAdapterDeviceSettings", "Entry"));

    if (nvram_bt_adapter_device_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutBTAdapterDeviceSettings(nvram_bt_adapter_device_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutBTAdapterDeviceSettings", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetBTAdapterDeviceSettings(
    _out_ NVRAM_BT_ADAPTER_DEVICE_SETTINGS *nvram_bt_adapter_device_settings)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetBTAdapterDeviceSettings", "Entry"));

    if (nvram_bt_adapter_device_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetBTAdapterDeviceSettings(nvram_bt_adapter_device_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetBTAdapterDeviceSettings", "Exit"));

    return status;
}


/* 59 Setter & Getter APIs for Prepaid Service Expiration Info */
STATUS  STORAGE_API_PutPrepaidServiceExpirationInfo(
    _in_ NVRAM_PREPAID_SERVICE_EXPIRATION *exp_info)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutPrepaidServiceExpirationInfo", "Entry"));

    if (exp_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutPrepaidServiceExpirationInfo(exp_info);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutPrepaidServiceExpirationInfo", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetPrepaidServiceExpirationInfo(
    _out_ NVRAM_PREPAID_SERVICE_EXPIRATION *exp_info)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetPrepaidServiceExpirationInfo", "Entry"));

    if (exp_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetPrepaidServiceExpirationInfo(exp_info);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetPrepaidServiceExpirationInfo", "Exit"));

    return status;
}

/* 59 Setter & Getter APIs for Prepaid Service Expiration Info */
STATUS  STORAGE_API_GetCUGGroupInfo(NVRAM_CUG_EPG_INFO* nv_cug_epg_info)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetCUGGroupInfo", "Entry"));

    if (nv_cug_epg_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetCUGGroupInfo(nv_cug_epg_info);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetCUGGroupInfo", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutCUGGroupInfo(NVRAM_CUG_EPG_INFO* nv_cug_epg_info)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutCUGGroupInfo", "Entry"));

    if (nv_cug_epg_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutCUGGroupInfo(nv_cug_epg_info);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutCUGGroupInfo", "Exit"));

    return status;
}



STATUS  STORAGE_API_GetCorruptionInfo(_out_ NVRAM_CORRUPTION_INFO *corruption_info)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetCorruptionInfo", "Entry"));

    if (corruption_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetCorruptionInfo(corruption_info);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetCorruptionInfo", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutCorruptionInfo(_in_ NVRAM_CORRUPTION_INFO *corruption_info)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutCorruptionInfo", "Entry"));

    if (corruption_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_PutCorruptionInfo(corruption_info);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutCorruptionInfo", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}


STATUS  STORAGE_API_InitializeBookedProgramDataToDefault(NVRAM_BOOKED_PROGRAM *booked_program)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_InitializeBookedProgramDataToDefault", "Entry"));

    if (booked_program == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = STORAGECONFIG_BookedProgramDataToDefault(booked_program);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_InitializeBookedProgramDataToDefault", "Exit"));

    return status;
}

XSTATUS  STORAGE_API_ResetBookedEventFromPPVHistory(_in_ XPROGHANDLE program_handle)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_ResetBookedEventFromPPVHistory", "Entry"));

    if (program_handle == XPROGHANDLE_ILLEGAL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NvReset_ResetBookedEventFromPPVHistory(program_handle);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_ResetBookedEventFromPPVHistory", "Exit"));

    return status;
}

STATUS  STORAGE_API_SetLNBConfigEx(_in_ USHORT ts_index,_in_ LNB_CONFIG_EX *lnb,
                                   _in_ USHORT orbital_position,_in_ UBYTE west_east_flag,
                                            _in_ UBYTE diseqc_port_mapped, USHORT satcr_no)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_SetLNBConfigEx", "Entry"));

    if (lnb == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NvReset_SetLNBConfigExWithCore(ts_index, lnb, orbital_position,
        west_east_flag, diseqc_port_mapped, satcr_no);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutSecondaryPinControl", "Exit"));

    return status;
}

void  STORAGE_API_ResetBlockedToDefault(void)
{
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_ResetBlockedToDefault", "Entry"));

    NvReset_ResetBlockedToDefault();

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_ResetBlockedToDefault", "Exit"));
}

void  STORAGE_API_ResetFavouritesToDefault(void)
{
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_ResetFavouritesToDefault", "Entry"));

    NvReset_ResetFavouritesToDefault(E_NV_ALL_FIELD_MASK);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_ResetFavouritesToDefault", "Exit"));
}

void  STORAGE_API_ResetNonActiveConfigLNBExToNoneWithCore(void)
{
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_ResetNonActiveConfigLNBExToNoneWithCore", "Entry"));

    NvReset_NonActiveConfigLNBExToNoneWithCore();

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_ResetNonActiveConfigLNBExToNoneWithCore", "Exit"));
}

STATUS  STORAGE_API_SetAudioOutputPreference(_in_ STORAGE_DIGITAL_AUDIO_DEVICE audio_device ,
    _in_ UBYTE audio_preference)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_SetAudioOutputPreference", "Entry"));

    status = NvUtil_SetAudioOutputPreference(audio_device, audio_preference);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_SetAudioOutputPreference", "Exit"));

    return status;
}

STATUS  STORAGE_API_SetAudioOutputDelay(_in_ STORAGE_DIGITAL_AUDIO_DEVICE audio_device ,_in_ USHORT delay)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_SetAudioOutputDelay", "Entry"));

    status = NvUtil_SetAudioOutputDelay(audio_device ,delay);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_SetAudioOutputDelay", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetDolbyDecoderSupport(_in_ STORAGE_DIGITAL_AUDIO_DEVICE audio_device ,
    _out_  BOOLEAN *dd_decoder_present,_out_ DIGITAL_AUDIO_OUTPUT_FORMAT *audio_device_support,
    _out_ OPMODE_SUPPORT *op_mode_switching)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetDolbyDecoderSupport", "Entry"));

    status = NvUtil_GetDolbyDecoderSupport(audio_device, dd_decoder_present,
        audio_device_support, op_mode_switching);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetDolbyDecoderSupport", "Exit"));

    return status;
}

STATUS STORAGE_API_GetWishList(_out_ NVRAM_WISH_LIST_ITEM *wish_list_item)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetWishList", "Entry"));

    if (wish_list_item == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetWishList(wish_list_item);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetWishList", "Exit"));

    return status;
}

STATUS STORAGE_API_PutWishList(_in_ NVRAM_WISH_LIST_ITEM *wish_list_item)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutWishList", "Entry"));

    if (wish_list_item == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutWishList(wish_list_item);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutWishList", "Exit"));

    return status;
}

STATUS STORAGE_API_PutWishListItem(_in_ NVRAM_WISH_LIST_ITEM *wish_list_item,
    _in_ USHORT nv_idx)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutWishListItem", "Entry"));

    if (wish_list_item == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutWishListItem(wish_list_item, nv_idx);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutWishListItem", "Exit"));

    return status;
}

STATUS STORAGE_API_GetWishListItem(_out_ NVRAM_WISH_LIST_ITEM *wish_list_item,
    _in_ USHORT nv_idx)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetWishListItem", "Entry"));

    if (wish_list_item == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetWishListItem(wish_list_item, nv_idx);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetWishListItem", "Exit"));

    return status;
}

STATUS STORAGE_API_GetFrontEndConfiguration(_in_ USHORT count,
    _out_ NVRAM_FRONTEND_CONFIGURATION *nv_config)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetFrontEndConfiguration", "Entry"));

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

    if (nv_config == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetFrontEndConfiguration(count, nv_config);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetFrontEndConfiguration", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS STORAGE_API_SetFrontEndConfiguration(_in_ USHORT count,
    _in_ NVRAM_FRONTEND_CONFIGURATION *nv_config)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_SetFrontEndConfiguration", "Entry"));

    if (nv_config == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_SetFrontEndConfiguration(count, nv_config);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_SetFrontEndConfiguration", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS STORAGE_API_GetNetworkConnectionPath(_out_ NVRAM_NETWORK_CONNECTION_PATH *nv_config, _in_ USHORT nv_idx)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetNetworkConnectionPath", "Entry"));

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

    if (nv_config == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
	status = NVRAM_GetNetworkConnectionPath(nv_idx, nv_config);
#else
    status = ILLEGAL_FEATURE;
#endif

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetNetworkConnectionPath", "Exit"));

    return status;
}

STATUS STORAGE_API_SetNetworkConnectionPath(_in_ NVRAM_NETWORK_CONNECTION_PATH *nv_config, _in_ USHORT nv_idx)
{
	STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_SetNetworkConnectionPath", "Entry"));

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

    if (nv_config == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

	status = NVRAM_SetNetworkConnectionPath(nv_idx, nv_config);
#else
    status = ILLEGAL_FEATURE;
#endif

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
    " STORAGE_API_SetNetworkConnectionPaths", "Exit"));

    return status;
}


STATUS STORAGE_API_GetServerURL(_out_ NVRAM_SERVER_URL_INFO *nv_url_info,
    _in_ USHORT client_index)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetServerURL", "Entry"));

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

    if (nv_url_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetServerURL(nv_url_info, client_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetServerURL", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS STORAGE_API_PutServerURL(_in_ NVRAM_SERVER_URL_INFO *nv_url_info,
    _in_ USHORT client_index)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutServerURL", "Entry"));

    if (nv_url_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutServerURL(nv_url_info, client_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutServerURL", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
STATUS STORAGE_API_GetQrcodeURL(_out_ NVRAM_QRCODE_URL_INFO *nv_url_info)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetQrcodeURL", "Entry"));

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

    if (nv_url_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetQrcodeURL(nv_url_info);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetQrcodeURL", "Exit"));
#else

    status = ILLEGAL_FEATURE;

#endif

    return status;
}

STATUS STORAGE_API_PutQrcodeURL(_in_ NVRAM_QRCODE_URL_INFO *nv_url_info)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutQrcodeURL", "Entry"));
    if (nv_url_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutQrcodeURL(nv_url_info);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutQrcodeURL", "Exit"));

#else

    status = ILLEGAL_FEATURE;

#endif

    return status;
}
#endif

STATUS STORAGE_API_GetCustomOSDSettings(_out_ NVRAM_CUSTOM_OSD_SETTINGS *OSDSettings)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetCustomOSDSettings", "Entry"));

    if (OSDSettings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetCustomOSDSettings(OSDSettings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetCustomOSDSettings", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;

}

STATUS STORAGE_API_PutCustomOSDSettings(_in_ NVRAM_CUSTOM_OSD_SETTINGS *OSDSettings)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutCustomOSDSettings", "Entry"));

    if (OSDSettings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutCustomOSDSettings(OSDSettings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutCustomOSDSettings", "Exit"));

#else
    status = ILLEGAL_FEATURE;
#endif

    return status;

}

STATUS STORAGE_API_GetAppMenuBlockConfig(_out_ NVRAM_APP_MENU_BLOCK_CONFIG *block_config)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetAppMenuBlockConfig", "Entry"));

    if (block_config == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetAppMenuBlockConfig(block_config);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetAppMenuBlockConfig", "Exit"));

#else
    status = ILLEGAL_FEATURE;
#endif

    return status;

}

STATUS STORAGE_API_PutAppMenuBlockConfig(_in_ NVRAM_APP_MENU_BLOCK_CONFIG *block_config)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutAppMenuBlockConfig", "Entry"));

    if (block_config == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutAppMenuBlockConfig(block_config);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutAppMenuBlockConfig", "Exit"));

#else
    status = ILLEGAL_FEATURE;
#endif

    return status;

}

STATUS STORAGE_API_GetActiveVideoOutputPorts(_out_ NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *video_ports)
{
    STATUS status = ERROR;

#ifdef FEATURE_HDSUPPORT
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetActiveVideoOutputPorts", "Entry"));

    if (video_ports == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetActiveVideoOutputPorts(video_ports);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetActiveVideoOutputPorts", "Exit"));

#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS STORAGE_API_SetActiveVideoOutputPorts(_in_ NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *video_ports)
{
    STATUS status = ERROR;

#ifdef FEATURE_HDSUPPORT
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_SetActiveVideoOutputPorts", "Entry"));

    if (video_ports == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_SetActiveVideoOutputPorts(video_ports);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_SetActiveVideoOutputPorts", "Exit"));

#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS STORAGE_API_GetPlaybackControlSettings(_out_ NVRAM_PLAYBACK_CONTROL_SETTINGS *playback_control_settings)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetPlaybackControlSettings", "Entry"));

    if (playback_control_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetPlaybackControlSettings(playback_control_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetPlaybackControlSettings", "Exit"));

#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS STORAGE_API_PutPlaybackControlSettings(_in_ NVRAM_PLAYBACK_CONTROL_SETTINGS *playback_control_settings)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutPlaybackControlSettings", "Entry"));

    if (playback_control_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutPlaybackControlSettings(playback_control_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutPlaybackControlSettings", "Exit"));

#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS STORAGE_API_GetSystemSettings(_out_ NVRAM_SYSTEM_SETTINGS *nvram_system_settings)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "STORAGE_API_GetSystemSettings", "Entry"));

    if (nvram_system_settings == NULL)
    {
        STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "STORAGE_API_GetSystemSettings", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetSystemSettings(nvram_system_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "STORAGE_API_GetSystemSettings", "Exit"));

    return status;
}

STATUS STORAGE_API_PutSystemSettings(_in_ NVRAM_SYSTEM_SETTINGS *nvram_system_settings)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        " STORAGE_API_PutSystemSettings", "Entry"));

    if (nvram_system_settings == NULL)
    {
        STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            " STORAGE_API_PutSystemSettings", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutSystemSettings(nvram_system_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "STORAGE_API_PutSystemSettings", "Exit"));

    return status;
}

STATUS STORAGE_API_PutEpgAdsConfig(_in_ STORAGE_EPG_ADS_CONFIG *epg_ads_config)
{
    STATUS status = ERROR;
#ifdef FEATURE_EPG_ADS
    NVRAM_EPG_ADS_CONFIG nvram_epg_ads_config = {0};
    NVRAM_BOOTUP_AD_CONFIG nv_bootup_ad_config = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutEpgAdsConfig", "Entry"));

    if (epg_ads_config == NULL)
    {
        STORAGE_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," STORAGE_API_PutEpgAdsConfig","epg_ads_config is NULL "));
        STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE," STORAGE_API_PutEpgAdsConfig", "Exit"));
        return ILLEGAL_PARAMETER;
    }

    if (epg_ads_config->commit_mask & BOOTUP_AD_CONFIG_MASK == BOOTUP_AD_CONFIG_MASK)
    {
        nv_bootup_ad_config.ad_duration = epg_ads_config->ad_duration;
        status = NVRAM_PutBootupAdConfig(&nv_bootup_ad_config);
    }
    /* As of now, there is no commit mask for "acquisition_req" param as it was legacy code. Hence not added any new CommitMask for
    the legacy members. If we comeup with a requirement to change both "ad_duration" & "acquisition_req", then the below 'else' shall be modified
    to check the commit mask for EpgAdsConfig too.	For now, adding it directly in 'else' part without CommitMask condtion check */
    else
    {
        nvram_epg_ads_config.acquisition_req = epg_ads_config->acquisition_req;
        status = NVRAM_PutEpgAdsConfig(&nvram_epg_ads_config);
    }
#else
    STORAGE_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," STORAGE_API_PutEpgAdsConfig ","FEATURE_EPG_ADS is not supported "));
    status = ILLEGAL_FEATURE;
#endif

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutEpgAdsConfig", "Exit"));

    return status;
}

STATUS STORAGE_API_GetEpgAdsConfig(_out_ STORAGE_EPG_ADS_CONFIG *epg_ads_config)
{
    STATUS status = ERROR;
#ifdef FEATURE_EPG_ADS
    NVRAM_EPG_ADS_CONFIG nvram_epg_ads_config = {0};
    NVRAM_BOOTUP_AD_CONFIG nv_bootup_ad_config = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetEpgAdsConfig", "Entry"));

    if (epg_ads_config == NULL)
    {
        STORAGE_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," STORAGE_API_GetEpgAdsConfig ","epg_ads_config is NULL "));
        STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE," STORAGE_API_GetEpgAdsConfig", "Exit"));
        return ILLEGAL_PARAMETER;
    }

    if (TRUE == NVRAM_IsItemAvailable(E_NV_BOOTUP_AD_CONFIG))
    {
        status = NVRAM_GetBootupAdConfig(&nv_bootup_ad_config);
	  if (OK == status)
	  {
	  	epg_ads_config->ad_duration = nv_bootup_ad_config.ad_duration;
	  }
    }

    if (TRUE == NVRAM_IsItemAvailable(E_NV_EPG_ADS_CONFIG))
    {
        status = NVRAM_GetEpgAdsConfig(&nvram_epg_ads_config);
        if (status == OK)
        {
            epg_ads_config->acquisition_req = nvram_epg_ads_config.acquisition_req;
        }
        else
        {
         /* if NVRAM read fails get the default client values */
            epg_ads_config->acquisition_req = CLIENT_IsADAcquisitionRequiredOnBootUp();
            status = OK;
        }
    }
#else
    STORAGE_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," STORAGE_API_GetEpgAdsConfig","FEATURE_EPG_ADS is not supported "));
    status = ILLEGAL_FEATURE;
#endif

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetEpgAdsConfig", "Exit"));

    return status;
}

STATUS STORAGE_API_PutSDOSDSafeArea(_in_ STORAGE_SD_OSD_SAFE_AREA *osd_area)
{
    STATUS status = ERROR;
    NVRAM_SD_OSD_SAFE_AREA nvram_osd_safe_area = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutSDOSDSafeArea", "Entry"));

    if (osd_area == NULL)
    {
        STORAGE_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," STORAGE_API_PutSDOSDSafeArea ","osd_area is NULL "));
        STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE," STORAGE_API_PutSDOSDSafeArea", "Exit"));
        return ILLEGAL_PARAMETER;
    }

    nvram_osd_safe_area.x_co_ordinate = osd_area->x_co_ordinate;
    nvram_osd_safe_area.y_co_ordinate = osd_area->y_co_ordinate;
    nvram_osd_safe_area.width         = osd_area->width;
    nvram_osd_safe_area.height        = osd_area->height;

    status = NVRAM_PutSDOSDSafeArea(&nvram_osd_safe_area);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutSDOSDSafeArea", "Exit"));

    return status;
}

STATUS STORAGE_API_GetSDOSDSafeArea(_out_ STORAGE_SD_OSD_SAFE_AREA *osd_area)
{
    STATUS status = ERROR;
    NVRAM_SD_OSD_SAFE_AREA nvram_osd_safe_area = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetSDOSDSafeArea", "Entry"));

    if (osd_area == NULL)
    {
        STORAGE_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," STORAGE_API_GetSDOSDSafeArea ","osd_area is NULL "));
        STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE," STORAGE_API_GetSDOSDSafeArea", "Exit"));
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetSDOSDSafeArea(&nvram_osd_safe_area);
    if (status == OK)
    {
        osd_area->x_co_ordinate = nvram_osd_safe_area.x_co_ordinate;
        osd_area->y_co_ordinate = nvram_osd_safe_area.y_co_ordinate;
        osd_area->width         = nvram_osd_safe_area.width;
        osd_area->height        = nvram_osd_safe_area.height;
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetSDOSDSafeArea", "Exit"));

    return status;
}

#ifdef ENGINE_PVR_TO_DVRLITE_STACK_MIGRATION
STATUS STORAGE_API_GetPVRToDVRLITEMapperBit(_out_ BOOLEAN *bit_value)
{
    STATUS  status      = ERROR;
    NVRAM_GENERAL_SETTINGS general_settings = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            " STORAGE_API_GetPVRToDVRLITEMapperBit", "Entry"));

    if (bit_value == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetGeneralSettings(&general_settings);
    if(status == OK)
    {
        *bit_value = (general_settings.ffs_list_start_index & PVR_TO_DVRLITE_MAPPER_MASK);
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "STORAGE_API_GetPVRToDVRLITEMapperBit", "Exit"));

    return status;
}

STATUS STORAGE_API_SetPVRToDVRLITEMapperBit(void)
{
    STATUS          status      = ERROR;
    NVRAM_GENERAL_SETTINGS general_settings = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            " STORAGE_API_SetPVRToDVRLITEMapperBit", "Entry"));

    status = NVRAM_GetGeneralSettings(&general_settings);
    if(status == OK)
    {
        general_settings.ffs_list_start_index |= PVR_TO_DVRLITE_MAPPER_MASK;
        status = NVRAM_PutGeneralSettings(&general_settings);
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "STORAGE_API_SetPVRToDVRLITEMapperBit", "Exit"));

    return status;
}
#endif

STATUS STORAGE_API_GetCustomServiceList(_out_ CUSTOM_SERVICE *custom_serv)
{
    STATUS status = ERROR;
    NVRAM_CUSTOM_SERVICE nv_custom_service[SAFE_ARRAY_SIZE(EPGE_NV_MAX_CUSTOM_SERVICES)] = {{0}};
    UBYTE indx = 0;
    UBYTE max_custom_serv = EPGE_NV_MAX_CUSTOM_SERVICES;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "STORAGE_API_GetCustomService", "Entry"));

    if (NULL == custom_serv)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetCustomServiceList(nv_custom_service);
    if (status == OK)
    {
        for (indx = 0; indx < max_custom_serv; indx++)
        {
            custom_serv[indx].purpose = nv_custom_service[indx].purpose;
            custom_serv[indx].id_type = nv_custom_service[indx].id_type;
            custom_serv[indx].service_identifier = nv_custom_service[indx].service_identifier;
        }
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "STORAGE_API_GetCustomService", "Exit"));
    return status;
}

STATUS STORAGE_API_PutCustomServiceList(_in_ CUSTOM_SERVICE *custom_serv)
{
    STATUS status = ERROR;
    UBYTE indx = 0;
    NVRAM_CUSTOM_SERVICE nv_custom_serv[SAFE_ARRAY_SIZE(EPGE_NV_MAX_CUSTOM_SERVICES)] = {{0}};
    UBYTE max_custom_serv = EPGE_NV_MAX_CUSTOM_SERVICES;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "STORAGE_API_PutCustomService", "Entry"));

    if (NULL == custom_serv)
    {
        return ILLEGAL_PARAMETER;
    }

    for (indx = 0; indx < max_custom_serv; indx++)
    {
        nv_custom_serv[indx].purpose = custom_serv[indx].purpose;
        nv_custom_serv[indx].id_type = custom_serv[indx].id_type;
        nv_custom_serv[indx].service_identifier = custom_serv[indx].service_identifier;
    }
    status = NVRAM_PutCustomServiceList(nv_custom_serv);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "STORAGE_API_PutCustomService", "Exit"));
    return status;
}

STATUS STORAGE_API_GetBoxPurchaseMode(_out_ UBYTE *box_mode)
{
    STATUS status = ERROR;
    NVRAM_BOX_PURCHASE_MODE nv_box_mode = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "STORAGE_API_GetBoxPurchaseMode", "Entry"));

    if (NULL == box_mode)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetBoxPurchaseMode(&nv_box_mode);
    if (status == OK)
    {
        *box_mode = nv_box_mode.box_purchase_mode;
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "STORAGE_API_GetBoxPurchaseMode", "Exit"));
    return status;
}

STATUS STORAGE_API_PutBoxPurchaseMode(_in_ UBYTE box_mode)
{
    STATUS status = ERROR;
    NVRAM_BOX_PURCHASE_MODE nv_box_mode = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "STORAGE_API_PutBoxPurchaseMode", "Entry"));

    nv_box_mode.box_purchase_mode = box_mode;
    status = NVRAM_PutBoxPurchaseMode(&nv_box_mode);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "STORAGE_API_PutBoxPurchaseMode", "Exit"));
    return status;
}

/* Setter & Getter APIs for Startup Service Ex */
STATUS STORAGE_API_PutStartUpServiceEx(_in_ STORAGE_STARTUP_SERVICE_EX *startup_service_ex)
{
    STATUS status = ERROR;
    NVRAM_STARTUP_SERVICE_EX nv_startup_srv_ex = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "STORAGE_API_PutStartUpServiceEx", "Entry"));

    if (startup_service_ex == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    nv_startup_srv_ex.is_updated_via_emm = startup_service_ex->is_updated_via_emm;

    status = NVRAM_PutStartUpServiceEx(&nv_startup_srv_ex);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "STORAGE_API_PutStartUpServiceEx", "Exit"));

    return status;
}

STATUS STORAGE_API_GetStartUpServiceEx(_out_ STORAGE_STARTUP_SERVICE_EX *startup_service_ex)
{
    STATUS status = ERROR;
    NVRAM_STARTUP_SERVICE_EX nv_startup_srv_ex = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetStartUpServiceEx", "Entry"));

    if (startup_service_ex == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetStartUpServiceEx(&nv_startup_srv_ex);
    if (OK == status)
    {
        startup_service_ex->is_updated_via_emm = nv_startup_srv_ex.is_updated_via_emm;
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetStartUpServiceEx", "Exit"));

    return status;
}

#ifdef FEATURE_TIME_BASED_BLOCK
STATUS STORAGE_API_GetTimeBasedBlockConfig(_out_ STORAGE_TIME_BASED_BLOCK_CONFIG *time_based_block_config,_in_ USHORT slot_index)
{
    STATUS status = ERROR;
    NVRAM_TIME_BASED_BLOCKED_CONFIG nv_time_based_block_config = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "STORAGE_API_GetTimeBasedBlockConfig", "Entry"));

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    if (time_based_block_config == NULL)
    {
        STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "STORAGE_API_GetTimeBasedBlockConfig", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetTimeBasedBlockConfig(&nv_time_based_block_config,slot_index);
    if (status == OK)
    {
        time_based_block_config->enabled    = nv_time_based_block_config.enabled;
        time_based_block_config->block_mode = nv_time_based_block_config.block_mode;
        time_based_block_config->recurrence_mode= nv_time_based_block_config.recurrence_mode;
        time_based_block_config->repeat_days= nv_time_based_block_config.repeat_days;
        time_based_block_config->start_time = nv_time_based_block_config.start_time;
        time_based_block_config->end_time   = nv_time_based_block_config.end_time;
    }
#else
    status = ILLEGAL_FEATURE;
#endif

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "STORAGE_API_GetTimeBasedBlockConfig", "Exit"));

    return status;
}

STATUS STORAGE_API_PutTimeBasedBlockConfig(_in_ STORAGE_TIME_BASED_BLOCK_CONFIG *time_based_block_config,_in_ USHORT slot_index)
{
    STATUS status = ERROR;
    NVRAM_TIME_BASED_BLOCKED_CONFIG nv_time_based_block_config = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        " STORAGE_API_PutTimeBasedBlockConfig", "Entry"));

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    if (time_based_block_config == NULL)
    {
        STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            " STORAGE_API_PutTimeBasedBlockConfig", "Exit"));

        return ILLEGAL_PARAMETER;
    }

    nv_time_based_block_config.enabled = time_based_block_config->enabled;
    nv_time_based_block_config.block_mode = time_based_block_config->block_mode;
    nv_time_based_block_config.recurrence_mode = time_based_block_config->recurrence_mode;
    nv_time_based_block_config.repeat_days = time_based_block_config->repeat_days;
    nv_time_based_block_config.start_time = time_based_block_config->start_time;
    nv_time_based_block_config.end_time = time_based_block_config->end_time;

    status = NVRAM_PutTimeBasedBlockConfig(&nv_time_based_block_config,slot_index);
#else
    status = ILLEGAL_FEATURE;
#endif

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "STORAGE_API_PutTimeBasedBlockConfig", "Exit"));

    return status;
}
#endif/*FEATURE_TIME_BASED_BLOCK*/

#ifdef FEATURE_SKIPPED_SERVICE
STATUS  STORAGE_API_GetSkippedChannelList(_out_ SKIPPED_CHANNEL *skipped_channel_list)
{
    STATUS status = ERROR;
    USHORT idx = 0;
    NVRAM_SKIPPED_CHANNEL nv_skipped_channel_list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_SKIPPED_SERVICES)] = {{0}};
    USHORT max_skipped_services = EPGE_NV_MAX_SKIPPED_SERVICES;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetSkippedChannelList", "Entry"));

    if (NULL == skipped_channel_list)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetSkippedChannelList(nv_skipped_channel_list);

    if (OK == status)
    {
        for(; idx < max_skipped_services; ++idx) {
            skipped_channel_list[idx].user_id = nv_skipped_channel_list[idx].user_id;
            skipped_channel_list[idx].pseudo_ch = nv_skipped_channel_list[idx].pseudo_ch;
        }
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetSkippedChannelList", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutSkippedChannelList(_in_ const SKIPPED_CHANNEL *skipped_channel_list)
{
    STATUS status = ERROR;
    USHORT idx = 0;
    NVRAM_SKIPPED_CHANNEL nv_skipped_channel_list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_SKIPPED_SERVICES)] = {{0}};
    USHORT max_skipped_services = EPGE_NV_MAX_SKIPPED_SERVICES;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutSkippedChannelList", "Entry"));

    if (NULL == skipped_channel_list)
    {
        return ILLEGAL_PARAMETER;
    }

    for ( ; idx < max_skipped_services; ++idx)
    {
        nv_skipped_channel_list[idx].user_id = skipped_channel_list[idx].user_id;
        nv_skipped_channel_list[idx].pseudo_ch = skipped_channel_list[idx].pseudo_ch;
    }

    status = NVRAM_PutSkippedChannelList(nv_skipped_channel_list);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutSkippedChannelList", "Exit"));

    return status;
}
#endif /* FEATURE_SKIPPED_SERVICE */

STATUS STORAGE_API_GetDynamicFontDownlaodCfg(_out_ STORAGE_DYNAMIC_FONT_DOWNLOAD_CONFIG *font_download_cfg)
{
    STATUS status = ERROR;
    NVRAM_DYNAMIC_FONT_DOWNLOAD_CONFIG nv_font_download_cfg = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetDynamicFontDownlaodCfg", "Entry"));

    if (NULL != font_download_cfg)
    {
        status = NVRAM_GetDynamicFontDownloadCfg(&nv_font_download_cfg);
        if (OK == status)
        {
            font_download_cfg->to_downalod = nv_font_download_cfg.to_downalod;
        }
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetDynamicFontDownlaodCfg", "Exit"));

    return status;
}

STATUS STORAGE_API_PutDynamicFontDownlaodCfg(_in_ STORAGE_DYNAMIC_FONT_DOWNLOAD_CONFIG *font_download_cfg)
{
    STATUS status = ERROR;
    NVRAM_DYNAMIC_FONT_DOWNLOAD_CONFIG nv_font_download_cfg = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutDynamicFontDownlaodCfg", "Entry"));

    if (NULL != font_download_cfg)
    {
        nv_font_download_cfg.to_downalod = font_download_cfg->to_downalod;
        status = NVRAM_PutDynamicFontDownloadCfg(&nv_font_download_cfg);
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutDynamicFontDownlaodCfg", "Exit"));
    return status;
}


#ifdef ERROR_PERSIST_MEDIUM_NVRAM

STATUS  STORAGE_API_PutCriticalError(_in_ CRITICAL_ERROR *critical_error,
                                            _in_ USHORT slot_index)
{
    STATUS status = ERROR;
    NVRAM_CRITICAL_ERROR nvram_critical_error = {0, 0, {0}};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutCriticaltError", "Entry"));

    if (critical_error == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    nvram_critical_error.state = critical_error->state;
    memcpy(&(nvram_critical_error.error_message), &(critical_error->error_message), EPGE_NV_MAX_CRITICAL_ERROR_MSG_SIZE);

    status = NVRAM_PutCriticalError(&nvram_critical_error, slot_index);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutCriticaltError", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetCriticalError(_out_ CRITICAL_ERROR *critical_error,
                                            _in_ USHORT slot_index)
{
    STATUS status = ERROR;
    NVRAM_CRITICAL_ERROR nvram_critical_error = {0, 0, {0}};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetCriticalError", "Entry"));

    if (critical_error == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetCriticalError(&nvram_critical_error, slot_index);

    if(status == OK)
    {
        critical_error->state = nvram_critical_error.state;
        memcpy(&(critical_error->error_message), &(nvram_critical_error.error_message) , EPGE_NV_MAX_CRITICAL_ERROR_MSG_SIZE);
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetCriticalError", "Exit"));

    return status;
}

#endif /*ERROR_PERSIST_MEDIUM_NVRAM*/

#if defined (FEATURE_MEDIA_GATEWAY_CLIENT) || defined (FEATURE_MRDVR_SRS_CLIENT)

STATUS  STORAGE_API_GetMediaServerSettings(_out_ MEDIASERVER_SETTINGS* mediaserver_settings)
{
    STATUS status = ERROR;
    NVRAM_MEDIASERVER_SETTINGS nvram_mediaserver_settings = {0,{0},{0},{0}};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetMediaServerSettings", "Entry"));

    if (mediaserver_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetMediaServerSettings(&nvram_mediaserver_settings);

    if(status == OK)
    {
        mediaserver_settings->device_type = nvram_mediaserver_settings.device_type;
        memcpy(&(mediaserver_settings->device_udn), &(nvram_mediaserver_settings.device_udn) , EPGE_NV_MAX_UDN_SIZE);
        memcpy(&(mediaserver_settings->friendly_name), &(nvram_mediaserver_settings.friendly_name) , EPGE_NV_MAX_FRIENDLY_NAME_SIZE);
        memcpy(&(mediaserver_settings->device_uuid), &(nvram_mediaserver_settings.device_uuid) , EPGE_NV_MAX_UUID_SIZE);
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetMediaServerSettings", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutMediaServerSettings(_in_ MEDIASERVER_SETTINGS* mediaserver_settings)
{
     STATUS status = ERROR;
     NVRAM_MEDIASERVER_SETTINGS nvram_mediaserver_settings = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutMediaServerSettings", "Entry"));

    if (mediaserver_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    nvram_mediaserver_settings.device_type = mediaserver_settings->device_type;
    memcpy(&(nvram_mediaserver_settings.device_udn), &(mediaserver_settings->device_udn), EPGE_NV_MAX_UDN_SIZE);
    memcpy(&(nvram_mediaserver_settings.friendly_name), &(mediaserver_settings->friendly_name), EPGE_NV_MAX_FRIENDLY_NAME_SIZE);
    memcpy(&(nvram_mediaserver_settings.device_uuid), &(mediaserver_settings->device_uuid), EPGE_NV_MAX_UUID_SIZE);
    status = NVRAM_PutMediaServerSettings(&nvram_mediaserver_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutMediaServerSettings", "Exit"));

    return status;
}

#endif /*FEATURE_MEDIA_GATEWAY_CLIENT*/

STATUS STORAGE_API_GetWishListEx(_out_ NVRAM_WISH_LIST_EX_ITEM *wish_list_item)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetWishListEx", "Entry"));

    if (wish_list_item == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetWishListEx(wish_list_item);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetWishListEx", "Exit"));

    return status;
}

STATUS STORAGE_API_PutWishListEx(_in_ NVRAM_WISH_LIST_EX_ITEM *wish_list_item)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutWishListEx", "Entry"));

    if (wish_list_item == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutWishListEx(wish_list_item);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutWishListEx", "Exit"));

    return status;
}

STATUS STORAGE_API_PutWishListExItem(_in_ NVRAM_WISH_LIST_EX_ITEM *wish_list_item,
    _in_ USHORT nv_idx)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutWishListExItem", "Entry"));

    if (wish_list_item == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_PutWishListExItem(wish_list_item, nv_idx);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutWishListExItem", "Exit"));

    return status;
}

STATUS STORAGE_API_GetWishListExItem(_out_ NVRAM_WISH_LIST_EX_ITEM *wish_list_item,
    _in_ USHORT nv_idx)
{
    STATUS status = ERROR;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetWishListExItem", "Entry"));

    if (wish_list_item == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetWishListExItem(wish_list_item, nv_idx);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetWishListExItem", "Exit"));

    return status;
}
/**************************** End of NVRAM functionlity **********************/

/* Deletes a FFS file identified by file_id */
FFS_ERROR  STORAGE_API_DeleteFile(_in_ UBYTE* file_name)
{
    FFS_ERROR   status = FFS_ERR_PARAMETER;

#ifdef FEATURE_FFS
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," STORAGE_API_Delete", "Entry"));

    if (file_name == NULL)
    {
        return status;
    }

    status =	FFSINFDelete(file_name);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," STORAGE_API_Delete", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif
    return status;
}

/* Get the size of an FFS file identified by file_id    */
FFS_ERROR  STORAGE_API_GetFileSize(_in_ ULONG file_id, _out_ ULONG* file_size)
{
    FFS_ERROR   status = FFS_ERR_PARAMETER;

#ifdef FEATURE_FFS

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," STORAGE_API_GetFileSize", "Entry"));

    if (file_size == NULL)
    {
        return status;
    }

    status = FFSINFGetSize(file_id, file_size);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," STORAGE_API_GetFileSize", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif
    return status;
}

/* Gets the info of an already opened file, (file Id and file Size) of an FFS file identified by file_name    */
FFS_ERROR  STORAGE_API_GetFileInfo(_in_ UBYTE *file_name, _out_ ULONG *file_id,
                            _out_ ULONG *file_size)
{
    FFS_ERROR   status = FFS_ERR_PARAMETER;

#ifdef FEATURE_FFS

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," STORAGE_API_GetFileInfo", "Entry"));

    if (file_name == NULL || file_size == NULL || file_id == NULL)
    {
        return status;
    }

    status = FFSINFGetFileInfo(file_name, file_id, file_size);
    FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE," STORAGE_API_GetFileInfo", "FFSINFGetFileInfo [%d]",status));
    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," STORAGE_API_GetFileInfo", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif
    return status;
}

/* Reads the FFS file identified by file_id, from "offset" bytes upto "size" bytes into "data"  */
FFS_ERROR  STORAGE_API_ReadFile(_in_ ULONG file_id, _in_ ULONG offset, _out_ UBYTE *data, _in_ ULONG* size)
{
    FFS_ERROR   status = FFS_ERR_PARAMETER;

#ifdef FEATURE_FFS

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," STORAGE_API_ReadFile", "Entry"));

    if (data == NULL || size == NULL)
    {
        return status;
    }

    status = FFSINFRead(file_id, offset, data, size);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," STORAGE_API_ReadFile", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

/* Write "data" to an FFS file identified by file_id, starting from "offset" bytes upto "size" */
FFS_ERROR  STORAGE_API_WriteFile(_in_ ULONG file_id, _in_ ULONG offset, _in_ UBYTE *data, _in_ ULONG size)
{
    FFS_ERROR   status = FFS_ERR_PARAMETER;

#ifdef FEATURE_FFS

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," STORAGE_API_WriteFile", "Entry"));

    if (data == NULL )
    {
        return status;
    }
    status = FFSINFWrite(file_id, offset, data, size);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," STORAGE_API_WriteFile", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif /* FEATURE_FFS */

    return status;
}

/* Opens the file with the given file name. */
FFS_ERROR  STORAGE_API_GetFile(_in_ UBYTE *file_name, _in_ OPEN_MODE file_open_mode, _in_ ULONG file_size,
                        _in_ BOOLEAN create, _out_ ULONG* file_id)
{
    FFS_ERROR status = FFS_ERR_PARAMETER;

#ifdef FEATURE_FFS
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," STORAGE_API_GetFile", "Entry"));

    if (file_name == NULL || file_id == NULL)
    {
        return status;
    }

    status = FFSINFGetFile(file_name, file_open_mode, file_size, create, file_id);
    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," STORAGE_API_GetFile", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif
    return status;
}

/*Get the contents of a file identified by file_name. This function allocates memory for file data and
returns the pointer to it.*/
FFS_ERROR  STORAGE_API_GetFileData(_in_ UBYTE *file_name, _out_ ULONG* size, _out_ UBYTE** data)
{
    FFS_ERROR status = FFS_ERR_PARAMETER;

#ifdef FEATURE_FFS

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," STORAGE_API_GetFileData", "Entry"));

    if(file_name == NULL || size == NULL)
    {
        return status;
    }

    *data = FFSINFGetFileData(file_name, size);

    if (*data != NULL)
        status = FFS_ERR_OK;

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," STORAGE_API_GetFileData", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif
    return status;
}

/* Closes the file with the given file ID */
FFS_ERROR  STORAGE_API_CloseFile(_in_ ULONG file_id)
{
    FFS_ERROR   status  = FFS_ERR_PARAMETER;

#ifdef FEATURE_FFS

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," STORAGE_API_CloseFile", "Entry"));

    status = FFSINFClose(file_id);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," STORAGE_API_CloseFile", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

FFS_ERROR  STORAGE_API_CreateDirectory(_in_ UBYTE *directory_name)
{
    FFS_ERROR   status  = FFS_ERR_PARAMETER;

#ifdef FEATURE_FFS

    if (directory_name == NULL)
    {
        return status;
    }

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"STORAGE_API_FFSINFCreateDirectory", "Entry"));

    status = FFSINFCreateDirectory(directory_name);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"STORAGE_API_FFSINFCreateDirectory", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

FFS_ERROR  STORAGE_API_DeleteDirectory(_in_ UBYTE *directory_name)
{
    FFS_ERROR   status  = FFS_ERR_PARAMETER;

#ifdef FEATURE_FFS

    if (directory_name == NULL)
    {
        return status;
    }

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," STORAGE_API_DeleteDirectory", "Entry"));

    status = FFSINFDeleteDirectory(directory_name);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," STORAGE_API_DeleteDirectory", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

ULONG  STORAGE_API_GetNumOfFiles(_in_ UBYTE *directory_name)
{
    ULONG       no_files = 0;

#ifdef FEATURE_FFS

    if (directory_name == NULL)
    {
        return no_files;
    }

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," STORAGE_API_GetNumOfFiles", "Entry"));

    no_files = FFSINFGetNumOfFiles(directory_name);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," STORAGE_API_GetNumOfFiles", "Exit"));
#else
    STORAGE_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE," STORAGE_API_GetNumOfFiles", "FEATURE_FFS is not supported "));
#endif

    return no_files;
}

FFS_ERROR  STORAGE_API_GetFileNames(_in_ UBYTE *directory_name,
    _in_out_ FFS_ACTIVE_FILES_INFO *active_file_info)
{
    FFS_ERROR   status  = FFS_ERR_PARAMETER;

#ifdef FEATURE_FFS

    if (directory_name == NULL)
    {
        return status;
    }

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," STORAGE_API_GetFileNames", "Entry"));

    status = FFSINFGetFileNames(directory_name, active_file_info);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," STORAGE_API_GetFileNames", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

UBYTE STORAGE_API_CheckSum(const void *data, USHORT len)
{
    UBYTE checkSum = 0;
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        " STORAGE_API_CheckSum", "Entry"));

    if ((NULL == data) || (0 == len))
    {
        STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            " STORAGE_API_CheckSum", "Exit"));
        return 0;
    }

    checkSum = CheckSum(data, len);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_CheckSum", "Exit"));
    return checkSum;
}

/* Retrieves the next cumulative spending limit reset date from NVRAM */
STATUS STORAGE_API_GetPPVConfiguration(_out_ STORAGE_PPV_CONFIGURATION *ppv_config)
{
    STATUS status = ERROR;
    NVRAM_PPV_CONFIGURATION nv_ppv_config = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        " STORAGE_API_GetPPVConfiguration", "Entry"));

    if (ppv_config == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetPPVConfiguration(&nv_ppv_config);
    if (status == OK)
    {
       ppv_config->next_csb_reset_date = nv_ppv_config.next_csb_reset_date;
    }

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        " STORAGE_API_GetPPVConfiguration", "Exit"));
    return status;
}

/* Store the next cumulative spending limit reset date to NVRAM */
STATUS STORAGE_API_SetPPVConfiguration(_in_ STORAGE_PPV_CONFIGURATION *ppv_config)
{
    STATUS status = ERROR;
    NVRAM_PPV_CONFIGURATION nv_ppv_config = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        " STORAGE_API_SetPPVConfiguration", "Entry"));

    if (ppv_config == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    nv_ppv_config.next_csb_reset_date = ppv_config->next_csb_reset_date;

    status = NVRAM_PutPPVConfiguration(&nv_ppv_config);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_SetPPVConfiguration", "Exit"));
    return status;
}


STATUS STORAGE_API_NvFETypesToFEArray(_in_ NVRAM_FRONT_END_TYPE nv_front_end_type,
    _out_ ULONG *front_end_types, _out_ USHORT *num_of_front_end)
{
    return NvUtil_NvFETypesToFEArray(nv_front_end_type, front_end_types, num_of_front_end);
}

STATUS STORAGE_API_GetEPGPrefLangSettings(_out_ STORAGE_EPG_PREF_LANG_SETTINGS *epg_pref_lang_settings)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_EPG_PREF_LANG_SETTINGS nv_epg_pref_lang_settings = { 0 };

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetEPGPrefLangSettings", "Entry"));

    if (epg_pref_lang_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetEPGPrefLangSettings(&nv_epg_pref_lang_settings);
    if(status == OK)
    {
        memcpy (epg_pref_lang_settings->epg_pref_language,nv_epg_pref_lang_settings.epg_pref_language, sizeof(epg_pref_lang_settings->epg_pref_language)) ;
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetEPGPrefLangSettings", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;

}

STATUS STORAGE_API_PutEPGPrefLangSettings(_in_ STORAGE_EPG_PREF_LANG_SETTINGS *epg_pref_lang_settings)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_EPG_PREF_LANG_SETTINGS nv_epg_pref_lang_settings = { 0 };

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutEPGPrefLangSettings", "Entry"));

    if (epg_pref_lang_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    memcpy (nv_epg_pref_lang_settings.epg_pref_language, epg_pref_lang_settings->epg_pref_language,sizeof(nv_epg_pref_lang_settings.epg_pref_language)) ;
    status = NVRAM_PutEPGPrefLangSettings(&nv_epg_pref_lang_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutEPGPrefLangSettings", "Exit"));

#else
    status = ILLEGAL_FEATURE;
#endif

    return status;

}

STATUS  STORAGE_API_PutStartUpServiceRef(_in_ SERVICE_REF *default_service)
{
    STATUS status = ERROR;
    NVRAM_STARTUP_SERVICE_REF nv_default_service = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
		" STORAGE_API_PutStartUpServiceRef", "Entry"));

    if (default_service == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    nv_default_service.service_id = default_service->service_id;
    nv_default_service.transport_stream_id = default_service->transport_stream_id;
    nv_default_service.original_network_id = default_service->original_network_id;

    status = NVRAM_PutStartUpServiceRef(&nv_default_service);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
		" STORAGE_API_PutStartUpServiceRef", "Exit"));
    return status;
}
#ifdef FEATURE_HDSUPPORT
STATUS STORAGE_API_PutPbitDCVideoMode (_in_ UBYTE video_mode)
{
	STATUS status = ERROR;
	NVRAM_PBIT_DC_VIDEO_MODE nv_video_mode = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
	" STORAGE_API_PutPbitDCVideoMode", "Entry"));

	nv_video_mode.restore_video_mode = video_mode;

	status = NVRAM_PutPbitDCVideoMode(&nv_video_mode);

	STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
		" STORAGE_API_PutPbitDCVideoMode", "Exit"));

	return status;
}

STATUS STORAGE_API_GetPbitDCVideoMode (_out_ UBYTE *video_mode)
{
	STATUS status = ERROR;
	NVRAM_PBIT_DC_VIDEO_MODE nv_video_mode = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
	" STORAGE_API_GetPbitDCVideoMode", "Entry"));

    if (video_mode == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

	status = NVRAM_GetPbitDCVideoMode(&nv_video_mode);
	if(status == OK)
	{
		*video_mode = nv_video_mode.restore_video_mode;
	}

	STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
		" STORAGE_API_GetPbitDCVideoMode", "Exit"));

	return status;
}
#endif /* FEATURE_HDSUPPORT */

STATUS  STORAGE_API_GetStartUpServiceRef(_in_ SERVICE_REF *default_service)
{
    STATUS status = ERROR;
	NVRAM_STARTUP_SERVICE_REF nv_default_service = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
		" STORAGE_API_GetStartUpServiceRef", "Entry"));

    if (default_service == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetStartUpServiceRef(&nv_default_service);
    if (status == OK)
    {
        default_service->service_id = nv_default_service.service_id ;
        default_service->transport_stream_id = nv_default_service.transport_stream_id;
        default_service->original_network_id = nv_default_service.original_network_id;
    }

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
		" STORAGE_API_GetStartUpServiceRef", "Exit"));
    return status;
}

STATUS  STORAGE_API_PutStartUpServRefEnableStatus(_in_ UBYTE is_startup_serv_ref_enabled)
{
    STATUS status = ERROR;
    NVRAM_STARTUP_SERVICE_ENABLE_STATUS nv_startup_srv_status = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "STORAGE_API_PutStartUpServRefEnableStatus", "Entry"));

    nv_startup_srv_status.is_startup_serv_enabled = is_startup_serv_ref_enabled;

    status = NVRAM_PutStartUpServRefEnableStatus(&nv_startup_srv_status);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "STORAGE_API_PutStartUpServRefEnableStatus", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetStartUpServRefEnableStatus(_out_ UBYTE *is_startup_serv_ref_enabled)
{
    STATUS status = ERROR;
    NVRAM_STARTUP_SERVICE_ENABLE_STATUS nv_startup_srv_status = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetStartUpServRefEnableStatus", "Entry"));

    if (is_startup_serv_ref_enabled == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetStartUpServRefEnableStatus(&nv_startup_srv_status);

    if (OK == status)
    {
        *is_startup_serv_ref_enabled = nv_startup_srv_status.is_startup_serv_enabled;
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetStartUpServRefEnableStatus", "Exit"));

    return status;
}

STATUS STORAGE_API_GetPrimeTimeFeatureStatus(_out_ UBYTE *enable_status)
{
    STATUS status = ERROR;
    NVRAM_PRIMETIME_SETTINGS nv_primetime_settings = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "STORAGE_API_GetPrimeTimeFeatureStatus", "Entry"));

    if (NULL == enable_status)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetPrimeTimeSettings(&nv_primetime_settings);
    if (status == OK)
    {
        *enable_status = nv_primetime_settings.is_enabled;
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "STORAGE_API_GetPrimeTimeFeatureStatus", "Exit"));
    return status;
}

STATUS STORAGE_API_PutPrimeTimeFeatureStatus(_in_ UBYTE enable_status)
{
    STATUS status = ERROR;
    NVRAM_PRIMETIME_SETTINGS nv_primetime_settings = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "STORAGE_API_PutPrimeTimeFeatureStatus", "Entry"));

    nv_primetime_settings.is_enabled = enable_status;
    status = NVRAM_PutPrimeTimeSettings(&nv_primetime_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "STORAGE_API_PutPrimeTimeFeatureStatus", "Exit"));
    return status;
}

STATUS STORAGE_API_GetPIPAutoLaunchStatus(_out_ UBYTE *enable_status)
{
    STATUS status = ERROR;
    NVRAM_PIP_SETTINGS nv_pip_settings = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "STORAGE_API_GetPIPAutoLaunchStatus", "Entry"));

    if (NULL == enable_status)
    {
        return ILLEGAL_PARAMETER;
    }
    status = NVRAM_GetPIPSettings(&nv_pip_settings);
    if (status == OK)
    {
        *enable_status = nv_pip_settings.is_autolaunch_enabled;
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "STORAGE_API_GetPIPAutoLaunchStatus", "Exit"));
    return status;
}

STATUS STORAGE_API_PutPIPAutoLaunchStatus(_in_ UBYTE enable_status)
{
    STATUS status = ERROR;
    NVRAM_PIP_SETTINGS nv_pip_settings = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "STORAGE_API_PutPIPAutoLaunchStatus", "Entry"));

    nv_pip_settings.is_autolaunch_enabled = enable_status;
    status = NVRAM_PutPIPSettings(&nv_pip_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "STORAGE_API_PutPIPAutoLaunchStatus", "Exit"));
    return status;
}

STATUS STORAGE_API_GetParentalSettings(_out_ STORAGE_PARENTAL_SETTINGS *parental_settings)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_PARENTAL_SETTINGS nv_parental_settings = { 0 };

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetParentalSettings", "Entry"));

    if (parental_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetParentalSettings(&nv_parental_settings);
    if(status == OK)
    {
        parental_settings->parental_rating = nv_parental_settings.parental_rating;
     }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetParentalSettings", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;

}

STATUS STORAGE_API_PutParentalSettings(_in_ STORAGE_PARENTAL_SETTINGS *parental_settings)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_PARENTAL_SETTINGS nv_parental_settings = { 0 };

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutParentalSettings", "Entry"));

    if (parental_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    nv_parental_settings.parental_rating = parental_settings->parental_rating;

    status = NVRAM_PutParentalSettings(&nv_parental_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutParentalSettings", "Exit"));

#else
    status = ILLEGAL_FEATURE;
#endif

    return status;

}

STATUS STORAGE_API_GetSatCRExtendedSettings(_out_ STORAGE_SATCR_EXTENDED_SETTINGS *satcr_extended_settings)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_SATCR_EXTENDED_SETTINGS nv_satcr_extended_settings = { 0 };

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetSatCRExtendedSettings", "Entry"));

    if (satcr_extended_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetSatCRExtendedSettings(&nv_satcr_extended_settings);
    if(status == OK)
    {
        satcr_extended_settings->satcr_ub_config_set = nv_satcr_extended_settings.satcr_ub_config_set;
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetSatCRExtendedSettings", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;

}

STATUS STORAGE_API_PutSATCRExtendedSettings(_in_ STORAGE_SATCR_EXTENDED_SETTINGS *satcr_extended_settings)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_SATCR_EXTENDED_SETTINGS nv_satcr_extended_settings = { 0 };

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutSATCRBoxTypeSettings", "Entry"));

    if (satcr_extended_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    nv_satcr_extended_settings.satcr_ub_config_set = satcr_extended_settings->satcr_ub_config_set;

    status = NVRAM_PutSatCRExtendedSettings(&nv_satcr_extended_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutSATCRExtendedSettings", "Exit"));

#else
    status = ILLEGAL_FEATURE;
#endif

    return status;

}

STATUS STORAGE_API_GetRecommendationSettings(_out_ STORAGE_RECOMMENDATION_SETTINGS *recommedation_settings)
{
    STATUS status = ERROR;
    NVRAM_RECOMMENDATION_SETTINGS rec_settings = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetRecommendationSettings", "Entry"));

    if (recommedation_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetRecommendationSettings(&rec_settings);
    if (OK == status)
    {
        recommedation_settings->enabled_status = rec_settings.enabled_status;
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetRecommendationSettings", "Exit"));

    return status;
}

STATUS STORAGE_API_PutRecommendationSettings(_in_ STORAGE_RECOMMENDATION_SETTINGS *recommedation_settings)
{
    STATUS status = ERROR;
    NVRAM_RECOMMENDATION_SETTINGS rec_settings = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutRecommendationSettings", "Entry"));

    if (recommedation_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    rec_settings.enabled_status = recommedation_settings->enabled_status;

    status = NVRAM_PutRecommendationSettings(&rec_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutRecommendationSettings", "Exit"));

    return status;
}

STATUS STORAGE_API_GetEULASettings(_in_ USHORT nvram_index, _out_ STORAGE_EULA_SETTINGS *eula_settings)
{
    STATUS status = ERROR;
    NVRAM_EULA_SETTINGS nv_eula_settings = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetEULASettings", "Entry"));

    if (eula_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetEULASettings(nvram_index, &nv_eula_settings);
    if (OK == status)
    {
        eula_settings->eula_status = nv_eula_settings.eula_status;
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetEULASettings", "Exit"));

    return status;
}

STATUS STORAGE_API_PutEULASettings(_in_ USHORT nvram_index, _in_ STORAGE_EULA_SETTINGS *eula_settings)
{
    STATUS status = ERROR;
    NVRAM_EULA_SETTINGS nv_eula_settings = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutEULASettings", "Entry"));

    if (eula_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }
    nv_eula_settings.eula_status= eula_settings->eula_status;

    status = NVRAM_PutEULASettings(nvram_index, &nv_eula_settings);
    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutEULASettings", "Exit"));

    return status;
}

STATUS STORAGE_API_GetMOCASettings(_out_ STORAGE_MOCA_SETTINGS *moca_settings)
{
    STATUS status = ERROR;
    NVRAM_MOCA_SETTINGS settings = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetMOCASettings", "Entry"));

    if (moca_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetMOCASettings(&settings);
    if (OK == status)
    {
        moca_settings->bridging_status = settings.bridging_status;
        moca_settings->activation_status = settings.activation_status;
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetMOCASettings", "Exit"));

    return status;
}

STATUS STORAGE_API_PutMOCASettings(_in_ STORAGE_MOCA_SETTINGS *moca_settings)
{
    STATUS status = ERROR;
    NVRAM_MOCA_SETTINGS settings = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutMOCASettings", "Entry"));

    if (moca_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    settings.bridging_status = moca_settings->bridging_status;
    settings.activation_status = moca_settings->activation_status;

    status = NVRAM_PutMOCASettings(&settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutMOCASettings", "Exit"));

    return status;
}


STATUS  STORAGE_API_GetNUANCESettings(_out_ STORAGE_NUANCE_SETTINGS* nuance_settings)
{
    STATUS status = ERROR;
    NVRAM_NUANCE_SETTINGS nvram_nuance_settings = {0,{0},{0}};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetNUANCESettings", "Entry"));

    if (nuance_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetNUANCESettings(&nvram_nuance_settings);

    if(status == OK)
    {
        memcpy(nuance_settings->nuance_app_id, nvram_nuance_settings.nuance_app_id , EPGE_NV_MAX_NUANCE_APPID_SIZE);
        memcpy(nuance_settings->nuance_app_key, nvram_nuance_settings.nuance_app_key , EPGE_NV_MAX_NUANCE_APPKEY_SIZE);
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetNUANCESettings", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutNUANCESettings(_in_ STORAGE_NUANCE_SETTINGS* nuance_settings)
{
    STATUS status = ERROR;
    NVRAM_NUANCE_SETTINGS nvram_nuance_settings = {0,{0},{0}};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutNUANCESettings", "Entry"));

    if (nuance_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    memcpy(nvram_nuance_settings.nuance_app_id, nuance_settings->nuance_app_id, EPGE_NV_MAX_NUANCE_APPID_SIZE);
    memcpy(nvram_nuance_settings.nuance_app_key, nuance_settings->nuance_app_key, EPGE_NV_MAX_NUANCE_APPKEY_SIZE);
    status = NVRAM_PutNUANCESettings(&nvram_nuance_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutNUANCESettings", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetAdultFilterSettings(_out_ STORAGE_ADULT_FILTER_SETTINGS* filter_settings)
{
    STATUS status = ERROR;
    NVRAM_ADULT_FILTER_SETTINGS nv_adult_filter_settings = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetAdultFilterSettings", "Entry"));

    if (filter_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetAdultFilterSetting(&nv_adult_filter_settings);

    if(status == OK)
    {
        filter_settings->is_adult_filter_enabled = nv_adult_filter_settings.is_adult_filter_enabled;
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetAdultFilterSettings", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutAdultFilterSettings(_in_ STORAGE_ADULT_FILTER_SETTINGS* filter_settings)
{
    STATUS status = ERROR;
    NVRAM_ADULT_FILTER_SETTINGS nv_adult_filter_settings = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutAdultFilterSettings", "Entry"));

    if (filter_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    nv_adult_filter_settings.is_adult_filter_enabled = filter_settings->is_adult_filter_enabled;
    status = NVRAM_PutAdultFilterSetting(&nv_adult_filter_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutAdultFilterSettings", "Exit"));

    return status;
}

STATUS STORAGE_API_GetHouseholdInfo(_out_ STORAGE_HOUSEHOLD_INFO *hh_info)
{
    STATUS status = ERROR;
    NVRAM_HOUSEHOLD_INFO nv_hh_info = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "STORAGE_API_GetHouseholdInfo", "Entry"));

    if (hh_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    if (TRUE == NVRAM_IsItemAvailable(E_NV_HOUSEHOLD_INFO))
    {
        status = NVRAM_GetHouseholdInfo(&nv_hh_info);
        if (status == OK)
        {
            hh_info->domain_id_len = nv_hh_info.domain_id_len;
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
            memcpy_s(hh_info->domain_id, sizeof(hh_info->domain_id), nv_hh_info.domain_id, sizeof(nv_hh_info.domain_id));
            memcpy_s(hh_info->household_id, sizeof(hh_info->household_id), nv_hh_info.household_id, sizeof(nv_hh_info.household_id));
#else
            memcpy(hh_info->domain_id, nv_hh_info.domain_id, sizeof(nv_hh_info.domain_id));
            memcpy(hh_info->household_id, nv_hh_info.household_id, sizeof(nv_hh_info.household_id));
#endif
        }
    }
    else
    {
        STORAGE_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,
            "STORAGE_API_GetHouseholdInfo","E_NV_HOUSEHOLD_INFO is not supported "));
        status = ILLEGAL_FEATURE;
    }

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_GetHouseholdInfo","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "STORAGE_API_GetHouseholdInfo", "Exit"));

    return status;
}

STATUS STORAGE_API_PutHouseHoldInfo(_in_ STORAGE_HOUSEHOLD_INFO *hh_info)
{
    STATUS status = ERROR;
    NVRAM_HOUSEHOLD_INFO nv_hh_info = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "STORAGE_API_PutHouseHoldInfo", "Entry"));

    if (hh_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    if (TRUE == NVRAM_IsItemAvailable(E_NV_HOUSEHOLD_INFO))
    {
        nv_hh_info.domain_id_len = hh_info->domain_id_len;
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
        memcpy_s(nv_hh_info.domain_id, EPGE_NV_MAX_DRM_DOMAIN_ID_LENGTH, hh_info->domain_id, EPGE_NV_MAX_DRM_DOMAIN_ID_LENGTH);
        memcpy_s(nv_hh_info.household_id, sizeof(nv_hh_info.household_id), hh_info->household_id, sizeof(hh_info->household_id) - 1);
#else
        memcpy(nv_hh_info.domain_id, hh_info->domain_id, EPGE_NV_MAX_DRM_DOMAIN_ID_LENGTH);
        memcpy(nv_hh_info.household_id, hh_info->household_id, sizeof(nv_hh_info.household_id));
#endif
        status = NVRAM_PutHouseholdInfo(&nv_hh_info);
    }
    else
    {
        STORAGE_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,
            "STORAGE_API_PutHouseHoldInfo","E_NV_HOUSEHOLD_INFO is not supported "));
        status = ILLEGAL_FEATURE;
    }

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
    " STORAGE_API_PutHouseHoldInfo","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "STORAGE_API_PutHouseHoldInfo", "Exit"));

    return status;
}

STATUS  STORAGE_API_GetIpcSwImageInfo(_out_ STORAGE_IPC_SW_IMAGE_INFO *ipc_image_info)
{
    STATUS status = ERROR;
    USHORT count = 0;
    NVRAM_IPC_SW_IMAGE_INFO nv_ipc_image_info[SAFE_ARRAY_SIZE(EPGE_NV_MAX_IPC_SW_IMAGES)] = {{0}};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetIpcSwImageInfo", "Entry"));

    if (ipc_image_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    if (TRUE == NVRAM_IsItemAvailable(E_NV_IPC_SW_IMAGE_INFO))
    {
        status = NVRAM_GetIpcSwImageInfo(nv_ipc_image_info);

        for (count = 0; count < EPGE_NV_MAX_IPC_SW_IMAGES ; count++)
        {
            ipc_image_info[count].manufacture_id = nv_ipc_image_info[count].manufacture_id;
            ipc_image_info[count].model_id = nv_ipc_image_info[count].model_id;
            ipc_image_info[count].hardware_id = nv_ipc_image_info[count].hardware_id;
            ipc_image_info[count].download_mode = nv_ipc_image_info[count].download_mode;
            ipc_image_info[count].download_type = nv_ipc_image_info[count].download_type;
            ipc_image_info[count].version = nv_ipc_image_info[count].version;
        }
    }
    else
    {
        STORAGE_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,
            "STORAGE_API_GetIpcSwImageInfo","E_NV_IPC_SW_IMAGE_INFO is not supported "));

        status = ILLEGAL_FEATURE;
    }

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_GetIpcSwImageInfo","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_GetIpcSwImageInfo", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutIpcSwImageInfo(_in_ STORAGE_IPC_SW_IMAGE_INFO *ipc_image_info)
{
    STATUS status = ERROR;
    USHORT count = 0;
    NVRAM_IPC_SW_IMAGE_INFO nv_ipc_image_info[SAFE_ARRAY_SIZE(EPGE_NV_MAX_IPC_SW_IMAGES)] = {{0}};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutIpcSwImageInfo", "Entry"));

    if (ipc_image_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    if (TRUE == NVRAM_IsItemAvailable(E_NV_IPC_SW_IMAGE_INFO))
    {
        for (count = 0; count < EPGE_NV_MAX_IPC_SW_IMAGES ; count++)
        {
            nv_ipc_image_info[count].manufacture_id = ipc_image_info[count].manufacture_id;
            nv_ipc_image_info[count].model_id = ipc_image_info[count].model_id;
            nv_ipc_image_info[count].hardware_id = ipc_image_info[count].hardware_id;
            nv_ipc_image_info[count].download_mode = ipc_image_info[count].download_mode;
            nv_ipc_image_info[count].download_type = ipc_image_info[count].download_type;
            nv_ipc_image_info[count].version = ipc_image_info[count].version;
        }

        status = NVRAM_PutIpcSwImageInfo(nv_ipc_image_info);
    }
    else
    {
        STORAGE_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,
            "STORAGE_API_PutIpcSwImageInfo","E_NV_IPC_SW_IMAGE_INFO is not supported "));

        status = ILLEGAL_FEATURE;
    }

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_PutIpcSwImageInfo","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_PutIpcSwImageInfo", "Exit"));

    return status;
}

STATUS  STORAGE_API_PutWifiAPConfigParams(_in_ STORAGE_WIFI_ACCESS_POINT_PARAMS *wifi_ap_params)
{
    STATUS status = ERROR;
    NVRAM_WIFI_ACCESS_POINT_PARAMS nv_wifi_ap_params = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                       " STORAGE_API_PutWifiAPConfigParams", "Entry"));

    if (wifi_ap_params == NULL)
    {
        return ILLEGAL_PARAMETER;
    }


    if (TRUE == NVRAM_IsItemAvailable(E_NV_WIFI_AP_SETTINGS))
    {
        nv_wifi_ap_params.ap_channel = wifi_ap_params->ap_channel;
        nv_wifi_ap_params.ap_interface = wifi_ap_params->ap_interface;
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
        memcpy_s(nv_wifi_ap_params.ssid, EPGE_NV_MAX_WIFI_AP_SSID_SIZE,wifi_ap_params->ssid, EPGE_NV_MAX_WIFI_AP_SSID_SIZE);
        memcpy_s(nv_wifi_ap_params.pwd, EPGE_NV_MAX_WIFI_AP_PWD_SIZE,wifi_ap_params->pwd, EPGE_NV_MAX_WIFI_AP_PWD_SIZE);
#else
        memcpy(nv_wifi_ap_params.ssid, wifi_ap_params->ssid, EPGE_NV_MAX_WIFI_AP_SSID_SIZE);
        memcpy(nv_wifi_ap_params.pwd, wifi_ap_params->pwd, EPGE_NV_MAX_WIFI_AP_PWD_SIZE);
#endif
        status = NVRAM_PutWifiAccessPointParams(&nv_wifi_ap_params);
    }
    else
    {
        STORAGE_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,
                      "STORAGE_API_PutWifiAPConfigParams","E_NV_WIFI_AP_SETTINGS is not supported "));

        status = ILLEGAL_FEATURE;
    }

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    " STORAGE_API_PutWifiAPConfigParams","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
                    " STORAGE_API_PutWifiAPConfigParams", "Exit"));

    return status;
}



STATUS  STORAGE_API_GetWifiAPConfigParams(_out_ STORAGE_WIFI_ACCESS_POINT_PARAMS *wifi_ap_params)
{
    STATUS status = ERROR;
    NVRAM_WIFI_ACCESS_POINT_PARAMS nv_wifi_ap_params = {0};


    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                       " STORAGE_API_GetWifiAPConfigParams", "Entry"));

    if (wifi_ap_params == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    if (TRUE == NVRAM_IsItemAvailable(E_NV_WIFI_AP_SETTINGS))
    {
        status = NVRAM_GetWifiAccessPointParams(&nv_wifi_ap_params);

        if(status == OK)
        {
                wifi_ap_params->ap_channel = nv_wifi_ap_params.ap_channel;
                wifi_ap_params->ap_interface = nv_wifi_ap_params.ap_interface;
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
                memcpy_s(wifi_ap_params->ssid,EPGE_NV_MAX_WIFI_AP_SSID_SIZE,nv_wifi_ap_params.ssid,EPGE_NV_MAX_WIFI_AP_SSID_SIZE);
                memcpy_s(wifi_ap_params->pwd,EPGE_NV_MAX_WIFI_AP_PWD_SIZE,nv_wifi_ap_params.pwd,EPGE_NV_MAX_WIFI_AP_PWD_SIZE);
#else
                memcpy(wifi_ap_params->ssid, nv_wifi_ap_params.ssid,EPGE_NV_MAX_WIFI_AP_SSID_SIZE);
                memcpy(wifi_ap_params->pwd,nv_wifi_ap_params.pwd,EPGE_NV_MAX_WIFI_AP_PWD_SIZE);
#endif
        }
    }
    else
    {
        STORAGE_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,
                      "STORAGE_API_GetIpcSwImageInfo","E_NV_IPC_SW_IMAGE_INFO is not supported "));

        status = ILLEGAL_FEATURE;
    }

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                  " STORAGE_API_GetWifiAPConfigParams","status[%d]", status));

    return status;
}


BOOLEAN STORAGE_API_IsItemMarkedForRecovery(_in_ UBYTE tag)
{
    return NvRecover_IsItemMarkedForRecovery(tag);
}

STATUS STORAGE_API_GetLocalPVRInfo(_out_ UBYTE *is_local_pvr_enabled)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_LOCAL_PVR_INFO nv_local_pvr_info = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                       " STORAGE_API_GetLocalPVRInfo", "Entry"));

    if (is_local_pvr_enabled == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetLocalPVRInfo(&nv_local_pvr_info);

    if(status == OK)
    {
        *is_local_pvr_enabled = nv_local_pvr_info.is_local_PVR_enabled;
    }

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                  " STORAGE_API_GetLocalPVRInfo","status[%d]", status));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS  STORAGE_API_PutLocalPVRInfo(_in_ UBYTE is_local_pvr_enabled)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_LOCAL_PVR_INFO nv_local_pvr_info = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                       " STORAGE_API_PutLocalPVRInfo", "Entry"));

    nv_local_pvr_info.is_local_PVR_enabled = is_local_pvr_enabled;

    status = NVRAM_PutLocalPVRInfo(&nv_local_pvr_info);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    " STORAGE_API_PutLocalPVRInfo","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
                    " STORAGE_API_PutLocalPVRInfo", "Exit"));
#else
        status = ILLEGAL_FEATURE;
#endif
    return status;
}

STATUS STORAGE_API_GetDAIInfo(_out_ NVRAM_DAI_INFO* dai_info)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_DAI_INFO nv_dai_info = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                       " STORAGE_API_GetDAIInfo", "Entry"));

    status = NVRAM_GetDAIInfo(dai_info);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                  " STORAGE_API_GetDAIInfo","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
                    " STORAGE_API_GetDAIInfo", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS STORAGE_API_PutDAIInfo(_in_ NVRAM_DAI_INFO* dai_info)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutDAIInfo", "Entry"));

    status = NVRAM_PutDAIInfo(dai_info);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_PutDAIInfo","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutDAIInfo", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif
    return status;
}

STATUS STORAGE_API_GetODUReprogramInfo(_out_ STORAGE_ODU_REPROGRAM_INFO *odu_reprogram_info)
{
    STATUS status = ERROR;
    NV_ODU_REPROGRAM_INFO nvram_odu_reprogram_info = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetODUReprogramInfo", "Entry"));

    if (!odu_reprogram_info)
    {
        STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                " STORAGE_API_GetODUReprogramInfo","invalid argument - odu_reprogram_info"));
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetODUReprogramInfo(&nvram_odu_reprogram_info);

    if(status == OK)
    {
        odu_reprogram_info->dcss_data_version = nvram_odu_reprogram_info.dcss_data_version;
        odu_reprogram_info->odu_vendor_type = nvram_odu_reprogram_info.odu_vendor_type;
        odu_reprogram_info->dcss_last_successful_stage_version = nvram_odu_reprogram_info.dcss_last_successful_stage_version;
    }
    else
    {
        status = ERROR;
    }
    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_GetODUReprogramInfo","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_GetODUReprogramInfo", "Exit"));

    return status;
}

STATUS STORAGE_API_PutODUReprogramInfo(_in_ STORAGE_ODU_REPROGRAM_INFO *odu_reprogram_info)
{
    STATUS status = ERROR;
    NV_ODU_REPROGRAM_INFO nvram_odu_reprogram_info = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutODUReprogramInfo", "Entry"));
    if (!odu_reprogram_info)
    {
        STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                " STORAGE_API_PutODUReprogramInfo","invalid argument - odu_reprogram_info"));
        return ILLEGAL_PARAMETER;
    }
    nvram_odu_reprogram_info.dcss_data_version = odu_reprogram_info->dcss_data_version;
    nvram_odu_reprogram_info.odu_vendor_type = odu_reprogram_info->odu_vendor_type;
    nvram_odu_reprogram_info.dcss_last_successful_stage_version = odu_reprogram_info->dcss_last_successful_stage_version;

    status = NVRAM_PutODUReprogramInfo(&nvram_odu_reprogram_info);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_PutODUReprogramInfo","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_PutODUReprogramInfo", "Exit"));

    return status;
}

STATUS STORAGE_API_GetOAuthInfo(_out_ STORAGE_OAUTH_INFO *oauth_info)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_OAUTH_INFO *nv_oauth_info = NULL;

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                       " STORAGE_API_GetOAuthInfo", "Entry"));

    if (NULL == oauth_info)
    {
        return ILLEGAL_PARAMETER;
    }

    if (TRUE == NVRAM_IsItemAvailable(E_NV_OAUTH_INFO))
    {
        nv_oauth_info = (NVRAM_OAUTH_INFO *)APIMalloc(sizeof(NVRAM_OAUTH_INFO));
        if (NULL != nv_oauth_info)
        {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
            memset_s(nv_oauth_info, sizeof(NVRAM_OAUTH_INFO), 0, sizeof(NVRAM_OAUTH_INFO));
#else
            memset(nv_oauth_info, 0, sizeof(NVRAM_OAUTH_INFO));
#endif
            status = NVRAM_GetOAuthInfo(nv_oauth_info);
            if (OK == status)
            {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                memcpy_s(oauth_info->client_id, sizeof(oauth_info->client_id), nv_oauth_info->client_id, sizeof(nv_oauth_info->client_id));
                memcpy_s(oauth_info->access_token, sizeof(oauth_info->access_token), nv_oauth_info->access_token, sizeof(nv_oauth_info->access_token));
#else
                memcpy(oauth_info->client_id, nv_oauth_info->client_id, sizeof(nv_oauth_info->client_id));
                memcpy(oauth_info->access_token, nv_oauth_info->access_token, sizeof(nv_oauth_info->access_token));
#endif
                oauth_info->access_token_validity = nv_oauth_info->access_token_validity;
            }
            APIFree(nv_oauth_info);
            nv_oauth_info = NULL;
        }
        else
        {
            STORAGE_ERROR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "STORAGE_API_GetOAuthInfo", "APIMalloc failed"));
            status = ERROR;
        }
    }
    else
    {
        STORAGE_ERROR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                      "STORAGE_API_GetOAuthInfo", "E_NV_OAUTH_INFO is not supported"));

        status = ILLEGAL_FEATURE;
    }

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                  " STORAGE_API_GetOAuthInfo","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
                    " STORAGE_API_GetOAuthInfo", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS STORAGE_API_PutOAuthInfo(_in_ STORAGE_OAUTH_INFO *oauth_info)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_OAUTH_INFO *nv_oauth_info = NULL;

    if (NULL == oauth_info)
    {
        return ILLEGAL_PARAMETER;
    }

    if (TRUE == NVRAM_IsItemAvailable(E_NV_OAUTH_INFO))
    {
        nv_oauth_info = (NVRAM_OAUTH_INFO *)APIMalloc(sizeof(NVRAM_OAUTH_INFO));
        if (NULL != nv_oauth_info)
        {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
            memset_s(nv_oauth_info, sizeof(NVRAM_OAUTH_INFO), 0, sizeof(NVRAM_OAUTH_INFO));

            memcpy_s(nv_oauth_info->client_id, sizeof(nv_oauth_info->client_id), oauth_info->client_id, sizeof(nv_oauth_info->client_id));
            memcpy_s(nv_oauth_info->access_token, sizeof(nv_oauth_info->access_token), oauth_info->access_token, sizeof(nv_oauth_info->access_token));
#else
            memset(nv_oauth_info, 0, sizeof(NVRAM_OAUTH_INFO));

            memcpy(nv_oauth_info->client_id, oauth_info->client_id, sizeof(nv_oauth_info->client_id));
            memcpy(nv_oauth_info->access_token, oauth_info->access_token, sizeof(nv_oauth_info->access_token));
#endif
            nv_oauth_info->access_token_validity = oauth_info->access_token_validity;
            status = NVRAM_PutOAuthInfo(nv_oauth_info);

            APIFree(nv_oauth_info);
            nv_oauth_info = NULL;
        }
        else
        {
            STORAGE_ERROR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "STORAGE_API_PutOAuthInfo", "APIMalloc failed"));
            status = ERROR;
        }
    }
    else
    {
        STORAGE_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,
            "STORAGE_API_PutOAuthInfo","E_NV_OAUTH_INFO is not supported"));
        status = ILLEGAL_FEATURE;
    }

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_PutOAuthInfo","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutOAuthInfo", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif
    return status;
}

STATUS STORAGE_API_GetRTNInfo(_out_ STORAGE_RTN_INFO *rtn_info)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_RTN_INFO nv_rtn_info = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                       " STORAGE_API_GetRTNInfo", "Entry"));

    if (NULL == rtn_info)
    {
        return ILLEGAL_PARAMETER;
    }

    if (TRUE == NVRAM_IsItemAvailable(E_NV_RTN_INFO))
    {
        status = NVRAM_GetRTNInfo(&nv_rtn_info);
        if (OK == status)
        {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
            memcpy_s(rtn_info->rtn, sizeof(rtn_info->rtn), nv_rtn_info.rtn, sizeof(nv_rtn_info.rtn));
#else
            memcpy(rtn_info->rtn, nv_rtn_info.rtn, sizeof(nv_rtn_info.rtn));
#endif
        }
    }
    else
    {
        STORAGE_ERROR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                      "STORAGE_API_GetRTNInfo", "E_NV_RTN_INFO is not supported"));

        status = ILLEGAL_FEATURE;
    }

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                  " STORAGE_API_GetRTNInfo","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
                    " STORAGE_API_GetRTNInfo", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

STATUS STORAGE_API_PutRTNInfo(_in_ STORAGE_RTN_INFO *rtn_info)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_RTN_INFO nv_rtn_info = {0};

    if (NULL == rtn_info)
    {
        return ILLEGAL_PARAMETER;
    }

    if (TRUE == NVRAM_IsItemAvailable(E_NV_RTN_INFO))
    {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        memcpy_s(nv_rtn_info.rtn, sizeof(nv_rtn_info.rtn), rtn_info->rtn, sizeof(nv_rtn_info.rtn));
#else
        memcpy(nv_rtn_info.rtn, rtn_info->rtn, sizeof(nv_rtn_info.rtn));
#endif
        status = NVRAM_PutRTNInfo(&nv_rtn_info);
    }
    else
    {
        STORAGE_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,
            "STORAGE_API_PutRTNInfo","E_NV_RTN_INFO is not supported"));
        status = ILLEGAL_FEATURE;
    }

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_PutRTNInfo","status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutRTNInfo", "Exit"));
#else
    status = ILLEGAL_FEATURE;
#endif
    return status;
}

STATUS STORAGE_API_PutDCSSStatusInfo(_in_ STORAGE_DCSS_LNB_INFO *dcss_info)
{
    STATUS status = ERROR;
    NVRAM_DCSS_LNB_INFO nv_dcss_info = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutDCSSStatusInfo", "Entry"));

    if (dcss_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    nv_dcss_info.nit_pid = dcss_info->nit_pid;
    nv_dcss_info.migration_id = dcss_info->migration_id;

    status = NVRAM_PutDCSSLNBINFO(&nv_dcss_info);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutDCSSStatusInfo", "Exit"));

    return status;
}

STATUS STORAGE_API_GetDCSSStatusInfo(_out_ STORAGE_DCSS_LNB_INFO *dcss_info)
{
    STATUS status = ERROR;
    NVRAM_DCSS_LNB_INFO nv_dcss_info = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetDCSSStatusInfo", "Entry"));

    if (dcss_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetDCSSLNBINFO(&nv_dcss_info);
    if (OK == status)
    {
        dcss_info->migration_id = nv_dcss_info.migration_id;
        dcss_info->nit_pid = nv_dcss_info.nit_pid;
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetDCSSStatusInfo", "Exit"));

    return status;
}

STATUS STORAGE_API_GetOnScreenLangEnable(_out_ UBYTE *lang_enable)
{
    STATUS status = ERROR;
    NVRAM_ON_SCREEN_LANG nv_lang_enable = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetOnScreenLangEnable", "Entry"));

    if (lang_enable == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetOnScreenLangEnable(&nv_lang_enable);
    if (OK == status)
    {
        *lang_enable = nv_lang_enable.on_screen_lang;
    }
    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetOnScreenLangEnable", "Exit"));

    return status;
}

STATUS STORAGE_API_PutOnScreenLangEnable(_in_ UBYTE lang_enable)
{
    STATUS status = NOT_OK;
    NVRAM_ON_SCREEN_LANG nv_lang_enable = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutOnScreenLangEnable", "Entry"));

    status = NVRAM_GetOnScreenLangEnable(&nv_lang_enable);
    if ((OK == status) && (nv_lang_enable.on_screen_lang != lang_enable))
    {
        nv_lang_enable.on_screen_lang = lang_enable;
        status = NVRAM_PutOnScreenLangEnable(&nv_lang_enable);
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutOnScreenLangEnable", "Exit"));

    return status;
}

STATUS STORAGE_API_GetNoSignalDescData(_out_ STORAGE_NOSIGNAL_DESC_DATA *nosignal_desc_data)
{
    STATUS status = ERROR;
    NVRAM_NOSIGNAL_DESC_DATA nv_nosignal_data = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetNoSignalDescData", "Entry"));

    if (NULL == nosignal_desc_data)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetNoSignalDescData(&nv_nosignal_data);
    if (OK == status)
    {
        nosignal_desc_data->desc_data_length = nv_nosignal_data.desc_data_length;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        memcpy_s(nosignal_desc_data->desc_data, sizeof(nosignal_desc_data->desc_data), nv_nosignal_data.desc_data, sizeof(nv_nosignal_data.desc_data));
#else
        memcpy(nosignal_desc_data->desc_data, nv_nosignal_data.desc_data, sizeof(nv_nosignal_data.desc_data));
#endif
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetNoSignalDescData", "Exit"));

    return status;
}

STATUS STORAGE_API_PutNoSignalDescData(_in_ STORAGE_NOSIGNAL_DESC_DATA *nosignal_desc_data)
{
    STATUS status = ERROR;
    NVRAM_NOSIGNAL_DESC_DATA nv_nosignal_data = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutNoSignalDescData", "Entry"));

    if (NULL == nosignal_desc_data)
    {
        return ILLEGAL_PARAMETER;
    }

    nv_nosignal_data.desc_data_length = nosignal_desc_data->desc_data_length;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    memcpy_s(nv_nosignal_data.desc_data, sizeof(nv_nosignal_data.desc_data), nosignal_desc_data->desc_data, sizeof(nosignal_desc_data->desc_data));
#else
    memcpy(nv_nosignal_data.desc_data, nosignal_desc_data->desc_data, sizeof(nosignal_desc_data->desc_data));
#endif

    status = NVRAM_PutNoSignalDescData(&nv_nosignal_data);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutNoSignalDescData", "Exit"));

    return status;
}

STATUS STORAGE_API_GetPeriodicRebootInfo(_out_ STORAGE_PERIODIC_REBOOT_INFO *periodic_reboot_info)
{
    STATUS status = ERROR;
    NVRAM_PERIODIC_REBOOT_INFO nv_periodic_reboot_info = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetPeriodicRebootInfo", "Entry"));

    if (periodic_reboot_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetPeriodicRebootInfo(&nv_periodic_reboot_info);
    if (OK == status)
    {
        periodic_reboot_info->feature_status= nv_periodic_reboot_info.feature_status;
        periodic_reboot_info->reboot_reason = nv_periodic_reboot_info.reboot_reason;
        periodic_reboot_info->last_mute_status= nv_periodic_reboot_info.last_mute_status;
        periodic_reboot_info->last_audio_output_level= nv_periodic_reboot_info.last_audio_output_level;
        periodic_reboot_info->last_tuned_channel= nv_periodic_reboot_info.last_tuned_channel;
        periodic_reboot_info->last_reboot_time= nv_periodic_reboot_info.last_reboot_time;
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetPeriodicRebootInfo", "Exit"));

    return status;
}

STATUS STORAGE_API_PutPeriodicRebootInfo(_in_ STORAGE_PERIODIC_REBOOT_INFO *periodic_reboot_info)
{
    STATUS status = ERROR;
    NVRAM_PERIODIC_REBOOT_INFO nv_periodic_reboot_info = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutPeriodicRebootInfo", "Entry"));

    if (periodic_reboot_info == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    nv_periodic_reboot_info.feature_status= periodic_reboot_info->feature_status;
    nv_periodic_reboot_info.reboot_reason = periodic_reboot_info->reboot_reason;
    nv_periodic_reboot_info.last_mute_status= periodic_reboot_info->last_mute_status;
    nv_periodic_reboot_info.last_audio_output_level = periodic_reboot_info->last_audio_output_level;
    nv_periodic_reboot_info.last_tuned_channel= periodic_reboot_info->last_tuned_channel;
    nv_periodic_reboot_info.last_reboot_time= periodic_reboot_info->last_reboot_time;

    status = NVRAM_PutPeriodicRebootInfo(&nv_periodic_reboot_info);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutPeriodicRebootInfo", "Exit"));

    return status;
}

STATUS STORAGE_API_GetChannelSegmentationInfo(_out_ STORAGE_CHANNEL_SEGMENTATION_INFO *channel_seg_info)
{
    STATUS status = ERROR;
    NVRAM_CHANNEL_SEGMENTATION_INFO nv_channel_seg_info = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_GetChannelSegmentationInfo", "Entry"));

    if (NULL == channel_seg_info)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetChannelSegmentationInfo(&nv_channel_seg_info);
    if (OK == status)
    {
        channel_seg_info->profile_version = nv_channel_seg_info.profile_version;
        channel_seg_info->profiles_count = nv_channel_seg_info.profiles_count;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        memcpy_s(channel_seg_info->profile_ids_list, sizeof(channel_seg_info->profile_ids_list), nv_channel_seg_info.profile_ids_list, sizeof(nv_channel_seg_info.profile_ids_list));
#else
        memcpy(channel_seg_info->profile_ids_list, nv_channel_seg_info.profile_ids_list, sizeof(nv_channel_seg_info.profile_ids_list));
#endif
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_GetChannelSegmentationInfo", "Exit"));

    return status;
}

STATUS STORAGE_API_PutChannelSegmentationInfo(_in_ STORAGE_CHANNEL_SEGMENTATION_INFO *channel_seg_info)
{
    STATUS status = ERROR;
    NVRAM_CHANNEL_SEGMENTATION_INFO nv_channel_seg_info = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " STORAGE_API_PutChannelSegmentationInfo", "Entry"));

    if (NULL == channel_seg_info)
    {
        return ILLEGAL_PARAMETER;
    }

    nv_channel_seg_info.profile_version = channel_seg_info->profile_version;
    nv_channel_seg_info.profiles_count = channel_seg_info->profiles_count;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    memcpy_s(nv_channel_seg_info.profile_ids_list, sizeof(nv_channel_seg_info.profile_ids_list), channel_seg_info->profile_ids_list, sizeof(channel_seg_info->profile_ids_list));
#else
    memcpy(nv_channel_seg_info.profile_ids_list, channel_seg_info->profile_ids_list, sizeof(channel_seg_info->profile_ids_list));
#endif

    status = NVRAM_PutChannelSegmentationInfo(&nv_channel_seg_info);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        " STORAGE_API_PutChannelSegmentationInfo", "Exit"));

    return status;
}

#ifdef FEATURE_HDMI_CEC_SUPPORT
STATUS STORAGE_API_GetHDMICECSettings(
    _out_ STORAGE_NVRAM_HDMI_CEC_SETTINGS *cec_settings)
{
    STATUS status = ERROR;
    NVRAM_HDMI_CEC_SETTINGS nv_cec_settings = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        " STORAGE_API_GetHDMICECSettings", "Entry"));

    if (cec_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetHDMICECSettings(&nv_cec_settings);
    if (OK == status)
    {
        cec_settings->cec_enable = nv_cec_settings.cec_enable;
        cec_settings->cec_one_touch_play_enable =
            nv_cec_settings.cec_one_touch_play_enable;
    }

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_GetHDMICECSettings", "Exit"));
    return status;
}

STATUS STORAGE_API_PutHDMICECSettings(
    _in_ const STORAGE_NVRAM_HDMI_CEC_SETTINGS *cec_settings)
{
    STATUS status = ERROR;
    NVRAM_HDMI_CEC_SETTINGS nv_cec_settings = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        " STORAGE_API_PutHDMICECSettings", "Entry"));

    if (cec_settings == NULL)
    {
        return ILLEGAL_PARAMETER;
    }

    nv_cec_settings.cec_enable = cec_settings->cec_enable;
    nv_cec_settings.cec_one_touch_play_enable =
        cec_settings->cec_one_touch_play_enable;
    status = NVRAM_PutHDMICECSettings(&nv_cec_settings);

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_PutHDMICECSettings", "Exit"));
    return status;
}
#endif /* FEATURE_HDMI_CEC_SUPPORT */

STATUS STORAGE_API_GetPAITTransponderListVersionInfo(_out_ STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO *transponder_list_version_info)
{
    STATUS status = ERROR;
    NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO nv_transponder_list_version_info = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        " STORAGE_API_GetPAITTransponderListVersionInfo", "Entry"));

    if (transponder_list_version_info == NULL)
    {
        STORAGE_ERROR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            " STORAGE_API_GetPAITTransponderListVersionInfo", "transponder_list_version_info is NULL"));
        return ILLEGAL_PARAMETER;
    }

    status = NVRAM_GetPAITTransponderListVersionInfo(&nv_transponder_list_version_info);
    if (OK == status)
    {
        transponder_list_version_info->pait_version = nv_transponder_list_version_info.pait_version;
        transponder_list_version_info->app_major_version = nv_transponder_list_version_info.app_major_version;
        transponder_list_version_info->app_minor_version = nv_transponder_list_version_info.app_minor_version;
        transponder_list_version_info->parse_status = nv_transponder_list_version_info.parse_status;
        transponder_list_version_info->last_updated_time = nv_transponder_list_version_info.last_updated_time;
    }

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_GetPAITTransponderListVersionInfo", "status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_GetPAITTransponderListVersionInfo", "Exit"));

    return status;
}

STATUS STORAGE_API_PutPAITTransponderListVersionInfo(_in_ STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO *transponder_list_version_info)
{
    STATUS status = ERROR;
    NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO nv_transponder_list_version_info = {0};

    STORAGE_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        " STORAGE_API_PutPAITTransponderListVersionInfo", "Entry"));

    if (transponder_list_version_info == NULL)
    {
        STORAGE_ERROR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            " STORAGE_API_PutPAITTransponderListVersionInfo", "transponder_list_version_info is NULL"));
        return ILLEGAL_PARAMETER;
    }

    nv_transponder_list_version_info.pait_version = transponder_list_version_info->pait_version;
    nv_transponder_list_version_info.app_major_version = transponder_list_version_info->app_major_version;
    nv_transponder_list_version_info.app_minor_version = transponder_list_version_info->app_minor_version;
    nv_transponder_list_version_info.parse_status = transponder_list_version_info->parse_status;
    nv_transponder_list_version_info.last_updated_time = transponder_list_version_info->last_updated_time;

    status = NVRAM_PutPAITTransponderListVersionInfo(&nv_transponder_list_version_info);

    STORAGE_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " STORAGE_API_PutPAITTransponderListVersionInfo", "status[%d]", status));

    STORAGE_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " STORAGE_API_PutPAITTransponderListVersionInfo", "Exit"));

    return status;
}