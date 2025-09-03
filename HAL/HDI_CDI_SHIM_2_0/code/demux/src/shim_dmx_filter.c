/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_dmx_tpid.c
*  Author              :  Babu Shanmugam
*  Originated          :  01/09/2008
*
*  Description         :  Demux code
*
*  CQs fixed
*  ULive00614390       :  Clone of [485209] - Reboot seen on 4 STBs 
*                         for overnight steadby state test
*******************************************************************************/
/* 
CQ ULive00643538 - Out of boud access in section filter fd's while polling 
ULive00677406 => CDI Proxy support for notifying a client when other client  performs an interested ioctl operation v1.28
CQ=>ULive00665799:Feature Diversity in PES -v1.29
CQ=>ULive00681722: The TV teletext is not displayed properly. It contains junk data.v1.31
ULive00691076 - Clock primed event handling based on the configuration v1.36 
CQ=>ULive00692978 - Demux code error handling v1.37
CQ=>ULive00775296 - VBI Teletext page becomes blank on some particular channels like TV1000 ...v1.53
CQ=>ULive00760544 - Modifications needed to support STBS platform - v1.59
CQ=>ULive00795519 - DVB subtitles are not displayed sometimes in service which has teletext data also - v1.68
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.73
CQ=>ULive00868874 - CLONE of 796218: Clone of 796196: [LIVE]- Delay in display of EBU subtitles are observed during Live viewing -v1.78
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive00882638=>Box crashes on continuous channel zap. v1.87
CQ=>ULive01103343 - - Klocworks Warnings to be removed v2.23
CQ=>ULive01132069  - Invalid error print in vbi data handling v2.41
CQ=>ULive01127736-provide closed caption data to CORE and insert the CC data on VBI v2.50
CQ=>ULive01148252 - SHIM2.0 changes to support boxes with only HD ports and NO analog ports - v2.53
CQ=>ULive01277972 - Box will show blank AV with no key response after comming out of standby, When box booted with SCART. v2.93
CQ=>ULive01268528 - Changes required in SHIM2.0 for supporting Demux Sharing capability - v2.99_CI_227
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284
CQ=>ULive01486621 - SHIM_2.0 changes to support Ntuners CI_347 
*/

#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdbool.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include <pthread.h>
#include <poll.h>
#include <errno.h>
#include <sys/select.h>
#include <stdarg.h>
#include <sys/mman.h>

#include "xtvtypes_new_xi64.h"
#include "type.h"
#include "hditype.h"
#include "hdidemux.h"
#include "hdisectn.h"
#include "ucos.h"
#include "hdicore.h" /* driver sync sem */
#include "common.h"
#include "demuxcommon.h"
#include "demuxcontrol.h"
#include "demuxelementaryfilter.h"
#include "demuxsectionfilter.h"
#include "demuxclockfilter.h"
#include "demuxtpidfilter.h"
#include "demuxremux.h"
#include "vbi.h"
#include "drvinit.h"

#include "shim_debug.h"
#include "shim_dmx_common.h"
#include "shim_dmx_priv.h"
#include "hdishim_common.h"

/******************/
/*  LOCAL MACROS  */
/******************/
#define MAX_FIELD_COUNT_PER_FRAME       (2)

/* The length of data to be read from section filter FIFO*/
#define SHIM_SECT_FIFO_DATA_LEN             (4)

/* Default PES FDS */
#define PES_READ_FIFO_INDEX                       0
#define TTML_PES_READ_FIFO_INDEX            1
/* Whenever new default pes fds added, DEFAULT_PES_FDS also to be increased */
#define DEFAULT_PES_FDS                               2

/**********************/
/*  EXTERN VARIABLES  */
/**********************/

extern OS_EVENT *driver_sync_sem;

#ifdef SHIM_TELETEXT_INSERTION_ON_VBI
extern OS_EVENT *vbiSem;
ULONG    field_count=0;
BOOLEAN  skip_even=TRUE;
unsigned int    current_request=0, out_standing_insert_requests=0;
BOOLEAN         processPesPacketBlock=FALSE;
UBYTE           ttxt_buffer[DMX_TELETEXT_BUFFER_SIZE*16*2];
VbiFrameData    VbiFrames[MAX_FRAMES];
VbiLineData     VbiLines[MAX_FRAMES][MAX_NO_VBI_LINES];
char            linedata[MAX_FRAMES*MAX_NO_VBI_LINES][MAX_BYTES_IN_LINE];
extern BOOLEAN  vbiTaskBlock;
extern int      VbiReadFifoFd;
extern int      VbiDataWriteFifoFd;
#endif
UBYTE      es_buffer[DMX_SUBTITLE_BUFFER_SIZE*16*2];

/**********************/
/*  GLOBAL VARIABLES  */
/**********************/

static int SectionWriteFifoFd = -1, SectionReadFifoFd = -1;
static int PesWriteFifoFd     = -1, PesReadFifoFd     = -1;
static int TtmlPesWriteFifoFd     = -1, TtmlPesReadFifoFd     = -1;
extern OS_EVENT *ttmlSem;

static SHIM_DMX_SECTION_FILTER_POLL_INFO sf_poll_info = {NULL,NULL,NULL,0,0};

/*************************/
/*  FUNCTION PROTOTYPES  */
/*************************/

void        shim_dmx_write_section_fifo(void);
void        shim_dmx_write_pes_fifo(void);
void        PesDataTask(void *data);
void        SectionTask(void *data);
void 	OpenTtmlDevice(int *fd);
int32_t ReadTTMLPesDatafromFifo(int fd, SHIM_DMX_ESFILTER_MW_INFO *ttml_mw_info);
	
#if defined SHIM_TELETEXT_INSERTION_ON_VBI
HDI_STATUS  initializeFrameBuffers(void);
void        GetPTS( UBYTE *pts_in_ptr, UBYTE *pts_out_ptr);
HDI_STATUS  bufferVBIlineData(VbiLineData vbiLine,
                              int         dataLength, 
                              int         frame_number,
                              int         lineNumber);
#endif

extern HDI_STATUS dmx_es_filter_get_consumers_run_status(SHIM_DMX_ESFILTER *filter, SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS *pcons_run_status);
extern bool SHIM_IsClockSyncPrimed(DEVICE_NO clkSyncDevice);
extern DEMUX_GROUP_CAPABILITIES  *demux_group_caps;

    /* BEGIN_IRIS_DATA_SEC_NEGATIVE_FILTER */
    /* PURPOSE: To support splice sw negative filter  */
#if defined (SHIM_CONFIG_SOFTWARE_FILTER_SUPPORT) || defined(IRIS_DATA_SEC_NEGATIVE_FILTER)
BOOLEAN shim_dmx_do_software_negative_filtering(SHIM_DMX_SECTION_FILTER *psection_filter,
                                                    UBYTE *section_Data,
                                                    UBYTE mode_Offset,
                                                    USHORT section_length);
void shim_dmx_check_for_software_negative_filter(DemuxSectionfilter *demux_section_filter,
                                                    SHIM_DMX_SECTION_FILTER *psection_filter,
                                                    SECTION_FILTER_PARAMS *filter_params_p);
#endif /*SHIM_CONFIG_SOFTWARE_FILTER_SUPPORT || IRIS_DATA_SEC_NEGATIVE_FILTER */
    /* END_IRIS_DATA_SEC_NEGATIVE_FILTER */

/**************************/
/*  FUNCTION DEFINITIONS  */
/**************************/

static int  OpenFifo( char *filename,int *read_fd, int *write_fd)
{
    int rv=-1;
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_NTRY, "Entering OpenFifo function");
   
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_MSG, "filename = %s", filename);
    rv = mkfifo((char *)filename, S_IRWXU);
    *read_fd    = open((char*)filename, O_NONBLOCK|O_RDONLY);
    *write_fd   = open((char*)filename, O_WRONLY);
    unlink((char*)filename);
    
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_XIT, "Status  :%d",rv);
    return (rv);
}

