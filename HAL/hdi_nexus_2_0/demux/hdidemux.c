/*******************************************************************************
*
* Copyright (c) Cisco Systems Inc. 2016
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this material.
*
********************************************************************************
*
* Project Name     : Android
* Task/Module Name :
* File Name        : hdidemux.c
* Author           : ayappanc (aychella@cisco.com)
* Description      :
*
********************************************************************************/

#include "ucos.h"           /* OSQPostToCore */
#include "type.h"
#include "xtvtypes.h"
#include "hditype.h"

#include "hdisectn.h"
#include "hdievent.h"
#include "hdidemux_impl.h"
#include "hdisectn_impl.h"

#include "berr.h"
#include "diagout.h"

#include "diagout.h"
#include "bstd.h"
#include "bkni.h"
#include "bkni_multi.h"
#include "bcmplayer.h"

BDBG_MODULE(hdidemux);

DEMUX_Context *pst_dmx_context;

unsigned int    tot_no_of_pidchannel;
pidchannel_info *gpst_pidchannel;
Mutex_t         *pidchannel_mutex;

unsigned int    tot_no_of_xconn;
xconn_info      *gpst_xconn_info;
Mutex_t         *xconn_mutex;

#define         RECPUMP_BUFFER_SIZE     (192512 * 8 * 6)
#define         MAX_NSR_RECORDINGS       4
record_info     ast_record_info[MAX_NSR_RECORDINGS];

playback_info   ast_playback_info[MAX_NSR_RECORDINGS];

static BOOLEAN is_valid_audio_type(UBYTE type);
static BOOLEAN is_valid_video_type(UBYTE type);
static HDI_STATUS DEMUX_P_HdiTypeToNexus(UBYTE type, ULONG *codec);
static BOOLEAN is_valid_pid(USHORT scidpid, UBYTE PidType);

record_info* record_retrieve_slot_by_value(XCONNECTION xconn);

#ifdef _DEBUG
#define DBG_MSG_DEMUX(X)            //NEXUS_SHIM_MSG(X)
#define DBG_WRN_DEMUX(X)            //NEXUS_SHIM_WRN(X)
#define DBG_ERR_DEMUX(X)            NEXUS_SHIM_ERR(X)
#else
#define DBG_MSG_DEMUX(X)
#define DBG_WRN_DEMUX(X)
#define DBG_ERR_DEMUX(X)
#endif //_DEBUG

#define XDB_SAM_CLIENT_ID    (9)

#ifdef ENABLE_MEMORY_TRACE
#define HEADER_SIZE             4
#define FOOTER_SIZE             4

#define MAX_NO_OF_MEM_TRACER    192
unsigned int mem_tracer_allocated_slots;

typedef struct _tag_memory_trace
{
    unsigned int    in_use;
    unsigned int    count;
    unsigned int    index;
    unsigned char   *file_name;
    unsigned int    line;
    int             act_req_size;
    int             request_size;
    void            *ptr_returned;
    unsigned int    *ptr_header;
    unsigned int    *ptr_footer;

} memory_trace;

Mutex_t *mem_tracer_mutex;
memory_trace mem_tracer[MAX_NO_OF_MEM_TRACER];

memory_trace* mem_tracer_get_free_slot(void)
{
    int             loop            = 0,
                    status          = 0;
    memory_trace    *pst_mem_trace  = NULL;

    Mutex_Lock(mem_tracer_mutex);
    for(loop = 0; loop < MAX_NO_OF_MEM_TRACER; ++loop)
    {
        if(!mem_tracer[loop].in_use)
        {
            mem_tracer[loop].in_use = TRUE;
            mem_tracer[loop].index  = loop;
            pst_mem_trace = &mem_tracer[loop];
            ++mem_tracer_allocated_slots;
            break;
        }
    }
    Mutex_Unlock(mem_tracer_mutex);

    return pst_mem_trace;
}

void mem_tracer_release_slot(memory_trace *pst_mem_trace)
{
    Mutex_Lock(mem_tracer_mutex);

    pst_mem_trace->in_use = FALSE;

    free(pst_mem_trace->ptr_header);
    --mem_tracer_allocated_slots;

    pst_mem_trace->ptr_header   = NULL;
    pst_mem_trace->ptr_footer   = NULL;
    pst_mem_trace->ptr_returned = NULL;

    Mutex_Unlock(mem_tracer_mutex);
}

memory_trace* mem_tracer_get_match_slot(void *ptr)
{
    int             loop            = 0;
    memory_trace    *pst_mem_trace  = NULL;

    Mutex_Lock(mem_tracer_mutex);
    for(loop = 0; loop < MAX_NO_OF_MEM_TRACER; ++loop)
    {
        if(mem_tracer[loop].in_use && (mem_tracer[loop].ptr_returned == ptr))
        {
            pst_mem_trace = &mem_tracer[loop];
            break;
        }
    }

    if(pst_mem_trace == NULL)
    {
        DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "memory tracer [0x%X] slot not available, %d %d", ptr, loop, MAX_NO_OF_MEM_TRACER));
    }

    if(pst_mem_trace == NULL)
    {
        unsigned int *ptr = NULL;

        mem_tracer_print_slots();

        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "this should not happen, box about to crash"));
        sleep(5);
        *ptr = 0x12345 / 0;
    }

    Mutex_Unlock(mem_tracer_mutex);

    return pst_mem_trace;
}

void mem_tracer_print_no_allocated_slots(void)
{
    Mutex_Lock(mem_tracer_mutex);
    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "mem_tracer_allocated_slots %d", mem_tracer_allocated_slots));
    Mutex_Unlock(mem_tracer_mutex);
}

void mem_tracer_print_slots(void)
{
    int             loop            = 0;
    memory_trace    *ptr_mem_trace  = NULL;

    if(NULL == mem_tracer_mutex)
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "mutex not initialised"));
        return;
    }

    Mutex_Lock(mem_tracer_mutex);

    for(loop = 0; loop < MAX_NO_OF_MEM_TRACER; ++loop)
    {
        if(mem_tracer[loop].in_use)
        {
            ptr_mem_trace = &mem_tracer[loop];

            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "count %05d, index %03d, from->%d %s, hp 0x%X, fp 0x%X, rp 0x%X, size %d, 0x%X 0x%X",
                    ptr_mem_trace->count,
                    loop,
                    ptr_mem_trace->line,
                    ptr_mem_trace->file_name,
                    ptr_mem_trace->ptr_header,
                    ptr_mem_trace->ptr_footer,
                    ptr_mem_trace->ptr_returned,
                    ptr_mem_trace->request_size,
                    *(ptr_mem_trace->ptr_header),
                    *(ptr_mem_trace->ptr_footer)));
        }
    }
    Mutex_Unlock(mem_tracer_mutex);

    return;
}

void mem_tracer_check_mem_overflow(void)
{
    if(NULL == mem_tracer_mutex)
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "mutex not initialised"));
        return;
    }

    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "In"));

    Mutex_Lock(mem_tracer_mutex);
    {
        int             loop            = 0;
        memory_trace    *ptr_mem_trace  = NULL;

        for(loop = 0; loop < MAX_NO_OF_MEM_TRACER; ++loop)
        {
            if(mem_tracer[loop].in_use)
            {
                ptr_mem_trace = &mem_tracer[loop];

                if((*(ptr_mem_trace->ptr_header) != 0xDEADBEAF) || (*(ptr_mem_trace->ptr_footer) != 0xDEADBEAF))
                {
                    unsigned int *ptr = NULL;

                    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "mem corrupted - count %05d, index %03d, from->%d %s, hp 0x%X, fp 0x%X, rp 0x%X, size %d, 0x%X 0x%X",
                            ptr_mem_trace->count,
                            ptr_mem_trace->index,
                            ptr_mem_trace->line,
                            ptr_mem_trace->file_name,
                            ptr_mem_trace->ptr_header,
                            ptr_mem_trace->ptr_footer,
                            ptr_mem_trace->ptr_returned,
                            ptr_mem_trace->request_size,
                            *(ptr_mem_trace->ptr_header),
                            *(ptr_mem_trace->ptr_footer)));

                    //sleep(5);
                    //*ptr = 0x12345 / 0;
                }
            }
        }
    }
    Mutex_Unlock(mem_tracer_mutex);

    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Out"));

    return;
}
#endif //ENABLE_MEMORY_TRACE

void mem_tracer_mutex_init(void)
{
#ifdef ENABLE_MEMORY_TRACE
    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "init"));

    if(NULL == mem_tracer_mutex)
    {
        if(NULL == (mem_tracer_mutex = malloc(sizeof(Mutex_t))))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "malloc failed"));
            return NOT_OK;
        }
        else if(NULL == (mem_tracer_mutex->os_event = (OS_EVENT *)OSSemCreate(1)))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "semaphore create failed"));
            return NOT_OK;
        }
        mem_tracer_mutex->task_id      = INVALID_TASK;
        mem_tracer_mutex->locked_count = 0U;
    }
#endif //ENABLE_MEMORY_TRACE
}

#define BYTES_PER_WORD  4

#ifdef ENABLE_MEMORY_TRACE
void* shim_memory_alloc_dbg(unsigned int req_size, unsigned int line, unsigned char *file)
#else
void* shim_memory_alloc(unsigned int req_size)
#endif //ENABLE_MEMORY_TRACE
{
    unsigned int    *ptr_header     = NULL;
    unsigned int    *ptr_footer     = NULL;
    unsigned int    *ptr_return     = NULL;
    unsigned int    mod_req_size    = ((req_size + 3) & 0xFFFFFFFC);
    unsigned int    tot_size        = mod_req_size;
    static unsigned int count       = 0;

#ifdef ENABLE_MEMORY_TRACE
    memory_trace *ptr_mem_trace     = NULL;
    tot_size = HEADER_SIZE + mod_req_size + FOOTER_SIZE;
#endif //ENABLE_MEMORY_TRACE

    if(NULL == (ptr_return = ptr_header = malloc(tot_size)))
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "malloc failed for tot_size %d", tot_size));
        return NULL;
    }
    memset(ptr_return, 0, tot_size);

#ifdef ENABLE_MEMORY_TRACE
    if(NULL == (ptr_mem_trace = mem_tracer_get_free_slot()))
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "memory tracer slot not available for size %d from %d %s",
                                                                    mod_req_size, line, file));
        mem_tracer_print_slots();
        return NULL;
    }
    ptr_footer  = (unsigned int *)(((unsigned int)ptr_header) + HEADER_SIZE + mod_req_size);
    ptr_return  = (((unsigned int)ptr_header) + HEADER_SIZE);

    *ptr_header = 0xDEADBEAF;
    *ptr_footer = 0xDEADBEAF;

    ptr_mem_trace->file_name    = file;
    ptr_mem_trace->line         = line;
    ptr_mem_trace->count        = ++count;
    ptr_mem_trace->act_req_size = req_size;
    ptr_mem_trace->request_size = mod_req_size;
    ptr_mem_trace->ptr_header   = ptr_header;
    ptr_mem_trace->ptr_footer   = ptr_footer;
    ptr_mem_trace->ptr_returned = ptr_return;
#endif //ENABLE_MEMORY_TRACE

    return ((void *)ptr_return);
}

#ifdef ENABLE_MEMORY_TRACE
void shim_memory_free_dbg(void *ptr_free, unsigned int line, unsigned char *file)
#else
void shim_memory_free(void *ptr_free)
#endif //ENABLE_MEMORY_TRACE
{
#ifdef ENABLE_MEMORY_TRACE
    void            *ptr            = NULL;
    memory_trace    *ptr_mem_trace  = NULL;
    unsigned int    *ptr_header     = NULL;
    unsigned int    *ptr_footer     = NULL;

    if(NULL != (ptr_mem_trace = mem_tracer_get_match_slot((((unsigned int)ptr_free)))))
    {
        ptr_header  = (unsigned int *)(((unsigned int)ptr_free) - HEADER_SIZE);
        ptr_footer  = (unsigned int *)(((unsigned int)ptr_header) + HEADER_SIZE + ptr_mem_trace->request_size);

        if((ptr_header != ptr_mem_trace->ptr_header) || (ptr_footer != ptr_mem_trace->ptr_footer) ||
            (0xDEADBEAF != *(ptr_mem_trace->ptr_header)) || (0xDEADBEAF != *(ptr_mem_trace->ptr_footer)))
        {
            unsigned int *ptr_ = NULL;

            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "this should not happen - from->%d %s, hp 0x%X, fp 0x%X, rp 0x%X, size %d, 0x%X 0x%X",
                    ptr_mem_trace->line,
                    ptr_mem_trace->file_name,
                    ptr_mem_trace->ptr_header,
                    ptr_mem_trace->ptr_footer,
                    ptr_mem_trace->ptr_returned,
                    ptr_mem_trace->request_size,
                    *(ptr_mem_trace->ptr_header),
                    *(ptr_mem_trace->ptr_footer),
                    line,
                    file));

            sleep(5);
            *ptr_ = 1 / 0;
        }
        mem_tracer_release_slot(ptr_mem_trace);
    }
#else
    free(ptr_free);
#endif //ENABLE_MEMORY_TRACE
}

unsigned int detach_demux_with_fe(media_pipe *pDemux)
{
    NEXUS_Error                     error                = NEXUS_UNKNOWN;
    NEXUS_ParserBandSettings        parserBandSettings;
    NEXUS_FrontendUserParameters    userParams;

#if defined(NSK2_NEXUS) || defined(FEATURE_MEDIACAS_SUPPORT)
    NEXUS_Platform_SetSharedHandle((void *)pDemux->h_parserband, true);
#endif //NSK2_NEXUS

    NEXUS_ParserBand_GetSettings((NEXUS_ParserBand)pDemux->h_parserband, &parserBandSettings);

    error = NEXUS_Frontend_GetUserParameters(pDemux->h_inputband, &userParams);

    if(userParams.isMtsif)
    {
        parserBandSettings.sourceType               = NEXUS_ParserBandSourceType_eMtsif;
        parserBandSettings.sourceTypeSettings.mtsif = NULL; //NEXUS_Frontend_GetConnector(pDemux->h_inputband);
        parserBandSettings.transportType            = NEXUS_TransportType_eTs;
    }
    else
    {
        parserBandSettings.sourceType                   = NEXUS_ParserBandSourceType_eInputBand;
        parserBandSettings.sourceTypeSettings.inputBand = NEXUS_InputBand_eMax; //(NEXUS_InputBand)userParams.param1;
        parserBandSettings.transportType                = NEXUS_TransportType_eTs;
    }
    error |= NEXUS_ParserBand_SetSettings((NEXUS_ParserBand)pDemux->h_parserband, &parserBandSettings);
    error |= NEXUS_Frontend_ReapplyTransportSettings(pDemux->h_inputband);

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "status %d, parserBand %d, 0x%X, isMtsif %d 0x%X",
                error,
                pDemux->demux_dev,
                pDemux->h_parserband,
                userParams.isMtsif,
                parserBandSettings.sourceTypeSettings.mtsif));

    return error;
}

HDI_STATUS Demux_ReportCapabilitiesToCore(void)
{
    HDI_STATUS                      hdi_status          = 0;
    unsigned int                    dmx_grp_loop        = 0,
                                    dmx_loop            = 0,
                                    no_of_dmx_grp       = 0;
    DEMUX_GROUP_CAPABILITIES        *pst_dmx_group_cap  = NULL;
    NEXUS_DEMUX_GROUP_CAPABILITIES  *pst_nexus_dmx_grp  = NULL;

    no_of_dmx_grp = get_number_of_demux_group_caps();

    if(!no_of_dmx_grp || (NULL == (pst_dmx_group_cap = shim_memory_alloc(no_of_dmx_grp * sizeof(DEMUX_GROUP_CAPABILITIES)))))
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "memory allocation failed, no_of_dmx_grp %d", no_of_dmx_grp));
        return NOT_OK;
    }
    memset(pst_dmx_group_cap, 0, no_of_dmx_grp * sizeof(DEMUX_GROUP_CAPABILITIES));

    for(dmx_grp_loop = 0; dmx_grp_loop < no_of_dmx_grp; ++dmx_grp_loop)
    {
        pst_nexus_dmx_grp = get_demux_group_info_caps(dmx_grp_loop);

        DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "dmx_grp_loop %d, size %d", dmx_grp_loop, (no_of_dmx_grp * sizeof(DEMUX_GROUP_CAPABILITIES))));

        pst_dmx_group_cap[dmx_grp_loop].num_section_filters  = pst_nexus_dmx_grp->num_section_filters;
        pst_dmx_group_cap[dmx_grp_loop].num_demuxes          = pst_nexus_dmx_grp->num_demuxes;

        if(NULL == (pst_dmx_group_cap[dmx_grp_loop].demux_info = shim_memory_alloc(pst_nexus_dmx_grp->num_demuxes * sizeof(DemuxInfo))))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "memory allocation failed"));
            return NOT_OK;
        }
        memset(pst_dmx_group_cap[dmx_grp_loop].demux_info, 0, (pst_dmx_group_cap[dmx_grp_loop].num_demuxes * sizeof(DemuxInfo)));

        for(dmx_loop = 0; dmx_loop < pst_dmx_group_cap[dmx_grp_loop].num_demuxes; ++dmx_loop)
        {
            pst_dmx_group_cap[dmx_grp_loop].demux_info[dmx_loop].demux_no = pst_nexus_dmx_grp->demux_info[dmx_loop].demux_no;

            if(NULL == (pst_dmx_group_cap[dmx_grp_loop].demux_info[dmx_loop].capabilties_ex = shim_memory_alloc(sizeof(DEMUX_CAPABILITY_EX))))
            {
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "memory allocation failed"));
                return NOT_OK;
            }
            memcpy(pst_dmx_group_cap[dmx_grp_loop].demux_info[dmx_loop].capabilties_ex,
                    &pst_nexus_dmx_grp->demux_info[dmx_loop].capabilties_ex,
                    sizeof(DEMUX_CAPABILITY_EX));

            DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "demux_no %d, capability 0x%X, dat_filtr %d, sec_filtr %d, fe 0x%X 0x%X",
                pst_dmx_group_cap[dmx_grp_loop].demux_info[dmx_loop].demux_no,
                pst_dmx_group_cap[dmx_grp_loop].demux_info[dmx_loop].capabilties_ex->capability,
                pst_dmx_group_cap[dmx_grp_loop].demux_info[dmx_loop].capabilties_ex->num_data_filters,
                pst_dmx_group_cap[dmx_grp_loop].demux_info[dmx_loop].capabilties_ex->num_section_filters,
                pst_dmx_group_cap[dmx_grp_loop].demux_info[dmx_loop].capabilties_ex->rf_frontends[0],
                pst_dmx_group_cap[dmx_grp_loop].demux_info[dmx_loop].capabilties_ex->rf_frontends[1]));
        }
    }


    if(OK != (hdi_status = CORESetDemuxGroupCapabilities(no_of_dmx_grp, pst_dmx_group_cap)))
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "demux set capabilitiy failed %d", hdi_status));
    }

    for(dmx_grp_loop = 0; dmx_grp_loop < no_of_dmx_grp; ++dmx_grp_loop)
    {
        for(dmx_loop = 0; dmx_loop < pst_dmx_group_cap[dmx_grp_loop].num_demuxes; ++dmx_loop)
        {
            shim_memory_free(pst_dmx_group_cap[dmx_grp_loop].demux_info[dmx_loop].capabilties_ex);
        }
        shim_memory_free(pst_dmx_group_cap[dmx_grp_loop].demux_info);
    }
    shim_memory_free(pst_dmx_group_cap);

