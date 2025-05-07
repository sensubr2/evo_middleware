/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core
*  Task/Module Name    : system
*  File Name           : testsuite.c
*  Author              : Madhusudhan Nagaraju
*  Originated          :
*
*  Description         : Contains VOD test application
*                      :
*
*
******************************************************************************/
#ifdef PLAYER_TEST_SUITE

/* General includes */
#include "type.h"
#include "ucos.h"
#include "device.h"
#include "xtvtypes.h"


/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apixdbg.h"

#include "apisvm.h"
#include "apiofs.h"
#include "apiplay.h"
#include "apirtc.h"

/* Intermodule includes */
#include "coretask.h"
#include "tv_core.h"
#include "coredbg.h"
#include "rtc.h"

#define REGISTER_NIT_LEN    (37)
#define UNREGISTER_NIT_LEN  (12)

static STATUS RegisterVodNIT(void);
static STATUS UnregisterVodNIT( void );

/**
 * Storage for values passed up via SetupForDummyNIT(), used by the routine
 * FinishAndRegisterNIT() to create a dummy-NIT section for the Core, and
 * to fill in the f_dvb_xxx fields defined above for a valid DVB tuning triplet.
 */
static USHORT f_stored_networkid = 0x1234;

/**
 * Pseudo version number for the built dummy nit.
 */
static UBYTE f_nit_version = 0;