void shim_dmx_write_section_fifo(void){
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_NTRY, "Entering shim_dmx_write_section_fifo function");

    write(SectionWriteFifoFd, "a", 1);
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_XIT, "Returning from shim_dmx_write_section_fifo function");

    return;
}

static void PollSectionFilter(void)
{
    int                     read_bytes=0,rv=-1,i=0;
    int                     no_filters = 0;
    nfds_t                  nfds = 0;
    UBYTE                   temp_buffer[SHIM_SECT_FIFO_DATA_LEN], err;
    int                     events = 0, uLoop = 0;
    SHIM_DMX_SECTION_FILTER *curr_filter = NULL;
    unsigned char error;
    int vLoop;
    int _no_filters;
#ifdef CRC_CHECK_REQUIRED
    HDI_PL_SECTION_CORRUPTED_XT section_corrupted_pl;
#endif

    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_NTRY, "");
    
    sf_poll_info.fds[0].fd       = SectionReadFifoFd;
    sf_poll_info.fds[0].events   = POLLIN |POLLNVAL;
    sf_poll_info.fds[0].revents  = 0;
    nfds=1;

    while(uLoop < MAX_NUM_DEMUX_GROUPS)
    {
        vLoop = 0;
        while(vLoop < shim_vdmx[uLoop].caps.numTransportStreamsMax)
        {
            if(shim_vdmx[uLoop].ts_channel[vLoop].isRouted)
            {
                _no_filters = 0;
                OSSemPend(shim_vdmx[uLoop].ts_channel[vLoop].sect_sem, 0, &err);
                if(dmx_tpid_get_section_params(uLoop, vLoop, &sf_poll_info.list[nfds - 1], &no_filters) != SHIM_DMX_OK)
                {
                    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "unalbe to get section params");
                }
                if(no_filters <= 0)
                {
                   DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_MSG, "Looks like there are no section filters allocated");
                   //break;
                }
                else
                {
                    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_MSG, "no_filters = %d for %d tschannel, %d dmx_grp", 
                                    no_filters, vLoop, uLoop);

                    sf_poll_info.list_size = no_filters;

                    while(_no_filters < no_filters)
                    {
                       sf_poll_info.fds[nfds].fd        = sf_poll_info.list[nfds - 1]->fd;
                       sf_poll_info.fds[nfds].events    = POLLIN;//arun: add pollpri also
                       sf_poll_info.fds[nfds].revents   = 0;
                       sf_poll_info.req_ids[nfds - 1]   = sf_poll_info.list[nfds - 1]->event_qualifier; /* req_id is local copy of event_qualifier */
                       DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_MSG, "added FD %d\n",sf_poll_info.fds[nfds].fd);
                        nfds++;
                        _no_filters++;
                   }
                }
                OSSemPost(shim_vdmx[uLoop].ts_channel[vLoop].sect_sem);
            }
            vLoop++;
        }
        uLoop++;
    }

    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_LOW_MSG, "nfds = %d", nfds);
    if((rv = DMX_POLL(sf_poll_info.fds, nfds, -1)) == -1)
    {
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "PollSectionFilter - poll failed");
    }
    else
    {
        if(sf_poll_info.fds[0].revents & POLLIN  )
        {
            read_bytes=read(sf_poll_info.fds[0].fd, temp_buffer,SHIM_SECT_FIFO_DATA_LEN);
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_LOW_MSG, "Poll awoken for fifo: %d ",read_bytes);
            rv--;
        }
        else
        {
            /*Assuming Task Preemption will not happen*/
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_LOW_MSG, "Poll awoken for section's fd");
            for(i=1;i<nfds;++i)
            {
                curr_filter = sf_poll_info.list[i-1];
                if(curr_filter !=NULL)
                {
                    if ((rv>0) && (sf_poll_info.fds[i].revents & POLLIN))
                    {
                        rv--;
                        SHIM_DMX_SECT_FILTER_SEMPEND(curr_filter,error);
                        if (error != OS_NO_ERR) 
                        {
                            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,SHIM_LOG_FATAL, "Failed to acquire section filter sem error :0x%x",error);
                            continue;
                        } 

                        /*  Once after getting POLLIN event for a particular section filter, CPU descheduling is happening in SectionTask before it 
                            reads the corresponding section data. At that point of time if channel change is requested, DatabaseManagerTask got CPU 
                            to stop and close the section filter.Then it allocates the same section filter with same fd as earlier and starts it.Now
                            SectionTask got CPU and try to read the section data for the earlier POLLIN event which becomes obsolete already.As a result
                            it is caught in blocking call inside driver by waiting for data which is not at all available. So in addition to fd condition
                            check, event qualifier check is also added to avoid reading for old request's POLLIN event. */

                        if((curr_filter) && \
                            (curr_filter->state == SHIM_DMX_FILTER_RUNNING) && \
                            (curr_filter->event_qualifier == sf_poll_info.req_ids[i-1]) && \
                            (curr_filter->fd == sf_poll_info.fds[i].fd))
                        {

                            /* Driver should notify after complete section is received.
                             * Reading for MINIMUM Section Length of 6 bytes
                             */
                             
                            read_bytes=read(sf_poll_info.fds[i].fd, &curr_filter->section_buffer[curr_filter->section_offset],SHIM_MINIMUM_SECTION_LENGTH - curr_filter->section_offset);
                            /* Parsing Section data only after receiving Section Header of min length 3 bytes */
                            if((read_bytes >= SHIM_MIN_SECTION_HEADER_LENGTH)
#if defined SHIM_SECTION_FILTER_DEBUG
                            && ( read_bytes <= SHIM_MINIMUM_SECTION_LENGTH) /* Data read should not be more than requetsed */
#endif
                            )
                            {
                                curr_filter->section_offset += read_bytes; 
                                HandleValidSection(curr_filter);
                            }
                            else if((read_bytes>0) && ((read_bytes+ curr_filter->section_offset) >= SHIM_MIN_SECTION_HEADER_LENGTH) 
#if defined SHIM_SECTION_FILTER_DEBUG
                               &&  ( read_bytes <= SHIM_MINIMUM_SECTION_LENGTH-curr_filter->section_offset) /* Data read should not be more than requetsed */
#endif
                            )
                            {
                            /* Parsing Section data only after receiving cumulative Section Header of min length 3 bytes 
                                                   * i.e. Section data is received in parts and this is not expected.
                                                   */
                                curr_filter->section_offset += read_bytes;
                                HandleValidSection(curr_filter);
                            }
                            else if (read_bytes > 0 && read_bytes < SHIM_MIN_SECTION_HEADER_LENGTH)
                            {
                              /*only part of the Section data is received and this is not expected
                               *  Awaiting to receive the min section header length to parse the section. 
                               */
                                DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_WARN,"Not expected ..... Still parsing the section data, read bytes : %d instead of %d\n",read_bytes,SHIM_MINIMUM_SECTION_LENGTH-curr_filter->section_offset);
                                curr_filter->section_offset += read_bytes;
                            }
                            else
                            {
                                   /* read failure.  returned 0, -1 
                                     *  or greater than requested when SHIM_SECTION_FILTER_DEBUG is enabled
                                                             */ 
                                DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR,"Unexpected Read failure, bytes read :%d error no : %d\n",read_bytes,errno);
                            }
                        }
                        else
                        {
                            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR,"Deferred Read as POLLIN event on fd is not valid anymore\n");
                        }
                        SHIM_DMX_SECT_FILTER_SEMPOST(curr_filter);
                    }
                
                    if(sf_poll_info.fds[i].revents & POLLPRI)
                    {
                        int ret = 0;
                        SHIM_DMX_SECT_FILTER_SEMPEND(curr_filter,error);
                        if (error != OS_NO_ERR) 
                        {
                            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,SHIM_LOG_FATAL, "Failed to acquire section filter sem error :0x%x",error);
                            continue;
                        } 
                        if ((curr_filter->event_qualifier == sf_poll_info.req_ids[i-1]) && \
                            (curr_filter->fd == sf_poll_info.fds[i].fd))
                        {
                            ret = DEMUX_SF_IOCTL(curr_filter->fd,DEMUX_GET_EVENTS,&events);
                            
#ifdef CRC_CHECK_REQUIRED
                            if (curr_filter->control_word & DEMUX_SECT_FILTER_CW_IS_CRC_FAILURE_NOTIFY_REQUIRED)
                            {
                                if((events & DEMUX_EVENT_CRC_FAILED) && ret == 0)
                                {
                                    section_corrupted_pl.event_qualifier = curr_filter->event_qualifier;
                                    section_corrupted_pl.request_tag     = curr_filter->request_tag;
                                    section_corrupted_pl.xconnection     = curr_filter->xconnection;
                                    OSQPostToCore(HDI_EV_SECTION_CORRUPTED_XT, 
                                                    &section_corrupted_pl, 
                                                    sizeof(section_corrupted_pl));
                                }
                            }
#endif
                        }
                        else
                        {
                            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR,"Deferred Read as POLLPRI event on fd is not valid anymore\n");
                        }
                        SHIM_DMX_SECT_FILTER_SEMPOST(curr_filter);
                    }
                }
                else
                {
                    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "No section filter in list(curr_filter is NULL).");
                }
            }
        }
    }
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_XIT,"");
    return;
}