/* aychella/16Oct2018 - For testing */
#if 0
    if(OK != (hdi_status = CORESetPlaySpeedLimitsXt(-64000, 64000, 1000)))
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "demux set plbk speed failed %d", hdi_status));
    }
#endif /* #if 0 */
    return hdi_status;
}

unsigned int Demux_Get_No_Of_SectionFilters(void)
{
    return pst_dmx_context->no_of_psi_filtr;
}

unsigned int Demux_Get_No_Of_DataFilters(void)
{
    return pst_dmx_context->no_of_dat_filtr;
}

void add_node_to_list(media_pipe *pst_mpipe_node, media_pipe  **pst_mpipe_list)
{
    if(NULL == *pst_mpipe_list)
    {
        pst_mpipe_node->next    = NULL;
        *pst_mpipe_list         = pst_mpipe_node;

        DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "if *pst_mpipe_list 0x%X, pst_mpipe_node 0x%X", *pst_mpipe_list, pst_mpipe_node));
    }
    else
    {
        pst_mpipe_node->next    = *pst_mpipe_list;
        *pst_mpipe_list         = pst_mpipe_node;

        DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "else *pst_mpipe_list 0x%X, pst_mpipe_node 0x%X", *pst_mpipe_list, pst_mpipe_node));
    }
}

void free_list_nodes(media_pipe **pst_mpipe_list)
{
    media_pipe  *temp_node  = NULL,
                *trav_node  = *pst_mpipe_list;

    while(trav_node)
    {
        temp_node = trav_node;
        trav_node = trav_node->next;
        shim_memory_free(temp_node);
    }
    *pst_mpipe_list = NULL;
}

xconn_info* xconn_allocate_slot(void)
{
    unsigned int    loop        = 0;
    xconn_info      *pst_xconn  = NULL;

    Mutex_Lock(xconn_mutex);

    for(loop = 0; loop < tot_no_of_xconn; ++loop)
    {
        if(!gpst_xconn_info[loop].in_use)
        {
            pst_xconn           = &gpst_xconn_info[loop];
            pst_xconn->in_use   = TRUE;
            break;
        }
    }
    Mutex_Unlock(xconn_mutex);

    return pst_xconn;
}

xconn_info  *xconn_find_slot_by_demux_and_cons_type(DEVICE_NO device_no, CONSUMER_DEV_TYPE cons_type)
{
    unsigned int    loop        = 0;
    xconn_info      *pst_xconn  = NULL;

    Mutex_Lock(xconn_mutex);

    for(loop = 0; loop < tot_no_of_xconn; ++loop)
    {
        if(gpst_xconn_info[loop].in_use && (gpst_xconn_info[loop].dmx_no == device_no) && (gpst_xconn_info[loop].cons_type == cons_type))
        {
            pst_xconn = &gpst_xconn_info[loop];
            break;
        }
    }
    Mutex_Unlock(xconn_mutex);

    return pst_xconn;
}


unsigned int xconn_deallocate_slot(xconn_info *pst_xconn)
{
    Mutex_Lock(xconn_mutex);

    pst_xconn->in_use = FALSE;

    Mutex_Unlock(xconn_mutex);

    return OK;
}

pidchannel_info* pidchannel_get_pid_match_slot(DEVICE_NO demux_dev, unsigned int xconn_no, USHORT pid)
{
    unsigned int    loop            = 0;
    pidchannel_info *pst_pidchan    = NULL;

    Mutex_Lock(pidchannel_mutex);

    for(loop = 0; loop < tot_no_of_pidchannel; ++loop)
    {
        if(gpst_pidchannel[loop].in_use && \
            (gpst_pidchannel[loop].dmx_no == demux_dev) && \
            (gpst_pidchannel[loop].xconn == xconn_no) && \
            (gpst_pidchannel[loop].pid == pid))
        {
            pst_pidchan = &gpst_pidchannel[loop];
            break;
        }
    }
    Mutex_Unlock(pidchannel_mutex);

    return pst_pidchan;
}

pidchannel_info* pidchannel_find_slot_for_type_and_xconn(UBYTE type, unsigned int xconn_no)
{
    unsigned int    loop            = 0;
    pidchannel_info *pst_pidchan    = NULL;

    Mutex_Lock(pidchannel_mutex);

    for(loop = 0; loop < tot_no_of_pidchannel; ++loop)
    {
        if(gpst_pidchannel[loop].in_use && (gpst_pidchannel[loop].type == type) && (gpst_pidchannel[loop].xconn == xconn_no))
        {
            pst_pidchan = &gpst_pidchannel[loop];
            break;
        }
    }
    Mutex_Unlock(pidchannel_mutex);

    return pst_pidchan;
}

unsigned int pidchannel_deallocate_slot(pidchannel_info *pst_pidchan)
{
    Mutex_Lock(pidchannel_mutex);

    pst_pidchan->in_use = FALSE;

    Mutex_Unlock(pidchannel_mutex);

    return OK;
}

pidchannel_info* pidchannel_get_slot_by_index(int pidchan_index)
{
    pidchannel_info *pst_pidchan_tmp = NULL;

    Mutex_Lock(pidchannel_mutex);

    if(pidchan_index < tot_no_of_pidchannel)
    {
        pst_pidchan_tmp = &gpst_pidchannel[pidchan_index];
    }

    Mutex_Unlock(pidchannel_mutex);

    return pst_pidchan_tmp;
}

pidchannel_info* pidchannel_allocate_slot(void)
{
    unsigned int    loop            = 0;
    pidchannel_info *pst_pidchan    = NULL;

    Mutex_Lock(pidchannel_mutex);

    for(loop = 0; loop < tot_no_of_pidchannel; ++loop)
    {
        if(!gpst_pidchannel[loop].in_use)
        {
            pst_pidchan         = &gpst_pidchannel[loop];
            pst_pidchan->in_use = TRUE;
            pst_pidchan->index  = loop;
            break;
        }
    }
    Mutex_Unlock(pidchannel_mutex);

    return pst_pidchan;
}

HDI_STATUS DEMUX_Init(void)
{
    unsigned int                    dmx_grp_loop            = 0,
                                    dmx_loop                = 0,
                                    tot_no_of_dmx           = 0,
                                    no_of_dmx_grp_cap       = 0,
                                    max_no_of_sec_fltr_cap  = 0,
                                    max_no_of_dat_fltr_cap  = 0;
    HDI_STATUS                      hdi_status              = OK;
    NEXUS_DEMUX_GROUP_CAPABILITIES  *pst_dmx_grp_cap        = NULL;

    do
    {
        if(NULL == (pst_dmx_context = shim_memory_alloc(sizeof(DEMUX_Context))))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "memory allocation failed"));
            hdi_status = NOT_OK;
            break;
        }
        memset(pst_dmx_context, 0, sizeof(DEMUX_Context));
        pst_dmx_context->header = 0xDEADBEAF;
        pst_dmx_context->footer = 0xDEADBEAF;

        DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pst_dmx_context 0x%X, hdr 0x%X, ftr 0x%X, size %d",
                                                pst_dmx_context,
                                                pst_dmx_context->header,
                                                pst_dmx_context->footer,
                                                sizeof(DEMUX_Context)));

        no_of_dmx_grp_cap = get_number_of_demux_group_caps();

        DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "no_of_dmx_grp_cap %d", no_of_dmx_grp_cap));

        for(dmx_grp_loop = 0; dmx_grp_loop < no_of_dmx_grp_cap; ++dmx_grp_loop)
        {
            pst_dmx_grp_cap = get_demux_group_info_caps(dmx_grp_loop); //shd not be NULL

            DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "num_demuxes %d", pst_dmx_grp_cap->num_demuxes));

            for(dmx_loop = 0; dmx_loop < pst_dmx_grp_cap->num_demuxes; ++dmx_loop)
            {
                NexusDemuxInfo  *pst_demux_cap  = &pst_dmx_grp_cap->demux_info[dmx_loop];
                media_pipe      *pst_demux_con  = NULL;

                if(NULL == (pst_demux_con = shim_memory_alloc(sizeof(media_pipe))))
                {
                    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "memory allocation failed"));
                    hdi_status = NOT_OK;
                    break;
                }

                DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pst_demux_con 0x%X, pst_demux_list 0x%X, size %d",
                                                        pst_demux_con,
                                                        pst_dmx_context->pst_demux_list,
                                                        (sizeof(media_pipe))));

                DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pst_dmx_context 0x%X, hdr 0x%X, ftr 0x%X, size %d",
                                                        pst_dmx_context,
                                                        pst_dmx_context->header,
                                                        pst_dmx_context->footer,
                                                        sizeof(DEMUX_Context)));

                memset(pst_demux_con, 0, (sizeof(media_pipe)));

                DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pst_demux_con 0x%X, pst_demux_list 0x%X",
                                                        pst_demux_con,
                                                        pst_dmx_context->pst_demux_list));

                DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pst_dmx_context 0x%X, hdr 0x%X, ftr 0x%X, size %d",
                                                        pst_dmx_context,
                                                        pst_dmx_context->header,
                                                        pst_dmx_context->footer,
                                                        sizeof(DEMUX_Context)));

                pst_demux_con->demux_group_no           = dmx_grp_loop;
                pst_demux_con->demux_dev                = pst_demux_cap->demux_no; //parserband_no
                pst_demux_con->cap.capability           = pst_demux_cap->capabilties_ex.capability;
                pst_demux_con->cap.num_data_filters     = pst_demux_cap->capabilties_ex.num_data_filters;
                pst_demux_con->cap.num_section_filters  = pst_demux_cap->capabilties_ex.num_section_filters;

                pst_demux_con->max_data_filters         = pst_demux_cap->capabilties_ex.num_data_filters;
                pst_demux_con->max_psi_filters          = pst_demux_cap->capabilties_ex.num_section_filters;
                pst_demux_con->max_pidchannels          = pst_demux_cap->capabilties_ex.num_data_filters + pst_demux_cap->capabilties_ex.num_section_filters + NEXUS_NO_OF_DATA_FILTERS_IN_DEMUX;
                pst_demux_con->h_parserband             = (void *)NEXUS_ParserBand_Open(pst_demux_cap->demux_no);

/* aychella/11Oct2018 - For testing */
#if 0
                if(pst_demux_cap->capabilties_ex.capability & DMC_HDPLAYBACK)
                {
                    NEXUS_PlaypumpOpenSettings  playpumpOpenSettings;

                    NEXUS_Playpump_GetDefaultOpenSettings(&playpumpOpenSettings);

                    if(NULL == (pst_demux_con->playpump_handle = NEXUS_Playpump_Open(NEXUS_ANY_ID, &playpumpOpenSettings)))
                    {
                        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "unable to open playpump"));
                        hdi_status = NOT_OK;
                        break;
                    }
                }
#endif /* #if 0 */
                DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "group_no %d, dev %d, cap 0x%X, dat_fltr %d, psi_filt %d, dat_fltr %d, psi_filt %d, pid_chans %d",
                                                        pst_demux_con->demux_group_no,
                                                        pst_demux_con->demux_dev,
                                                        pst_demux_con->cap.capability,
                                                        pst_demux_con->cap.num_data_filters,
                                                        pst_demux_con->cap.num_section_filters,
                                                        pst_demux_con->max_data_filters,
                                                        pst_demux_con->max_psi_filters,
                                                        pst_demux_con->max_pidchannels));

                max_no_of_sec_fltr_cap += pst_demux_con->max_psi_filters;
                max_no_of_dat_fltr_cap += pst_demux_con->max_data_filters;

                DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pst_demux_con 0x%X, pst_demux_list 0x%X",
                                                        pst_demux_con,
                                                        pst_dmx_context->pst_demux_list));

                add_node_to_list((void *)pst_demux_con, (void **)&pst_dmx_context->pst_demux_list);

                DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pst_demux_con 0x%X, pst_demux_list 0x%X",
                                                        pst_demux_con,
                                                        pst_dmx_context->pst_demux_list));

                DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pst_dmx_context 0x%X, hdr 0x%X, ftr 0x%X, size %d\n",
                                                        pst_dmx_context,
                                                        pst_dmx_context->header,
                                                        pst_dmx_context->footer,
                                                        sizeof(DEMUX_Context)));
                ++tot_no_of_dmx;
            }

            if(OK != hdi_status) //to break outer loop
            {
                break;
            }
        }

        if(OK == hdi_status)
        {
            pst_dmx_context->no_of_demux        = tot_no_of_dmx;
            pst_dmx_context->no_of_dat_filtr    = max_no_of_dat_fltr_cap;
            pst_dmx_context->no_of_psi_filtr    = max_no_of_sec_fltr_cap;
            //tot_no_of_pidchannel                = pst_dmx_context->no_of_demux * MAX_NO_OF_PID_CHANNEL_PER_DEMUX;
            tot_no_of_pidchannel                = pst_dmx_context->no_of_demux * (max_no_of_dat_fltr_cap + max_no_of_sec_fltr_cap) + NEXUS_NO_OF_DATA_FILTERS_IN_DEMUX;
            tot_no_of_xconn                     = MAX_NO_OF_XCONN;

            //allocate memory for pid channels
            if(NULL == (gpst_pidchannel = shim_memory_alloc(tot_no_of_pidchannel * sizeof(pidchannel_info))))
            {
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "memory allocation failed"));
                hdi_status = NOT_OK;
                break;
            }
            memset(gpst_pidchannel, 0, (tot_no_of_pidchannel * sizeof(pidchannel_info)));

            if(NULL == (gpst_xconn_info = shim_memory_alloc(tot_no_of_xconn * sizeof(xconn_info))))
            {
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "memory allocation failed"));
                hdi_status = NOT_OK;
                break;
            }
            memset(gpst_xconn_info, 0, (tot_no_of_xconn * sizeof(xconn_info)));

            if(BERR_SUCCESS != (hdi_status = Mutex_Init(&pst_dmx_context->pipe_mutex, NULL)))
            {
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unable to create pipe_mutex, status %d", hdi_status));
                break;
            }

            if(BERR_SUCCESS != (hdi_status = Mutex_Init(&xconn_mutex, NULL)))
            {
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unable to create xconn_mutex, status %d", hdi_status));
                break;
            }

            if(BERR_SUCCESS != (hdi_status = Mutex_Init(&pidchannel_mutex, NULL)))
            {
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unable to create pidchannel_mutex, status %d", hdi_status));
                break;
            }

            if(OK != (hdi_status = Demux_ReportCapabilitiesToCore()))
            {
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "report to core failed"));
                break;
            }
        }
        else
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "error case"));
            break;
        }

    }while(0);

    if(OK != hdi_status)
    {
        free_list_nodes((void **)&pst_dmx_context->pst_demux_list); //free demux nodes
        pst_dmx_context->pst_demux_list = NULL;

        if(gpst_pidchannel)
        {
            shim_memory_free(gpst_pidchannel);
        }

        if(gpst_xconn_info)
        {
            shim_memory_free(gpst_xconn_info);
        }
    }
    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "hdi_status %d, demux Devices %d %d",
                                        hdi_status, tot_no_of_dmx, pst_dmx_context->no_of_demux));
    return hdi_status;
}

void print_media_list(int line, char *file_name);

void print_media_list(int line, char *file_name)
{
    media_pipe *pst_demux_list = pst_dmx_context->pst_demux_list;

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "called from %d -> %s", line, file_name));

    while(pst_demux_list)
    {
        DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pst_demux_list 0x%X, dmx_no %d", pst_demux_list, pst_demux_list->demux_dev));

        if((pst_demux_list->demux_dev != 0) &&  (pst_demux_list->demux_dev != 1))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "nxt 0x%X, is_conf %d, dmx_no %d, capa 0x%X, data_f %d, sec_f %d, p_dev %d, p_type, dmx_no %d",
                        pst_demux_list->next,
                        pst_demux_list->is_configured,
                        pst_demux_list->demux_dev,
                        pst_demux_list->cap.capability,
                        pst_demux_list->cap.num_data_filters,
                        pst_demux_list->cap.num_section_filters,
                        pst_demux_list->prod_dev,
                        pst_demux_list->prod_type,
                        pst_demux_list->demux_group_no));

            //mem_tracer_print_slots();
        }
        pst_demux_list = pst_demux_list->next;
    }
}

