/*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:    This file contains the functionality necessary to support
                    the AV Transport interface of the UMR (renderer).

 */
/* General includes */
#include "stdio.h"
#include "type.h"
#include "ucos.h"

#include "apitype.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "coredbg.h"

#include "system_common.h"
#include "systemconfig_common.h"
#include "systemutil_xml.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "system_common.h"
#include "semaphore.h"
#include "memman_api.h"
#include "ssm_upnp.h"
#include "ssm_upnp_device.h"
#include "upnp.h"

#include "umr.h"
#include "umr_avt.h"

#define AVT_COMM_INDEX               (0)
#define AVT_DESC_LENGTH_INDEX            (1)
#define AVT_COMM_ACCP_DESC_BASE_INDEX       (0)
#define AVT_COMM_ACCP_STATUS_INDEX          (1)

#define AVT_INVALID_DESC_DATA               (0xFF)

#define DESC_COMM_TYPE_INDEX              (5)
#define DESC_LENGTH_INDEX            (5)

#define GET_UBYTE(p_byte)   ((UBYTE)*(p_byte))
#define GET_USHORT(p_byte)  (USHORT)((USHORT)*(p_byte) << 8 | *(p_byte+1))
#define GET_12BIT(p_byte)  (USHORT)((USHORT)(*(p_byte) & 0x0F) << 8 | *(p_byte+1))
#define GET_24BIT(p_byte)   (int)((int)*p_byte<<16 | (int)*(p_byte+1)<<8 | *(p_byte+2))
#define GET_ULONG(p_byte)   (ULONG)((ULONG)*(p_byte) << 24 | (ULONG)*(p_byte+1) << 16 |\
                                    (ULONG)*(p_byte+2) << 8 | *(p_byte+3))

ULONG invalid_desc_data = 0xFF;

UMR_AVT_SYSTEM_STATE    requested_sys_state = {0xFF, {{{0xFF, 0xFF, 0xFF}}} , 0xFF, 0, 0};

extern MEMMAN_API_MemoryPoolHandle     *g_umr_pool_handle;

/******************************STATIC METHODS **********************************/
static void Get4bytes_from_Ulong(UBYTE *p, ULONG v)
{
    p[0] = v>>24;
    p[1] = v>>16;
    p[2] = v>>8;
    p[3] = v;
}


static void Get2bytes_from_Ushort(UBYTE *p, USHORT v)
{
    p[0] = v>>8;
    p[1] = v;
}
/*****************************************************************************/