void SectionTask(void *data)
{
    int     rv  = -1;
    int i;
    int num_section_filters = 0;

    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_NTRY, "data = %p", data);

    /*OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
    OSSemPost(driver_sync_sem);*/

    if((rv=OpenFifo("/fifo/section", &SectionReadFifoFd,&SectionWriteFifoFd))==-1)
    {
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "SectionTask  Failed to create Fifo");
    }
    else
    {
        if(demux_group_caps!=NULL)
        {
            num_section_filters = 0;

            for (i=0;i<MAX_NUM_DEMUX_GROUPS;i++)
            {
                num_section_filters += demux_group_caps[i].num_section_filters;
            }
        }
        else
        {
            num_section_filters = (MAX_OPEN_FILTERS_POSSIBLE *MAX_NUM_DEMUX_GROUPS);
        }

        /* memory allocated here will not freed to avoid memory holes */
        sf_poll_info.fds = (struct pollfd*) DMX_MALLOC((sizeof(struct pollfd)) * (num_section_filters + 1));
        sf_poll_info.req_ids = (USHORT*) DMX_MALLOC((sizeof(USHORT)) * num_section_filters);
        sf_poll_info.list = (SHIM_DMX_SECTION_FILTER**) DMX_MALLOC((sizeof(SHIM_DMX_SECTION_FILTER*)) * num_section_filters);
        sf_poll_info.list_size = 0;
        sf_poll_info.max_list_size = num_section_filters;

        if ((sf_poll_info.fds != NULL) && (sf_poll_info.req_ids != NULL) && (sf_poll_info.list != NULL))
        {
            while(1)
            {
                PollSectionFilter();
            }
        }
    }
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_XIT, "");
    return;
}

void shim_dmx_write_pes_fifo(void){
    int ret = 0;
    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_NTRY, "Entering shim_dmx_write_pes_fifo function ");

    ret = write(PesWriteFifoFd, "a", 1);

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MSG, "shim_dmx_write_pes_fifo called wrote %d bytes.........", ret);
    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_XIT, "Returning from shim_dmx_write_pes_fifo function");

    return;
}


#if defined SHIM_TELETEXT_INSERTION_ON_VBI
void GetPTS( UBYTE *pts_in_ptr, UBYTE *pts_out_ptr)
{
    DEMUX_DBG(FEATURE_DMX_REST_ALL, DMX_NTRY, " ");
    pts_out_ptr[0] = (pts_in_ptr[3] << 7) | (pts_in_ptr[4] >> 1);
    pts_out_ptr[1] = ((pts_in_ptr[2] << 6) & 0x80 ) | (pts_in_ptr[3] >> 1);
    pts_out_ptr[2] = (pts_in_ptr[1] << 6) | (pts_in_ptr[2] >> 2);
    pts_out_ptr[3] = ((pts_in_ptr[0] << 5) & 0xC0) | (pts_in_ptr[1] >> 2);
    pts_out_ptr[4] = (pts_in_ptr[0] >> 3) & 0x01;
    DEMUX_DBG(FEATURE_DMX_REST_ALL, DMX_XIT, "returning OK");            
    return;
}

HDI_STATUS initializeFrameBuffers(void){
    int i,j,k=0;
    
   DEMUX_DBG(FEATURE_DMX_REST_ALL, DMX_NTRY, "");
    for(i=0;i<MAX_FRAMES;i++)
    {
        for(j=0;j<MAX_NO_VBI_LINES;j++)
        {
            /*initialize VBI lines */
            VbiLines[i][j].line=-1;
            /* VbiLines[i][j].data=malloc(MAX_BYTES_IN_LINE);*/
            VbiLines[i][j].data=(uint8_t*)linedata[k];
            k++;
            /*initialze frame buffers*/
            VbiFrames[i].numLines=0;
            VbiFrames[i].lines=VbiLines[i];
        }
    }
    DEMUX_DBG(FEATURE_DMX_REST_ALL, DMX_XIT, "returning OK");
    return OK;
}

HDI_STATUS bufferVBIlineData(VbiLineData vbiLine,int dataLength, int frame_number,int lineNumber){

    VBI_DBG(FEATURE_VBI_REST_ALL, SHIM_LOG_INTERNAL_ENTRY, "");
    if(lineNumber<=MAX_NO_VBI_LINES-1)
    {
        if(vbiLine.line != VBI_NULL_LINE )
        {
            VbiLines[frame_number][lineNumber].line=vbiLine.line;

            if(dataLength<=MAX_BYTES_IN_LINE)
            {
                /*copy the vbi data*/
                memcpy(VbiLines[frame_number][lineNumber].data,vbiLine.data,dataLength);
                /*increment the number of lines in the frame*/
                VbiFrames[frame_number].numLines++;
               VBI_DBG(FEATURE_VBI_REST_ALL, SHIM_LOG_INTERNAL_EXIT, "returning OK");                
                return OK;
            }
            else
            {
                VBI_DBG(FEATURE_VBI_REST_ALL,LOG_ERROR, "bufferVBIlineData:dataLength %d is more than max %d",
                    dataLength,MAX_BYTES_IN_LINE);
               VBI_DBG(FEATURE_VBI_REST_ALL, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK");
                return NOT_OK;
            }

            VBI_DBG(FEATURE_VBI_REST_ALL, SHIM_LOG_INTERNAL_EXIT, "returning OK");            
            return OK;
        }
    }
    else
    {
        VBI_DBG(FEATURE_VBI_REST_ALL, LOG_ERROR, "bufferVBIlineData: lineNumber %d is more than max %d",
            lineNumber,MAX_NO_VBI_LINES-1);
        VBI_DBG(FEATURE_VBI_REST_ALL, SHIM_LOG_INTERNAL_EXIT, "returning NOT_OK");    
        return NOT_OK;
    }
    VBI_DBG(FEATURE_VBI_REST_ALL, SHIM_LOG_INTERNAL_EXIT, "returning OK");
    return OK;
}

HDI_STATUS ProcessPesPacket (UBYTE *data, ULONG data_len)
{
    HDI_STATUS      status = OK;
    SHORT           remaining_length = 0;
    /* PES header */
    ULONG           packet_start_code_prefix = 0;
    UBYTE           stream_id = 0;
    USHORT          PES_packet_length = 0;
    UBYTE           type_10 = 0;
    UBYTE           PES_scrambling_control = 0;
    UBYTE           PES_priority;
    UBYTE           data_alignment_indicator = 0;
    UBYTE           PTS_DTS_Flags = 0;
    UBYTE           PES_header_data_length = 0,err;
    /* PES_data_field */
    UBYTE           data_identifier = 0;
    UBYTE           data_unit_id = 0;
    UBYTE           data_unit_length = 0;
    UBYTE           field_parity = 0;
    uint16_t        line_offset = 0;
    UBYTE           framing_code = 0;
    int             rv,retv;
#ifndef SHIM_WORKAROUND_SKIP_VBI_INSERTION_ON_VBIFRAME_Q_FULL
     int readLength;
    char            buf[5];
#endif 
    VbiLineData     VBI_data;
    int             dataLength;

    BOOLEAN         oddLine,evenLine;
    
    /* Modified: in order to avoid odd-even fields combination mismatch these variables are changed into static variable */
    static    BOOLEAN   evenBOFTriggered = FALSE; 
    static    BOOLEAN   oddBOFTriggered = FALSE; 

    int             triggerCount=0;
    static int      slot_number=0;/*frame  index in the buffer*/
    static int      line_number=0;/*index in each frame buffer and will be reset to zero for every frame*/
    PTS             pts;
    DEMUX_PES_DBG(FEATURE_PES_PROCESS,SHIM_LOG_INTERNAL_ENTRY, " ");

    DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_DEBUG_MSG,"Time[%d] TTX --- : --- ProcessPesPacket entered PES packet length=%d",OSTimeGet(),data_len);

#ifdef SHIM_WORKAROUND_SKIP_VBI_INSERTION_ON_VBIFRAME_Q_FULL
    if(out_standing_insert_requests >= (MAX_FRAMES-1))
    {
        DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_ERROR,"There are %d outstanding requests blocking and skipping VBI insertion at Ticks:%d",out_standing_insert_requests,OSTimeGet());
        return OK;
    }