media_pipe* media_pipe_get_info(DEVICE_NO demux_device)
{
    media_pipe *pst_dmx_trav = pst_dmx_context->pst_demux_list;

    Mutex_Lock(pst_dmx_context->pipe_mutex);

    while(pst_dmx_trav)
    {
        if(pst_dmx_trav->demux_dev == demux_device)
        {
            break;
        }
        pst_dmx_trav = pst_dmx_trav->next;
    }
    Mutex_Unlock(pst_dmx_context->pipe_mutex);

    return pst_dmx_trav;
}

xconn_info* xconn_find_match_slot(unsigned int dmx_no, unsigned int xconn_type)
{
    unsigned int    loop        = 0;
    xconn_info      *pst_xconn  = NULL;

    Mutex_Lock(xconn_mutex);

    for(loop = 0; loop < tot_no_of_xconn; ++loop)
    {
        if(gpst_xconn_info[loop].in_use && \
            (gpst_xconn_info[loop].dmx_no == dmx_no) && \
            (gpst_xconn_info[loop].xconn_type == xconn_type))
        {
            pst_xconn = &gpst_xconn_info[loop];
            break;
        }
    }
    Mutex_Unlock(xconn_mutex);

    return pst_xconn;
}

xconn_info* xconn_find_slot_info(unsigned int xconnection)
{
    unsigned int    loop        = 0;
    xconn_info      *pst_xconn  = NULL;

    Mutex_Lock(xconn_mutex);

    for(loop = 0; loop < tot_no_of_xconn; ++loop)
    {
        if(gpst_xconn_info[loop].in_use && (gpst_xconn_info[loop].xconn_no == xconnection))
        {
            pst_xconn = &gpst_xconn_info[loop];
            break;
        }
    }
    Mutex_Unlock(xconn_mutex);

    return pst_xconn;
}

BOOLEAN xconn_is_already_routed(XCONNECTION xconnection)
{
    unsigned int    loop        = 0;
    BOOLEAN         is_found    = FALSE;
    xconn_info      *pst_xconn  = NULL;

    Mutex_Lock(xconn_mutex);

    for(loop = 0; loop < tot_no_of_xconn; ++loop)
    {
        pst_xconn = &gpst_xconn_info[loop];

        if(pst_xconn->in_use && (pst_xconn->xconn_no == xconnection))
        {
            is_found = TRUE;
            break;
        }
    }
    Mutex_Unlock(xconn_mutex);

    return is_found;
}


int xconn_determine_type(PRODUCER_DEV_TYPE prod_type, CONSUMER_DEV_TYPE cons_type)
{
    XCONN_TYPE xconn_type = XCONN_TYPE_UNKNOWN;

    switch(prod_type)
    {
        case PDT_SATFRONTEND:
        {
            if(cons_type == CDT_DECODER)
            {
                xconn_type = XCONN_TYPE_LIVE;
            }
            else if (cons_type == CDT_FILE)
            {
                xconn_type = XCONN_TYPE_RECORD;
            }
            else if (cons_type == CDT_UNSPECIFIED)
            {
                xconn_type = XCONN_TYPE_NULL_CONSUMER;
            }
        }
        break;

        case PDT_FILE:
        {
            if(cons_type == CDT_DECODER)
            {
                xconn_type = XCONN_TYPE_PLAYBACK;
            }
            else
            {
                xconn_type = XCONN_TYPE_NULL_CONSUMER; //this shd not come
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "check what went wrong"));
            }
        }
        break;
    }
    return xconn_type;
}

playback_info* playback_retrieve_slot_by_value(XCONNECTION xconn)
{
    unsigned int    loop            = 0;
    playback_info   *pst_playback   = NULL;

    for(loop = 0; loop < MAX_NSR_RECORDINGS; ++loop)
    {
        if(ast_playback_info[loop].in_use && (ast_playback_info[loop].xconn_no == xconn))
        {
            pst_playback = &ast_playback_info[loop];
            break;
        }
    }
    return pst_playback;
}

void beginningOfStreamCallback(void *context, int param)
{
    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "begin"));
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
}

void endOfStreamCallback(void *context, int param)
{
    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "end"));
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
}

HDI_STATUS attach_playpump_with_playback(media_pipe *pst_demux_con, xconn_info *pst_xconn)
{
    int                         nr_val;
    HDI_STATUS                  hdi_status      = OK;
    playback_info               *pst_playback   = NULL;
    NEXUS_PlaybackSettings      playbackSettings;
    NEXUS_PlaypumpOpenSettings  playpumpOpenSettings;

    do
    {
        if(NULL == (pst_playback = playback_retrieve_slot_by_value((XCONNECTION)pst_xconn->xconn_no)))
        {
            hdi_status = NO_SPACE;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "playback slot not available - xcon %d", (XCONNECTION)pst_xconn->xconn_no));
            break;
        }

        if(!(pst_playback->playback_state & PLAYBACK_STATE_FILE_OPENED))
        {
            hdi_status = PARAMETER_ERROR;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "file not opened - xcon %d", (XCONNECTION)pst_xconn->xconn_no));
            break;
        }

        if(!(pst_demux_con->cap.capability & DMC_HDPLAYBACK))
        {
            hdi_status = NO_SPACE;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "playback slot not available - xcon %d", (XCONNECTION)pst_xconn->xconn_no));
            break;
        }

        NEXUS_Playpump_GetDefaultOpenSettings(&playpumpOpenSettings);

        if(NULL == (pst_demux_con->playpump_handle = NEXUS_Playpump_Open(NEXUS_ANY_ID, &playpumpOpenSettings)))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "unable to open playpump"));
            hdi_status = NOT_OK;
            break;
        }

        if(NULL == (pst_demux_con->playback_handle = NEXUS_Playback_Create()))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "unable to create playback"));
            hdi_status = NOT_OK;
            break;
        }
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "playpump_handle 0x%X, playback_handle 0x%X", pst_demux_con->playpump_handle, pst_demux_con->playback_handle));

/* aychella/11Oct2018 - can be done at playback start? */
#if 1
        NEXUS_Playback_GetSettings(pst_demux_con->playback_handle, &playbackSettings);
        playbackSettings.playpump           = pst_demux_con->playpump_handle;
        playbackSettings.simpleStcChannel   = NULL;
        playbackSettings.stcTrick           = false;
        playbackSettings.playpumpSettings.transportType = NEXUS_TransportType_eTs;

        playbackSettings.beginningOfStreamAction            = NEXUS_PlaybackLoopMode_ePause;    /* action that shall be taken at the begining of stream */
        playbackSettings.beginningOfStreamCallback.callback = beginningOfStreamCallback;

        playbackSettings.endOfStreamAction              = NEXUS_PlaybackLoopMode_ePause;     /* action that shall be taken at the end of stream */
        playbackSettings.endOfStreamCallback.callback   = endOfStreamCallback;

        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "playpump_handle 0x%X, playback_handle 0x%X", pst_demux_con->playpump_handle, pst_demux_con->playback_handle));

        if(OK != (nr_val = NEXUS_Playback_SetSettings(pst_demux_con->playback_handle, &playbackSettings)))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "unable to set playback settings, nr_val %d", nr_val));
            hdi_status = NOT_OK;
            break;
        }
#endif /* #if 0 */

    }while(0);

    if(OK != hdi_status)
    {
        if(pst_playback)
        {
            if(pst_demux_con->playpump_handle)
            {
                NEXUS_Playpump_Close(pst_demux_con->playpump_handle);
                pst_demux_con->playpump_handle = NULL;
            }

            if(pst_demux_con->playback_handle)
            {
                NEXUS_Playback_Destroy(pst_demux_con->playback_handle);
                pst_demux_con->playback_handle = NULL;
            }
        }
    }
    return hdi_status;
}

void* FE_SAT_Get_Inputband_Handle(ULONG uInputBand);

HDI_STATUS attach_demux_with_fe(media_pipe *pDemux)
{
    HDI_STATUS                      status              = OK;
    NEXUS_Error                     error               = NEXUS_UNKNOWN;
    NEXUS_ParserBandSettings        parserBandSettings;
    NEXUS_FrontendUserParameters    userParams;

    do
    {
        if(NULL == (pDemux->h_inputband = FE_SAT_Get_Inputband_Handle(pDemux->prod_dev))) //fe to be initialised before dmx
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Frontend handle is NULL", pDemux->prod_dev));
            status = HARDWARE_RESTRICTION;
            break;
        }
        DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "h_inputband 0x%X, h_parserband 0x%X",
                                pDemux->h_inputband,
                                pDemux->h_parserband));

#if defined(NSK2_NEXUS) || defined(FEATURE_MEDIACAS_SUPPORT)
        NEXUS_Platform_SetSharedHandle((void *)pDemux->h_parserband, true);
#endif //NSK2_NEXUS

        NEXUS_ParserBand_GetSettings((NEXUS_ParserBand)pDemux->h_parserband, &parserBandSettings);

        if(OK != (error = NEXUS_Frontend_GetUserParameters(pDemux->h_inputband, &userParams)))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "error in FE GetUserParameters %d", error));
            status = NOT_OK;
            break;
        }

        if(userParams.isMtsif)
        {
            parserBandSettings.sourceType               = NEXUS_ParserBandSourceType_eMtsif;
            parserBandSettings.sourceTypeSettings.mtsif = NEXUS_Frontend_GetConnector(pDemux->h_inputband);
            parserBandSettings.transportType            = NEXUS_TransportType_eTs;
        }
        else
        {
            parserBandSettings.sourceType                   = NEXUS_ParserBandSourceType_eInputBand;
            parserBandSettings.sourceTypeSettings.inputBand = (NEXUS_InputBand)userParams.param1;
            parserBandSettings.transportType                = NEXUS_TransportType_eTs;
        }

        if(OK != (error = NEXUS_ParserBand_SetSettings((NEXUS_ParserBand)pDemux->h_parserband, &parserBandSettings)))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "error in FE GetUserParameters %d", error));
            status = NOT_OK;
            break;
        }

        if(OK != (error = NEXUS_Frontend_ReapplyTransportSettings(pDemux->h_inputband)))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "error in FE GetUserParameters %d", error));
            status = NOT_OK;
            break;
        }
        DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "parserBand %d, 0x%X, isMtsif %d 0x%X",
                    pDemux->demux_dev,
                    pDemux->h_parserband,
                    userParams.isMtsif,
                    parserBandSettings.sourceTypeSettings.mtsif));

    }while(0);

    return status;
}

HDI_STATUS HDIDemuxRouteXt(DEVICE_NO            demux_device,
                            XCONNECTION         xconnection,
                            PRODUCER_DEV_TYPE   prod_type,
                            DEVICE_NO           prod_device,
                            CONSUMER_DEV_TYPE   cons_type,
                            DEVICE_NO           cons_device)
{
    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "FEATURE_NOT_SUPPORTED"));
    return FEATURE_NOT_SUPPORTED;
}

unsigned int ser_chge_time_ticks, ser_chge_time_milli_secs, g_xconn;

HDI_STATUS HDISHIM_DemuxRouteXt(DEVICE_NO           demux_device,
                                 XCONNECTION        xconnection,
                                 PRODUCER_DEV_TYPE  prod_type,
                                 DEVICE_NO          prod_device,
                                 CONSUMER_DEV_TYPE  cons_type,
                                 DEVICE_NO          cons_device)

{
    int             i           = 0;
    HDI_STATUS      status      = OK;
    media_pipe      *pDemux     = NULL;
    xconn_info      *pst_xconn  = NULL;

    printf("route() - In - time %u %u, diff %d %d\n",
                        OSTimeGet(), OSTimeGetInMilliSecs(),
                        (OSTimeGet() - ser_chge_time_ticks), (OSTimeGetInMilliSecs() - ser_chge_time_milli_secs));

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "demux:%ld xconn:0x%lx prod:(t=%d,d=%ld) cons:(t=%d,d=%ld)",
                        demux_device, xconnection, prod_type, prod_device, cons_type, cons_device));
    do
    {
        /* validate demux_device */
        if(NULL == (pDemux = media_pipe_get_info(demux_device)))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux device not available %d", demux_device));
            status = HARDWARE_RESTRICTION;
            break;
        }

        if(NULL != (pst_xconn = xconn_find_slot_info(xconnection)))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Duplicate xconnection %d on demux %d", xconnection, demux_device));
            status = HARDWARE_RESTRICTION;
            break;
        }

        // TBD -- need to validate producer/consumer type and device numbers?
        if(NULL == (pst_xconn = xconn_allocate_slot()))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "memory allocation failed"));
            status = NO_SPACE;
            break;
        }

        pDemux->prod_dev    = prod_device;
        pDemux->prod_type   = prod_type;

        pst_xconn->xconn_no = xconnection;

        //config producer
        if(!pDemux->is_configured)
        {
            switch(prod_type)
            {
                case PDT_SATFRONTEND:   //attach tuner & demux
                {
                    if(OK != (status = attach_demux_with_fe(pDemux)))
                    {
                        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "error in fe & demux config, %d", status));
                        break;
                    }
                }
                break;

                case PDT_FILE:  //configure playback
                {
                    if(OK != (status = attach_playpump_with_playback(pDemux, pst_xconn)))
                    {
                        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "error in playpump & plaback config, %d", status));
                        break;
                    }
                }
                break;

                default:
                {
                    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "TODO - ayappanc"));
                    status = HARDWARE_RESTRICTION;
                    break;
                }
            }
            pDemux->is_configured = TRUE;
        }
        else
        {
            DBG_WRN_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "demux %d is already routed", demux_device));
        }

        if(OK != status)
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "exiting the process in mid, status %d", status));
            break;
        }

        //configure consumers
        switch(cons_type)
        {
            case CDT_DECODER:   //configure A/V decoder
            {
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "TODO - ayappanc - CDT_DECODER"));
            }
            break;

            case CDT_FILE:  //configure record
            {
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "TODO - ayappanc - CDT_FILE"));
                status = OK;
            }
            break;

            case CDT_UNSPECIFIED:
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "null xconnection - CDT_UNSPECIFIED"));
            break;
        }

        pst_xconn->cons_dev     = cons_device;
        pst_xconn->cons_type    = cons_type;
        pst_xconn->dmx_no       = demux_device;
        pst_xconn->xconn_no     = xconnection;

        if(XCONN_TYPE_UNKNOWN == (pst_xconn->xconn_type = xconn_determine_type(prod_type, cons_type)))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "invalid producer and consumer type"));
            status = PARAMETER_ERROR;
            break;
        }

        /* If present call the routing callback. We do not use the context */
        if(pst_dmx_context->demuxRouteCallback.callback)
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Validate this api - ayappanc"));
            pst_dmx_context->demuxRouteCallback.callback(pst_dmx_context->demuxRouteCallback.context, demux_device);
        }
        pDemux->xconn_cnt = pDemux->xconn_cnt + 1;
    }
    while(0);

    if(OK != status)
    {
        //detatch demux/fe if not associated with other xconnections
        if(pDemux && pDemux->h_parserband && pDemux->h_inputband && (pDemux->xconn_cnt == 0))
        {
            detach_demux_with_fe(pDemux);
        }
    }
    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "status %d", status));

    printf("route() - Out - status %d, demux %ld, xconn %d, prod(t = %d, d = %ld), cons(t = %d, d = %ld), time %u %u, diff %d %d\n",
                        status, demux_device, xconnection, prod_type, prod_device, cons_type, cons_device,
                        OSTimeGet(), OSTimeGetInMilliSecs(),
                        (OSTimeGet() - ser_chge_time_ticks), (OSTimeGetInMilliSecs() - ser_chge_time_milli_secs));

    //g_xconn = xconnection;

    return status;
}

void pidchannel_release_resource(pidchannel_info *pst_pidchan, unsigned int xconn_type, void *handle)
{
    Mutex_Lock(pidchannel_mutex);

    if(pst_pidchan && pst_pidchan->pidchannel_h)
    {
        if(XCONN_TYPE_LIVE == xconn_type)
        {
            NEXUS_PidChannel_Close(pst_pidchan->pidchannel_h);
            pst_pidchan->pidchannel_h = NULL;
        }
        else if(XCONN_TYPE_PLAYBACK == xconn_type)
        {
            if(handle)
            {
                NEXUS_Playback_ClosePidChannel(handle, pst_pidchan->pidchannel_h);
                pst_pidchan->pidchannel_h = NULL;
            }
        }
        else if(XCONN_TYPE_RECORD == xconn_type)
        {
            if(handle)
            {
                NEXUS_Record_RemovePidChannel((NEXUS_RecordHandle)handle, pst_pidchan->pidchannel_h);
            }
            NEXUS_PidChannel_Close(pst_pidchan->pidchannel_h);
            pst_pidchan->pidchannel_h = NULL;
        }
    }
    Mutex_Unlock(pidchannel_mutex);
}

unsigned int xconn_release_resources(media_pipe *pDemux, xconn_info *pst_dmx_xconn)
{
    int             loop            = 0;
    pidchannel_info *pst_pidchan    = NULL;

    Mutex_Lock(pidchannel_mutex);

    for(loop = 0; loop < tot_no_of_pidchannel; ++loop)
    {
        pst_pidchan = &gpst_pidchannel[loop];

        if(pst_pidchan->in_use && (pst_pidchan->xconn == pst_dmx_xconn->xconn_no))
        {
            if((pst_pidchan->type == pid_type_psi_data) || (pst_pidchan->type == pid_type_pes_data))
            {
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pes/psi filter to be cleared before demux unroute"));
                printf("pes/psi filter to be cleared before demux unroute\n");
            }
            else
            {
                void        *handle     = NULL;
                record_info *pst_record = NULL;

                if(pst_dmx_xconn->xconn_type == XCONN_TYPE_LIVE)
                {
                    handle = NULL;
                }
                else if(pst_dmx_xconn->xconn_type == XCONN_TYPE_RECORD) //this is also done in close record
                {
                    if(NULL != (pst_record = record_retrieve_slot_by_value(pst_dmx_xconn->xconn_no)))
                    {
                        handle = pst_record->record_handle;
                    }
                }
                else if(pst_dmx_xconn->xconn_type == XCONN_TYPE_PLAYBACK) //this is also done in close playback
                {
                    handle = pDemux->playback_handle;
                }
                pidchannel_release_resource(pst_pidchan, pst_dmx_xconn->xconn_type, handle); //todo - ensure docders are closed
                pidchannel_deallocate_slot(pst_pidchan);
            }
        }
    }
    Mutex_Unlock(pidchannel_mutex);
}