void UMR_AVT_Test_Suite_Appl_Comm_Accp(UBYTE *payload_desc, UBYTE valid_comm_accp)
{
    UBYTE    *desc_to_send_avt     = NULL;
//    UBYTE    *payload_desc         = NULL;
    ULONG    status_to_send        = 0; //TO DO : based on what this will be set?
    UBYTE    in_index              = 5; //starting after command type desc n status
    UBYTE    out_index             = 0;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_AVT_Test_Suite_Appl_Comm_Accp","Entry"));

//    payload_desc = (UBYTE *)payload;


    /* TO DO: Check if the length of the desc to send is OK since len varies for diff actions n stream types. */
    desc_to_send_avt = (UBYTE *)MEMMAN_API_AllocStaticP(g_umr_pool_handle, 256);


    /* Additional params to be filled in for command acceptance. */
    desc_to_send_avt[0] = 1;
//    desc_to_send_avt[1] = 2;

    Get4bytes_from_Ulong(&desc_to_send_avt[1], status_to_send);


    /* Copy AVT command type, and its descriptor length. */
#if 0
    desc_to_send_avt[in_index] = payload_desc[out_index];
    in_index++;
    out_index++;
    desc_to_send_avt[in_index] = payload_desc[out_index];
    in_index++;
    out_index++;
    desc_to_send_avt[in_index++] = payload_desc[out_index++];
#endif

    memcpy((void *)&desc_to_send_avt[in_index], (void *)&payload_desc[out_index], 3);
    in_index   += 3;
    out_index  += 3;

    /* For play speed type, copy the speed. */
    if( (UMR_AVT_COMMAND_PLAY_SPEED == payload_desc[0]) &&
                 (UMR_AVT_TRANSPORT_TYPE_LIVE != payload_desc[3+4]) )
    {
        requested_sys_state.speed = GET_ULONG(&payload_desc[out_index]);

        memcpy((void *)&desc_to_send_avt[in_index], (void *)&payload_desc[out_index], 4);
        in_index   += 4;
        out_index  += 4;

        printf("UMR_AVT_Test_Suite_Appl_Comm_Accp: speed %u \n", requested_sys_state.speed);
    }


    /* For jump type, copy the position. */
    if( (UMR_AVT_COMMAND_PLAY_JUMP == payload_desc[0]) &&
            (UMR_AVT_TRANSPORT_TYPE_LIVE != payload_desc[3 + 4]) )
    {
        requested_sys_state.position = GET_ULONG(&payload_desc[out_index]);

        memcpy((void *)&desc_to_send_avt[in_index], (void *)&payload_desc[out_index], 4);
        in_index   += 4;
        out_index  += 4;

        printf("UMR_AVT_Test_Suite_Appl_Comm_Accp: position %u \n", requested_sys_state.position);
    }


    /* Copy the type of the stream to be played - live, record or RB. */
    desc_to_send_avt[in_index]            = payload_desc[out_index];    /// LIVE/ REC/ RB
    requested_sys_state.transport_type    = desc_to_send_avt[in_index];
    printf("UMR_AVT_Test_Suite_Appl_Comm_Accp: transport_type %u \n", requested_sys_state.transport_type);
    in_index++;
    out_index++;

    if(valid_comm_accp) //comm accp should be successful;. hence, copy the incoming params itself.
    {
        /* Live params passed only for play and stop type, hence copy the same. */
        if((UMR_AVT_COMMAND_START_PLAY == payload_desc[0]) || (UMR_AVT_COMMAND_STOP == payload_desc[0]))
        {
            if(UMR_AVT_TRANSPORT_TYPE_LIVE == requested_sys_state.transport_type)
            {
                memcpy((void *)&desc_to_send_avt[in_index], (void *)&payload_desc[out_index], 6 + 16); //6 is triplets(2*3) + 16 reserved

                requested_sys_state.transport.live.service.original_network_id = GET_USHORT(&payload_desc[out_index]);
                requested_sys_state.transport.live.service.transport_stream_id = GET_USHORT(&payload_desc[out_index + 2]);
                requested_sys_state.transport.live.service.service_id          = GET_USHORT(&payload_desc[out_index + 4]);

                in_index += 6;
                out_index += 6;
            }
        }


        /* Record params has more fields only for play, hence copy the params accordingly. */
        if(UMR_AVT_TRANSPORT_TYPE_RECORDED == requested_sys_state.transport_type)
        {
            if(UMR_AVT_COMMAND_START_PLAY == payload_desc[0])
            {
                memcpy((void *)&desc_to_send_avt[in_index], (void *)&payload_desc[out_index], 12 + 16);
                requested_sys_state.transport.file.program_id = GET_ULONG(&payload_desc[out_index]);
                requested_sys_state.position                  = GET_ULONG(&payload_desc[out_index + 4]);
                requested_sys_state.speed                     = GET_ULONG(&payload_desc[out_index + 8]);

                in_index += 12;
                out_index += 12;
            }
            else
            {
                memcpy((void *)&desc_to_send_avt[in_index], (void *)&payload_desc[out_index], 4 + 16);
                requested_sys_state.transport.file.program_id = GET_ULONG(&payload_desc[out_index]);

                in_index += 4;
                out_index += 4;
            }
        }


        /* Review Buffer params has more fields only for play, hence copy the params accordingly. */
        if(UMR_AVT_TRANSPORT_TYPE_RB == requested_sys_state.transport_type)
        {
            if(UMR_AVT_COMMAND_START_PLAY == payload_desc[0])
            {
                memcpy((void *)&desc_to_send_avt[in_index], (void *)&payload_desc[out_index], 10 + 16);
                requested_sys_state.transport.reviewbuf.service.original_network_id = GET_USHORT(&payload_desc[out_index]);
                requested_sys_state.transport.reviewbuf.service.transport_stream_id = GET_USHORT(&payload_desc[out_index + 2]);
                requested_sys_state.transport.reviewbuf.service.service_id          = GET_USHORT(&payload_desc[out_index + 4]);
                requested_sys_state.speed                                           = GET_ULONG(&payload_desc[out_index + 6]);

                in_index += 10;
                out_index += 10;
            }
            else
            {
                memcpy((void *)&desc_to_send_avt[in_index], (void *)&payload_desc[out_index], 6 + 16);
                requested_sys_state.transport.reviewbuf.service.original_network_id = GET_USHORT(&payload_desc[out_index]);
                requested_sys_state.transport.reviewbuf.service.transport_stream_id = GET_USHORT(&payload_desc[out_index + 2]);
                requested_sys_state.transport.reviewbuf.service.service_id          = GET_USHORT(&payload_desc[out_index + 4]);

                in_index += 6;
                out_index += 6;
            }
        }
    }
    else
    {
#if 0
        if(UMR_AVT_TRANSPORT_TYPE_LIVE == requested_sys_state.transport_type)
        {
            memcpy((void *)&desc_to_send_avt[in_index], (void *)&payload_desc[out_index], 6 + 16);
        }
        else if(UMR_AVT_TRANSPORT_TYPE_RECORDED == requested_sys_state.transport_type)
        {
            memcpy((void *)&desc_to_send_avt[in_index], (void *)&payload_desc[out_index], 12 + 16);
        }
        else if(UMR_AVT_TRANSPORT_TYPE_RB == requested_sys_state.transport_type)
        {
            memcpy((void *)&desc_to_send_avt[in_index], (void *)&payload_desc[out_index], 10 + 16);
        }
#else
        if(UMR_AVT_TRANSPORT_TYPE_LIVE == requested_sys_state.transport_type)
        {
            memset((void *)&desc_to_send_avt[in_index], invalid_desc_data, 6 + 16);
        }
        else if(UMR_AVT_TRANSPORT_TYPE_RECORDED == requested_sys_state.transport_type)
        {
            memset((void *)&desc_to_send_avt[in_index], invalid_desc_data, 12 + 16);
            printf("UMR_AVT_Test_Suite_Appl_Comm_Accp: REC: %u %u %u %u %u\n", desc_to_send_avt[in_index],
                    desc_to_send_avt[in_index + 1], desc_to_send_avt[in_index + 2],
                    desc_to_send_avt[in_index + 5], desc_to_send_avt[in_index + 12]);
        }
        else if(UMR_AVT_TRANSPORT_TYPE_RB == requested_sys_state.transport_type)
        {
            memset((void *)&desc_to_send_avt[in_index], invalid_desc_data, 10 + 16);
        }
#endif
    }
#if 0
    if(NULL != comm_accp_desc )
    {
        comm_accp_desc = (UBYTE *)MEMMAN_API_AllocStaticP(g_umr_pool_handle, 256);
    }

    comm_accp_desc = desc_to_send_avt;
#endif
    API_AVT_UpdateStatus(desc_to_send_avt);

    /* Memory allocation failed */
    if(NULL != desc_to_send_avt)
    {
         /* Free the data storage passed in from AVT. */
         (void)MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)desc_to_send_avt);
         desc_to_send_avt = NULL;
    }