#endif /* SHIM_WORKAROUND_SKIP_VBI_INSERTION_ON_VBIFRAME_Q_FULL */
    if (data_len > (9 + 5)) /*(LENGTH_TO_PTS_DTS + LENGTH_TO_PTS_DTS_FLAG))*/
    {
        /* process PES header */
        packet_start_code_prefix = (*data++)<<16;
        packet_start_code_prefix += (*data++)<<8;
        packet_start_code_prefix += (*data++);
        stream_id = *data++;
        PES_packet_length = (*data++)<<8;
        PES_packet_length +=(*data++);
        /* Handle Teletext packets here - padding packets below */
        if ( (packet_start_code_prefix == 0x000001 /*PES_PACKET_START_CODE_PREFIX*/ ) &&
             (stream_id == 0xbd /*PES_SUB_STREAM_ID*/) )
        {
            type_10 = (*data & 0xC0)>>6;
            PES_scrambling_control = (*data & 0x30)>>4;
            PES_priority = (*data & 0x08)>>3;
            data_alignment_indicator = (*data & 0x04)>>2;
            data++;
            PTS_DTS_Flags = (*data &0xC0)>>6;
            /* jump ESCR_flag:1, ES_rate_flag:1, DSM_trick_mode_flag:1,
            additional_copy_info_flag:1, PES_CRC_flag:1, PES_extension_flag:1 */
            data++;

            PES_header_data_length = *data++;

            /* Check the rest of header info */
            if ((type_10 == 2) &&
            (PES_scrambling_control == 0 /*PES_NOT_SCRAMBLED*/))
            {
                /* Get PTS and jump the PES header to carry on with PES_packet_data_bytes */

                if ((PES_header_data_length  > 0 ) && (data_len > PES_header_data_length)) 
                {
                    if ((PTS_DTS_Flags == 2) || (PTS_DTS_Flags == 3))
                    {
                        GetPTS (data, pts.pts_value);
                    }

                    data += PES_header_data_length;
                }

                data_identifier = *data++;
                if (((data_identifier >= 0x10 /*TTXT_SUB_EBU_DATA_IDENTIFIER_10*/) &&
                (data_identifier <= 0x1F /*TTXT_SUB_EBU_DATA_IDENTIFIER_1F*/))
                /*|| ((data_identifier >= 0x99) && (data_identifier <= 0x9B))*/
                )
                {
                    remaining_length = (PES_packet_length -
                    PES_header_data_length -
                    3 /*PES_FLAGS_SIZE*/ -
                    1 /*PES_DATA_IDENTIFIER_SIZE*/);

                    /*commented: in order to avoid odd-even fields combination mismatch this statement is not needed */
                    /* oddBOFTriggered=evenBOFTriggered=FALSE; */
                    triggerCount=0;

                    while (remaining_length > 0)
                    {
                        data_unit_id = *data++;
                        data_unit_length = *data++;
                        if (data_unit_id == 0x02 || data_unit_id == 0x03
                        /*|| data_unit_id == 0xC0 || data_unit_id == 0xC1 ||
                        data_unit_id == 0xC5 || data_unit_id == 0xC6*/) /*TTXT_SUB_EBU_TELETEXT_NON_SUBTITLE_DATA*/
                        {

                            line_offset = (*(data + 0) & 0x1F);    /* line_offset: 5 bits, mask with 0x1F to get line_offset */
                            field_parity = ((*(data++) & 0x20) >> 5);

                            if (field_parity == 0)
                            {                        
                                line_offset += 313;
                            }

                            framing_code = (*(data++));

                            oddLine=evenLine=FALSE;


                            if(line_offset >=FIRST_TTX_ODD_LINE && line_offset <= LAST_TTX_ODD_LINE)
                            {
                                oddLine=TRUE;
                                skip_even=FALSE;
                            }
                            if(line_offset>=FIRST_TTX_EVEN_LINE && line_offset<=LAST_TTX_EVEN_LINE)
                            {
                                evenLine=TRUE;
                            }

                            if(oddLine || (evenLine && !skip_even))
                            {
                                if(oddLine  && !oddBOFTriggered)
                                {
                                    /*This is BOF of an odd field*/
                                    oddBOFTriggered=TRUE;
                                    evenBOFTriggered=FALSE;
                                    field_count++;

                                    /* Earlier, we handled only teletext packets in the order {Odd-Even, Odd-Even} repeatedly.   
                                        but in some cases we are getting in the order {Odd-Even, Odd-Odd}.
                                        in such cases we have added the following condition.
                                    */

                                    if ( field_count > (MAX_FIELD_COUNT_PER_FRAME + 1) )                    
                                    {
                                       field_count = 1;
                                                   DEMUX_PES_DBG(FEATURE_PES_VBI_INSERTION,LOG_ERROR, "ODD count mismatched!! ");                             
                                    }                             

                             
                                    if((field_count>1) && (field_count%MAX_FIELD_COUNT_PER_FRAME==1))
                                    {
                                        field_count=1;

                                        OSSemPend(vbiSem,OS_NO_TIMEOUT,&err);
                                        if(err!=OS_NO_ERR)
                                        {
                                            DEMUX_PES_DBG(FEATURE_PES_VBI_INSERTION, LOG_ERROR, "OSSemPend vbiSem failed with errno %d ",
                                                errno);
                                        }

                                        /*a new frame is enqueued in the pool....increment */
                                        out_standing_insert_requests++;

                                        err=OSSemPost(vbiSem);
                                        if(err!=OS_NO_ERR)
                                        {
                                            DEMUX_PES_DBG(FEATURE_PES_VBI_INSERTION, LOG_ERROR,"OSSemPost vbiSem failed with errno %d ",
                                                errno);
                                        }

                                        if(vbiTaskBlock && out_standing_insert_requests>=1)
                                        {
                                            retv=write(VbiDataWriteFifoFd,"GO",2);
                                            if(retv<0)
                                            {
                                                DEMUX_PES_DBG(FEATURE_PES_VBI_INSERTION, LOG_ERROR, "write failed retval=  %d  with errno %d",
                                                    retv,errno);
                                            }
                                        }
                                    }
#ifndef SHIM_WORKAROUND_SKIP_VBI_INSERTION_ON_VBIFRAME_Q_FULL

                                    /*if the out_standing_insert_requests is more than the queue size then
                                    block till queue gets an empty slot*/
                                    if(out_standing_insert_requests >= MAX_FRAMES)
                                    {
                                        processPesPacketBlock=TRUE;
                                        DEMUX_PES_DBG(FEATURE_PES_VBI_INSERTION,LOG_DEBUG_MSG, "ProcessPesPacket: There are %d outstanding \
                                            requests blocking on read ",MAX_FRAMES);
                                        memset(buf,0,5);
                                        readLength=read(VbiReadFifoFd,buf,2);
                                        if(readLength<0)
                                        {
                                            DEMUX_PES_DBG(FEATURE_PES_VBI_INSERTION, LOG_ERROR, "ProcessPesPacket read failed readlength=%d errno %d ",
                                                readLength,errno);
                                        }
                                        processPesPacketBlock=FALSE;
                                    }
#endif /*SHIM_WORKAROUND_SKIP_VBI_INSERTION_ON_VBIFRAME_Q_FULL*/ 
                                    /*find the next empty slot in the queue*/
                                    slot_number=(current_request + out_standing_insert_requests)%MAX_FRAMES;

                                    VbiFrames[slot_number].numLines=0;
                                    /*initatialize line_number*/
                                    line_number=0;
                                }                            
                                else if(evenLine && !evenBOFTriggered)
                                {
                                    /*This is BOF of an even field*/
                                    evenBOFTriggered=TRUE;
                                    oddBOFTriggered=FALSE;
                                    field_count++;
                                }

                                if(evenLine && skip_even)
                                {
                                    /*DEMUX_DBG(ALL_FEATURES,DMX_ERR,"skipped %d" ,line_offset);*/
                                }
                                else
                                {
                                    /*insert actual line data*/
                                    VBI_data.line=line_offset;
                                    VBI_data.data= data;
                                    dataLength =data_unit_length-2;

                                    /*enqueue the line here*/

                                    /* DEMUX_DBG(ALL_FEATURES,DMX_ERR,"%d  %d buffered vbi line %d ",slot_number,line_number,line_offset);  */
                                    rv = bufferVBIlineData(VBI_data,dataLength,slot_number,line_number);
                                    if(rv!= OK)
                                    {
                                        DEMUX_PES_DBG(FEATURE_PES_VBI_INSERTION,LOG_ERROR, "ProcessPesPacket():vbi_insertion failed");
                                    }
                                    line_number++;
                                }
                            }
                            else
                            {
                                field_count=0;
                            }

                            data += (data_unit_length-2);
                        }
                        else
                        {
                            if(data_unit_id == 0)
                            {
                                break;
                            }
                            data += data_unit_length;
                        }
                        remaining_length -= (data_unit_length+2);
                    }
                }
                else
                {
                    data += PES_packet_length;
                    status = OK;
                    DEMUX_PES_DBG(FEATURE_PES_PROCESS,SHIM_LOG_WARNING, "data_identifier:%d not matched",data_identifier);                    
                }
            }
            else
            {
                status = OK; /* PES_HEADER_ERROR -- Need to define*/
                DEMUX_PES_DBG(FEATURE_PES_PROCESS,SHIM_LOG_WARNING, "<PES scrambled> type_10:%d PES_scrambling_control:%d",type_10,PES_scrambling_control);
            }
        }
        else if ( (packet_start_code_prefix == 0x000001 /* PES_PACKET_START_CODE_PREFIX*/) &&
                  (stream_id == 0xbe /*PES_PADDING_STREAM_ID*/) )
        {
            /* handle padding stream packet */
            status = OK;
        }
        else
        {
            status = OK;
        }
    }
    DEMUX_PES_DBG(FEATURE_PES_PROCESS,SHIM_LOG_INTERNAL_EXIT, "returning status %d", status);
    return (status);
}
#endif /* SHIM_TELETEXT_INSERTION_ON_VBI */

