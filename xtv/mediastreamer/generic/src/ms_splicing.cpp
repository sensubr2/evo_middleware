/*
Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
*/

/**
 * @mainpage MS splicing - Media Streamer
 *
 * MS splicing Header File
 *
 * Splicing is a functionality to quickly switch between assets (add substitution)
 *
 * @author Elad Dinur
 *
 *
 */


/**
 * @brief Media Streamer (MS) splicing API
 *
 */


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */

#include "ms_mor.hpp"
extern "C"
{
#include "ms_splicing.h"
}

/**
 * @defgroup MS_API_SPLICING_GROUP MS Splicing interface
 *
 * @{
 */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_SPLICING_FILE_ID, "MS_SPLICING");


MS_STATUS MS_SPLICING_Init (void)
{
    return MS_STATUS_OK;
}

MS_STATUS MS_SPLICING_Term (void)
{
    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS MS_SPLICING_SubstitutionStart(XCONNECTION main_asset_xcon,
                        MS_XCON_TYPE   xcon_type)
{
    const char  itemExtInfo = {0};
    MS_STATUS status = MS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MS_SPLICING_SubstitutionStart");

    XDEBUG_TRACE3_2("main_asset_xcon [hMC=0x%x], xcon_type = %d Starts...",
        main_asset_xcon,xcon_type);

    if(xcon_type != MS_XCON_TYPE_LOCAL_LIVE)
    {
         XDEBUG_ERR1_1("Unexpected media connection type %d (not live viewing)",xcon_type);
         status = MS_STATUS_ERROR;
    }

    /* calling the sub-components */
    if (MS_STATUS_OK == status)
    {
        MSCPP::MS_MOR::OpenItem(main_asset_xcon, xcon_type, &itemExtInfo);
    }

    return status;
}

/*===========================================================================*/
MS_STATUS MS_SPLICING_SubstitutionEnd(XCONNECTION main_asset_xcon)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_SPLICING_SubstitutionEnd");

    XDEBUG_TRACE3_1("main_asset_xcon [hMC=0x%x], Starts...", main_asset_xcon);

    /* calling the media streamer */
    MSCPP::MS_MOR::CloseItem(main_asset_xcon);

    XDEBUG_TRACE3_1("main_asset_xcon  [hMC=0x%x], Ends...", main_asset_xcon);

    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS MS_SPLICING_SwitchPointDef(XCONNECTION main_asset_xcon,
                     MS_SPLICING_SWITCH_DEFINITION *p_switch_point_def)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_SPLICING_SwitchPointDef");

    if(p_switch_point_def == NULL)
    {
        XDEBUG_ERR1_1("p_switch_point_def is NULL, main_asset_xcon [hMC=0x%x]", main_asset_xcon);
        return MS_STATUS_ERROR;
    }

    XDEBUG_TRACE3_3("h_media_connection  [hMC=0x%x],from_xcon [hMC=0x%x],to_xcon [hMC=0x%x]",
                            main_asset_xcon,
                            p_switch_point_def->from_xcon,
                            p_switch_point_def->to_xcon);

    return MSCPP::MS_MOR::SwitchPointDef(main_asset_xcon, p_switch_point_def);
}

MS_STATUS MS_SPLICING_SubstitutionReset(XCONNECTION main_asset_xcon)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_SPLICING_SubstitutionReset");

    return MSCPP::MS_MOR::SubstitutionReset(main_asset_xcon);
}

MS_STATUS MS_SPLICING_CancelSwitchPointDef( XCONNECTION main_asset_xcon,
                                            uint32_t    from_playlist_entry_id,
                                            uint32_t    to_playlist_entry_id)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_SPLICING_CancelSwitchPointDef");

    return MSCPP::MS_MOR::CancelSwitchPointDef(main_asset_xcon, from_playlist_entry_id, to_playlist_entry_id);
}

MS_STATUS MS_SPLICING_Halt(XCONNECTION main_asset_xcon, MS_SPLICING_HALT_CALLBACK halt_ended_callback, const void *p_private_data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_SPLICING_Halt");

    return MSCPP::MS_MOR::Halt(main_asset_xcon,halt_ended_callback,p_private_data);
}

MS_STATUS MS_SPLICING_Resume(XCONNECTION    main_asset_mcon)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_SPLICING_Resume");

    return MSCPP::MS_MOR::Resume(main_asset_mcon);
}

MS_STATUS MS_RegisterSpliceEventsNfy(MSNFY_SpliceEventsMessages   func)
{
    return MSCPP::MS_MOR::RegisterSpliceEventsNfy(func);
}

MS_STATUS MS_SPLICING_IsSwitchPointDefTooLate(XCONNECTION                       main_asset,
                                              uint32_t                          from_playlist_entry_id,
                                              uint32_t                          to_playlist_entry_id,
                                              MS_SHREC_POSITION_MSEC            shrec_msec_position,
                                              MS_SHREC_POSITION_PACKET_NUM      shrec_packet_number,
                                              MS_SPLICING_IS_TOO_LATE_CALLBACK  callback)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_SPLICING_IsSwitchPointDefTooLate");

    return MSCPP::MS_MOR::IsSwitchPointDefTooLate(main_asset,
                                                from_playlist_entry_id,
                                                to_playlist_entry_id,
                                                shrec_msec_position,
                                                shrec_packet_number,
                                                callback);
}

MS_STATUS MS_SPLICING_SetStartLiveInSubstitionParameters(XCONNECTION                main_asset,
                                                        uint32_t                    starting_subst_entry_id,
                                                        bool                        is_start_subst_offset_valid,
                                                        MS_SHREC_POSITION_MSEC     shrec_msec_position)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_SPLICING_SetStartLiveInSubstitionParameters");

    return MSCPP::MS_MOR::SetStartLiveInSubstitionParameters(main_asset, starting_subst_entry_id, (XBOOL)is_start_subst_offset_valid, shrec_msec_position);
}