//    CMIMemoryRelease(payload);
    // TO DO:Perform a API call here to UMR task.

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_AVT_Test_Suite_Appl_Comm_Accp","Exit"));
}



void UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_AVT_RESPONSE_STATUS resp_status, UBYTE response_valid)
{
    UBYTE *desc = NULL;
    UBYTE in_index= 0;
    UBYTE out_index= 3; //starting after transport type

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_AVT_Test_Suite_Appl_Action_Resp","Entry"));

    /* TO DO: Check if the length of the desc to send is OK since len varies for diff actions n stream types. */
    desc  = (UBYTE *)MEMMAN_API_AllocStaticP(g_umr_pool_handle, 256);

    desc[0] = resp_status;
    if(UMR_AVT_TRANSPORT_TYPE_LIVE == requested_sys_state.transport_type)
    {
        if(EPGE_STATUS_SIGNAL_STATE != resp_status)
        {
            desc[1] = 00;
            desc[2] = 22 + 1; // 1 is always for the transport type.
        }
        else
        {
            desc[1] = 00;
            desc[2] = 23 + 1;
        }
    }
    else if(UMR_AVT_TRANSPORT_TYPE_RECORDED == requested_sys_state.transport_type)
    {
        if(EPGE_STATUS_PLAY_SPEED != resp_status)
        {
            desc[1] = 00;
            desc[2] = 20 + 1;
        }
        else
        {
            desc[1] = 00;
            desc[2] = 24 + 1;
        }
    }
    else if(UMR_AVT_TRANSPORT_TYPE_RB == requested_sys_state.transport_type)
    {
        desc[1] = 00;
        if((EPGE_STATUS_PLAY_STARTED == resp_status) || (EPGE_STATUS_PLAY_SPEED == resp_status))
        {
            desc[2] = 26 + 1;
        }
        else
        {
            desc[2] = 22 + 1;
        }
    }


    if((EPGE_STATUS_PLAY_SPEED == resp_status) &&
        ((UMR_AVT_TRANSPORT_TYPE_RECORDED == requested_sys_state.transport_type) ||
        (UMR_AVT_TRANSPORT_TYPE_RB == requested_sys_state.transport_type)))
    {
        Get4bytes_from_Ulong(&desc[out_index], requested_sys_state.speed);
        out_index += 4;
    }

    if((EPGE_STATUS_SIGNAL_STATE == resp_status) && (UMR_AVT_TRANSPORT_TYPE_LIVE == requested_sys_state.transport_type))
    {
        //TO DO: feed the signal state with different values for testing.
        desc[out_index] = (UBYTE)requested_sys_state.transport_status;
//        Get4bytes_from_Ulong(&desc[out_index], requested_sys_state.transport_status);
        out_index += 1;
    }

    desc[out_index++] =  (UBYTE)requested_sys_state.transport_type;

    if(TRUE == response_valid)
    {
        if(UMR_AVT_TRANSPORT_TYPE_LIVE == requested_sys_state.transport_type)
        {
            Get2bytes_from_Ushort(&desc[out_index], requested_sys_state.transport.live.service.original_network_id);
            Get2bytes_from_Ushort(&desc[out_index + 2], requested_sys_state.transport.live.service.transport_stream_id);
            Get2bytes_from_Ushort(&desc[out_index + 4], requested_sys_state.transport.live.service.service_id);
            out_index += 6;
        }
        else if(UMR_AVT_TRANSPORT_TYPE_RECORDED == requested_sys_state.transport_type)
        {
            Get4bytes_from_Ulong(&desc[out_index], requested_sys_state.transport.file.program_id);
            out_index += 4;
        }
        else if(UMR_AVT_TRANSPORT_TYPE_RB == requested_sys_state.transport_type)
        {
            Get2bytes_from_Ushort(&desc[out_index], requested_sys_state.transport.reviewbuf.service.original_network_id);
            Get2bytes_from_Ushort(&desc[out_index + 2], requested_sys_state.transport.reviewbuf.service.transport_stream_id);
            Get2bytes_from_Ushort(&desc[out_index + 4], requested_sys_state.transport.reviewbuf.service.service_id);
            out_index += 6;
            if(EPGE_STATUS_PLAY_STARTED == resp_status)
            {
                Get4bytes_from_Ulong(&desc[out_index], requested_sys_state.speed);
                out_index += 4;
            }
        }
    }
    else if(FALSE == response_valid)
    {
        if(UMR_AVT_TRANSPORT_TYPE_LIVE == requested_sys_state.transport_type)
        {
            memset(&desc[out_index], invalid_desc_data, 6 + 4 + 4 + 16); //4: speed, 4: position
            out_index += 22;
        }
        if(UMR_AVT_TRANSPORT_TYPE_RECORDED == requested_sys_state.transport_type)
        {
            memset(&desc[out_index], invalid_desc_data, 4 + 4 + 16);//4 for speed - these additionals r only or sme cases.
            printf("UMR_AVT_Test_Suite_Appl_Comm_Accp: REC:  %u %u %u %u %u \n", desc[out_index],
                    desc[out_index + 1], desc[out_index + 2],
                    desc[out_index + 5], desc[out_index + 12]);
            out_index += 20;
        }
        else if(UMR_AVT_TRANSPORT_TYPE_RB == requested_sys_state.transport_type)
        {
            memset(&desc[out_index], invalid_desc_data , 10 + 16); //lets keep 4 bytes extra itself in order to decrease complexity.
            out_index += 26;
        }
    }

#if 0
    if(NULL != action_resp_desc)
    {
        action_resp_desc = (UBYTE *)MEMMAN_API_AllocStaticP(g_umr_pool_handle, 256);
    }

    action_resp_desc = desc;
#endif

    API_AVT_UpdateStatus(desc);

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_AVT_Test_Suite_Appl_Action_Resp","Exit"));
}