void OpenTtmlDevice(int *fd)
{
    if(NULL != fd)
    {
        *fd = TtmlPesWriteFifoFd;
    }
   DEMUX_PES_DBG(FEATURE_PES_PROCESS,SHIM_LOG_DEBUG_HIGH, "Trying to OpenTtmlDevice : Writefd %d ",*fd);
}

#define MAX_TTML_PES_RETRY_TIME (10 * 1000) /* Retry for pending PES data will be done for a maximum of 10 ms. Reconfigure if needed */
#define DELAY_FOR_TTML_PES_RETRY (1 * 1000)

int32_t ReadTTMLPesDatafromFifo(int fd, SHIM_DMX_ESFILTER_MW_INFO *ttml_mw_info)
{
    int bytes_read=0;
    int buf_index = 0;
    int32_t read_data_length=0;
    static int32_t remaining_bytes=0;
    ULONG retry_time = 0;
    int i = 0;

    DEMUX_PES_DBG(FEATURE_PES_PROCESS,SHIM_LOG_INTERNAL_ENTRY, "ReadTTMLPes for fd %d", fd);

    if(NULL != ttml_mw_info)
    {
        remaining_bytes = ttml_mw_info->remaining_length;
    }
    else
    {
        DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_ERROR, "ttml_mw_info is NULL.");
    }

    if(remaining_bytes > 0)
    {
        DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_DEBUG_MSG, "Going for Pending read: pending bytes = %d", remaining_bytes);
    }
    else
    {
        /* Going to read a new pes packet. Get the packet legnth first*/
        /* 5th and 6th byte of Pes header tells the size of the remaining bytes. */
        bytes_read=read(fd, es_buffer,6); /* Read the first 6 bytes to know the size of remaining PES packet.*/
        if(bytes_read == 6)
        {
            remaining_bytes = ((es_buffer[4] << 8) | es_buffer[5]);
            read_data_length = bytes_read;
            buf_index = bytes_read;

            DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_DEBUG_MSG, "New Pes read, 6bytes read. Total pes packet length = %d", (bytes_read + remaining_bytes) );
        }
        else
        {
            /* Read error */
            DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_ERROR, "Couldn't read firts 6 bytes of PES header from FIFO. bytes_read = %d", bytes_read);
        }
    }

    bytes_read = 0;
    /* Read PES from FIFO */
    if(remaining_bytes > 0)
    {
        do {
            i++;
            DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_DEBUG_MSG, "=========== Read attempt %d =============", i);

            bytes_read = read(fd, &es_buffer[buf_index], remaining_bytes);
            if(bytes_read > 0 )
            {
                /* Able to read some data, update the byte count and pointers accordingly */
                remaining_bytes = remaining_bytes - bytes_read;
                read_data_length+=bytes_read;
                buf_index += bytes_read;

                DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_DEBUG_MSG, "current bytes_read = %d, data read so far = %d", bytes_read, read_data_length);

                if(remaining_bytes <=0 )
                {
                    DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_DEBUG_MSG, "Complete data is Read. Returning");
                    break;
                }
            }

            /* Adding a timeout check here..*/
            if(retry_time >= MAX_TTML_PES_RETRY_TIME)
            {
                DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_DEBUG_MSG, "MAX_TTML_PES_RETRY_TIME(10 ms) reached. So breaking the read loop. Total retry_time = %lu", retry_time);
                break;
            }

            /* wait for a milisec and try to read remaining bytes */
            usleep(DELAY_FOR_TTML_PES_RETRY); /*DELAY_FOR_TTML_PES_RETRY = 1 * 1000 micro sec = 1 milli sec */

            retry_time = (retry_time + DELAY_FOR_TTML_PES_RETRY);
            DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_DEBUG_MSG, "retry_time = %lu", retry_time);
        } while (remaining_bytes > 0);
    }

    DEMUX_PES_DBG(FEATURE_PES_PROCESS,SHIM_LOG_INTERNAL_EXIT, "returning read_data_length %d", read_data_length);

    return read_data_length;
}