BOOLEAN VODTestApp(ULONG event, void *payload)
{

    /* Configure everything here */
    static ULONG player_handle, session_handle;
    UBYTE vod_rtsp_url[256] = "rtsp://10.101.13.13/88888888/16/20101215/268435547/jdft20101127_out_out.ts?";
    UBYTE heartbeat_acs_url[256] = "http://10.101.13.12:8082/EPG/jsp/STBStateReport.jsp?sessID=IPQAM001|403.000|9716|2";
    UBYTE http_cookie_str_val[100] = "JSESSIONID=AB7DF6A0ABAC64F56AC511296C987775";
    UBYTE vod_qam_ip_addr[50] = "10.101.13.20";
    UBYTE vod_qam_port_range[20] = "9716";
    VOD_VENDOR_TYPE vendor_type = CABLE_VOD_VENDOR_TYPE_HUAWEI;
    USHORT heartbeat_acs_interval = 10000;
    DELIVERY_DESC tuning_deliv = {0};
    ULONG curr_position = 0;
    SHORT speed_num = 0;
    USHORT speed_den = 0;
    ULONG position_in_msecs = 0;
    ULONG timer_id;
    XCONNECTION vod_xconn = XCONNECTION_INVALID;
    IP_NETWK_IFACE netwk_if_config;
    GENERIC_EVENT_REF ev_ref = {0};
    static BOOLEAN return_path_configured = FALSE;
    BOOLEAN processed = FALSE;
    static BOOLEAN f_set_speed_on = FALSE, f_vod_playback_on = FALSE;
    static SHORT current_speed = 0xFFFF;
    SHORT temp_speed = 0xFFFF;

    USHORT stream_status;
    ev_ref.event_ref.dvb_ref.service_id = 9999;
    ev_ref.event_ref.dvb_ref.transport_stream_id = 1;
    ev_ref.event_ref.dvb_ref.original_network_id = 0xFFFF;
    ev_ref.event_ref.dvb_ref.event_id = 37;

    if(return_path_configured == FALSE)
    {
        netwk_if_config.ifType = IP_IF_ETHERNET;
        APIOfsConfigReturnPath(&netwk_if_config);
        return_path_configured = TRUE;
    }
    switch(event)
    {
        case EV_IR_KEY_GREEN:

            CoreDebug("Engine.c,\t TaskApp() SUCCESS !!!! - CreatePlayer ");
            if(OK == APICreatePlayer(VOD_CABLE_PLAYER, &player_handle))
            {
                CoreDebug("Engine.c,\t TaskApp() SUCCESS !!!! - CreatePlayerSessionEx ");
                if(OK == APICreatePlayerSessionEx(player_handle, &session_handle))
                {
                    PLAYER_PARAMETER play_param;

                    CoreDebug("Engine.c,\t TaskApp() SUCCESS !!!! - Session creation ");

                    /* Fill vod_rtsp_url */
                    play_param.vod_serv_url_ex.vod_server_url = vod_rtsp_url;
                    play_param.vod_serv_url_ex.vod_server_url_length = strlen(vod_rtsp_url);
                    APISetPlayerSessionParameter(player_handle, session_handle, PLAYER_PARAM_TYPE_VOD_SERVER_URL_EX, &play_param);

                    /* Fill service ref here */
                    play_param.vod_event_ref.event_ref = ev_ref;
                    APISetPlayerSessionParameter(player_handle, session_handle, PLAYER_PARAM_TYPE_VOD_EVENT_REF, &play_param);

                    /* Update play_param.delivery_info here */
                    memset(&play_param,0,sizeof(PLAYER_PARAMETER));
                    play_param.delivery_info = (PLAYER_PARAMETER_DELIVERY_INFO) tuning_deliv;
                    APISetPlayerSessionParameter(player_handle, session_handle, PLAYER_PARAM_TYPE_DELIVERY_INFO, &play_param);

                    /* Update Heartbeat URL, Heartbeat interval, HTTP Cookie here VOD QAM IP and port range in vod_vendor_params */
                    play_param.vod_vendor_params.vendor_type = vendor_type;
                    play_param.vod_vendor_params.vod_vsp.cab_huawei.service_heartbeat_url = heartbeat_acs_url;
                    play_param.vod_vendor_params.vod_vsp.cab_huawei.service_heartbeat_interval = heartbeat_acs_interval;
                    play_param.vod_vendor_params.vod_vsp.cab_huawei.http_cookie = http_cookie_str_val;
                    play_param.vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_addr = vod_qam_ip_addr;
                    play_param.vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_port_range = vod_qam_port_range;

                    APISetPlayerSessionParameter(player_handle, session_handle, PLAYER_PARAM_TYPE_VENDOR_SPECIFIC, &play_param);

                    /* Mark this is clear asset playback */
                    play_param.asset_flags = CLEAR_VOD_ASSET;
                    APISetPlayerSessionParameter(player_handle, session_handle, PLAYER_PARAM_TYPE_ASSET_FLAGS, &play_param);

                    CoreDebug("Engine.c,\t TaskApp() SUCCESS !!!! - Session creation ");

                    /* Start VOD Session here */
                    APIStartPlayerSession(player_handle, session_handle);

                    f_vod_playback_on = TRUE;

                    (void)TimerSetTimerEx(&timer_id, 20000,
                                  APP_EV_QUEUE,
                                  APP_TASK,
                                  OSGetTaskID(),EV_IR_KEY_YELLOW);

                }
                else
                {
                    APIDestroyPlayer(player_handle);
                    player_handle = 0;
                    CoreDebug("Engine.c,\t TaskApp() ERROR !!!! - Session creation ");
                }
            }
            processed = FALSE;
            break;

        case EV_IR_KEY_RED:
            UnregisterVodNIT();
            APIStopPlay(player_handle, session_handle);
            processed = FALSE;
            f_vod_playback_on = FALSE;
            break;
        case EV_IR_KEY_YELLOW:
            if(TRUE == f_vod_playback_on)
            {
                 if(APIGetPosition( player_handle, session_handle, &position_in_msecs) == OK)
                 {
                     CoreDebug("Engine.c,\t TaskApp() Current Play position = %lu ",position_in_msecs);

                     (void)TimerSetTimerEx(&timer_id, 20000,
                                   APP_EV_QUEUE,
                                   APP_TASK,
                                   OSGetTaskID(),EV_IR_KEY_YELLOW);

                 }
                 else
                 {
                     CoreDebug("Engine.c,\t TaskApp() ERROR !!!! -Failed to get the current position ");
                 }
            }
            processed = FALSE;
            break;

        case EV_PLAYER_SESSION_CREATE_SUCCESS:
             {

                 STATUS xstatus= OK;
                 XLOCATOR_EVENT loc_event = {0};
                 XLOCATOR src_cfg = {0};
                 MW_EVENT_REF mw_event_ref = {0};


                 CoreDebug("Engine.c,\t TaskApp() - EV_PLAYER_SESSION_CREATE_SUCCESS ");

                 /* Register Supplementary section */
                 RegisterVodNIT();

                 /* Call CORE_CONN_Configure() or CORE_SelectAVService() here and then APIStartPlay() */
                 APIGetXConnectionByType(&vod_xconn,XCONNTYPE_LIVE_VIEWING);
                 mw_event_ref.service_id             = 1;
                 mw_event_ref.transport_stream_id    = 0x56;
                 mw_event_ref.original_network_id    = 0x1234;

                 xstatus = XMW_LOCATOR_EVENT_Make(FALSE,  mw_event_ref,  &loc_event);
                 xstatus = XMW_LOCATOR_MakeFromLocatorEvent(&loc_event, &src_cfg);

                 CORE_SelectAVService(vod_xconn,&src_cfg);

                 if(OK == APIStartPlay(player_handle, session_handle, ev_ref, NULL, 0, 0, END_POSITION, 1, 0))
                 {
                     CoreDebug("Engine.c,\t TaskApp() - Start Play SUCESSS ");
                 }
                 else
                 {
                     CoreDebug("Engine.c,\t TaskApp() ERROR !!!! - Start Play failure ");
                 }
                 processed = TRUE;
              }
            break;

        case EV_PLAYER_SESSION_CREATE_FAILURE:
            CoreDebug("Engine.c,\t TaskApp() ERROR !!!! - EV_PLAYER_SESSION_CREATE_FAILURE received ");
            CoreDebug("Engine.c,\t TaskApp() Player Error code = %d  ",((PL_PLAYER_SESSION_CREATE_FAILURE *)payload)->error_code);
            APIDestroyPlayer(player_handle);
            player_handle = 0;
            session_handle = 0;
            current_speed = 0XFFFF;
            processed = TRUE;
            break;

        case EV_PLAYER_PLAY_SUCCESS:

            CoreDebug("Engine.c,\t TaskApp() SUCCESS !!!! - EV_PLAYER_PLAY_SUCCESS received ");
            current_speed = 1;
#if 0
            HDIStartAudioXt(0);
            HDIStartVideoXt(0);
#endif
            HDIEnableVideoPlaneXt(0, TRUE);

            processed = TRUE;
            break;

        case EV_PLAYER_PLAY_FAILURE:
             CoreDebug("Engine.c,\t TaskApp() ERROR !!!! - EV_PLAYER_PLAY_FAILURE received ");
             APIDestroyPlayerSession(player_handle, session_handle);
             session_handle = 0;
             processed = TRUE;
             break;

        case EV_IR_KEY_PLAY:
            if(TRUE == f_vod_playback_on)
            {
                 CoreDebug("Engine.c,\t TaskApp() SUCCESS !!!! - PLAY key pressed...");
                 if(OK == APISetSpeed(player_handle, session_handle, 1, 1, CURRENT_POSITION))
                 {
                     f_set_speed_on = TRUE;
                     current_speed = 1;
                     CoreDebug("Engine.c,\t TaskApp() SUCCESS !!!! - VOD Play success");
                 }
                 else
                 {
                     CoreDebug("Engine.c,\t TaskApp() ERROR !!!! - VOD Play failed");
                 }
                 processed = TRUE;
            }
            else
            {
                processed = FALSE;
            }
             break;

        case EV_IR_KEY_PAUSE:
        case EV_IR_KEY_SELECT:
            if(TRUE == f_vod_playback_on)
            {
                CoreDebug("Engine.c,\t TaskApp() SUCCESS !!!! - PAUSE key pressed...");
                if(current_speed == 0)
                {
                    if(OK == APISetSpeed(player_handle, session_handle, 1, 1, CURRENT_POSITION))
                    {
                        f_set_speed_on = TRUE;
                        current_speed = 1;
                        CoreDebug("Engine.c,\t TaskApp() SUCCESS !!!! - VOD Play Speed");
                    }
                }
                else if(OK == APISetSpeed(player_handle, session_handle, 0, 1, CURRENT_POSITION))
                {
                    f_set_speed_on = TRUE;
                    current_speed = 0;
                    CoreDebug("Engine.c,\t TaskApp() SUCCESS !!!! - VOD Pause Speed");
                }
                processed = TRUE;
            }
            else
            {
                processed = FALSE;
            }
            break;

        case EV_IR_KEY_FASTFORWARD:
        case EV_IR_KEY_RIGHT:
            CoreDebug("Engine.c,\t TaskApp() SUCCESS !!!! - FAST_FORW key pressed...");
            if(TRUE == f_vod_playback_on)
            {
                if(current_speed == 32)
                {
                    processed = TRUE;
                    break;
                }
                if(current_speed == 0 || current_speed < 0)
                {
                    current_speed = 1;
                }
                if(OK == APISetSpeed(player_handle, session_handle, (2 * current_speed), 1, CURRENT_POSITION))
                {
                    f_set_speed_on = TRUE;
                    current_speed *= 2;
                    CoreDebug("Engine.c,\t TaskApp() SUCCESS !!!! - VOD FF Speed");
                }
                else
                {
                    CoreDebug("Engine.c,\t TaskApp() ERROR !!!! - VOD FF Speed");
                }
                processed = TRUE;
            }
            else
            {
                CoreDebug("Engine.c,\t TaskApp() VOD playback is not in progress");
                processed = FALSE;
            }
            break;

        case EV_IR_KEY_REWIND:
        case EV_IR_KEY_LEFT:
             if( TRUE == f_vod_playback_on)
             {
                CoreDebug("Engine.c,\t TaskApp() SUCCESS !!!! - FAST_BACKWARD key pressed...");
                if(current_speed == -32)
                {
                    processed = TRUE;
                    break;
                }
                if(current_speed == 0 || current_speed > 0)
                {
                    current_speed = 1;
                }
                temp_speed = current_speed;
                if(current_speed <0)
                {
                    temp_speed = -(temp_speed);
                }
                if(OK == APISetSpeed(player_handle, session_handle, (-2 * temp_speed), 1, CURRENT_POSITION))
                {
                    f_set_speed_on = TRUE;
                    if(current_speed <0 )
                    current_speed *= 2;
                    else
                    current_speed *= -2;
                    CoreDebug("Engine.c,\t TaskApp() SUCCESS !!!! - VOD RW Speed");
                }
                else
                {
                    CoreDebug("Engine.c,\t TaskApp() ERROR !!!! - VOD RW Speed");
                }
                processed = TRUE;
             }
             else
             {
                processed = FALSE;
             }
            break;


        case EV_PLAYER_STOP_SUCCESS:
            CoreDebug("Engine.c,\t TaskApp() SUCCESS !!!! - EV_PLAYER_STOP_SUCCESS received ");
            APIDestroyPlayerSession(player_handle, session_handle);
            session_handle = 0;
            f_vod_playback_on = FALSE;
            processed = TRUE;
            break;

        case EV_PLAYER_STOP_FAILURE:
             CoreDebug("Engine.c,\t TaskApp() ERROR !!!! - EV_PLAYER_STOP_FAILURE received ");
             APIDestroyPlayerSession(player_handle, session_handle);
             session_handle = 0;
             f_vod_playback_on = FALSE;
             processed = TRUE;
             break;

        case EV_PLAYER_SESSION_DESTROY_SUCCESS:
             CoreDebug("Engine.c,\t TaskApp() SUCCESS !!!! - EV_PLAYER_SESSION_DESTROY_SUCCESS received ");
             APIDestroyPlayer(player_handle);
             session_handle = 0;
             player_handle = 0;
             current_speed = 0XFFFF;
             f_vod_playback_on = FALSE;
             processed = TRUE;
             break;

        case EV_PLAYER_SESSION_DESTROY_FAILURE:
             APIDestroyPlayer(player_handle);

             CoreDebug("Engine.c,\t TaskApp() ERROR !!!! - EV_PLAYER_SESSION_DESTROY_FAILURE received ");
             f_vod_playback_on = FALSE;
             session_handle = 0;
             player_handle = 0;
             current_speed = 0XFFFF;
             processed = TRUE;
             break;

        case EV_PLAYER_SET_POSITION_SUCCESS:
             CoreDebug("Engine.c,\t TaskApp() EV_PLAYER_SET_POSITION_SUCCESS  received ");
             if(OK == APIGetPosition(player_handle, session_handle, &curr_position))
             {
                 CoreDebug("Engine.c,\t Current position = %lu milliseconds",curr_position);
             }
             else
             {
                 CoreDebug("Engine.c Falied to get the current position");
             }
             processed = TRUE;
             break;

        case EV_PLAYER_SET_POSITION_FAILURE:
             CoreDebug("Engine.c,\t TaskApp() ERROR !!!! - EV_PLAYER_SET_POSITION_FAILURE received ");
             CoreDebug("Engine.c,\t TaskApp() error code = %d ",((PL_PLAYER_SET_POSITION_FAILURE*)payload)->error_code);
             processed = TRUE;
             break;

        case EV_PLAYER_STREAM_STATUS_CHANGE:
             CoreDebug("Engine.c,\t TaskApp() !!!! - EV_PLAYER_STREAM_STATUS_CHANGE received ");
             CoreDebug("Engine.c,\t TaskApp() Current stream status = %d",((PL_PLAYER_STREAM_STATUS_CHANGE*)payload)->stream_status);
             stream_status = ((PL_PLAYER_STREAM_STATUS_CHANGE*)payload)->stream_status;
             if(stream_status == STREAM_REACHED_END)
             {
                APISetSpeed(player_handle,session_handle,-2,1, CURRENT_POSITION);
             }
             else if(stream_status == STREAM_REACHED_START)
             {
                 APISetSpeed(player_handle, session_handle, 1, 1, CURRENT_POSITION);

             }

             processed = TRUE;
             break;

        case EV_PLAYER_SET_SPEED_SUCCESS:

             CoreDebug("Engine.c,\t TaskApp() EV_PLAYER_SET_SPEED_SUCCESS  received ");
             if(OK == APIGetSpeed(player_handle, session_handle, &speed_num, &speed_den))
             {
                 current_speed = speed_num/speed_den;
                 CoreDebug("Engine.c,\t Current speed = %dX ",current_speed);
             }
             else
             {
                 speed_num = 0;
                 speed_den = 0;
                 CoreDebug("Engine.c Falied to get the current position");
             }
             processed = TRUE;
             break;

      case EV_PLAYER_SET_SPEED_FAILURE:

           CoreDebug("Engine.c,\t TaskApp() !!!!!!!! EV_PLAYER_SET_SPEED_FAILURE  received ");
           CoreDebug("Engine.c,\t TaskApp() error code = %d ",((PL_PLAYER_SET_SPEED_FAILURE*)payload)->error_code);
           if(OK == APIGetSpeed(player_handle, session_handle, &speed_num, &speed_den))
           {
               current_speed = speed_num/speed_den;
               CoreDebug("Engine.c,\t Current speed = %dX ",current_speed);
               APISetSpeed(player_handle,session_handle,speed_num * 2,speed_den,CURRENT_POSITION);
           }

           processed = TRUE;
           break;

       default:
          processed = FALSE;
          break;
    }

    return processed;
}