/******************  LIVE ACTIVITIES START *******************************/
void  Responses_Play_Live( UBYTE valid_response)
{
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_PLAY_STARTED, valid_response);
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_SIGNAL_STATE, valid_response);
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_PLAY_STOPPED, valid_response);
}

void  Responses_Stop_Live( UBYTE valid_response)
{
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_SIGNAL_STATE, valid_response);
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_PLAY_STOPPED, valid_response);
}
/**********************  LIVE ACTIVITIES END ***************************/


/***********************  RECORD ACTIVITIES START***********************/
void  Responses_Play_Record( UBYTE valid_response)
{
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_PLAY_STARTED, valid_response);
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_SIGNAL_STATE, valid_response);
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_AVT_CONTENT_EXPIRED, valid_response);
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_PLAY_STOPPED, valid_response);
}

void  Responses_Speed_Record( UBYTE valid_response)
{
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_PLAY_STARTED, valid_response);
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_PLAY_SPEED, valid_response);
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_END_OF_FILE_REACHED, valid_response);
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_BEGINNING_OF_FILE_REACHED, valid_response);
//    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_AVT_CONTENT_EXPIRED, valid_response);
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_PLAY_STOPPED, valid_response);
}

void  Responses_Jump_Record( UBYTE valid_response)
{
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_PLAY_STARTED, valid_response);
//    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_SIGNAL_STATE, valid_response);
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_END_OF_FILE_REACHED, valid_response);
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_BEGINNING_OF_FILE_REACHED, valid_response);
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_PLAY_STOPPED, valid_response);
}

void  Responses_Stop_Record( UBYTE valid_response)
{
//    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_SIGNAL_STATE, valid_response);
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_PLAY_STOPPED, valid_response);
}
/**********************  RECORD ACTIVITIES END*****************************/


/******************  REVIEW BUFFER ACTIVITIES START***********************/
void  Responses_Play_RB( UBYTE valid_response)
{
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_PLAY_STARTED, valid_response);
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_SIGNAL_STATE, valid_response);
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_PLAY_STOPPED, valid_response);
}

void  Responses_Speed_RB( UBYTE valid_response)
{
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_PLAY_STARTED, valid_response);
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_PLAY_SPEED, valid_response);
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_END_OF_FILE_REACHED, valid_response);
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_BEGINNING_OF_FILE_REACHED, valid_response);
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_PLAY_STOPPED, valid_response);
}