static void PollPesFilter(void)
{
    int                     data=0,rv=-1,i=0;
    struct pollfd           fds[MAX_OPEN_FILTERS_POSSIBLE + DEFAULT_PES_FDS];
    SHIM_DMX_ESFILTER       *pes_list[MAX_OPEN_FILTERS_POSSIBLE];
    int                     no_filters = 0;
    nfds_t                  nfds = 0;
    UBYTE                   pesBuffer[64],err;
    int                      uLoop = 0;
    ULONG                   buffer_length = 0;
    size_t                  buffer_level  = 0;
    int                     poll_retval=0;
    HDI_STATUS              HdiStatus = OK;

    fds[PES_READ_FIFO_INDEX].fd       = PesReadFifoFd;
    fds[PES_READ_FIFO_INDEX].events   = POLLIN; 
    fds[PES_READ_FIFO_INDEX].revents  = 0;
    fds[TTML_PES_READ_FIFO_INDEX].fd       = TtmlPesReadFifoFd;
    fds[TTML_PES_READ_FIFO_INDEX].events   = POLLIN; 
    fds[TTML_PES_READ_FIFO_INDEX].revents  = 0;
    nfds=DEFAULT_PES_FDS;

   DEMUX_PES_DBG(FEATURE_PES_PROCESS,SHIM_LOG_INTERNAL_ENTRY, "PES : PollPesFilter entered");
 
    while(uLoop < MAX_NUM_DEMUX_GROUPS)
    {
        int vLoop = 0;
        while(vLoop < shim_vdmx[uLoop].caps.numTransportStreamsMax)
        {
            if(shim_vdmx[uLoop].ts_channel[vLoop].isRouted)
            {
                int _no_filters = 0;
                
                OSSemPend(shim_vdmx[uLoop].ts_channel[vLoop].es_sem, 0, &err);
                if(dmx_tpid_get_open_es_params(uLoop, vLoop, 
                                &pes_list[nfds - DEFAULT_PES_FDS], &no_filters) != SHIM_DMX_OK)
                {
                    DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_DEBUG_MSG, "unable to get pes params");
                }
                if(no_filters <= 0)
                {
                    DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_WARNING, 
                        "Looks like there are no pes filters allocated");
                }
                else
                {
                     DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_DEBUG_MSG, 
                    "PES : no_filters = %d for %d tschannel, %d dmx_grp", 
                                    no_filters, vLoop, uLoop);
                    while(_no_filters < no_filters)
                    {
                    
                        if(pes_list[nfds - DEFAULT_PES_FDS]->state == SHIM_DMX_FILTER_RUNNING)
                        {
                            fds[nfds].fd        = pes_list[nfds - DEFAULT_PES_FDS]->fd;
                            fds[nfds].events    = POLLIN; //arun:pollpri is also required
                            fds[nfds].revents   = 0;
                            nfds++;
                        }
                        _no_filters++;
                    }
                }
                OSSemPost(shim_vdmx[uLoop].ts_channel[vLoop].es_sem);
            
            }
            vLoop++;
        }
        uLoop++;
    }
  
    DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_DEBUG_MSG, " PES : nfds = %d", nfds);
    if((poll_retval = DMX_POLL(fds, nfds, -1)) == -1)
    {
        DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_ERROR, "PollPesFilter - poll failed");
    }
    else
    {
        if(fds[PES_READ_FIFO_INDEX].revents & POLLIN  )
        {

#ifdef SHIM_TELETEXT_INSERTION_ON_VBI

            UBYTE vbi_err;

            field_count = 0;
            skip_even   = TRUE;

            /*reset the globals*/
            OSSemPend(vbiSem,OS_NO_TIMEOUT,&vbi_err);
            if(vbi_err!=OS_NO_ERR)
            {
                DEMUX_PES_DBG(FEATURE_PES_VBI_INSERTION, LOG_ERROR, "PollPesFilter: OSSemPend vbiSem failed  with err value " , vbi_err);
            }

            out_standing_insert_requests=0;
            current_request=0;
            for(i=0;i<MAX_FRAMES;i++)
            {         
                VbiFrames[i].numLines=0;
            }

            vbi_err = OSSemPost(vbiSem);
            if(vbi_err != OS_NO_ERR)
            {
                DEMUX_PES_DBG(FEATURE_PES_VBI_INSERTION, LOG_ERROR, "PollPesFilter: OSSemPost vbiSem failed  with err value %d ",vbi_err);
            }
#endif  /* SHIM_TELETEXT_INSERTION_ON_VBI */

            data=read(fds[PES_READ_FIFO_INDEX].fd, pesBuffer,64);
            DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_DEBUG_MSG, " PES : Poll awoken for fifo");
            poll_retval--;
        }
        else if(fds[TTML_PES_READ_FIFO_INDEX].revents & POLLIN  )
        {
            SHIM_DMX_ESFILTER pes_list_1;
            int                common_filter=0;
            int32_t pes_data_length=0;
            UBYTE ttml_err;

            DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_DEBUG_MSG, " PES : Poll awoken for fifo");
            poll_retval--;

            memset(&pes_list_1, 0, sizeof(SHIM_DMX_ESFILTER));

            OSSemPend(ttmlSem,OS_NO_TIMEOUT,&ttml_err);
            if(ttml_err!=OS_NO_ERR)
            {
                DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_ERROR, "PollPesFilter: OSSemPend ttmlSem failed  with err value " , ttml_err);
            }


            HdiStatus = HDISHIM_Get_TTML_SUBTITLE_MwInfo(&(pes_list_1.mw_info));

	    pes_data_length=ReadTTMLPesDatafromFifo(fds[TTML_PES_READ_FIFO_INDEX].fd, pes_list_1.mw_info );

            if(NULL != pes_list_1.mw_info)
            {
                DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_DEBUG_MSG, "Time[%d]: TTML PES read from FIFO. buffer_length = %d",OSTimeGet(), pes_data_length);

                pes_list_1.consumer_type = SHIM_DMX_FILTER_CONSUMER_MW_CORE;
                pes_list_1.state = SHIM_DMX_FILTER_RUNNING; 
                pes_list_1.Cons_RunStatus = SHIM_DMX_ESFILTER_CONSUMER_CORE_RUNNING;

                //added workaround until we get fix from graphics 
                if(pes_list_1.consumer_type == (SHIM_DMX_FILTER_CONSUMER_MW_CORE | SHIM_DMX_FILTER_CONSUMER_MW_SHIM))
                {
                    common_filter = 1;
                }
                HdiStatus = HandleValidPesPackets(&pes_list_1, 
                                                                     &es_buffer[0],
                                                                     pes_data_length, 
                                                                     common_filter);
                if(HdiStatus != OK)
                {
                    DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_ERROR, "HandleValidPesPackets failed");
                }
            }
            else
            {
                DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_DEBUG_MSG, "Time[%d]: pes_list_1.mw_info is NULL. Not sending subtitle PES",OSTimeGet());
            }

            ttml_err = OSSemPost(ttmlSem);
            if(ttml_err != OS_NO_ERR)
            {
                DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_ERROR, "PollPesFilter: OSSemPost ttmlSem failed  with err value %d ",ttml_err);
            }

        }        
        else
        {
            SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS cons_run_status;
            /*Assuming Task Preemption will not happen*/
            DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_DEBUG_MSG, "PES :  Poll awoken for pes's fd");
    
            for(i=DEFAULT_PES_FDS;i<nfds;++i)
            {
#if 0
                if(fds[i].revents & POLLPRI)
                {
                    DMX_IOCTL(pes_list[i-1]->fd,DEMUX_GET_EVENTS, &events);
                    DEMUX_DBG(ALL_FEATURES, DMX_MSG, "PES :  got a poll prio event, event = %d\n", events);
                }
#endif
                if ( (poll_retval>0) && (fds[i].revents & POLLIN))
                {
                    poll_retval--;

                    HdiStatus = dmx_es_filter_get_consumers_run_status(pes_list[i-DEFAULT_PES_FDS], &cons_run_status);
                    if ( HdiStatus != OK )
                    {
                        DEMUX_DBG(FEATURE_DMX_ES_FILTER, LOG_ERROR, "Failed to Get Consumer run status");
                    }
                            
                    if( pes_list[i-DEFAULT_PES_FDS]->consumer_type & SHIM_DMX_FILTER_CONSUMER_MW_CORE &&
                        pes_list[i-DEFAULT_PES_FDS]->state == SHIM_DMX_FILTER_RUNNING && 
                        ( cons_run_status & SHIM_DMX_ESFILTER_CONSUMER_CORE_RUNNING ))
                    {
                        rv = DEMUX_ES_IOCTL(fds[i].fd,DEMUX_ELEMENTARYFILTER_GET_BUFFER_STATE, &buffer_level);
                        if(rv != -1)
                        {
                            if(buffer_level > (sizeof(es_buffer)-5))
                            {
                                DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_ERROR, "Time[%d] buffer_level = %d of pes filter:%d is  more than the available buffer = %d \n",OSTimeGet(),buffer_level,i,sizeof(es_buffer));
                                buffer_level = sizeof(es_buffer)-5;
                            }
                            DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_DEBUG_MSG, "Time[%d] Reading PES data for PES filter :%d from the driver buffer with buffer level=%d ",OSTimeGet(),i,buffer_level);                                  
                            if((buffer_length = read(fds[i].fd, &es_buffer[5], buffer_level)) > 0 )
                            {
                                int                common_filter=0;
           
                                DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_DEBUG_MSG, "Time[%d] PES data read  successfully for pes filter:%d  : buffer_length = %d",OSTimeGet(),i,buffer_length);
                                         
                                //added workaround until we get fix from graphics 
                                if(pes_list[i-DEFAULT_PES_FDS]->consumer_type == (SHIM_DMX_FILTER_CONSUMER_MW_CORE | SHIM_DMX_FILTER_CONSUMER_MW_SHIM))
                                {
                                    common_filter = 1;
                                }

                                /* BEGIN_IRIS_LIVE_FIX_DYNAMIC_SUBT_WA */
                                /* PURPOSE: Caldero v3 platform video freeze in IRIS channel when dynamic subt change */
#if defined ( DAI_WA_FOR_DYNAMIC_SUBTITLE_CHANGE ) || defined (IRIS_LIVE_FIX_DYNAMIC_SUBT_WA)
                                if (TRUE == HDISHIM_DEMUX_GetSubtitleCAEnableStatus ())
#endif /* DAI_WA_FOR_DYNAMIC_SUBTITLE_CHANGE || IRIS_LIVE_FIX_DYNAMIC_SUBT_WA */
                                /* END_IRIS_LIVE_FIX_DYNAMIC_SUBT_WA */
                                {
                                    HdiStatus = HandleValidPesPackets(pes_list[i-DEFAULT_PES_FDS],
                                                                         &es_buffer[5],
                                                                         buffer_length,
                                                                         common_filter);
                                    if(HdiStatus != OK)
                                    {
                                        DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_ERROR, "HandleValidPesPackets failed");
                                        break;
                                    }
                                }
                            }
                            else
                            {
                                DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_ERROR, " PES : err : buffer_length = %d", buffer_length);
                            }
                        }
                        else
                        {
                            DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_ERROR, "ioctl DEMUX_ELEMENTARYFILTER_GET_BUFFER_STATE failed, err %d",
                                          errno);
                        }
                    }