unsigned int release_demux_producer_devices(media_pipe *pDemux, XCONNECTION xconnection)
{
    switch(pDemux->prod_type)
    {
        case PDT_SATFRONTEND:
        {
            if(pDemux->h_parserband)
            {
                detach_demux_with_fe(pDemux);
            }
        }
        break;

        case PDT_FILE:
        {
        }
        break;
    }
}

HDI_STATUS HDIDemuxUnrouteXt(DEVICE_NO demux_device)
{
    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "FEATURE_NOT_SUPPORTED - %d", FEATURE_NOT_SUPPORTED));
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_DemuxUnrouteXt(DEVICE_NO demux_device, XCONNECTION xconnection)
{
    NEXUS_StcChannelSettings    stcSettings = {0};
    int             i           = 0,
                    loop        = 0;
    HDI_STATUS      status      = OK;
    media_pipe      *pDemux     = NULL;
    xconn_info      *pst_xconn  = NULL;

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "device %d, xconnection %d, 0x%X", demux_device, xconnection, pst_dmx_context->demuxUnrouteCallback.callback));

    printf("unroute() - In - time %u %u, diff %d %d\n",
                        OSTimeGet(), OSTimeGetInMilliSecs(),
                        (OSTimeGet() - ser_chge_time_ticks), (OSTimeGetInMilliSecs() - ser_chge_time_milli_secs));
    do
    {
        if(NULL == (pDemux = media_pipe_get_info(demux_device)))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux device not available %d", demux_device));
            status = PARAMETER_ERROR;
            break;
        }

        if(!pDemux->is_configured)
        {
            DBG_WRN_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "demux %d is already closed", demux_device));
            status = PARAMETER_ERROR;
            break;
        }

        if(NULL == (pst_xconn = xconn_find_slot_info(xconnection)))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested xcon not available dmx %d, xcon %d", demux_device, xconnection));
            status = PARAMETER_ERROR;
            break;
        }
        xconn_release_resources(pDemux, pst_xconn);

        if(pDemux->playback_handle!=NULL)
        {
            NEXUS_Playback_Destroy(pDemux->playback_handle);
            pDemux->playback_handle=NULL;
            if(pDemux->playpump_handle!=NULL)
            {
                NEXUS_Playpump_Close(pDemux->playpump_handle);
                pDemux->playpump_handle=NULL;

            }
        }

        xconn_deallocate_slot(pst_xconn);
        --pDemux->xconn_cnt;

        if(pDemux->xconn_cnt == 0) //release producer, if no xconn is associated
        {
            release_demux_producer_devices(pDemux, xconnection);
            pDemux->is_configured = FALSE;
        }

    }while(0);

    /* If present call the unrouting callback */
    if(pst_dmx_context->demuxUnrouteCallback.callback)
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Validate this api - ayappanc"));
        pst_dmx_context->demuxUnrouteCallback.callback(pst_dmx_context->demuxUnrouteCallback.context, demux_device);
    }
    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "status %d", status));

    //printf("Unroute-> status %d, device %d, xconnection %d\n", status, demux_device, xconnection);
    printf("unroute() - Out - status %d, device %d, xconnection %d, time %u %u, diff %d %d\n",
                        status, demux_device, xconnection,
                        OSTimeGet(), OSTimeGetInMilliSecs(),
                        (OSTimeGet() - ser_chge_time_ticks), (OSTimeGetInMilliSecs() - ser_chge_time_milli_secs));

    if(xconnection != 1 && pst_xconn->xconn_type != XCONN_TYPE_RECORD)
    {   
        disconnect_client_resource();
    }
    return status;
}

int validate_es_type(ESDESC *pid_list)
{
    unsigned char *type;

    switch(pid_list->type)
    {
        case ESD_VIDEO:
            type = "VIDEO";
        break;

        case ESD_VIDEO_HD:
            type = "VIDEO_HD";
        break;

        case ESD_VIDEO_MPEG4:
            type = "VIDEO_MPEG4";
        break;

        case ESD_AUDIO:
            type = "AUDIO";
        break;

        case ESD_AUDIO_AC3:
            type = "AUDIO_AC3";
        break;

        case ESD_AUDIO_DOLBY_PLUS:
            type = "AUDIO_DOLBY_PLUS";
        break;

        case ESD_AUDIO_MPEG4:
            type = "AUDIO_MPEG4";
        break;

        case ESD_AUDIO_MPEG4_HE_AAC:
            type = "AUDIO_MPEG4_HE_AAC";
        break;

        case ESD_AUDIO_MPEG4_HE_AAC_V2:
            type = "AUDIO_MPEG4_HE_AAC_V2";
        break;

        case ESD_AUDIO_MPEG2_AAC:
            type = "AUDIO_MPEG2_AAC";
        break;

        case ESD_SUBTITLE:
            type = "SUBTITLE";
        break;

        case ESD_TELETEXT:
            type = "TELETEXT";
        break;

        case ESD_DSMCC_OBJ_CAROUSEL:
            type = "DSMCC_OBJ_CAROUSEL";
        break;

        case ESD_PCR:
            type = "PCR";
        break;

        case ESD_VIDEO_HEVC:
            type = "VIDEO_HEVC";
        break;

        default:
            DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "default - pid 0x%X, type 0x%X", pid_list->es_pid, pid_list->type));
            return PARAMETER_ERROR;
    }
    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pid 0x%X, type 0x%X, type: %s", pid_list->es_pid, pid_list->type, type));
    return OK;
}

BOOLEAN clear_pid_check_consumer_state(xconn_info *pst_xconn, UBYTE PidType);

int handle_playback_decoder_pids(media_pipe *pst_demux, xconn_info *pst_xconn, UBYTE no_components, ESDESC *pid_list)
{
    int             i               = 0;
    HDI_STATUS      status          = OK;
    ULONG           codec_type      = 0;
    XCONN_TYPE      xconn_type      = XCONN_TYPE_UNKNOWN;
    pidchannel_info *pst_pidchannel = NULL;
    playback_info   *pst_playback   = NULL;
    do
    {
        if(NULL == (pst_playback = playback_retrieve_slot_by_value((XCONNECTION)pst_xconn->xconn_no)))
        {
            status = NO_SPACE;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "playback slot not available - xcon %d", (XCONNECTION)pst_xconn->xconn_no));
            break;
        }

        for(i = 0; i < no_components; ++i) //no_components -> shall be always one incase of live and playback
        {
            if(pid_list[i].es_pid == ESD_CLEAR_PID)
            {
                if(clear_pid_check_consumer_state(pst_xconn, pid_list[i].type) == TRUE)
                {
                    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder is active, cannot be stopped"));
                    status = COMPONENT_ACTIVE;
                    break;
                }

                if(NULL == (pst_pidchannel = pidchannel_find_slot_for_type_and_xconn(pid_list[i].type, pst_xconn->xconn_no)))
                {
                    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "respective pidchannel not available"));
                    status = NO_PID;
                    break;
                }
                pidchannel_release_resource(pst_pidchannel, pst_xconn->xconn_type, pst_demux->playback_handle);
                pidchannel_deallocate_slot(pst_pidchannel);
            }
            else
            {
                NEXUS_PlaybackPidChannelSettings    playbackPidSettings;

                if(NULL == (pst_pidchannel = pidchannel_allocate_slot()))
                {
                    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pidchannel is not available"));
                    status = NO_SPACE;
                    break;
                }
                pst_pidchannel->dmx_no  = pst_xconn->dmx_no;
                pst_pidchannel->xconn   = pst_xconn->xconn_no;
                pst_pidchannel->pid     = pid_list[i].es_pid;
                pst_pidchannel->type    = pid_list[i].type;

                if(is_valid_pid(pst_pidchannel->pid, pst_pidchannel->type) == FALSE)
                {
                    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "parameter error"));
                    status = PARAMETER_ERROR;
                    break;
                }
                NEXUS_Playback_GetDefaultPidChannelSettings(&playbackPidSettings);

                DEMUX_P_HdiTypeToNexus(pst_pidchannel->type, &codec_type);

                if(is_valid_video_type(pst_pidchannel->type))
                {
                    playbackPidSettings.pidSettings.pidType         = NEXUS_PidType_eVideo;
                    playbackPidSettings.pidTypeSettings.video.codec = codec_type;
                    playbackPidSettings.pidTypeSettings.video.index = true;
                    playbackPidSettings.pidTypeSettings.video.simpleDecoder = get_video_decoder();
                }
                else if(is_valid_audio_type(pst_pidchannel->type))
                {
                    playbackPidSettings.pidSettings.pidType = NEXUS_PidType_eAudio;
                    playbackPidSettings.pidTypeSettings.audio.simpleDecoder = get_audio_decoder();
                }
                else
                {
                    playbackPidSettings.pidSettings.pidType = NEXUS_PidType_eOther;
                }

                if(NULL == (pst_pidchannel->pidchannel_h = NEXUS_Playback_OpenPidChannel(
                                                                        (NEXUS_PlaybackHandle)pst_demux->playback_handle,
                                                                        pst_pidchannel->pid,
                                                                        &playbackPidSettings)))
                {
                    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pidchannel is not available, h_parserband 0x%X, playback_handle 0x%X, xcon %d, pidchannel_h 0x%X, pid 0x%X, type %d",
                            pst_demux->h_parserband,
                            pst_demux->playback_handle,
                            pst_pidchannel->xconn,
                            pst_pidchannel->pidchannel_h,
                            pst_pidchannel->pid,
                            pst_pidchannel->type));

                    status = NO_SPACE;
                    break;
                }
                DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "h_parserband 0x%X, xcon %d, pidchannel_h 0x%X, pid 0x%X, type %d",
                            pst_demux->h_parserband,
                            pst_pidchannel->xconn,
                            pst_pidchannel->pidchannel_h,
                            pst_pidchannel->pid,
                            pst_pidchannel->type));

#if defined(NSK2_NEXUS) || defined(FEATURE_MEDIACAS_SUPPORT)
                NEXUS_Platform_SetSharedHandle((void *)pst_pidchannel->pidchannel_h, TRUE);
#endif //NSK2_NEXUS
                if(is_valid_video_type(pst_pidchannel->type) && pst_dmx_context->videoCallback.callback)
                {
                    pst_dmx_context->videoCallback.callback(pst_dmx_context->videoCallback.context,
                                                                pst_dmx_context->videoCallback.param);
                }

                if(is_valid_audio_type(pst_pidchannel->type) && pst_dmx_context->audioCallback.callback)
                {
                    pst_dmx_context->audioCallback.callback(pst_dmx_context->audioCallback.context,
                                                                pst_dmx_context->audioCallback.param);
                }
            }
        }
        pst_playback->playback_state = pst_playback->playback_state | PLAYBACK_STATE_PID_CONFIGURED;

    }while(0);

    return OK;
}

int handle_live_decoder_pids(media_pipe *pst_demux, xconn_info *pst_xconn, UBYTE no_components, ESDESC *pid_list)
{
    int             i               = 0;
    HDI_STATUS      status          = OK;
    XCONN_TYPE      xconn_type      = XCONN_TYPE_UNKNOWN;
    pidchannel_info *pst_pidchannel = NULL;

    do
    {
        for(i = 0; i < no_components; ++i) //no_components -> shall be always one incase of live and playback
        {
            if(pid_list[i].es_pid == ESD_CLEAR_PID)
            {
                if(clear_pid_check_consumer_state(pst_xconn, pid_list[i].type) == TRUE)
                {
                    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder is active, cannot be stopped"));
                    status = COMPONENT_ACTIVE;
                    break;
                }

                if(NULL == (pst_pidchannel = pidchannel_find_slot_for_type_and_xconn(pid_list[i].type, pst_xconn->xconn_no)))
                {
                    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "respective pidchannel not available - pid_type %d", pid_list[i].type));
                    status = NO_PID;
                    break;
                }
                pidchannel_release_resource(pst_pidchannel, pst_xconn->xconn_type, NULL);
                pidchannel_deallocate_slot(pst_pidchannel);
            }
            else if((ESD_SUBTITLE != pid_list[i].type) && (ESD_TELETEXT != pid_list[i].type))
            {
                NEXUS_PidChannelSettings    pidChannelSettings = {0};

                if(NULL == (pst_pidchannel = pidchannel_allocate_slot()))
                {
                    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pidchannel is not available"));
                    status = NO_SPACE;
                    break;
                }
                pst_pidchannel->dmx_no  = pst_xconn->dmx_no;
                pst_pidchannel->xconn   = pst_xconn->xconn_no;
                pst_pidchannel->pid     = pid_list[i].es_pid;
                pst_pidchannel->type    = pid_list[i].type;

                if(is_valid_pid(pst_pidchannel->pid, pst_pidchannel->type) == FALSE)
                {
                    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "parameter error"));
                    status = PARAMETER_ERROR;
                    break;
                }

                NEXUS_PidChannel_GetDefaultSettings(&pidChannelSettings);
                pidChannelSettings.pidChannelIndex = NEXUS_PID_CHANNEL_OPEN_NOT_MESSAGE_CAPABLE;

                if(pst_xconn->xconn_type == XCONN_TYPE_LIVE)
                {
                    if(NULL == (pst_pidchannel->pidchannel_h = NEXUS_PidChannel_Open(
                                                                            (NEXUS_ParserBand)pst_demux->h_parserband,
                                                                            pst_pidchannel->pid,
                                                                            &pidChannelSettings)))
                    {
                        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pidchannel is not available"));
                        status = NO_SPACE;
                        break;
                    }
                    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "h_parserband 0x%X, pidchannel_h 0x%X, pid 0x%X, type %d",
                                pst_demux->h_parserband,
                                pst_pidchannel->pidchannel_h,
                                pst_pidchannel->pid,
                                pst_pidchannel->type));
                }
                else
                {
                    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pst_xconn->xconn_type %d, TODO for PLAYBACK/RECORD", pst_xconn->xconn_type));
                    status = PARAMETER_ERROR;
                    break;
                }

#if defined(NSK2_NEXUS) || defined(FEATURE_MEDIACAS_SUPPORT)
                NEXUS_Platform_SetSharedHandle((void *)pst_pidchannel->pidchannel_h, TRUE);
#endif //NSK2_NEXUS
                if(is_valid_video_type(pst_pidchannel->type) && pst_dmx_context->videoCallback.callback)
                {
                    pst_dmx_context->videoCallback.callback(pst_dmx_context->videoCallback.context,
                                                                pst_dmx_context->videoCallback.param);
                }

                if(is_valid_audio_type(pst_pidchannel->type) && pst_dmx_context->audioCallback.callback)
                {
                    pst_dmx_context->audioCallback.callback(pst_dmx_context->audioCallback.context,
                                                                pst_dmx_context->audioCallback.param);
                }
            }
        }

    }while(0);

    return OK;
}

void playback_clear_pids(media_pipe *pst_dmx, xconn_info *pst_xconn)
{
    unsigned int    loop            = 0;
    playback_info   *pst_playback   = NULL;
    pidchannel_info *pst_pidchan    = NULL;

    Mutex_Lock(pidchannel_mutex);

    for(loop = 0; loop < tot_no_of_pidchannel; ++loop)
    {
        pst_pidchan = &gpst_pidchannel[loop];

        if(pst_pidchan->in_use && (pst_pidchan->xconn == pst_xconn->xconn_no))
        {
            pidchannel_release_resource(pst_pidchan, pst_xconn->xconn_type, pst_dmx->playback_handle);
            pidchannel_deallocate_slot(pst_pidchan);
        }
    }
    Mutex_Unlock(pidchannel_mutex);
}

void record_clear_pids(xconn_info *pst_xconn)
{
    unsigned int    loop            = 0;
    record_info     *pst_record     = NULL;
    pidchannel_info *pst_pidchan    = NULL;

    Mutex_Lock(pidchannel_mutex);

    if(NULL == (pst_record = record_retrieve_slot_by_value(pst_xconn->xconn_no)))
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "record handle not available for xcon %d", pst_xconn->xconn_no));
        return;
    }

    for(loop = 0; loop < tot_no_of_pidchannel; ++loop)
    {
        pst_pidchan = &gpst_pidchannel[loop];

        if(pst_pidchan->in_use && (pst_pidchan->xconn == pst_xconn->xconn_no))
        {
            pidchannel_release_resource(pst_pidchan, pst_xconn->xconn_type, pst_record->record_handle);
            pidchannel_deallocate_slot(pst_pidchan);
        }
    }
    Mutex_Unlock(pidchannel_mutex);
}