void  Responses_Jump_RB( UBYTE valid_response)
{
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_PLAY_STARTED, valid_response);
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_END_OF_FILE_REACHED, valid_response);
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_BEGINNING_OF_FILE_REACHED, valid_response);
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_PLAY_STOPPED, valid_response);
}

void  Responses_Stop_RB( UBYTE valid_response)
{
    UMR_AVT_Test_Suite_Appl_Action_Resp(EPGE_STATUS_PLAY_STOPPED, valid_response);
}
/******************  REVIEW BUFFER ACTIVITIES END***********************/


void Live_Comm_accp_success_Action_resp_success(void *desc_tag)
{
    UBYTE                *payload_desc = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Live_Comm_accp_success_Action_resp_success","Entry"));

    if(NULL != payload_desc)
    {
        UMR_AVT_Test_Suite_Appl_Comm_Accp(payload_desc, TRUE);

        if(UMR_AVT_COMMAND_START_PLAY == payload_desc[0])
        {
            Responses_Play_Live(TRUE);
        }
        else if(UMR_AVT_COMMAND_STOP == payload_desc[0])
        {
            Responses_Stop_Live(TRUE);
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Live_Comm_accp_success_Action_resp_success","Action does not exist !!"));
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Live_Comm_accp_success_Action_resp_success","payload_desc is NULL"));
    }


    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Live_Comm_accp_success_Action_resp_success","Exit"));
}

void Live_Comm_accp_success_Action_resp_fail(UBYTE *payload_desc)
{
    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SUCC_FAIL ::Live_Comm_accp_success_Action_resp_fail","Entry"));

    if(NULL != payload_desc)
    {
        UMR_AVT_Test_Suite_Appl_Comm_Accp(payload_desc, TRUE);

        if(UMR_AVT_COMMAND_START_PLAY == payload_desc[0])
        {
            Responses_Play_Live(FALSE);
        }
        else if(UMR_AVT_COMMAND_STOP == payload_desc[0])
        {
            Responses_Stop_Live(FALSE);
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Live_Comm_accp_success_Action_resp_fail", \
                                    "Action does not exist !!"));
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Live_Comm_accp_success_Action_resp_fail","payload_desc is NULL !!"));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Live_Comm_accp_success_Action_resp_fail","Exit"));
}

void Live_Comm_accp_fail_Action_resp_fail(UBYTE *payload_desc)
{
    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FAIL_FAIL:: Live_Comm_accp_fail_Action_resp_fail","Entry"));

    if(NULL != payload_desc)
    {
        UMR_AVT_Test_Suite_Appl_Comm_Accp(payload_desc, FALSE);

        if(UMR_AVT_COMMAND_START_PLAY == payload_desc[0])
        {
            Responses_Play_Live(FALSE);
        }
        else if(UMR_AVT_COMMAND_STOP == payload_desc[0])
        {
            Responses_Stop_Live(FALSE);
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Live_Comm_accp_fail_Action_resp_fail","Action does not exist !!"));
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Live_Comm_accp_fail_Action_resp_fail","payload_desc is NULL !!"));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Live_Comm_accp_fail_Action_resp_fail","Exit"));
}


void Record_Comm_accp_success_Action_resp_success(UBYTE *payload_desc)
{
    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SUC_SUCC:: Record_Comm_accp_success_Action_resp_success","Entry"));

    if(NULL != payload_desc)
    {
        UMR_AVT_Test_Suite_Appl_Comm_Accp(payload_desc, TRUE);

        if(UMR_AVT_COMMAND_START_PLAY == payload_desc[0])
        {
            Responses_Play_Record(TRUE);
        }
        else if(UMR_AVT_COMMAND_PLAY_SPEED == payload_desc[0])
        {
            Responses_Speed_Record(TRUE);
        }
        else if(UMR_AVT_COMMAND_PLAY_JUMP== payload_desc[0])
        {
            Responses_Jump_Record(TRUE);
        }
        else if(UMR_AVT_COMMAND_STOP == payload_desc[0])
        {
            Responses_Stop_Record(TRUE);
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Record_Comm_accp_success_Action_resp_success","Action does not exist !!"));
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Record_Comm_accp_success_Action_resp_success","payload_desc is NULL"));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Record_Comm_accp_success_Action_resp_success","Exit"));
}


void Record_Comm_accp_success_Action_resp_fail(UBYTE *payload_desc)
{
    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SUCC_FAIL ::Record_Comm_accp_success_Action_resp_fail","Entry"));

    if(NULL != payload_desc)
    {
        UMR_AVT_Test_Suite_Appl_Comm_Accp(payload_desc, TRUE);

        if(UMR_AVT_COMMAND_START_PLAY == payload_desc[0])
        {
            Responses_Play_Record(FALSE);
        }
        else if(UMR_AVT_COMMAND_PLAY_SPEED == payload_desc[0])
        {
            Responses_Speed_Record(FALSE);
        }
        else if(UMR_AVT_COMMAND_PLAY_JUMP== payload_desc[0])
        {
            Responses_Jump_Record(FALSE);
        }
        else if(UMR_AVT_COMMAND_STOP == payload_desc[0])
        {
            Responses_Stop_Record(FALSE);
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Record_Comm_accp_success_Action_resp_fail", \
                                    "Action does not exist !!"));
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Record_Comm_accp_success_Action_resp_fail","payload_desc is NULL !!"));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Record_Comm_accp_success_Action_resp_fail","Exit"));
}

void Record_Comm_accp_fail_Action_resp_fail(UBYTE *payload_desc)
{
    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FAIL_FAIL:: Record_Comm_accp_fail_Action_resp_fail","Entry"));

    if(NULL != payload_desc)
    {
        UMR_AVT_Test_Suite_Appl_Comm_Accp(payload_desc, FALSE);

        if(UMR_AVT_COMMAND_START_PLAY == payload_desc[0])
        {
            Responses_Play_Record(FALSE);
        }
        else if(UMR_AVT_COMMAND_PLAY_SPEED == payload_desc[0])
        {
            Responses_Speed_Record(FALSE);
        }
        else if(UMR_AVT_COMMAND_PLAY_JUMP== payload_desc[0])
        {
            Responses_Jump_Record(FALSE);
        }
        else if(UMR_AVT_COMMAND_STOP == payload_desc[0])
        {
            Responses_Stop_Record(FALSE);
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Record_Comm_accp_fail_Action_resp_fail","Action does not exist !!"));
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Record_Comm_accp_fail_Action_resp_fail","payload_desc is NULL !!"));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Record_Comm_accp_fail_Action_resp_fail","Exit"));
}


void RB_Comm_accp_success_Action_resp_success(UBYTE *payload_desc)
{
    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SUC_SUCC:: RB_Comm_accp_success_Action_resp_success","Entry"));

    if(NULL != payload_desc)
    {
        UMR_AVT_Test_Suite_Appl_Comm_Accp(payload_desc, TRUE);

        if(UMR_AVT_COMMAND_START_PLAY == payload_desc[0])
        {
            Responses_Play_RB(TRUE);
        }
        else if(UMR_AVT_COMMAND_PLAY_SPEED == payload_desc[0])
        {
            Responses_Speed_RB(TRUE);
        }
        else if(UMR_AVT_COMMAND_PLAY_JUMP== payload_desc[0])
        {
            Responses_Jump_RB(TRUE);
        }
        else if(UMR_AVT_COMMAND_STOP == payload_desc[0])
        {
            Responses_Stop_RB(TRUE);
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RB_Comm_accp_success_Action_resp_success","Action does not exist !!"));
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "RB_Comm_accp_success_Action_resp_success","payload_desc is NULL"));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "RB_Comm_accp_success_Action_resp_success","Exit"));
}