#ifdef SHIM_TELETEXT_INSERTION_ON_VBI
                    else if((pes_list[i-DEFAULT_PES_FDS]->consumer_type & SHIM_DMX_FILTER_CONSUMER_MW_SHIM)\
                                &&(pes_list[i-DEFAULT_PES_FDS]->state == SHIM_DMX_FILTER_RUNNING )             
                                &&( cons_run_status & SHIM_DMX_ESFILTER_CONSUMER_SHIM_RUNNING )) 
                    {
                        UBYTE   *ttxt_buf = ttxt_buffer;
                        int     unread_data_length;
                        static int     ttxt_pkt_offset=0;
                        int     ttxt_pkt_len, data_length = 0;

                        rv=DEMUX_ES_IOCTL(fds[i].fd,DEMUX_ELEMENTARYFILTER_GET_BUFFER_STATE,&buffer_level);
                        if(rv==0)
                        {
                            if(buffer_level > (sizeof(ttxt_buffer)-ttxt_pkt_offset) )
                            {
                                DEMUX_PES_DBG(FEATURE_PES_VBI_INSERTION, LOG_ERROR,"Time[%d] buffer_level = %d is more than the available buffer = %d ttxt_pkt_offset = %d \n",OSTimeGet(),buffer_level,(sizeof(ttxt_buffer)-ttxt_pkt_offset),ttxt_pkt_offset);
                                buffer_level = (sizeof(ttxt_buffer)-ttxt_pkt_offset);     
                            }

                            data_length = read(fds[i].fd,&ttxt_buffer[ttxt_pkt_offset], buffer_level);

                            if(data_length>0)
                            {
                                DEMUX_PES_DBG(FEATURE_PES_VBI_INSERTION, LOG_DEBUG_MSG,
                                    "Time[%d] TTXT --- : --- succ : buffer_level = %d, buffer_length = %d",OSTimeGet(), 
                                    buffer_level, data_length);                        
                                unread_data_length = data_length + ttxt_pkt_offset;

                                while(unread_data_length >= 6)
                                {
                                    if((ttxt_buf[0]==0) && (ttxt_buf[1]==0) && ( ttxt_buf[2]==1))
                                    {
                                        ttxt_pkt_len = ((ttxt_buf[4]) <<8 | ttxt_buf[5]);
                                                
                                        if(unread_data_length < ttxt_pkt_len+6)
                                        {
                                            DEMUX_PES_DBG(FEATURE_PES_VBI_INSERTION, LOG_DEBUG_MSG,
                                                                    "TTXT --- : --- unread_data_len = %d, ttxt_pact_len = %d",
                                                                        unread_data_length, ttxt_pkt_len);
                                                    
                                            ttxt_pkt_offset = unread_data_length;
                                            break;
                                        }
                                        else
                                        {
                                            DEMUX_PES_DBG(FEATURE_PES_VBI_INSERTION, LOG_DEBUG_MSG,
                                                                        "TTXT --- : --- Before calling the processpespacket()");
#ifdef SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING
                                            if (TRUE == SHIM_IsClockSyncPrimed (0)) /* VEDHA: todo change with clockSyncIndex */
                                            {
                                                HdiStatus = ProcessPesPacket(ttxt_buf, ttxt_pkt_len+6);
                                                if(HdiStatus != OK)
                                                {
                                                    DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_ERROR, "ProcessPesPacket failed");
                                                }
                                            }
                                            else
                                            {
                                                DEMUX_PES_DBG(FEATURE_PES_VBI_INSERTION, LOG_DEBUG_MSG,
                                                                        "TTXT --- : --- Clock Not Primed Skipping PES packet ()");                                                                               
                                            }
#else
                                            HdiStatus = ProcessPesPacket(ttxt_buf, ttxt_pkt_len+6);
                                            if(HdiStatus != OK)
                                            {
                                                DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_ERROR, "ProcessPesPacket failed");
                                            }

#endif /* SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING */

                                            ttxt_pkt_offset = 0;
                                            unread_data_length -= ttxt_pkt_len+6;
                                            ttxt_buf += ttxt_pkt_len+6;
                                        }
                                    }
                                    else
                                    {
                                        DEMUX_PES_DBG(FEATURE_PES_VBI_INSERTION, LOG_DEBUG_MSG, 
                                                                "TTXT --- : --- condition check failed!!!");
                                        
                                        unread_data_length=0;
                                        ttxt_pkt_offset = 0;
                                        
                                        break;
                                    }
                                }

                                if(unread_data_length > 0)
                                {
                                    memcpy(ttxt_buffer, ttxt_buf, unread_data_length);
                                    ttxt_pkt_offset = unread_data_length;
                                }
                            }
                        }
                        else
                        {
                            DEMUX_PES_DBG(FEATURE_PES_VBI_INSERTION, LOG_ERROR,"DEMUX_ELEMENTARYFILTER_GET_BUFFER_STATE IOCTL failed errno = %d ",errno);
                        }
                    }