/****************************************************************************
 *
 *  Function Name : addBits
 *  Description   : Private function to append bits to a stream, used for
 *                  building a NIT section.
 *
 *                  The specified number of bits from a given a value are
 *                  appended MSB first to a buffer, with byte and bit index
 *                  values supplied and updated.
 *
 *                  It is assumed that the buffer was cleared before starting
 *                  to add bits, therefore it is only necessary for this routine
 *                  to write "1"'s.
 *
 *  Arguments     : buffer          Base address of buffer
 *                  p_bit_index     Pointer to storage for current bit offset
 *                  p_byte_index    Pointer to storage for current byte offset
 *                  nbits           Number of significant bits to append
 *                  value           Data value
 *
 *  Returns       : nothing.
 *
 ******************************************************************************/

static void addBits(UBYTE *buffer, UBYTE *p_bit_index, UBYTE *p_byte_index,
                    UBYTE nbits, ULONG value )
{
    ULONG src_msk = ((ULONG)1 << (nbits-1));
    ULONG i;

    for (i=0; i<nbits; i++)
    {
        if (value&src_msk)
        {
            buffer[ p_byte_index[0] ] |= (1<<p_bit_index[0]);
        }
        src_msk>>=1;
        if (p_bit_index[0] == 0)
        {
            p_bit_index[0] = 7;
            p_byte_index[0]++;
        } else {
            p_bit_index[0]--;
        }
    }
}