void RB_Comm_accp_success_Action_resp_fail(UBYTE *payload_desc)
{
    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SUCC_FAIL ::RB_Comm_accp_success_Action_resp_fail","Entry"));

    if(NULL != payload_desc)
    {
        UMR_AVT_Test_Suite_Appl_Comm_Accp(payload_desc, TRUE);

        if(UMR_AVT_COMMAND_START_PLAY == payload_desc[0])
        {
            Responses_Play_RB(FALSE);
        }
        else if(UMR_AVT_COMMAND_PLAY_SPEED == payload_desc[0])
        {
            Responses_Speed_RB(FALSE);
        }
        else if(UMR_AVT_COMMAND_PLAY_JUMP== payload_desc[0])
        {
            Responses_Jump_RB(FALSE);
        }
        else if(UMR_AVT_COMMAND_STOP == payload_desc[0])
        {
            Responses_Stop_RB(FALSE);
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RB_Comm_accp_success_Action_resp_fail", \
                                    "Action does not exist !!"));
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RB_Comm_accp_success_Action_resp_fail","payload_desc is NULL !!"));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "RB_Comm_accp_success_Action_resp_fail","Exit"));
}

void RB_Comm_accp_fail_Action_resp_fail(UBYTE *payload_desc)
{
    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FAIL_FAIL:: RB_Comm_accp_fail_Action_resp_fail","Entry"));

    if(NULL != payload_desc)
    {
        UMR_AVT_Test_Suite_Appl_Comm_Accp(payload_desc, FALSE);

        if(UMR_AVT_COMMAND_START_PLAY == payload_desc[0])
        {
            Responses_Play_RB(FALSE);
        }
        else if(UMR_AVT_COMMAND_PLAY_SPEED == payload_desc[0])
        {
            Responses_Speed_RB(FALSE);
        }
        else if(UMR_AVT_COMMAND_PLAY_JUMP== payload_desc[0])
        {
            Responses_Jump_RB(FALSE);
        }
        else if(UMR_AVT_COMMAND_STOP == payload_desc[0])
        {
            Responses_Stop_RB(FALSE);
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RB_Comm_accp_fail_Action_resp_fail","Action does not exist !!"));
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RB_Comm_accp_fail_Action_resp_fail","payload_desc is NULL !!"));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "RB_Comm_accp_fail_Action_resp_fail","Exit"));
}

#if 0
void Record_Comm_accp_fail_Action_resp_success(void *desc_tag)
{
    UBYTE                *payload_desc = NULL;
//    MEMORY_TAG            desc_tag;

//If command acceptance itself fails, then there is no need to check if status update is proper or not.

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Comm_accp_fail_Action_resp_fail","Entry"));

//    desc_tag  = (MEMORY_TAG *)payload;

    if(CMIMemoryLock(desc_tag, (void**)&payload_desc) == OK)
    {

        UMR_AVT_Test_Suite_Appl_Comm_Accp(payload_desc, TRUE);

        if(UMR_AVT_COMMAND_START_PLAY == payload_desc[0])
        {
            Responses_Play_Record(FALSE);
        }
        else if(UMR_AVT_COMMAND_PLAY_SPEED == payload_desc[0])
        {
            Responses_Speed_Record(FALSE);
        }
        else if(UMR_AVT_COMMAND_PLAY_JUMP== payload_desc[0])
        {
            Responses_Jump_Record(FALSE);
        }
        else if(UMR_AVT_COMMAND_STOP == payload_desc[0])
        {
            Responses_Stop_Record(FALSE);
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Comm_accp_fail_Action_resp_fail","Action does not exist !!"));
        }
        CMIMemoryUnlock(desc_tag);
        CMIMemoryRelease(&desc_tag);
    }
    else
    {
        CMIMemoryRelease(&desc_tag);
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Comm_accp_fail_Action_resp_fail","Exit"));
}
#endif

/*******************************************************************************
                    SERIALISATION TEST CODE STARTS
*******************************************************************************/

typedef struct SERIALISE_STRUCT_
{
    UBYTE *ptr;
    BOOLEAN validity;
}SERIALISE_STRUCT;

SERIALISE_STRUCT g_serialise_desc = {NULL, FALSE};

void UMRAVT_Test_Send_Engine_Status_Response(EPGE_AVT_RESPONSE_STATUS resp_status, UBYTE *payload_desc)
{
    UBYTE *desc_to_send_avt = NULL;
    UBYTE engine_cmd_index= 0;
    UBYTE avt_cmd_index= 3; //starting after transport type
    int i = 0;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMRAVT_Test_Send_Engine_Status_Response","Entry"));

    /* TO DO: Check if the length of the desc_to_send_avt to send is OK since len varies for diff actions n stream types. */
    desc_to_send_avt  = (UBYTE *)MEMMAN_API_AllocStaticP(g_umr_pool_handle, 256);

    /* command type(1) */
    desc_to_send_avt[engine_cmd_index++] = resp_status;

    /* desc_to_send_avt length (2) */
    desc_to_send_avt[engine_cmd_index++] = 00;
    desc_to_send_avt[engine_cmd_index++] = 20;

    /* transport type (1) */
    desc_to_send_avt[engine_cmd_index++]= payload_desc[avt_cmd_index];
    avt_cmd_index++;

    /* Triplet (6)*/
    memcpy((void*)&desc_to_send_avt[engine_cmd_index], (void *)&payload_desc[avt_cmd_index], 6);

    UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMRAVT_Test_Send_Comm_Accp_Response","Engine Response PLAY STARTED Descriptor"));
    for(i = 0; i < COMMAND_DESC_MAX_SIZE; i++)
        printf("%X ", desc_to_send_avt[i]);

    API_UMR_AVT_UpdateStatus(desc_to_send_avt);

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMRAVT_Test_Send_Engine_Status_Response","Exit"));
}

void UMRAVT_Test_Send_Comm_Accp_Response(UBYTE *payload_desc, UBYTE valid_comm_accp)
{
    UBYTE    *desc_to_send_avt     = NULL;
    ULONG    status_to_send        = 0; //TO DO : based on what this will be set?
    UBYTE    engine_cmd_index              = 7; //starting after command type desc n status
    UBYTE    avt_cmd_index             = 0;
    int i = 0;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMRAVT_Test_Send_Comm_Accp_Response","Entry"));

    desc_to_send_avt = (UBYTE *)MEMMAN_API_AllocStaticP(g_umr_pool_handle, 256);

    /* 1st Byte is Engine Response Type: ACCEPTANCE/RESPONSE */
    desc_to_send_avt[0] = 1;

    /* 2nd and 3rd Bytes are desc length, not filling this  */
    desc_to_send_avt[1] = 0;
    desc_to_send_avt[2] = 20;

    /* 4th Byte is status */
    Get4bytes_from_Ulong(&desc_to_send_avt[3], status_to_send);

    /* 5 & 6 th AVT command.type(1) & Desc length(2) */
    memcpy((void *)&desc_to_send_avt[engine_cmd_index], (void *)&payload_desc[avt_cmd_index], 3);
    engine_cmd_index   += 3;
    avt_cmd_index  += 3;

    /* Copy the type of the stream to be played - live, record or RB. */
    desc_to_send_avt[engine_cmd_index] = payload_desc[avt_cmd_index];    /// LIVE/ REC/ RB
    requested_sys_state.transport_type    = desc_to_send_avt[engine_cmd_index];
    engine_cmd_index++;
    avt_cmd_index++;

    if(valid_comm_accp) //comm accp should be successful;. hence, copy the incoming params itself.
    {
        /* Live params passed only for play and stop type, hence copy the same. */
        if(UMR_AVT_COMMAND_START_PLAY == payload_desc[0])
        {
            if(UMR_AVT_TRANSPORT_TYPE_LIVE == requested_sys_state.transport_type)
            {
                memcpy((void *)&desc_to_send_avt[engine_cmd_index], (void *)&payload_desc[avt_cmd_index], 6); //6 is triplets(2*3) + 16 reserved

                requested_sys_state.transport.live.service.original_network_id = GET_USHORT(&payload_desc[avt_cmd_index]);
                requested_sys_state.transport.live.service.transport_stream_id = GET_USHORT(&payload_desc[avt_cmd_index + 2]);
                requested_sys_state.transport.live.service.service_id          = GET_USHORT(&payload_desc[avt_cmd_index + 4]);

                engine_cmd_index += 6;
                avt_cmd_index += 6;
            }
        }
    }

    UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMRAVT_Test_Send_Comm_Accp_Response","Engine CMD ACCP Response Descriptor"));

    for(i = 0; i < COMMAND_DESC_MAX_SIZE; i++)
        printf("%X ", desc_to_send_avt[i]);
    printf("\n");

    API_UMR_AVT_UpdateStatus(desc_to_send_avt);

    /* Memory allocation failed */
    if(NULL != desc_to_send_avt)
    {
         /* Free the data storage passed in from AVT. */
         (void)MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)desc_to_send_avt);
         desc_to_send_avt = NULL;
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMRAVT_Test_Send_Comm_Accp_Response","Exit"));
}


void UMRAVT_Test_Send_ActionResponse(void *desc_tag)
{
    UBYTE                *payload_desc = NULL;
    int i = 0;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMRAVT_Test_Send_ActionResponse","Entry"));

    payload_desc = (UBYTE *)desc_tag;

    if(NULL != payload_desc)
    {
        UMRAVT_Test_Send_Comm_Accp_Response(payload_desc, TRUE);

        if(UMR_AVT_COMMAND_START_PLAY == payload_desc[0])
        {
            UMRAVT_Test_Send_Engine_Status_Response(EPGE_STATUS_PLAY_STARTED, payload_desc);
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMRAVT_Test_Send_ActionResponse","Action does not exist !!"));
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMRAVT_Test_Send_ActionResponse","payload_desc is NULL"));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMRAVT_Test_Send_ActionResponse","Exit"));
}

void UMRAVT_Test_ActionResponse_Serialise(void)
{
    uint8_t i = 0;
    UBYTE l_desc[COMMAND_DESC_MAX_SIZE];

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMRAVT_Test_ActionResponse_Serialise", "ENTRY"));

    while(FALSE == g_serialise_desc.validity)
    {
        sleep(2); /* To avoid RACE condition mutex can be used,
                        working fine now so left with delay */
    }

    memcpy((void *)l_desc, (void *)g_serialise_desc.ptr, COMMAND_DESC_MAX_SIZE);
    g_serialise_desc.validity = FALSE;

    /* Freeing descriptor */
    MEMMAN_API_FreeStaticP(g_umr_pool_handle, g_serialise_desc.ptr);
    g_serialise_desc.ptr = NULL;

    UMRAVT_Test_Send_ActionResponse(l_desc);

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMRAVT_Test_ActionResponse_Serialise", "EXIT"));
}

void UMRAVT_Test_ActionRequest_Serialise(UBYTE *desc)
{
    uint8_t i = 0;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMRAVT_Test_ActionRequest_Serialise", "ENTRY"));

    UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMRAVT_Test_ActionRequest_Serialise", "AVT Command Descriptor"));

    for(i = 0; i < COMMAND_DESC_MAX_SIZE; i++)
        printf("%X ", desc[i]);
    printf("\n");

    if(desc != NULL)
    {
        g_serialise_desc.ptr = (UBYTE *)MEMMAN_API_AllocStaticP(g_umr_pool_handle, COMMAND_DESC_MAX_SIZE);
        memcpy((void *)g_serialise_desc.ptr, (void *)desc, COMMAND_DESC_MAX_SIZE);
        g_serialise_desc.validity = TRUE;
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMRAVT_Test_ActionRequest_Serialise", "Invalid desc"));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMRAVT_Test_ActionRequest_Serialise", "EXIT"));
}