int handle_record_pids(media_pipe *pst_demux, xconn_info *pst_xconn, UBYTE no_components, ESDESC *pid_list)
{
    int             i               = 0;
    ULONG           codec_type      = 0;
    HDI_STATUS      status          = OK;
    XCONN_TYPE      xconn_type      = XCONN_TYPE_UNKNOWN;
    pidchannel_info *pst_pidchannel = NULL;
    record_info     *pst_record     = NULL;
    NEXUS_Error     nerror          = 0;

    do
    {
        record_clear_pids(pst_xconn); //pmt update

        if(NULL == (pst_record = record_retrieve_slot_by_value(pst_xconn->xconn_no)))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "record handle not available for xcon %d", pst_xconn->xconn_no));
            status = NO_SPACE;
            break;
        }
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "xcon %d, rec_h 0x%X, file_h 0x%X, recpump_h 0x%X, rec_state %d, rec_mode %d, file %s",
                    pst_record->xconn_no,
                    pst_record->record_handle,
                    pst_record->file_handle,
                    pst_record->recpump_handle,
                    pst_record->record_state,
                    pst_record->open_mode,
                    pst_record->file_name));

        for(i = 0; i < no_components; ++i) //no_components -> shall be always one incase of live and playback
        {
            NEXUS_PidChannelSettings        pidChannelSettings  = {0};
            NEXUS_SimpleStcChannelSettings  stcSettings         = {0};
            NEXUS_RecordPidChannelSettings  record_pidSettings  = {0};

            if(NULL == (pst_pidchannel = pidchannel_allocate_slot()))
            {
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pidchannel is not available"));
                status = NO_SPACE;
                break;
            }
            pst_pidchannel->dmx_no  = pst_xconn->dmx_no;
            pst_pidchannel->xconn   = pst_xconn->xconn_no;
            pst_pidchannel->pid     = pid_list[i].es_pid;
            pst_pidchannel->type    = pid_list[i].type;

            if(is_valid_pid(pst_pidchannel->pid, pst_pidchannel->type) == FALSE)
            {
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "parameter error"));
                status = PARAMETER_ERROR;
                break;
            }

            NEXUS_PidChannel_GetDefaultSettings(&pidChannelSettings);
            pidChannelSettings.pidChannelIndex = NEXUS_PID_CHANNEL_OPEN_NOT_MESSAGE_CAPABLE;

            if(NULL == (pst_pidchannel->pidchannel_h = NEXUS_PidChannel_Open(
                                                                    (NEXUS_ParserBand)pst_demux->h_parserband,
                                                                    pst_pidchannel->pid,
                                                                    &pidChannelSettings)))
            {
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pidchannel is not available"));
                status = NO_SPACE;
                break;
            }
            NEXUS_Record_GetDefaultPidChannelSettings(&record_pidSettings);

            if(is_valid_video_type(pst_pidchannel->type))
            {
                DEMUX_P_HdiTypeToNexus(pst_pidchannel->type, &codec_type);

                record_pidSettings.recpumpSettings.pidType                     = NEXUS_PidType_eVideo;
                record_pidSettings.recpumpSettings.pidTypeSettings.video.index = true;
                record_pidSettings.recpumpSettings.pidTypeSettings.video.codec = codec_type;

                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "h_parserband 0x%X, pidchannel_h 0x%X, pid 0x%X, type %d %d",
                        pst_demux->h_parserband,
                        pst_pidchannel->pidchannel_h,
                        pst_pidchannel->pid,
                        pst_pidchannel->type,
                        codec_type));
            }
            else if(is_valid_audio_type(pst_pidchannel->type))
            {
                record_pidSettings.recpumpSettings.pidType = NEXUS_PidType_eAudio;
            }
            else
            {
                record_pidSettings.recpumpSettings.pidType = NEXUS_PidType_eOther;
            }

            DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "h_parserband 0x%X, pidchannel_h 0x%X, pid 0x%X, type %d",
                        pst_demux->h_parserband,
                        pst_pidchannel->pidchannel_h,
                        pst_pidchannel->pid,
                        pst_pidchannel->type));

            if(OK != (nerror = NEXUS_Record_AddPidChannel(pst_record->record_handle, pst_pidchannel->pidchannel_h, &record_pidSettings)))
            {
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "add pid to record failed, nerror %d, record_handle 0x%X", nerror, pst_record->record_handle));
                status = NO_SPACE;
                break;
            }

#if defined(NSK2_NEXUS) || defined(FEATURE_MEDIACAS_SUPPORT)
            NEXUS_Platform_SetSharedHandle((void *)pst_pidchannel->pidchannel_h, TRUE);
#endif //NSK2_NEXUS
            /*
                No need to handle decoder callbacks on recording
            */
#if 0
            if(is_valid_video_type(pst_pidchannel->type) && pst_dmx_context->videoCallback.callback)
            {
                pst_dmx_context->videoCallback.callback(pst_dmx_context->videoCallback.context,
                                                            pst_dmx_context->videoCallback.param);
            }

            if(is_valid_audio_type(pst_pidchannel->type) && pst_dmx_context->audioCallback.callback)
            {
                pst_dmx_context->audioCallback.callback(pst_dmx_context->audioCallback.context,
                                                            pst_dmx_context->audioCallback.param);
            }
#endif            
        }

        if(OK != status)
        {
            break;
        }
        pst_record->record_state = pst_record->record_state | RECORD_STATE_PID_CONFIGURED;

    }while(0);

    return OK;
}

HDI_STATUS HDISetConsumerPidsXt(DEVICE_NO demux_device, UBYTE no_components, ESDESC *pid_list)
{
    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "FEATURE_NOT_SUPPORTED"));
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISHIM_SetConsumerPidsXt(DEVICE_NO demux_device, XCONNECTION xconnection, UBYTE no_components, ESDESC *pid_list)
{
    unsigned int    i           = 0;
    HDI_STATUS      hdiStatus   = OK;
    media_pipe      *pDemux     = NULL;
    xconn_info      *pst_xconn  = NULL;

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "dmx_no %d, xconn %d, no_comps %d, pid_list 0x%X",
                                            demux_device, xconnection, no_components, pid_list));
    do
    {
        if(no_components == 0)
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "invalid parameter"));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        for(i = 0; i < no_components; ++i)
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "es type-pid 0x%X, type 0x%X",
                                                pid_list[i].es_pid, pid_list[i].type));

            if(OK != (hdiStatus = validate_es_type(&pid_list[i])))
            {
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "es type is not supported-pid 0x%X, type 0x%X",
                                                    pid_list[i].es_pid, pid_list[i].type));
                hdiStatus = PARAMETER_ERROR;
                break;
            }
        }

        if(OK != hdiStatus)
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "hdiStatus %d", hdiStatus));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        if((NULL == (pDemux = media_pipe_get_info(demux_device))) || (!pDemux->is_configured))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux device not available %d", demux_device));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        if(NULL == (pst_xconn = xconn_find_slot_info(xconnection)))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL,
                                "requested xcon slot is not available dmx %d, xcon %d",
                                demux_device, xconnection));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        switch(pst_xconn->cons_type)
        {
            case CDT_DECODER:
            {
                if(pst_xconn->xconn_type == XCONN_TYPE_LIVE)
                {
                    hdiStatus = handle_live_decoder_pids(pDemux, pst_xconn, no_components, pid_list);
                }
                else if(pst_xconn->xconn_type == XCONN_TYPE_PLAYBACK)
                {
                    hdiStatus = handle_playback_decoder_pids(pDemux, pst_xconn, no_components, pid_list);
                }
            }
            break;

            case CDT_FILE:
            {
                hdiStatus = handle_record_pids(pDemux, pst_xconn, no_components, pid_list);
            }
            break;

            default:
                break;
        }

    }while(0);

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "hdiStatus %d", hdiStatus));

    return hdiStatus;
}

pidchannel_info* pidchannel_find_pcr_slot(DEVICE_NO dmx_no)
{
    unsigned int    loop            = 0;
    pidchannel_info *pst_pidchan    = NULL;

    Mutex_Lock(pidchannel_mutex);

    for(loop = 0; loop < tot_no_of_pidchannel; ++loop)
    {
        if(gpst_pidchannel[loop].in_use && \
            (gpst_pidchannel[loop].dmx_no == dmx_no) && \
            (ESD_PCR == gpst_pidchannel[loop].type))
        {
            pst_pidchan = &gpst_pidchannel[loop];
            break;
        }
    }
    Mutex_Unlock(pidchannel_mutex);

    return pst_pidchan;
}

DEVICE_NO global_demux_device = 0xABCD;

HDI_STATUS HDIEnablePcrRecoveryXt(DEVICE_NO demux_device)
{
    media_pipe                      *pDemux             = NULL;
    pidchannel_info                 *pst_pcr_pidchannel = NULL;
    NEXUS_SimpleStcChannelSettings  stcSettings;
    NEXUS_PlaybackSettings          playbackSettings;

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "%ld", demux_device));

    if((NULL == (pDemux = media_pipe_get_info(demux_device))) || (!pDemux->is_configured))
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux device not available %d", demux_device));
        return PARAMETER_ERROR;
    }

    if(pDemux->bPcrRecovery == TRUE)
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "bPcrRecovery already enabled"));
        return OK;
    }

    if(NULL == (pst_pcr_pidchannel = pidchannel_find_pcr_slot(demux_device)))
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "no pcr pid channel available"));
        return NO_PID;
    }

    if(pDemux->stcChannel == NULL)
    {
        NEXUS_SimpleStcChannel_GetDefaultSettings(&stcSettings);

        if(pst_pcr_pidchannel->pidchannel_h)
        {
            stcSettings.mode = (pDemux->prod_type == PDT_FILE) ? NEXUS_StcChannelMode_eAuto : NEXUS_StcChannelMode_ePcr;
            stcSettings.sync = NEXUS_SimpleStcChannelSyncMode_eDefaultAdjustmentConcealment; //NEXUS_SimpleStcChannelSyncMode_eOff;
            stcSettings.modeSettings.pcr.pidChannel = pst_pcr_pidchannel->pidchannel_h;

            pDemux->stcChannel = NEXUS_SimpleStcChannel_Create(&stcSettings);
            NEXUS_SimpleStcChannel_SetSettings(pDemux->stcChannel, &stcSettings);
        }
        else
        {
            pDemux->stcChannel = NEXUS_SimpleStcChannel_Create(NULL);
        }

        if(pDemux->prod_type == PDT_FILE)
        {
            int nr_val;

            NEXUS_Playback_GetSettings(pDemux->playback_handle, &playbackSettings);

            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "playpump_handle 0x%X, playback_handle 0x%X", playbackSettings.playpump, pDemux->playback_handle));

            playbackSettings.playpump           = pDemux->playpump_handle;
            playbackSettings.simpleStcChannel   = pDemux->stcChannel;
            playbackSettings.stcTrick           = true;
            playbackSettings.playpumpSettings.transportType = NEXUS_TransportType_eTs;

            playbackSettings.beginningOfStreamAction            = NEXUS_PlaybackLoopMode_ePause;    /* action that shall be taken at the begining of stream */
            playbackSettings.beginningOfStreamCallback.callback = beginningOfStreamCallback;

            playbackSettings.endOfStreamAction              = NEXUS_PlaybackLoopMode_ePause;     /* action that shall be taken at the end of stream */
            playbackSettings.endOfStreamCallback.callback   = endOfStreamCallback;

            if(OK != (nr_val = NEXUS_Playback_SetSettings(pDemux->playback_handle, &playbackSettings)))
            {
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "unable to set playback settings, nr_val %d", nr_val));
                return NOT_OK;
            }
        }
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "stcChannel 0x%X", pDemux->stcChannel));

        global_demux_device = demux_device;
    }
    else
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "stc is already created"));
    }
    pDemux->bPcrRecovery = TRUE;

    return OK;
}

HDI_STATUS HDIDisablePcrRecoveryXt(DEVICE_NO demux_device)
{
    media_pipe                 *pDemux = NULL;
    NEXUS_SimpleStcChannelSettings  stcSettings;

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "%ld", demux_device));

    /* validate device_no */
    if((NULL == (pDemux = media_pipe_get_info(demux_device))) || (!pDemux->is_configured))
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux device not available %d", demux_device));
        return PARAMETER_ERROR;
    }

    if(pDemux->bPcrRecovery == FALSE)
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "bPcrRecovery already disabled"));
        return OK;
    }

    if(pDemux->stcChannel)
    {
        NEXUS_SimpleStcChannel_Destroy(pDemux->stcChannel);
        pDemux->stcChannel = NULL;
    }

    pDemux->bPcrRecovery = FALSE;

    return OK;
}

HDI_STATUS HDIGetPcrXt(DEVICE_NO demux_device, PCR *pcr_p)
{
    media_pipe      *pDemux     = NULL;
    unsigned int    stc_value   = 0;

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "%ld", demux_device));

    /* validate device_no */
    if((NULL == (pDemux = media_pipe_get_info(demux_device))) || (!pDemux->is_configured))
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux device not available %d", demux_device));
        return PARAMETER_ERROR;
    }

    if(pcr_p == NULL)
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "invalid parameter"));
        return (PARAMETER_ERROR);
    }

    if(pDemux->bPcrRecovery == FALSE)
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NO_PCR %d", NO_PCR));
        return (NO_PCR);
    }

    /* Clear out the PCR value */
    memset(pcr_p, 0x00, sizeof(*pcr_p));

    {
        NEXUS_SimpleStcChannel_GetStc(pDemux->stcChannel, &stc_value);

        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "stcChannel 0x%X, stc_value 0x%X", pDemux->stcChannel, stc_value));

        pcr_p->pcr_value[0] = (stc_value & 0xff00007f)<<1;   /*lastValue (1st~7th) -> pcr_value (2nd~8th) and pcr_value(1st) = 0*/
        pcr_p->pcr_value[1] = (stc_value & 0x00007f80)>>7;   /*lastValue (8th~15th) -> pcr_value (9th~16th)*/
        pcr_p->pcr_value[2] = (stc_value & 0x007f8000)>>15;  /*lastValue (16th~23rd) -> pcr_value (17th~24th)*/
        pcr_p->pcr_value[3] = (stc_value & 0x7f800000)>>23;  /*lastValue (24tht~31st) -> pcr_value (25th~32nd)*/
        pcr_p->pcr_value[4] = (stc_value & 0x80000000)>>31;  /*lastValue (32nd) -> pcr_value (33rd)*/

        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "stcChannel 0x%X, stc_value 0x%X, 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X\n",
                                            pDemux->stcChannel,
                                            stc_value,
                                            pcr_p->pcr_value[0],
                                            pcr_p->pcr_value[1],
                                            pcr_p->pcr_value[2],
                                            pcr_p->pcr_value[3],
                                            pcr_p->pcr_value[4]));
    }
    return OK;
}

HDI_STATUS HDIEnableDecoderXt(XCONNECTION xconn, DEVICE_NO decoder)
{
    HDI_STATUS hdiStatus;

    if(xconn != 1)
    {
        connect_client_resource();
    }

    /* Qualify the decoder number first */
    if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "invalid parameter"));
        return (PARAMETER_ERROR);
    }

    hdiStatus = AUDIO_EnableDecoder(xconn, decoder);
    if(hdiStatus)
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "error %d", hdiStatus));
        return (hdiStatus);
    }
    hdiStatus = VIDEO_EnableDecoder(xconn, decoder);
    if (hdiStatus)
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "error %d", hdiStatus));
        return (hdiStatus);
    }
    return OK;
}

HDI_STATUS HDIDisableDecoderXt(DEVICE_NO decoder)
{
    HDI_STATUS hdiStatus;

    if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
        return (PARAMETER_ERROR);
    }

    hdiStatus = VIDEO_DisableDecoder(decoder);
    if(hdiStatus)
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "hdiStatus %d", hdiStatus));
        return (hdiStatus);
    }

    hdiStatus = AUDIO_DisableDecoder(decoder);
    if (hdiStatus)
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "hdiStatus %d", hdiStatus));
        return (hdiStatus);
    }
    return OK;
}

HDI_STATUS HDIAllocatePesFilterXt(DEVICE_NO device_no, UBYTE pes_data_filter_id)
{
    return AllocatePesFilterXt(device_no, pes_data_filter_id, false);
}

HDI_STATUS HDIConfigurePesFilterXt(DEVICE_NO device_no, UBYTE pes_data_filter_id,
                                   USHORT filter_qualifier, USHORT pid)
{
    return ConfigurePesFilterXt(device_no,
                                   pes_data_filter_id,
                                   filter_qualifier,
                                   pid, NULL, NULL, 0, false);
}

HDI_STATUS HDIDisablePesFilterXt(DEVICE_NO device_no, UBYTE pes_data_filter_id)
{
    return DisablePesFilterXt(device_no, pes_data_filter_id, false);
}

HDI_STATUS HDIDeallocatePesFilterXt(DEVICE_NO device_no, UBYTE pes_data_filter_id)
{
    return DeallocatePesFilterXt(device_no, pes_data_filter_id, false);
}

HDI_STATUS HDISetEncryptionMode(DEVICE_NO demux_device, SCRAMBLE_MODE mode)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

HDI_STATUS DEMUX_RegisterVideoCallback(DEMUX_Callback callback, void *context, int param)
{
    pst_dmx_context->videoCallback.callback = callback;
    pst_dmx_context->videoCallback.context  = context;
    pst_dmx_context->videoCallback.param    = param;

    return OK;
}

HDI_STATUS DEMUX_RegisterAudioCallback(DEMUX_Callback callback, void *context, int param)
{
    pst_dmx_context->audioCallback.callback = callback;
    pst_dmx_context->audioCallback.context  = context;
    pst_dmx_context->audioCallback.param    = param;

    return OK;
}

HDI_STATUS DEMUX_RegisterTeletextCallback(DEMUX_Callback callback, void *context, int param)
{
    pst_dmx_context->teletextCallback.callback  = callback;
    pst_dmx_context->teletextCallback.context   = context;
    pst_dmx_context->teletextCallback.param     = param;

    return OK;
}

HDI_STATUS DEMUX_RegisterDemuxRouteCallback(DEMUX_Callback callback, void *context)
{
    pst_dmx_context->demuxRouteCallback.callback = callback;
    pst_dmx_context->demuxRouteCallback.context  = context;

    return OK;
}


HDI_STATUS DEMUX_RegisterDemuxUnrouteCallback(DEMUX_Callback callback, void *context)
{
    pst_dmx_context->demuxUnrouteCallback.callback   = callback;
    pst_dmx_context->demuxUnrouteCallback.context    = context;

    return OK;
}