#endif /* SHIM_TELETEXT_INSERTION_ON_VBI */
                    else
                    {
                        DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_DEBUG_MSG, " CORE doesnt require this PES data; also VBI insertion is not required. Hence read and discard the data");
                        
                        rv = DEMUX_ES_IOCTL(fds[i].fd,DEMUX_ELEMENTARYFILTER_GET_BUFFER_STATE, &buffer_level);
                        if(rv != -1)
                        {
                            if(buffer_level > (sizeof(es_buffer)-5))
                            {
                                DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_ERROR, "Time[%d] buffer_level = %d of pes filter:%d is  more than the available buffer = %d \n",OSTimeGet(),buffer_level,i,sizeof(es_buffer));
                                buffer_level = sizeof(es_buffer)-5;
                            }
                            DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_DEBUG_MSG, "Time[%d] Reading PES data for PES filter :%d from the driver buffer with buffer level=%d ",OSTimeGet(),i,buffer_level);                                  
                            if((buffer_length = read(fds[i].fd, &es_buffer[5], buffer_level)) > 0 )
                            {
                                /*  Just Read and discard data */
                                DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_DEBUG_MSG, "Time[%d] PES data read  successfully for pes filter:%d  : buffer_length = %d",OSTimeGet(),i,buffer_length);
                                         
                            }
                            else
                            {
                                DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_ERROR, " PES : err : buffer_length = %d", buffer_length);
                            }
                        }
                        else
                        {
                            DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_ERROR, "ioctl DEMUX_ELEMENTARYFILTER_GET_BUFFER_STATE failed, err %d",
                                          errno);
                        }
                    }                    
                }
            }                 
        }
    }
}

void PesDataTask(void *data)
{
    int     rv  = -1;

    DEMUX_PES_DBG(FEATURE_PES_PROCESS, SHIM_LOG_INTERNAL_ENTRY, "data = %p", data);

    /*OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
    OSSemPost(driver_sync_sem);*/
    if((rv=OpenFifo("/fifo/pesdatattml0", &TtmlPesReadFifoFd,&TtmlPesWriteFifoFd))==-1)
    {
        DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_ERROR, "Pesdata  Failed to create Fifo for TTML subtitle");
    }

    if((rv=OpenFifo("/fifo/pesdata", &PesReadFifoFd,&PesWriteFifoFd))==-1)
    {
        DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_ERROR, "Pesdata  Failed to create Fifo");
    }
    else
    {
        while(1)
        {
            PollPesFilter();
        }
    }
    
    DEMUX_PES_DBG(FEATURE_PES_PROCESS, SHIM_LOG_INTERNAL_EXIT, "");
    return;
}

/* BEGIN_IRIS_DATA_SEC_NEGATIVE_FILTER */
/* PURPOSE: To support splice sw negative filter  */
#if defined (SHIM_CONFIG_SOFTWARE_FILTER_SUPPORT) || defined(IRIS_DATA_SEC_NEGATIVE_FILTER)
 /*******************************************************************************
 *
 *  Function Name : shim_dmx_do_software_negative_filtering
 *  Description  : Software user defined negative filter verification
 *
 *  Parameters      : psection_filter - value/mask/mode stored in this structure, while sent request
 *                  : mode_Offset - Offset into section and filter parameters to begin testing
 *                  : section_length - length of the section
 *  Returns         : true if section would be selected by the filter_params' negative filter bits
 *                  : false if section would not selected by the params
 *
 ******************************************************************************/
BOOLEAN  shim_dmx_do_software_negative_filtering(
    SHIM_DMX_SECTION_FILTER *psection_filter,
    UBYTE *section_Data,
    UBYTE mode_Offset,
    USHORT section_length)
{
    uint32_t   filterCount, section_data_count;

    for (filterCount = mode_Offset ; filterCount < DEMUX_SECT_FILTER_CONFIG_LENGTH; filterCount++)
    {
        /* Don't need to filter the section length data bytes. (i.e . Byte1 & Byte2).
          So skip those two unfilterable data bytes*/
        section_data_count = filterCount;
        if (section_data_count > 0U)
        {
            section_data_count += 2U;
        }

        if (section_data_count >= section_length)
        {
            return false;
        }

        /* Negative filtering */
        if (((section_Data[section_data_count] ^ psection_filter->value[filterCount]) & psection_filter->mode[filterCount]) != 0U)
        {
            return true;
        }
    }

    return false;
}

 /***************************************************************************************
 *
 *  Function Name : shim_dmx_check_for_software_negative_filter
 *  Description: CDI supports only 8 bytes of negative filtering and the negative filtering for 4 additional bytes is done in SHIM.
 *              This function examines the last 4 bytes of the 'mode' bits stored in the filter request to determine whether
 *              software negative filtering is required. If any of the 'mode' bits in last 4 bytes is non-zero, corresponding
 *              bits in 'value' and 'mask' are set to positive filtering and negative filtering for them is done once section is
 *              acquired.
 *
 *  Parameters  : demux_section_filter - Structure of demux section filter request
 *              : psection_filter - structure of SHIM section filter. To decide which filter mode will be choose
 *              : filter_params_p - Structure of filter params, which is send from CORE
 *  Returns     : No retrun
 *
 ******************************************************************************************/
void shim_dmx_check_for_software_negative_filter(
    DemuxSectionfilter *demux_section_filter,
    SHIM_DMX_SECTION_FILTER *psection_filter,
    SECTION_FILTER_PARAMS *filter_params_p)
{
    UBYTE filter_mode_count = 0;
    SECTION_FILTER_MODE filter_mode = SECTION_FILTER_MODE_HARDWARE;

    for(filter_mode_count = DEMUX_SECTIONFILTER_MODE_LENGTH; filter_mode_count<DEMUX_SECTIONFILTER_LENGTH;filter_mode_count++)
    {
        /* Remove negatively filtered bits */
        demux_section_filter->mask[filter_mode_count] &= (uint8_t) ~filter_params_p->mode[filter_mode_count];

        /* Copy value and remove invalid bits */
        demux_section_filter->value[filter_mode_count] = filter_params_p->value[filter_mode_count] & demux_section_filter->mask[filter_mode_count];

        /*If any one of the filter mode is non zero(i.e. Negative filtering), then set the filter mode as SECTION_FILTER_MODE_SOFTWARE */
        if(filter_params_p->mode[filter_mode_count] != 0)
            filter_mode = SECTION_FILTER_MODE_SOFTWARE;
    }
    psection_filter->filter_mode = filter_mode;
}
#endif /*SHIM_CONFIG_SOFTWARE_FILTER_SUPPORT || IRIS_DATA_SEC_NEGATIVE_FILTER */
/* END_IRIS_DATA_SEC_NEGATIVE_FILTER */