/****************************************************************************
 *
 *  Function Name : FinishAndRegisterNIT
 *  Description   : Called in response to the VOD server providing us with
 *                  cable MPEG tuning parameters. Used in conjunction with
 *                  the information previously passed in via SetupForDummyNIT()
 *                  to build a NIT table for Core, and create the DVB tuning
 *                  triplet needed for the application.
 *
 *  Arguments     : qamMode, frequency, programNumber   MPEG tune triplet.
 *
 *  Returns       : OK  on success, otherwise ERROR.
 *
 ******************************************************************************/

static STATUS RegisterVodNIT(void)
{
    STATUS rc = ERROR;

    UBYTE qamMode = 3; /*QAM64 from hdifront.h*/
    ULONG frequency = 0x4030000;
    ULONG stored_symbolrate = 0x68750;
    UBYTE stored_innerFEC = 15;
    UBYTE stored_outerFEC = 2;
    USHORT stored_original_network_id = 0x1234;
    USHORT stored_transport = 0x56;

    /* Okay, we have :-
            f_stored_symbol_rate
            f_stored_innerFEC
            f_stored_outerFEC
            f_stored_networkid
            f_stored_original_network_id
            f_stored_transport

            qamMode
            frequency
            programNumber

        Which together should be all the information we need to build a NIT
        section for Core, and to fill in the

                f_dvb_network   f_dvb_transport     f_dvb_service

        file globals above, with a suitable DVB triplet for tuning to the
        supplied service.


        Each time we register a NIT section with Core we must increment the
        version field so that it is accepted, the global f_nit_version is
        used for that purpose.

        Core API for adding a NIT section is described in STA-9093
    */

    /* bump NIT version */
    f_nit_version++;

    /* build and register NIT

        NIT Table

            table_id                                 8 bits
            section_syntax_indicator                 1 bit          must be 1
            reserved                                 1 bit
            reserved                                 2 bits
            section_length                          12 bits         byte length of data after this field
            network_id                              16 bits
            reserved                                 2 bits
            version_number                           5 bits
            current_next_indicator                   1 bit          1? valid
            section_number                           8 bits         0x00    first section
            last_section_number                      8 bits         0x00    last section (Ie this table is singular)
            reserved                                 4 bits
            network_descriptors_length              12 bits         0x000   we have no descriptors
                0..n descriptors()
            reserved                                 4 bits
            transport_stream_loop_len               12 bits         byte size after this field until CRC32
                for 0..n
                    transport_stream_id             16 bits
                    original_network_id             16 bits
                    reserved                         4 bits
                    transport_descriptors_length    12 bits         we have 1 descriptor, this is 0x0B
                        for 0..n
                            descriptor()                            a single cable delivery descriptor
            CRC32                                   32 bits


        ******
        CQ21249 SK - change cable_delivery_system_descriptor (0x44)
                    to private_cable_delivery_system_descriptor (0xE7)
                    and add descriptor_subtag
        ******

        Cable Delivery Descriptor

            descriptor_tag       8 bits     0xE7
            descriptor_length    8 bits     byte length after this field ( 0x0B )
            frequency           32 bits
            reserved            12 bits
            FEC_outer            4 bits
            modulation           8 bits
            symbol_rate         28 bits
            FEC_inner            4 bits
            descriptor_subtag   16 bits     0xFFFF
                            ------
                               120 bits (15 bytes)

        All reserved bits shall be set to 1

        Unrolling all this into a table which just describes 1 cable delivery lookup

        1   table_id                                 8 bits         0x41 NIT_other
        2   section_syntax_indicator                 1 bit          0x1
        3   reserved                                 1 bit          0x1
        4   reserved                                 2 bits         0x3
        5   section_length                          12 bits         0x20
        6   network_id                              16 bits         f_stored_network_id
        7   reserved                                 2 bits         0x3
        8   version_number                           5 bits         f_nit_version & 0x1F
        9   current_next_indicator                   1 bit          0x1
        10  section_number                           8 bits         0x00
        11  last_section_number                      8 bits         0x00
        12  reserved                                 4 bits         0xF
        13  network_descriptors_length              12 bits         0x000
        14  reserved                                 4 bits         0xF
        15  transport_stream_loop_len               12 bits         0x13
        16          transport_stream_id             16 bits         f_stored_transport
        17          original_network_id             16 bits         f_stored_original_network_id
        18          reserved                         4 bits         0xF
        19          transport_descriptors_length    12 bits         0x0D
        20              descriptor_tag               8 bits         0xE7
        21              descriptor_length            8 bits         0x0B
        22              frequency                   32 bits         frequency
        23              reserved                    12 bits         0xFFF
        24              FEC_outer                    4 bits         f_stored_outerFEC
        25              modulation                   8 bits         qamMode
        26              symbol_rate                 28 bits         f_stored_symbol_rate
        27              FEC_inner                    4 bits         f_stored_innerFEC
        28              descriptor_subtag           16 bits         0xFFFF
        29  CRC32                                   32 bits         0x00000000 core won't use
                                                ------------
                                                   296 bits (37 bytes)
    */
    {       /* -- NIT builder -- */
        UBYTE nit[REGISTER_NIT_LEN];
        UBYTE bitindex = 7;
        UBYTE byteindex = 0;

        memset(nit,0,REGISTER_NIT_LEN);
        addBits(nit, &bitindex, &byteindex,  8, 0x00000041);                    /*  1 */
        addBits(nit, &bitindex, &byteindex,  1, 0x00000001);                    /*  2 */
        addBits(nit, &bitindex, &byteindex,  1, 0x00000001);                    /*  3 */
        addBits(nit, &bitindex, &byteindex,  2, 0x00000003);                    /*  4 */
        addBits(nit, &bitindex, &byteindex, 12, 0x00000020);                    /*  5 */
        addBits(nit, &bitindex, &byteindex, 16, f_stored_networkid);            /*  6 */
        addBits(nit, &bitindex, &byteindex,  2, 0x00000003 );                   /*  7 */
        addBits(nit, &bitindex, &byteindex,  5, (ULONG)f_nit_version & 0x1F);           /*  8 */
        addBits(nit, &bitindex, &byteindex,  1, 0x00000001);                    /*  9 */
        addBits(nit, &bitindex, &byteindex,  8, 0x00000000);                    /* 10 */
        addBits(nit, &bitindex, &byteindex,  8, 0x00000000);                    /* 11 */
        addBits(nit, &bitindex, &byteindex,  4, 0x0000000F);                    /* 12 */
        addBits(nit, &bitindex, &byteindex, 12, 0x00000000);                    /* 13 */
        addBits(nit, &bitindex, &byteindex,  4, 0x0000000F);                    /* 14 */
        addBits(nit, &bitindex, &byteindex, 12, 0x00000013);                    /* 15 */
        addBits(nit, &bitindex, &byteindex, 16, stored_transport);          /* 16 */
        addBits(nit, &bitindex, &byteindex, 16, stored_original_network_id);    /* 17 */
        addBits(nit, &bitindex, &byteindex,  4, 0x0000000F);                    /* 18 */
        addBits(nit, &bitindex, &byteindex, 12, 0x0000000D);                    /* 19 */
        addBits(nit, &bitindex, &byteindex,  8, 0x000000E7);                    /* 20 */
        addBits(nit, &bitindex, &byteindex,  8, 0x0000000B);                    /* 21 */
        addBits(nit, &bitindex, &byteindex, 32, frequency);                     /* 22 */
        addBits(nit, &bitindex, &byteindex, 12, 0x00000FFF);                    /* 23 */
        addBits(nit, &bitindex, &byteindex,  4, stored_outerFEC);               /* 24 */
        addBits(nit, &bitindex, &byteindex,  8, qamMode);                       /* 25 */
        addBits(nit, &bitindex, &byteindex, 28, stored_symbolrate);         /* 26 */
        addBits(nit, &bitindex, &byteindex,  4, stored_innerFEC);               /* 27 */
        addBits(nit, &bitindex, &byteindex, 16, 0x0000FFFF);                    /* 28 */
        addBits(nit, &bitindex, &byteindex, 32, 0x00000000);                    /* 29 */

#ifdef OUTPUT_DEBUG_INFO
        {
            int i;
            DEBUG_OutputDebugString("Calling APIRegisterSupplementarySection()");
            for (i=0; i<REGISTER_NIT_LEN; i++)
            {
                if (i%8==0)
                {
                    DEBUG_OutputDebugString("\n");
                }
                DEBUG_OutputDebugString("%02x, ",nit[i]);
            }
        }
#endif /* OUTPUT_DEBUG_INFO */

        rc = APIRegisterSupplementarySection(nit);
    }

    return rc;
}