HDI_STATUS DEMUX_GetDemuxStatus(XCONNECTION xconn, DEMUX_DemuxStatus *pStatus)
{
    HDI_STATUS      status          = NOT_OK;
    unsigned int    loop            = 0;
    media_pipe      *pst_dmx        = NULL;
    xconn_info      *pst_xconn      = NULL;
    pidchannel_info *pst_pidchan    = NULL;

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "xconn %d", xconn));

    if(NULL == (pst_xconn = xconn_find_slot_info(xconn)))
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested xcon slot is not available, xcon %d", xconn));
        return status;
    }
    else if((NULL == (pst_dmx = media_pipe_get_info(pst_xconn->dmx_no))) || (!pst_dmx->is_configured))
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux device  %d not available", pst_xconn->dmx_no));
        return status;
    }

    Mutex_Lock(pidchannel_mutex);

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "xconn %d", xconn));

    pStatus->stcChannel = pst_dmx->stcChannel;

    for(loop = 0; loop < tot_no_of_pidchannel; ++loop)
    {
        pst_pidchan = &gpst_pidchannel[loop];

        if(pst_pidchan->in_use && (pst_pidchan->xconn == xconn))
        {
            switch(pst_pidchan->type)
            {
                case ESD_VIDEO:
                case ESD_VIDEO_MPEG4:
                case ESD_VIDEO_HD:
                case ESD_VIDEO_MPEG4_HD:
                case ESD_VIDEO_HEVC:
                {
                    pStatus->videoPidChannel = pst_pidchan->pidchannel_h;
                    DEMUX_P_HdiTypeToNexus(pst_pidchan->type, (ULONG *)&pStatus->videoCodec);
                    status = OK;

                    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pid 0x%X, type 0x%X, pidChannel 0x%X",
                                pst_pidchan->pid,
                                pst_pidchan->type,
                                pst_pidchan->pidchannel_h));
                }
                break;

                case ESD_AUDIO:
                case ESD_AUDIO_AC3:
                case ESD_AUDIO_DOLBY_PLUS:
                case ESD_AUDIO_MPEG4:
                case ESD_AUDIO_MPEG4_HE_AAC:
                case ESD_AUDIO_MPEG4_HE_AAC_V2:
                case ESD_AUDIO_MPEG2_AAC:
                {
                    pStatus->audioPidChannel = pst_pidchan->pidchannel_h;
                    DEMUX_P_HdiTypeToNexus(pst_pidchan->type, (ULONG *)&pStatus->audioCodec);
                    status = OK;

                    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pid 0x%X, type 0x%X, pidChannel 0x%X",
                                pst_pidchan->pid,
                                pst_pidchan->type,
                                pst_pidchan->pidchannel_h));
                }
                break;

                case ESD_PCR:
                {
                    pStatus->stcChannel     = NULL;
                    pStatus->pcrPidChannel  = pst_pidchan->pidchannel_h;

                    if((pst_dmx->bPcrRecovery == TRUE) && pst_pidchan->pidchannel_h)
                    {
                        pStatus->stcChannel = pst_dmx->stcChannel;
                    }
                    status = OK;

                    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pid 0x%X, type 0x%X, pidChannel 0x%X, stcChannel 0x%X",
                                pst_pidchan->pid,
                                pst_pidchan->type,
                                pst_pidchan->pidchannel_h,
                                pStatus->stcChannel));
                }
                break;
            }
        }
    }
    Mutex_Unlock(pidchannel_mutex);

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "status %d", status));

    return status;
}

static HDI_STATUS DEMUX_P_HdiTypeToNexus(UBYTE type, ULONG *codec)
{
    *codec = 0;

    switch(type)
    {
        case ESD_VIDEO:
            *codec = NEXUS_VideoCodec_eMpeg2;
        break;

        case ESD_VIDEO_HD:
            *codec = NEXUS_VideoCodec_eMpeg2;
        break;

        case ESD_VIDEO_MPEG4:
            *codec = NEXUS_VideoCodec_eH264;
        break;

        case ESD_VIDEO_HEVC:
            *codec = NEXUS_VideoCodec_eH265;
        break;

        case ESD_AUDIO:
            *codec = NEXUS_AudioCodec_eMpeg;
        break;

        case ESD_AUDIO_AC3:
            *codec = NEXUS_AudioCodec_eAc3;
        break;

        case ESD_AUDIO_DOLBY_PLUS:
            *codec = NEXUS_AudioCodec_eAc3Plus;
        break;

        case ESD_AUDIO_MPEG4:
            *codec = NEXUS_AudioCodec_eAacLoas;
        break;

        case ESD_AUDIO_MPEG4_HE_AAC:
            *codec = NEXUS_AudioCodec_eAacPlus;
        break;

        case ESD_AUDIO_MPEG4_HE_AAC_V2:
            *codec = NEXUS_AudioCodec_eAacPlus;
        break;

        case ESD_AUDIO_MPEG2_AAC:
            *codec = NEXUS_AudioCodec_eAac;
        break;

        case ESD_SUBTITLE:
        case ESD_TELETEXT:
        case ESD_DSMCC_OBJ_CAROUSEL:
        case ESD_PCR:
        default:
            /* If any of the PIDs in the list is of type unknown, bail out */
            return PARAMETER_ERROR;
    }
    return OK;
}

static BOOLEAN is_valid_audio_type(UBYTE type)
{
    BOOLEAN bIsAudio = FALSE;

    switch(type)
    {
        case ESD_AUDIO:
        case ESD_AUDIO_AC3:
        case ESD_AUDIO_DOLBY_PLUS:
        case ESD_AUDIO_MPEG4:
        case ESD_AUDIO_MPEG4_HE_AAC:
        case ESD_AUDIO_MPEG4_HE_AAC_V2:
        case ESD_AUDIO_MPEG2_AAC:
            bIsAudio = TRUE;
        break;

        default:
            break;
    }
    //DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "type %d, bIsAudio 0x%X", type, bIsAudio));

    return bIsAudio;
}

static BOOLEAN is_valid_video_type(UBYTE type)
{
    BOOLEAN bIsVideo = FALSE;

    switch (type)
    {
        case ESD_VIDEO:
        case ESD_VIDEO_MPEG4:
        case ESD_VIDEO_HD:
        case ESD_VIDEO_MPEG4_HD:
        case ESD_VIDEO_HEVC:
            bIsVideo = TRUE;
        break;

        default:
            break;
    }
    //DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "type %d, bIsVideo 0x%X", type, bIsVideo));
    return bIsVideo;
}

static BOOLEAN is_valid_pid(USHORT scidpid, UBYTE PidType)
{
    BOOLEAN RetVal = FALSE;

    if(PidType == ESD_PCR)
    {
        if((scidpid < 0x0002) || ((scidpid >= MIN_PID_VALUE) && (scidpid <= MAX_PID_VALUE)))
        {
            RetVal = TRUE;
        }
        return RetVal;
    }

    if((is_valid_audio_type(PidType)) || (is_valid_video_type(PidType)))
    {
        if ((scidpid >= MIN_AUDIO_VIDEO_PID_VALUE) && (scidpid <= MAX_AUDIO_VIDEO_PID_VALUE))
        {
            RetVal = TRUE;
        }
        return RetVal;
    }

    if (PidType == ESD_TELETEXT)
    {
        if ((scidpid >= MIN_TT_PID_VALUE) && (scidpid <= MAX_PID_VALUE))
        {
            RetVal = TRUE;
        }
        return RetVal;
    }

    RetVal = FALSE;
    if((scidpid >= MIN_PID_VALUE) && (scidpid <= MAX_PID_VALUE))
    {
        RetVal = TRUE;
    }
    else
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "scidpid 0x%X, is_valid_pid :: Fail!", scidpid));
    }
    return RetVal;
}

BOOLEAN clear_pid_check_consumer_state(xconn_info *pst_xconn, UBYTE PidType)
{
    BOOLEAN bIsRunning = FALSE;

    switch(PidType)
    {
        case ESD_VIDEO:
        case ESD_VIDEO_MPEG4:
        case ESD_VIDEO_HD:
        case ESD_VIDEO_MPEG4_HD:
        {
            bIsRunning = VIDEO_IsDecoderStarted(pst_xconn->cons_dev);
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "video - bIsRunning %d", bIsRunning));
        }
        break;

        case ESD_AUDIO:
        case ESD_AUDIO_AC3:
        case ESD_AUDIO_DOLBY_PLUS:
        case ESD_AUDIO_MPEG4:
        case ESD_AUDIO_MPEG4_HE_AAC:
        case ESD_AUDIO_MPEG4_HE_AAC_V2:
        case ESD_AUDIO_MPEG2_AAC:
        {
            bIsRunning = AUDIO_IsDecoderStarted(pst_xconn->cons_dev);
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "audio - bIsRunning %d", bIsRunning));
        }
        break;

        case ESD_PCR:
            //bIsRunning = pDemux->bPcrRecovery; TODO
        default:
            break;
    }
    return bIsRunning;
}

#if defined(NSK2_NEXUS) || defined(FEATURE_MEDIACAS_SUPPORT)

ULONG HDISHIM_GetParserBand(XCONNECTION xconn)
{
    media_pipe  *pst_dmx    = NULL;
    xconn_info  *pst_xconn  = NULL;

    if(NULL == (pst_xconn = xconn_find_slot_info(xconn)))
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested xcon slot is not available, xcon %d", xconn));
        return 0xFFFFFFFF;
    }
    else if((NULL == (pst_dmx = media_pipe_get_info(pst_xconn->dmx_no))) || (!pst_dmx->is_configured))
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux device not available %d", pst_xconn->dmx_no));
        return 0xFFFFFFFF;
    }
    return pst_dmx->h_parserband;
}

NEXUS_PidChannelHandle HDISHIM_GetPidChannel(XCONNECTION xconn, USHORT es_pid, UBYTE hdi_es_type)
{
    unsigned int            loop                = 0;
    pidchannel_info         *pst_pidchan        = NULL;
    NEXUS_PidChannelHandle  PidChannelHandle    = NULL;

    Mutex_Lock(pidchannel_mutex);

    for(loop = 0; loop < tot_no_of_pidchannel; ++loop)
    {
        pst_pidchan = &gpst_pidchannel[loop];

        if(pst_pidchan->in_use && \
            (pst_pidchan->xconn == xconn) && \
            (pst_pidchan->pid == es_pid) && \
            (pst_pidchan->type == hdi_es_type))
        {
            PidChannelHandle = pst_pidchan->pidchannel_h;
            break;
        }
    }
    Mutex_Unlock(pidchannel_mutex);

    return PidChannelHandle;
}
#endif //NSK2_NEXUS

#ifdef ENABLE_MUTEX_TRACE

#define MAX_NO_MUTEX    100
Mutex_t *mutex_arr[MAX_NO_MUTEX];
int     tot_mutex;

unsigned int Mutex_Init_dbg(Mutex_t **pmutex, Context *ctx, unsigned int line, unsigned char *file)
#else
unsigned int Mutex_Init(Mutex_t **pmutex, Context *ctx)
#endif //ENABLE_MUTEX_TRACE
{
    unsigned int return_status = NOT_OK;
    (void) ctx;

    if(NULL != pmutex)
    {
        if(NULL == (*pmutex = shim_memory_alloc(sizeof(Mutex_t))))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "malloc failed"));
            return NOT_OK;
        }
        else if(NULL == ((*pmutex)->os_event = (OS_EVENT *)OSSemCreate(1)))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "semaphore create failed"));
            return NOT_OK;
        }
        (*pmutex)->task_id      = INVALID_TASK;
        (*pmutex)->locked_count = 0U;
        return_status           = OK;

#ifdef ENABLE_MUTEX_TRACE
        (*pmutex)->init_line_no = line;
        strncpy((*pmutex)->init_file, file, MAX_DBG_NAME_LENGTH);
        (*pmutex)->init_file[MAX_DBG_NAME_LENGTH] = 0;

        DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "(*pmutex) 0x%X, task_id %d, locked_count %d, os_event 0x%X",
                                (*pmutex), (*pmutex)->task_id, (*pmutex)->locked_count, (*pmutex)->os_event));

        mutex_arr[tot_mutex]    = *pmutex;
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "init from, idx %d, MutexInfo 0x%X, %d %s",
                                tot_mutex, mutex_arr[tot_mutex], (*pmutex)->init_line_no, (*pmutex)->init_file));
        ++tot_mutex;
#endif //ENABLE_MUTEX_TRACE
    }
    return return_status;
}

#ifdef ENABLE_MUTEX_TRACE

OS_EVENT *mutex_tracer;

void mutex_tracer_mutex_init(void)
{
    if(NULL == (mutex_tracer = (OS_EVENT *)OSSemCreate(1)))
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "semaphore create failed"));
        return NOT_OK;
    }
}

void print_mutex_status(void)
{
    int                 loop            = 0;
    unsigned char       sem_error;
    Mutex_t             *MutexInfo      = NULL;
    Mutexlock_info_t    *pst_lock_trav  = NULL;

    OSSemPend((OS_EVENT *)mutex_tracer, 0, &sem_error);

    for(loop = 0; loop < tot_mutex; ++loop)
    {
        MutexInfo = mutex_arr[loop];

        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "inited from MutexInfo 0x%X, %d %s, locked_count %d",
                                                                MutexInfo,
                                                                MutexInfo->init_line_no,
                                                                MutexInfo->init_file,
                                                                MutexInfo->locked_count));
        pst_lock_trav = MutexInfo->pst_lock_info;

        while(pst_lock_trav)
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "locked from %d %s",
                                                                pst_lock_trav->lock_line_no,
                                                                pst_lock_trav->lock_file));
            pst_lock_trav = pst_lock_trav->pst_next;
        }
    }
    OSSemPost((OS_EVENT *)mutex_tracer);
}

void push_mutex_lock_info(Mutex_t* MutexInfo, unsigned int line, unsigned char *file)
{
    unsigned char       sem_error;
    Mutexlock_info_t    *pst_lock_data = NULL;

    OSSemPend((OS_EVENT *)mutex_tracer, 0, &sem_error);

    pst_lock_data = malloc(sizeof(Mutexlock_info_t));

    if(NULL != pst_lock_data)
    {
        pst_lock_data->pst_next     = NULL;
        pst_lock_data->lock_line_no = line;

        strncpy(pst_lock_data->lock_file, file, MAX_DBG_NAME_LENGTH);
        pst_lock_data->lock_file[MAX_DBG_NAME_LENGTH] = 0;

        //DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "lock from %d %s", pst_lock_data->lock_line_no, pst_lock_data->lock_file));

        if(NULL == MutexInfo->pst_lock_info)
        {
            MutexInfo->pst_lock_info    = pst_lock_data;
        }
        else
        {
            pst_lock_data->pst_next     = MutexInfo->pst_lock_info;
            MutexInfo->pst_lock_info    = pst_lock_data;
        }
    }
    OSSemPost((OS_EVENT *)mutex_tracer);

    return OK;
}

void pop_mutex_lock_info(Mutex_t* MutexInfo, unsigned int line, unsigned char *file)
{
    unsigned char       sem_error;
    Mutexlock_info_t    *pst_lock_temp  = MutexInfo->pst_lock_info;

    OSSemPend((OS_EVENT *)mutex_tracer, 0, &sem_error);

    if(pst_lock_temp)
    {
        MutexInfo->pst_lock_info = pst_lock_temp->pst_next;
        free(pst_lock_temp);
    }
    OSSemPost((OS_EVENT *)mutex_tracer);

    return OK;
}
#endif //ENABLE_MUTEX_TRACE

#ifdef ENABLE_MUTEX_TRACE
unsigned int Mutex_Lock_dbg(Mutex_t* MutexInfo, unsigned int line, unsigned char *file)
#else
unsigned int Mutex_Lock(Mutex_t* MutexInfo)
#endif //ENABLE_MUTEX_TRACE
{
    unsigned int    return_status = NOT_OK;
    unsigned char   sem_error;
    unsigned char   task_id;
#ifndef ENABLE_MUTEX_TRACE
    unsigned int    line    = 0;
    unsigned char   *file   = " ";
#endif //!ENABLE_MUTEX_TRACE

    if(NULL != MutexInfo)
    {
        task_id = OSGetTaskID();

        if(MutexInfo->task_id == task_id)
        {
            ++MutexInfo->locked_count;
            return_status = OK;

#ifdef ENABLE_MUTEX_TRACE
            push_mutex_lock_info(MutexInfo, line, file);
#endif //!ENABLE_MUTEX_TRACE
        }
        else
        {
#ifdef ENABLE_MUTEX_TRACE
            push_mutex_lock_info(MutexInfo, line, file);
#endif //!ENABLE_MUTEX_TRACE
            OSSemPend((OS_EVENT *)MutexInfo->os_event, 0, &sem_error);
            if(OK == sem_error)
            {
                MutexInfo->locked_count++;
                MutexInfo->task_id = task_id;
                return_status = OK;
            }
            else
            {
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "sem_error %d", sem_error));
            }
        }
    }
    else
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "received mutex is NULL - called from %d %s, task_id %d\n", line, file, task_id));
        return_status = NOT_OK;
    }
    return return_status;
}

#ifdef ENABLE_MUTEX_TRACE
unsigned int Mutex_Unlock_dbg(Mutex_t* MutexInfo, unsigned int line, unsigned char *file)
#else
unsigned int Mutex_Unlock(Mutex_t* MutexInfo)
#endif //ENABLE_MUTEX_TRACE
{
    unsigned int    return_status = NOT_OK;
    unsigned char   task_id;
#ifndef ENABLE_MUTEX_TRACE
    unsigned int    line    = 0;
    unsigned char   *file   = " ";
#endif //!ENABLE_MUTEX_TRACE

    if(NULL != MutexInfo)
    {
        task_id = OSGetTaskID();

        if(task_id == MutexInfo->task_id)
        {
            if(0 != MutexInfo->locked_count)
            {
                --MutexInfo->locked_count;

#ifdef ENABLE_MUTEX_TRACE
                pop_mutex_lock_info(MutexInfo, line, file);
#endif //ENABLE_MUTEX_TRACE

                if(0 == MutexInfo->locked_count)
                {
                    MutexInfo->task_id = INVALID_TASK;
                    OSSemPost((OS_EVENT *)MutexInfo->os_event);
                    return_status = OK;
                }
                else
                {
                    return_status = OK;
                }
            }
        }
    }
    else
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "received mutex is NULL - called from %d %s, task_id %d\n", line, file, task_id));
        return_status = NOT_OK;
    }
    return return_status;
}