/****************************************************************************
 *
 *  Function Name : UnregisterNIT
 *  Description   : Unregister NIT-O section when we receive a SessionEnded
 *                  message from the VOD Engine
 *
 *  Arguments     : None
 *
 *  Returns       : OK  on success, otherwise ERROR.
 *
 ******************************************************************************/

static STATUS UnregisterVodNIT( void )
{
    STATUS rc = ERROR;

    /*
    CQ19371 states:
    The API specifies that Core will remove a section from the database when
    its tid extensions match but has a NULL body,
    i.e. a section length of 9

    The NULL section must contain all information upto and including the last
    table_id_extension for that type of table, and the section length must reflect
    this length + the CRC length.
    (Core can live without the CRC length when removing sections if not adding 4 it
    makes life easier),

    So for the tables we use...

        NIT
        tableid                 checked
        section length (9)      checked
        network id              checked (last field before optional CRC data)
        CRC                     not required, but must be present in the section length


    NIT Table

        1   table_id                                 8 bits         0x41 NIT_other
        2   section_syntax_indicator                 1 bit          0x1
        3   reserved                                 1 bit          0x1
        4   reserved                                 2 bits         0x3
        5   section_length                          12 bits         0x9
        6   network_id                              16 bits         f_stored_network_id
        7   reserved                                 2 bits         0x3
        8   version_number                           5 bits         f_nit_version & 0x1F
        9   current_next_indicator                   1 bit          0x1
        10  section_number                           8 bits         0x00
        11  last_section_number                      8 bits         0x00
        12  CRC32                                   32 bits         0x00000000 core won't use
                                                ------------
                                                    96 bits (12 bytes)
    */
    {       /* -- NIT builder -- */
        UBYTE nit[UNREGISTER_NIT_LEN];
        UBYTE bitindex = 7;
        UBYTE byteindex = 0;

        memset(nit,0,UNREGISTER_NIT_LEN);
        addBits(nit, &bitindex, &byteindex,  8, 0x00000041);                    /*  1 */
        addBits(nit, &bitindex, &byteindex,  1, 0x00000001);                    /*  2 */
        addBits(nit, &bitindex, &byteindex,  1, 0x00000001);                    /*  3 */
        addBits(nit, &bitindex, &byteindex,  2, 0x00000003);                    /*  4 */
        addBits(nit, &bitindex, &byteindex, 12, 0x00000009);                    /*  5 */
        addBits(nit, &bitindex, &byteindex, 16, f_stored_networkid);            /*  6 */
        addBits(nit, &bitindex, &byteindex,  2, 0x00000003 );                   /*  7 */
        addBits(nit, &bitindex, &byteindex,  5, (ULONG)f_nit_version & 0x1F);           /*  8 */
        addBits(nit, &bitindex, &byteindex,  1, 0x00000001);                    /*  9 */
        addBits(nit, &bitindex, &byteindex,  8, 0x00000000);                    /* 10 */
        addBits(nit, &bitindex, &byteindex,  8, 0x00000000);                    /* 11 */
        addBits(nit, &bitindex, &byteindex, 32, 0x00000000);                    /* 12 */

#ifdef OUTPUT_DEBUG_INFO
        {
            int i;
            DEBUG_OutputDebugString("Calling APIRegisterSupplementarySection()");
            for (i=0; i<UNREGISTER_NIT_LEN; i++)
            {
                if (i%8==0)
                {
                    DEBUG_OutputDebugString("\n");
                }
                DEBUG_OutputDebugString("%02x, ",nit[i]);
            }
        }
#endif /* OUTPUT_DEBUG_INFO */

        rc = APIRegisterSupplementarySection(nit);
    }

    return rc;
}

#else
static char dummy = 0;

#endif /*PLAYER_TEST_SUITE*/