unsigned int Mutex_Destroy(Mutex_t* MutexInfo)
{
    (void)MutexInfo;
    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "."));
    return OK;
}

void test_pcr_value(int demux_device)
{
    PCR         pcr_p;
    HDI_STATUS  status;

    status = HDIGetPcrXt(demux_device, &pcr_p);

    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "status %d, 0xX 0xX 0xX 0xX 0xX",
                                    status,
                                    pcr_p.pcr_value[0],
                                    pcr_p.pcr_value[1],
                                    pcr_p.pcr_value[2],
                                    pcr_p.pcr_value[3],
                                    pcr_p.pcr_value[4]));
}

void print_pcr_value()
{
    PCR pcr_p;

    if(global_demux_device != 0xABCD)
    {
        //HDIGetPcrXt(global_demux_device, &pcr_p);
    }
}

playback_info* playback_allocate_slot(void)
{
    unsigned int    loop            = 0;
    playback_info   *pst_playback   = NULL;

    for(loop = 0; loop < MAX_NSR_RECORDINGS; ++loop)
    {
        if(!ast_playback_info[loop].in_use)
        {
            pst_playback = &ast_playback_info[loop];
            pst_playback->in_use = TRUE;
            break;
        }
    }
    return pst_playback;
}

unsigned int playback_deallocate_slot(playback_info *pst_playback)
{
    pst_playback->in_use            = FALSE;
    pst_playback->playback_state    = 0x00;
    pst_playback->file_handle       = NULL;

    return OK;
}

record_info* record_retrieve_slot_by_value(XCONNECTION xconn)
{
    unsigned int    loop        = 0;
    record_info     *pst_record = NULL;

    for(loop = 0; loop < MAX_NSR_RECORDINGS; ++loop)
    {
        if(ast_record_info[loop].in_use && (ast_record_info[loop].xconn_no == xconn))
        {
            pst_record = &ast_record_info[loop];
            break;
        }
    }
    return pst_record;
}

record_info* record_allocate_slot(void)
{
    unsigned int    loop        = 0;
    record_info     *pst_record = NULL;

    for(loop = 0; loop < MAX_NSR_RECORDINGS; ++loop)
    {
        if(!ast_record_info[loop].in_use)
        {
            pst_record = &ast_record_info[loop];
            pst_record->in_use = TRUE;
            break;
        }
    }
    return pst_record;
}

unsigned int record_deallocate_slot(record_info *pst_record)
{
    pst_record->in_use          = FALSE;
    pst_record->record_state    = 0x00;
    pst_record->record_handle   = NULL;
    pst_record->file_handle     = NULL;
    pst_record->recpump_handle  = NULL;

    return OK;
}

int get_stats_from_previous_recording(const char *fname, const char *index, uint64_t *offset, unsigned *timestamp)
{
    BNAV_Player_Settings cfg;
    BNAV_Player_Handle bcmplayer;
    BNAV_Player_Position position;
    FILE *file;
    NEXUS_Error rc;
    uint64_t fsize, trunc;
    long firstIndex, lastIndex;

    /* read data file size. this will allow indexing to resume with correct offsets. */
    file = fopen(fname, "r");
    if (!file) return BERR_TRACE(-1);
    fseek(file, 0, SEEK_END);
    fsize = ftello(file);
    fclose(file);

    /* data file must be truncated to a satisfy both packet (188) and direct I/O page (4096) alignment.
       see NEXUS_Record_StartAppend() header for why this is necessary */
    trunc = fsize%(uint64_t)(188/4*4096);
    rc = truncate(fname, fsize-trunc);
    if (rc) return BERR_TRACE(-1);
    BDBG_WRN(("truncate %s %u -> %u", fname, (unsigned)fsize, (unsigned)(fsize-trunc)));
    *offset = fsize-trunc;
    BDBG_ASSERT((*offset)%188==0);
    BDBG_ASSERT((*offset)%4096==0);


    /* read last timestamp from the existing index. this will allow indexing to resume with continuously incrementing timestamps */
    file = fopen(index, "r");
    if (!file) return BERR_TRACE(-1);
    fseek(file, 0, SEEK_END);
    fsize = ftello(file);

    BNAV_Player_GetDefaultSettings(&cfg);
    cfg.videoPid = 1; /* don't care */
    cfg.filePointer = file;
    cfg.readCb = (BP_READ_CB)fread;
    cfg.tellCb = (BP_TELL_CB)ftell;
    cfg.seekCb = (BP_SEEK_CB)fseek;
    rc = BNAV_Player_Open(&bcmplayer, &cfg);
    if (rc) return BERR_TRACE(rc);

    /* read them back to learn navVersion for BNAV_GetEntrySize */
    BNAV_Player_GetSettings(bcmplayer, &cfg);

    /* index file may contain an entry that points to an offset that we just truncated */
    trunc = 0;
    rc = BNAV_Player_DefaultGetBounds(bcmplayer, file, &firstIndex, &lastIndex);
    if (rc) return BERR_TRACE(rc);
    while (1) {
        rc = BNAV_Player_GetPositionInformation(bcmplayer, lastIndex-(long)trunc, &position);
        if (rc) return BERR_TRACE(rc);
        *timestamp = position.timestamp;
        if ((uint64_t)position.offsetLo < *offset) { 
            break; 
        }
        else if (++trunc) {
            BDBG_WRN(("removing nav entry %ld with offset %lu", position.index, position.offsetLo));
        }
    }

    BNAV_Player_Close(bcmplayer);
    fclose(file);

    rc = truncate(index, fsize-trunc*BNAV_GetEntrySize(cfg.navVersion));
    if (rc) return BERR_TRACE(-1);

    return 0;
}

static BOOLEAN is_file_exists(unsigned char *file_name)
{
    FILE *file;
    if (file = fopen(file_name, "r")){
        fclose(file);
        return TRUE;
    }
    return FALSE;
}


HDI_STATUS HDISHIM_OpenRecordXt(XCONNECTION xconnection, SHIM_OPEN_PARAMS *params, TAG *tag_p)
{
    HDI_STATUS                      status              = OK;
    record_info                     *pst_record         = NULL;
    NEXUS_RecpumpOpenSettings       recpumpOpenSettings = {0};
    NEXUS_RecordPidChannelSettings  pidSettings         = {0};
    NEXUS_RecordSettings            recordSettings      = {0};

    do
    {
        if(NULL == tag_p)
        {
            status = PARAMETER_ERROR;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR - xcon %d", xconnection));
            break;
        }

        if(NULL == (pst_record = record_allocate_slot()))
        {
            status = NO_SPACE;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "record slot not available - xcon %d", xconnection));
            break;
        }
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "xcon %d, rec_type %d, path %s, open_mode %d, enc_type %d",
                                                                xconnection,
                                                                params->type,
                                                                params->open_params.rec_params.disk_path,
                                                                params->open_params.rec_params.open_mode,
                                                                params->open_params.rec_params.content_encryption_type));

        NEXUS_Recpump_GetDefaultOpenSettings(&recpumpOpenSettings);
        recpumpOpenSettings.data.bufferSize = RECPUMP_BUFFER_SIZE;
        recpumpOpenSettings.data.dataReadyThreshold = recpumpOpenSettings.data.bufferSize / 4;

        recpumpOpenSettings.index.bufferSize = 192512 * 6;
        recpumpOpenSettings.index.dataReadyThreshold = recpumpOpenSettings.index.bufferSize / 4;

        pst_record->open_mode       = params->open_params.rec_params.open_mode;
        pst_record->open_mode       = FILE_LINEAR_NEW;
        pst_record->record_state    = pst_record->record_state | RECORD_STATE_FILE_OPENED;
        pst_record->xconn_no        = xconnection;
        *tag_p                      = xconnection;

        //NEXUS_ANY_ID -- todo work for index
        if(NULL == (pst_record->recpump_handle = (void *)NEXUS_Recpump_Open(NEXUS_ANY_ID, &recpumpOpenSettings)))
        {
            status = NO_SPACE;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "unable to open recpump - xcon %d", xconnection));
            break;
        }

        if(NULL == (pst_record->record_handle = NEXUS_Record_Create()))
        {
            status = NO_SPACE;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "unable to open record - xcon %d", xconnection));
            break;
        }
        NEXUS_Record_GetSettings(pst_record->record_handle, &recordSettings);
        recordSettings.recpump = pst_record->recpump_handle;

        recordSettings.recpumpSettings.timestampType        = NEXUS_TransportTimestampType_eNone;
        recordSettings.recpumpSettings.outputTransportType  = NEXUS_TransportType_eTs;

        NEXUS_Record_SetSettings(pst_record->record_handle, &recordSettings);

        memset(pst_record->file_name, 0, sizeof(pst_record->file_name));
        memset(pst_record->index_name, 0, sizeof(pst_record->index_name));

        sprintf(pst_record->pmt_name, "%s/rec.pmt", params->open_params.rec_params.disk_path);
        sprintf(pst_record->file_name, "%s/rec.ts", params->open_params.rec_params.disk_path);
        sprintf(pst_record->index_name, "%s/rec.nav", params->open_params.rec_params.disk_path);

        if( is_file_exists(pst_record->file_name) \
            && is_file_exists(pst_record->index_name))
        {
            pst_record->open_mode = FILE_LINEAR_APPEND;
        }


        if(FILE_LINEAR_NEW == pst_record->open_mode)
        {
            status = SAM_MkDir(XDB_SAM_CLIENT_ID, params->open_params.rec_params.disk_path); 
            if(NULL == (pst_record->file_handle = NEXUS_FileRecord_OpenPosix(pst_record->file_name, pst_record->index_name)))
            {
                status = NO_SPACE;
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "unable to create file - xcon %d, %s", xconnection, pst_record->file_name));
                break;
            }
        }
        else if(FILE_LINEAR_APPEND == pst_record->open_mode)
        {
            get_stats_from_previous_recording(pst_record->file_name, pst_record->index_name, &pst_record->start_offset, &pst_record->time_stamp);
            pst_record->file_handle = NEXUS_FileRecord_AppendPosix(pst_record->file_name, pst_record->index_name);
#if 0
            //TODO - append to be reworked
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "append to be reworked - xcon %d", xconnection));

            if(NULL == (pst_record->file_handle = NEXUS_FileRecord_OpenPosix(pst_record->file_name, pst_record->index_name)))
            {
                status = NO_SPACE;
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "unable to create file - xcon %d, %s", xconnection, pst_record->file_name));
                break;
            }
#endif			
        }
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "xcon %d, rec_h 0x%X, file_h 0x%X, recpump_h 0x%X, rec_state %d, rec_mode %d, file %s",
                    pst_record->xconn_no,
                    pst_record->record_handle,
                    pst_record->file_handle,
                    pst_record->recpump_handle,
                    pst_record->record_state,
                    pst_record->open_mode,
                    pst_record->file_name));
    }while(0);

    if(OK != status)
    {
        if(pst_record)
        {
            if(pst_record->recpump_handle)
            {
                NEXUS_Recpump_Close(pst_record->recpump_handle);
            }

            if(pst_record->record_handle)
            {
                NEXUS_Record_Destroy(pst_record->record_handle);
            }

            if(pst_record->file_handle)
            {
                NEXUS_FileRecord_Close(pst_record->file_handle);
            }
            record_deallocate_slot(pst_record);
        }
    }
    return status;
}

HDI_STATUS HDIStartRecordXt(TAG tag)
{
    HDI_STATUS  status      = OK;
    record_info *pst_record = NULL;

    do
    {
        if(NULL == (pst_record = record_retrieve_slot_by_value((XCONNECTION)tag)))
        {
            status = NO_SPACE;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "record slot not available - xcon %d", (XCONNECTION)tag));
            break;
        }

        if(!(pst_record->record_state & RECORD_STATE_PID_CONFIGURED))
        {
            status = PARAMETER_ERROR;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pid is not configured - xcon %d", (XCONNECTION)tag));
            break;
        }
       if(pst_record->open_mode==FILE_LINEAR_APPEND)
        {
            NEXUS_RecordAppendSettings appendSettings;
            NEXUS_Record_GetDefaultAppendSettings(&appendSettings);
            appendSettings.startingOffset = pst_record->start_offset;
            appendSettings.timestamp = pst_record->time_stamp;
            if(OK != (status = NEXUS_Record_StartAppend(pst_record->record_handle, pst_record->file_handle, &appendSettings)))
            {
                status = NO_SPACE;
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "failed to start record - status %d", status));
                break;
            }
        }
        else
        {
            if(OK != (status = NEXUS_Record_Start(pst_record->record_handle, pst_record->file_handle)))
            {
                status = NO_SPACE;
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "failed to start record - status %d", status));
                break;
            }
        }

        pst_record->record_state = pst_record->record_state | RECORD_STATE_STARTED;

        if(pst_record->record_state & RECORD_STATE_STOPPED)
        {
            pst_record->record_state = pst_record->record_state & (~RECORD_STATE_STOPPED);
        }

    }while(0);

    return status;
}

HDI_STATUS HDIStopRecordXt(TAG tag)
{
    HDI_STATUS  status      = OK;
    record_info *pst_record = NULL;

    do
    {
        if(NULL == (pst_record = record_retrieve_slot_by_value((XCONNECTION)tag)))
        {
            status = NO_SPACE;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "record slot not available - xcon %d", (XCONNECTION)tag));
            break;
        }
        if(!(pst_record->record_state & RECORD_STATE_STARTED))
        {
            status = PARAMETER_ERROR;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "record not started - xcon %d", (XCONNECTION)tag));
            break;
        }

        //shd we do clear pids here or in dmx_unroute/stop record
        if(pst_record->record_handle)
        {
            NEXUS_Record_Stop(pst_record->record_handle);
        }
        pst_record->record_state = pst_record->record_state | RECORD_STATE_STOPPED;

    }while(0);

    return status;
}

HDI_STATUS HDICloseFileXt(TAG tag)
{
    HDI_STATUS      status          = OK;
    record_info     *pst_record     = NULL;
    playback_info   *pst_playback   = NULL;

    do
    {
        if(NULL != (pst_record = record_retrieve_slot_by_value((XCONNECTION)tag)))
        {
            if(pst_record->record_handle)
            {
                if(!(pst_record->record_state & RECORD_STATE_STOPPED))
                {
                    NEXUS_Record_Stop(pst_record->record_handle);
                }
            }

            if(pst_record->file_handle)
            {
                NEXUS_FileRecord_Close(pst_record->file_handle);
            }

            if(pst_record->recpump_handle)
            {
                //NEXUS_Recpump_Stop(pst_record->recpump_handle);
                NEXUS_Recpump_Close(pst_record->recpump_handle);
            }
            record_deallocate_slot(pst_record);

            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "closing record - xcon %d", (XCONNECTION)tag));
        }
        else if(NULL != (pst_playback = playback_retrieve_slot_by_value((XCONNECTION)tag)))
        {
            if(pst_playback->file_handle)
            {
                NEXUS_FilePlay_Close(pst_playback->file_handle);
                pst_playback->file_handle = NULL;
            }
            playback_deallocate_slot(pst_playback);

            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "closing playback - xcon %d", (XCONNECTION)tag));
        }
        else
        {
            status = NOT_OK;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "file type not available - xcon %d", (XCONNECTION)tag));
        }
    }while(0);

    return status;
}

HDI_STATUS HDISHIM_OpenPlayXt(XCONNECTION xconnection, SHIM_OPEN_PARAMS *params, TAG *tag_p)
{
    HDI_STATUS status = OK;

    status = HDIOpenPlayXt(xconnection, params->open_params.pfromHdd_params.disk_path, tag_p);
}

HDI_STATUS HDIOpenPlayXt(XCONNECTION xconnection, UBYTE *path_p, TAG *tag_p)
{
    HDI_STATUS                  status          = OK;
    playback_info               *pst_playback   = NULL;
    NEXUS_PlaypumpOpenSettings  playpumpOpenSettings;

    do
    {
        if(NULL == tag_p)
        {
            status = PARAMETER_ERROR;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR - xcon %d", xconnection));
            break;
        }

        if(NULL == (pst_playback = playback_allocate_slot()))
        {
            status = NO_SPACE;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "record slot not available - xcon %d", xconnection));
            break;
        }
        DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "xcon %d, path %s", xconnection, path_p));

        memset(pst_playback->file_name, 0, sizeof(pst_playback->file_name));
        memset(pst_playback->index_name, 0, sizeof(pst_playback->index_name));

        sprintf(pst_playback->pmt_name, "%s/rec.pmt", path_p);
        sprintf(pst_playback->file_name, "%s/rec.ts", path_p);
        sprintf(pst_playback->index_name, "%s/rec.nav", path_p);


        pst_playback->playback_state    = pst_playback->playback_state | PLAYBACK_STATE_FILE_OPENED;
        pst_playback->xconn_no          = xconnection;
        *tag_p                          = xconnection;

        if(NULL == (pst_playback->file_handle = NEXUS_FilePlay_OpenPosix(pst_playback->file_name, pst_playback->index_name)))
        {
            status = NO_SPACE;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "failed to open xcon %d, file %s", xconnection, pst_playback->file_name));
            break;
        }

        {
            static unsigned char pmt_buf[1024];
            FILE *fp_pmt = NULL;
            unsigned int len_2_read = 0,
            len_read = 0;

            if(NULL == (fp_pmt = fopen(pst_playback->pmt_name, "rb")))
            {
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "unable to open file in read mode - xcon %d", (XCONNECTION)xconnection));
                return NOT_OK;
            }
            fseek(fp_pmt, 0, SEEK_END);
            len_2_read = ftell(fp_pmt);
            fseek(fp_pmt, 0, SEEK_SET);
            len_read = fread(pmt_buf, 1, len_2_read, fp_pmt);

            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "xcon %d, len_2_read %d, len_read %d", (XCONNECTION)xconnection, len_2_read, len_read));
            fclose(fp_pmt);
            COREPmtTransferXt(xconnection, len_2_read, pmt_buf);

        }
    }while(0);

    if(OK != status)
    {
        if(pst_playback)
        {
            if(pst_playback->file_handle)
            {
                NEXUS_FilePlay_Close(pst_playback->file_handle);
            }
            playback_deallocate_slot(pst_playback);
        }
    }
    return status;
}

HDI_STATUS HDIStartPlayXt(TAG tag)
{
    NEXUS_Error                 n_error                 = 0;
    HDI_STATUS                  status                  = OK;
    media_pipe                  *pDemux                 = NULL;
    xconn_info                  *pst_xconn              = NULL;
    playback_info               *pst_playback           = NULL;
    NEXUS_PlaybackSettings      playbackSettings;
    NEXUS_PlaybackStartSettings playbackStartSettings;

    do
    {
        if(NULL == (pst_xconn = xconn_find_slot_info(tag)))
        {
            status = NO_SPACE;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "xconn slot not available - xcon %d", (XCONNECTION)tag));
            break;
        }

        if((NULL == (pDemux = media_pipe_get_info(pst_xconn->dmx_no))) || (!pDemux->is_configured))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux device not available %d", pst_xconn->dmx_no));
            status = HARDWARE_RESTRICTION;
            break;
        }

        if(NULL == (pst_playback = playback_retrieve_slot_by_value((XCONNECTION)tag)))
        {
            status = NO_SPACE;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "playback slot not available - xcon %d", (XCONNECTION)tag));
            break;
        }

        if(!(pst_playback->playback_state & PLAYBACK_STATE_PID_CONFIGURED))
        {
            status = PARAMETER_ERROR;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pid is not configured - xcon %d", (XCONNECTION)tag));
            break;
        }
        NEXUS_Playback_GetDefaultStartSettings(&playbackStartSettings);
        if(OK != (n_error = NEXUS_Playback_Start(pDemux->playback_handle,
                                                    pst_playback->file_handle,
                                                    NULL/*&playbackStartSettings*/)))
        {
            status = NO_SPACE;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "failed to start playback - n_error %d", n_error));
            break;
        }
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "status %d, pb_h 0x%X, f_h 0x%X",
                                                        status,
                                                        pDemux->playback_handle,
                                                        pst_playback->file_handle));

        pst_playback->playback_state = pst_playback->playback_state | PLAYBACK_STATE_STARTED;
        {
            NEXUS_PlaybackStatus    pStatus;
            unsigned int            position = 0;

            n_error = NEXUS_Playback_GetStatus(pDemux->playback_handle, &pStatus);

            printf("%d demux.c>>n_error %d: pos %d, frst %d, lst %d, rdpos %d\n",
                __LINE__,
                n_error,
                pStatus.position,
                pStatus.first,
                pStatus.last,
                pStatus.readPosition);

            switch(pst_playback->offset_type)
            {
                case FILE_START:
                    position = pStatus.first + pst_playback->offset;
                break;

                case FILE_CURRENT:
                    position = pStatus.position + pst_playback->offset;
                break;

                case FILE_END:
                    position = pStatus.last - pst_playback->offset;
                break;
            }

            if(OK != (n_error = NEXUS_Playback_Seek(pDemux->playback_handle, position)))
            {
                status = PARAMETER_ERROR;
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "playback seek failed - n_error %d", n_error));
                break;
            }

            if(OK != (status = NEXUS_Playback_Play(pDemux->playback_handle)))
            {
                status = PARAMETER_ERROR;
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "playback play failed - n_error %d", n_error));
                break;
            }
        }

    }while(0);

    return status;
}

HDI_STATUS HDIStopPlayXt(TAG tag)
{
    HDI_STATUS      status          = OK;
    playback_info   *pst_playback   = NULL;
    media_pipe      *pDemux         = NULL;
    xconn_info      *pst_xconn      = NULL;

    do
    {
        if(NULL == (pst_playback = playback_retrieve_slot_by_value((XCONNECTION)tag)))
        {
            status = NO_SPACE;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "record slot not available - xcon %d", (XCONNECTION)tag));
            break;
        }

        if(NULL == (pst_xconn = xconn_find_slot_info(tag)))
        {
            status = NO_SPACE;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "xconn slot not available - xcon %d", (XCONNECTION)tag));
            break;
        }

        if((NULL == (pDemux = media_pipe_get_info(pst_xconn->dmx_no))) || (!pDemux->is_configured))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux device not available %d", pst_xconn->dmx_no));
            status = HARDWARE_RESTRICTION;
            break;
        }

        if(!(pst_playback->playback_state & PLAYBACK_STATE_STARTED))
        {
            status = PARAMETER_ERROR;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "playback not started - xcon %d", (XCONNECTION)tag));
            break;
        }

        if(pDemux->playback_handle)
        {
            NEXUS_Playback_Stop(pDemux->playback_handle);
        }
        pst_playback->playback_state = pst_playback->playback_state | PLAYBACK_STATE_STOPPED;

    }while(0);

    return status;
}

HDI_STATUS HDISetPlaySpeedXt(TAG tag, LONG speed)
{
    HDI_STATUS                      status          = OK;
    playback_info                   *pst_playback   = NULL;
    xconn_info                      *pst_xconn      = NULL;
    media_pipe                      *pDemux         = NULL;
    NEXUS_Error                     n_error         = 0;
    NEXUS_PlaybackTrickModeSettings st_trickmodesettings;

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "xcon %d, speed %d", (XCONNECTION)tag, speed));

    do
    {
        if(NULL == (pst_playback = playback_retrieve_slot_by_value((XCONNECTION)tag)))
        {
            status = NO_SPACE;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "record slot not available - xcon %d", (XCONNECTION)tag));
            break;
        }

        if(NULL == (pst_xconn = xconn_find_slot_info(tag)))
        {
            status = NO_SPACE;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "xconn slot not available - xcon %d", (XCONNECTION)tag));
            break;
        }

        if((NULL == (pDemux = media_pipe_get_info(pst_xconn->dmx_no))) || (!pDemux->is_configured))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux device not available %d", pst_xconn->dmx_no));
            status = HARDWARE_RESTRICTION;
            break;
        }

#if 0 //revisit - TODO
        if(!(pst_playback->playback_state & PLAYBACK_STATE_PID_CONFIGURED) ||
            !(pst_playback->playback_state & PLAYBACK_STATE_STARTED))
        {
            status = PARAMETER_ERROR;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "playback pid not configured - xcon %d", (XCONNECTION)tag));
            break;
        }
#endif /* NEVER */

        NEXUS_Playback_GetDefaultTrickModeSettings(&st_trickmodesettings);
        st_trickmodesettings.rate = speed;

        if(OK != (n_error = NEXUS_Playback_TrickMode(pDemux->playback_handle, &st_trickmodesettings)))
        {
            status = PARAMETER_ERROR;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "playback trick mode failed - xcon %d", (XCONNECTION)tag));
            break;
        }
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "xcon %d, speed %d", (XCONNECTION)tag, speed));

    }while(0);

    return status;
}

HDI_STATUS HDIGetPlayPositionXt(TAG tag, ULONG *offset_p)
{
    HDI_STATUS              status          = OK;
    playback_info           *pst_playback   = NULL;
    xconn_info              *pst_xconn      = NULL;
    media_pipe              *pDemux         = NULL;
    NEXUS_Error             n_error         = 0;
    NEXUS_PlaybackStatus    pStatus;

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "xcon %d", (XCONNECTION)tag));

    do
    {
        if(NULL == (pst_playback = playback_retrieve_slot_by_value((XCONNECTION)tag)))
        {
            status = NO_SPACE;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "record slot not available - xcon %d", (XCONNECTION)tag));
            break;
        }

        if(NULL == (pst_xconn = xconn_find_slot_info(tag)))
        {
            status = NO_SPACE;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "xconn slot not available - xcon %d", (XCONNECTION)tag));
            break;
        }

        if((NULL == (pDemux = media_pipe_get_info(pst_xconn->dmx_no))) || (!pDemux->is_configured))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux device not available %d", pst_xconn->dmx_no));
            status = HARDWARE_RESTRICTION;
            break;
        }

#if 0 // revisit TODO
        if(!(pst_playback->playback_state & PLAYBACK_STATE_PID_CONFIGURED) ||
            !(pst_playback->playback_state & PLAYBACK_STATE_STARTED))
        {
            status = PARAMETER_ERROR;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "playback pid not configured - xcon %d", (XCONNECTION)tag));
            break;
        }
#endif /* NEVER */

        if(OK != (n_error = NEXUS_Playback_GetStatus(pDemux->playback_handle, &pStatus)))
        {
            status = PARAMETER_ERROR;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "playback get status failed - xcon %d", (XCONNECTION)tag));
            break;
        }
        *offset_p = pStatus.position;
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "xcon %d, *offset_p %d", (XCONNECTION)tag, *offset_p));

    }while(0);

    return status;
}

HDI_STATUS HDISHIM_GetPlayPosition(TAG tag, OFFSET_TYPE offset_type, LONG *offset_p)
{
    HDI_STATUS                      status          = OK;
    playback_info                   *pst_playback   = NULL;
    xconn_info                      *pst_xconn      = NULL;
    media_pipe                      *pDemux         = NULL;
    NEXUS_Error                     n_error         = 0;
    NEXUS_PlaybackStatus            pStatus;

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "xcon %d", (XCONNECTION)tag));

    do
    {
        if(NULL == (pst_playback = playback_retrieve_slot_by_value((XCONNECTION)tag)))
        {
            status = NO_SPACE;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "record slot not available - xcon %d", (XCONNECTION)tag));
            break;
        }

        if(NULL == (pst_xconn = xconn_find_slot_info(tag)))
        {
            status = NO_SPACE;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "xconn slot not available - xcon %d", (XCONNECTION)tag));
            break;
        }

        if((NULL == (pDemux = media_pipe_get_info(pst_xconn->dmx_no))) || (!pDemux->is_configured))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux device not available %d", pst_xconn->dmx_no));
            status = HARDWARE_RESTRICTION;
            break;
        }

        if(!(pst_playback->playback_state & PLAYBACK_STATE_PID_CONFIGURED) ||
            !(pst_playback->playback_state & PLAYBACK_STATE_STARTED))
        {
            status = PARAMETER_ERROR;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "playback pid not configured - xcon %d", (XCONNECTION)tag));
            break;
        }

        if(OK != (n_error = NEXUS_Playback_GetStatus(pDemux->playback_handle, &pStatus)))
        {
            status = PARAMETER_ERROR;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "playback get status failed - xcon %d", (XCONNECTION)tag));
            break;
        }

        switch(offset_type)
        {
            case FILE_START:
                *offset_p = pStatus.position;
            break;

            case FILE_CURRENT:
                status = PARAMETER_ERROR;
             break;

            case FILE_END:
                *offset_p = pStatus.last - pStatus.position;
            break;
        }
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "xcon %d, *offset_p %d", (XCONNECTION)tag, *offset_p));

    }while(0);

    return status;
}

HDI_STATUS HDISetPlayPositionXt(TAG tag, OFFSET_TYPE offset_type, LONG offset)
{
    HDI_STATUS                      status          = OK;
    playback_info                   *pst_playback   = NULL;
    xconn_info                      *pst_xconn      = NULL;
    media_pipe                      *pDemux         = NULL;
    NEXUS_Error                     n_error         = 0;
    NEXUS_PlaybackStatus            pStatus;
    const NEXUS_PlaybackSettings    settings;
    NEXUS_PlaybackPosition          position;

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "xcon %d", (XCONNECTION)tag));

    do
    {
        if(NULL == (pst_playback = playback_retrieve_slot_by_value((XCONNECTION)tag)))
        {
            status = NO_SPACE;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "record slot not available - xcon %d", (XCONNECTION)tag));
            break;
        }

        if(NULL == (pst_xconn = xconn_find_slot_info(tag)))
        {
            status = NO_SPACE;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "xconn slot not available - xcon %d", (XCONNECTION)tag));
            break;
        }

        if((NULL == (pDemux = media_pipe_get_info(pst_xconn->dmx_no))) || (!pDemux->is_configured))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux device not available %d", pst_xconn->dmx_no));
            status = HARDWARE_RESTRICTION;
            break;
        }

        if(!(pst_playback->playback_state & PLAYBACK_STATE_PID_CONFIGURED) ||
            !(pst_playback->playback_state & PLAYBACK_STATE_STARTED))
        {
            pst_playback->offset        = offset;
            pst_playback->offset_type   = offset_type;

            status = OK;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "playback pid not configured, hence do this on playback - xcon %d", (XCONNECTION)tag));
            break;
        }

        if(OK != (n_error = NEXUS_Playback_GetStatus(pDemux->playback_handle, &pStatus)))
        {
            status = PARAMETER_ERROR;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "playback get status failed - xcon %d", (XCONNECTION)tag));
            break;
        }

        switch(offset_type)
        {
            case FILE_START:
                position = pStatus.first + offset;
            break;

            case FILE_CURRENT:
                position = pStatus.position + offset;
            break;

            case FILE_END:
                position = pStatus.last - offset;
            break;
        }

        if(OK != (n_error = NEXUS_Playback_Seek(pDemux->playback_handle, position)))
        {
            status = PARAMETER_ERROR;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "playback get status failed - xcon %d", (XCONNECTION)tag));
            break;
        }

        if(OK != (n_error = NEXUS_Playback_Play(pDemux->playback_handle)))
        {
            status = PARAMETER_ERROR;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "playback get status failed - xcon %d", (XCONNECTION)tag));
            break;
        }

        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "xcon %d, new_offset %d", (XCONNECTION)tag, position));

    }while(0);

    return status;
}

HDI_STATUS HDIGetFileDurationXt(TAG tag, ULONG *duration_p)
{
    HDI_STATUS              status          = OK;
    playback_info           *pst_playback   = NULL;
    xconn_info              *pst_xconn      = NULL;
    media_pipe              *pDemux         = NULL;
    NEXUS_Error             n_error         = 0;
    NEXUS_PlaybackStatus    pStatus;
	record_info				*pst_record		= NULL;
	BOOLEAN					is_recording;
	NEXUS_RecordStatus 		recStatus;
    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "xcon %d", (XCONNECTION)tag));

    do
    {
    	if(NULL != (pst_record = record_retrieve_slot_by_value((XCONNECTION)tag)))
    	{
    		is_recording = TRUE;
			
			if(OK != (n_error = NEXUS_Record_GetStatus(pst_record->record_handle, &recStatus)))
	        {
	            status = PARAMETER_ERROR;
	            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "recording get status failed - xcon %d", (XCONNECTION)tag));
	            break;
	        }
			*duration_p = recStatus.lastTimestamp;
    	}
		else if(NULL != (pst_playback = playback_retrieve_slot_by_value((XCONNECTION)tag)))
		{
	        if(NULL == (pst_xconn = xconn_find_slot_info(tag)))
	        {
	            status = NO_SPACE;
	            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "xconn slot not available - xcon %d", (XCONNECTION)tag));
	            break;
	        }

	        if((NULL == (pDemux = media_pipe_get_info(pst_xconn->dmx_no))) || (!pDemux->is_configured))
	        {
	            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux device not available %d", pst_xconn->dmx_no));
	            status = HARDWARE_RESTRICTION;
	            break;
	        }

	        if(!(pst_playback->playback_state & PLAYBACK_STATE_PID_CONFIGURED) ||
	            !(pst_playback->playback_state & PLAYBACK_STATE_STARTED))
	        {
	            status = PARAMETER_ERROR;
	            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "playback pid not configured - xcon %d", (XCONNECTION)tag));
	            break;
	        }

	        if(OK != (n_error = NEXUS_Playback_GetStatus(pDemux->playback_handle, &pStatus)))
	        {
	            status = PARAMETER_ERROR;
	            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "playback get status failed - xcon %d", (XCONNECTION)tag));
	            break;
	        }
	        *duration_p = pStatus.last - pStatus.first;

	        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "xcon %d, duration_p %d", (XCONNECTION)tag, *duration_p));
		}
		else
		{
			status = NO_SPACE;
			DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "record or slot not available - xcon %d", (XCONNECTION)tag));
			break;
		}
    }while(0);

    return status;
}

HDI_STATUS HDISHIMGetDurationXt(TAG tag)
{
    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "not required FEATURE_NOT_SUPPORTED - xcon %d", (XCONNECTION)tag));
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISavePmtDataXt(XCONNECTION xconnection, USHORT data_length, UBYTE *pmt_data)
{
    HDI_STATUS status = OK;
    unsigned char pmt_file[MAX_FILE_NAME_SIZE] = {0};
    record_info *pst_record = NULL;
    FILE *fp_pmt = NULL;
    unsigned int written_len = 0;

    DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "xconnection - xcon %d", xconnection));

    do
    {
        if(NULL == (pst_record = record_retrieve_slot_by_value((XCONNECTION)xconnection)))
        {
            status = NO_SPACE;
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "record slot not available - xcon %d", (XCONNECTION)xconnection));
            break;
        }

        if(NULL == (fp_pmt = fopen(pst_record->pmt_name, "wb")))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "unable to open file in write mode - xcon %d filename:%s", (XCONNECTION)xconnection, pst_record->pmt_name));
            return NOT_OK;
        }
        written_len = fwrite((void *)pmt_data, 1, data_length, fp_pmt);

        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "xcon %d, data_length %d, written_len %d",
            (XCONNECTION)xconnection,
            data_length,
            written_len));
        fclose(fp_pmt);
    }while(0);

    return status;
}

void *alloc_memory_(uint32_t size)
{
    void *ptr = NULL;

    ptr = shim_memory_alloc(size);

    return ptr;
}

void free_memory_(void *ptr)
{
    shim_memory_free(ptr);
}

