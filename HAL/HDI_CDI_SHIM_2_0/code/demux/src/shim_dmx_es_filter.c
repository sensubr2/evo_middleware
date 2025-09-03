/*
CQ=> ULive00677406 => CDI Proxy support for notifying a client when other client  performs an interested ioctl operation v1.28
CQ=> ULive00665799:Feature Diversity in PES -v1.29
CQ=> ULive00680153 - Teletext Stop Start Handling not proper v1.31
CQ=> ULive00691076 - Clock primed event handling based on the configuration v1.36
CQ=> ULive00765973 - Es filter middle ware info not released when STB subtitle/ttxt is not inovked. v1.50
CQ=> ULive00764214=>[IL][S13]Subtitle loss/delay when transitioning from rewind trick modes to normal playback v1.50
CQ=>ULive00767817 - Oslo - DVB subtitle are not displayed on selecting it from Language banner if service has DVB and EBU subtitles - v1.53
CQ=>ULive00863867 - Compatibility of SHIM code for both Little and big endian v.175
CQ=>ULive00863867 - Compatibility of SHIM code for both Little and big endian - v1.76
CQ=>ULive00868874 - CLONE of 796218: Clone of 796196: [LIVE]- Delay in display of EBU subtitles are observed during Live viewing -v1.78
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive01127736-provide closed caption data to CORE and insert the CC data on VBI v2.50
CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284
CQ=>ULive01491540 - issue 19 changes on demux PES injection for nonTS phase-2 CI_377
*/

#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdbool.h>
#include <sys/types.h>
#include <string.h>
#include <errno.h>
#include <stdarg.h>
#include "type.h"
#include "hditype.h"
#include "hdievent.h"
#include "ucos.h"
#include "demuxcommon.h"
#include "demuxelementaryfilter.h"
#include "shim_dmx_common.h"
#include "shim_dmx_priv.h"
#include "shim_ip.h"

#ifdef FEATURE_HWESP
#include "drvesprocessor.h"
#endif /* FEATURE_HWESP */

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h"
#endif

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(DPES_SHIM)
XDEBUG_DEFINE_FILE("shim_dmx_es_filter.c", DPES_SHIM)
static const char *shim_ver = "DPES_SHIM 2.0";
SHIM_XDebugLog(dpes,DPES_SHIM)
#endif


#define PES_SUB_STREAM_ID       0xbd
#define PES_PADDING_STREAM_ID   0xbe
#define SHIM_PES_HEADER_LENGTH      (0x06)
#define SHIM_PLAYBACK_BURST_HANDLE_COUNT  (20)  /* 20 iterations */
#define SHIM_PLAYBACK_BURST_HANDLE_DELAY   4 /* 4 ticks */
#define SHIM_TS_PACKET_DATA_LENGTH                 (184) /* 184 bytes of data in a TS Packet + 4 bytes header */
#define TTML_PES_WAIT_FOR_SPACE_DELAY    4 /* 4 ticks */
#define TTML_PES_WAIT_FOR_SPACE_MAX_COUNT 5 /* Retrying for space in PEX_RX buffer will be done for a maximum of 5 times. So max possible delay will be 4 * 5 = 20 ticks. Reconfigure if needed */


int        subtitle_filter_time;
UBYTE      packet_buffer[MAX_PES_PACKET_SIZE];
extern UBYTE      es_buffer[DMX_SUBTITLE_BUFFER_SIZE*16*2];
static void PostPesPacketToCore(SHIM_DMX_ESFILTER_MW_INFO  *mw_info);
extern void shim_dmx_write_pes_fifo(void);
HDI_STATUS dmx_es_filter_set_consumers_run_status(SHIM_DMX_ESFILTER *filter, SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS cons_run_status);
HDI_STATUS dmx_es_filter_get_consumers_run_status(SHIM_DMX_ESFILTER *filter, SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS *pcons_run_status);
extern bool SHIM_IsClockSyncPrimed(DEVICE_NO clkSyncDevice);

#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
extern HDI_STATUS COREGetProducerDevInfo(XCONNECTION xconn, PRODUCER_DEV_TYPE *prod_dev_type, PRODUCER_DEV_SUB_TYPE *prod_sub_type);
#endif /* IP_FRONTEND_SUPPORTED, SHIM_MEMORY_FRONDEND_SUPPORTED */

void SHIM_FreePesFilterBuffer(SHIM_DMX_ESFILTER   *pes_filter);

#ifdef DEMUX_PES_INJECTION_SUPPORT
#define DMX_ESF_FIND_FREE_ES_FILTER(dmx_grp_no, result)                         \
{                                                                                   \
    int loop = 0;                                                                   \
    while(loop < MAX_NUM_ES_FILTERS){                                            \
        if(shim_vdmx[dmx_grp_no].es_filter_data[loop].state == SHIM_DMX_FILTER_CLOSED){  \
            shim_vdmx[dmx_grp_no].es_filter_data[loop].esFilter_id = loop;         \
            result = ( shim_vdmx[dmx_grp_no].es_filter_data + loop );            \
            break;                                                                  \
        }                                                                           \
        loop++;                                                                     \
    }                                                                               \
}


#define DMX_ESF_FIND_ES_FILTER(es_list, mem, result)              \
{                                                                                   \
    SHIM_DMX_ES_FILTER_LIST *_es_list = es_list;                              \
    while(_es_list){                                                              \
        if(_es_list->_##mem   == mem){                                            \
            result = ( _es_list );                                                \
            break;                                                                  \
        }                                                                           \
        _es_list = _es_list->next;                                              \
    }                                                                               \
}
#endif /* DEMUX_PES_INJECTION_SUPPORT */

HDI_STATUS dmx_es_filter_open(int dmx_group_no, SHIM_DMX_ESFILTER **esfilter, SHIM_DMX_FILTER_CONSUMER_TYPE cons_type)
{
   int                open_fd=-1, retval=OK;
   char               es_filter_path[NDS_MAX_DEV_LENGTH];
   SHIM_DMX_ESFILTER  *es_filter;

    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_NTRY, "dmx_group_no     = %d",
                       dmx_group_no);

    if(*esfilter == NULL)
    {
        sprintf(es_filter_path, "%s%d%s", DEMUX_DEVICE_NAME, dmx_group_no, ES_FILTER);
        open_fd  = DEMUX_ES_OPEN(es_filter_path, O_RDWR);
        if(open_fd < 0)
        {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR, "Open of es filter FAILED with error %d",errno);
            return NOT_OK;
        }
        else
        {
            es_filter = DMX_CALLOC(1, sizeof(SHIM_DMX_ESFILTER));
            if (es_filter == NULL)
            {
                DEMUX_ES_CLOSE(open_fd);
                DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR, "Failed to allocate memory of size %d bytes ",sizeof(SHIM_DMX_ESFILTER));
                return NOT_OK;
            }
            es_filter->fd = open_fd;
            es_filter->state = SHIM_DMX_FILTER_OPENED;
            DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_MSG, "ES filter move to opened state");
            *esfilter = es_filter;
        }
    }

    if((cons_type == SHIM_DMX_FILTER_CONSUMER_MW_CORE ||
        cons_type == SHIM_DMX_FILTER_CONSUMER_MW_SHIM ||
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For SCD to configure es filter for CDI client type */
        cons_type == SHIM_DMX_FILTER_CONSUMER_MW_CDI_CLIENT)
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
        && !(*esfilter)->mw_info)
    {
        (*esfilter)->mw_info = DMX_CALLOC(1, sizeof(SHIM_DMX_ESFILTER_MW_INFO));
        if ((*esfilter)->mw_info == NULL)
        {
            DEMUX_ES_CLOSE(open_fd);
            /* TODO Should we free es_filter here */
            DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR, "Failed to allocate memory of size %d bytes ",sizeof(SHIM_DMX_ESFILTER_MW_INFO));
            return NOT_OK;
        }
    }
    (*esfilter)->consumer_type |= cons_type;


    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_XIT, "retal = %d", retval);
    return retval;
}



HDI_STATUS dmx_es_filter_set_bufSize(SHIM_DMX_ESFILTER *es_filter, size_t bufsize)
{
    int retval=OK, rv;
    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_NTRY, "buffer size %d", bufsize);

    rv = DEMUX_ES_IOCTL(es_filter->fd, DEMUX_SET_BUFFER_SIZE,&bufsize);
    if(rv < 0)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR, "DEMUX_SET_BUFFER_SIZE FAILED with error %d",errno);
        retval = NOT_OK;
    }
    else
    {
        es_filter->state = SHIM_DMX_FILTER_BUFFER_ALLOCATED;

        /* BEGIN_IRIS_LIVE_SWESP*/
        /* PURPOSE: To configure esfilter alternate buffer output mode */
#if defined(IRIS_LIVE_SWESP) || defined(SHIM_ENABLE_DAI_SDK_SWESP)
        if(es_filter->mw_info)
#endif /* defined(IRIS_LIVE_SWESP) || defined(SHIM_ENABLE_DAI_SDK_SWESP) */
        /* END_IRIS_LIVE_SWESP */
        {
            es_filter->mw_info->buffer_size = bufsize;
        }
    }

    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_XIT, "retal = %d", retval);
    return retval;
}


HDI_STATUS dmx_es_filter_set_filter(SHIM_DMX_ESFILTER *es_filter, int stream_type, int filter_mode, char *cons_dev_path)
{
    DemuxElementaryfilter demux_elementary_filter;
    int rv, retval = OK;
#ifdef FEATURE_HWESP
    char         *EsProcessorname = NULL;
    SHIM_ESPROCESSOR_DEVICE_SETUP   Devicesetup;
#endif /* FEATURE_HWESP */

    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_NTRY, "stream type %d, filter mode %d cons_dev_path %s", stream_type, filter_mode, cons_dev_path);

#ifdef FEATURE_HWESP
    memset(&Devicesetup, 0, sizeof (Devicesetup));
    Devicesetup.EsFilterFd  = es_filter->fd;

    switch(es_filter->consumer_type)
    {
        case SHIM_DMX_FILTER_CONSUMER_AUDIO_DECODER:
        case SHIM_DMX_FILTER_CONSUMER_VIDEO_DECODER:
        {
            Devicesetup.ESF_ConsumerType = \
                ((es_filter->consumer_type == SHIM_DMX_FILTER_CONSUMER_VIDEO_DECODER) ? \
                    SHIM_ESPROCESSOR_PES_TYPE_VIDEO : SHIM_ESPROCESSOR_PES_TYPE_AUDIO);
            strncpy(Devicesetup.consumer_devname, cons_dev_path,(strlen(cons_dev_path) + 1));
            EsProcessorname = SHIM_ESProcessor_DeviceSetup(Devicesetup);
            demux_elementary_filter.outputDevice.length = strlen(EsProcessorname)+1;
            demux_elementary_filter.outputDevice.name = EsProcessorname;
        }
        break;

        default:
        {
            demux_elementary_filter.outputDevice.length = strlen(cons_dev_path)+1;
            demux_elementary_filter.outputDevice.name = cons_dev_path;
        }
    }
#else
    demux_elementary_filter.outputDevice.length = strlen(cons_dev_path)+1;
    demux_elementary_filter.outputDevice.name = cons_dev_path;
#endif /* FEATURE_HWESP */
    demux_elementary_filter.filterMode = filter_mode;
    demux_elementary_filter.streamType = stream_type;

    rv = DEMUX_ES_IOCTL(es_filter->fd, DEMUX_ELEMENTARYFILTER_SET_FILTER,&demux_elementary_filter);
    if(rv < 0)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR, "DEMUX_ELEMENTARYFILTER_SET_FILTER FAILED with error %d",errno);
        retval = NOT_OK;
    }
    else
    {
        es_filter->state = SHIM_DMX_FILTER_STOPPED;
        es_filter->filterMode = filter_mode;
        es_filter->streamType = stream_type;
    }
    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_XIT, "retal = %d", retval);

    return retval;
}


HDI_STATUS dmx_es_filter_start_stop_filter(SHIM_DMX_ESFILTER *es_filter, int mode)
{
    int rv, retval = OK;

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_NTRY, "p_es_filter %p, mode %d", es_filter, mode);

    if(es_filter)
    {
        if(mode == 1)
        {
            if(es_filter->state != SHIM_DMX_FILTER_RUNNING)
            {
                rv = DEMUX_ES_IOCTL(es_filter->fd, DEMUX_START,NULL);
                if(rv < 0)
                {
                    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR, "DEMUX_START FAILED with error %d",errno);
                    retval = NOT_OK;
                }
                else
                {
                    es_filter->state = SHIM_DMX_FILTER_RUNNING;
                }
            }
        }
        else
        {
            if(es_filter->state != SHIM_DMX_FILTER_STOPPED)
            {
                rv = DEMUX_ES_IOCTL(es_filter->fd, DEMUX_STOP,NULL);
                if(rv < 0)
                {
                    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_MSG, "DEMUX_STOP FAILED with error %d",errno);
                    retval = NOT_OK;
                }
                else
                {
                es_filter->state = SHIM_DMX_FILTER_STOPPED;
                }
            }
        }
    }
    else
    {
        retval = NOT_OK;
    }

    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_XIT, "retal = %d", retval);

    return retval;
}


HDI_STATUS  dmx_es_filter_set_filterId_filterQualifier_vdemuxNo(SHIM_DMX_ESFILTER *es_filter, int pes_data_filter_id, int filter_qualifier, int vdemux_no)
{
    int retval = OK;

    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_NTRY, "pes_data_filter_id %d, filter_qualifier %d", pes_data_filter_id, filter_qualifier);

    if(es_filter->mw_info)
    {
        es_filter->mw_info->pes_filter_id = pes_data_filter_id;
        es_filter->mw_info->filter_qualifier = filter_qualifier;
        es_filter->mw_info->demux_no = vdemux_no;
    }
    else
    {
        retval = NOT_OK;
    }

    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_XIT, "retal = %d", retval);

    return retval;
}

HDI_STATUS dmx_es_filter_attach_tpid(SHIM_DMX_ESFILTER *filter, uint8_t tpid_id)
{
    int retval=OK, rv;

    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_NTRY,"device with fd %d tpid_id %d", filter->fd, tpid_id);
    rv = DEMUX_ES_IOCTL(filter->fd, DEMUX_ATTACH_TPIDFILTER,&tpid_id);
    if(rv < 0)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR, "IOCTL DEMUX_ATTACH_TPIDFILTER failed err = %d", errno);
        retval = NOT_OK;
    }
    else
    {
        filter->state = SHIM_DMX_FILTER_ATTACHED;

        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_MSG, "DEVICE_CHAIN consumer_type[%d],tpid_id[%d] \n",
			filter->consumer_type, tpid_id);
        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_MSG, "ES filter move to attached state");
    }
    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_XIT,"retval %d", retval);

    return retval;
}

#ifdef DEMUX_PES_INJECTION_SUPPORT
HDI_STATUS dmx_find_esfilter_and_attach_tsChannel(int dmx_group_no, int tschannel_no, USHORT streamId, SHIM_DMX_ESFILTER *esFilterParam, char *cons_dev_path)
{
    int                  retval, new_esFilter=0;
    SHIM_DMX_TSCHANNEL  *tschannel=NULL;
    SHIM_DMX_ESFILTER *esFilter=NULL;
    OS_EVENT             *filter_sem = NULL, *tpid_sem=NULL;
    UBYTE                 os_err;

    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_NTRY, "dmx_group_no  = %d, tschannel_no %d",dmx_group_no, tschannel_no);
    do
    {
	    retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no, &tschannel);

	    if(retval != OK)
	    {
	        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
	        retval=NOT_OK;
	        break;
	    }

	    filter_sem = tschannel->es_sem;

	    OSSemPend(filter_sem, 0, &os_err);

	    /* pass pointer to the beginning of tpid list in the demux group as arg to the below function */
	    esFilter = shim_vdmx[dmx_group_no].es_filter_data;

	    retval = dmx_tschannel_find_esFilter(tschannel, streamId, &esFilter);

	    if(retval != OK)
	    {
	      DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MSG, "Warning dmx_tschannel_find_esFilter() Failed May be first time pid set");
	      retval = OK;
	    }

	    if(esFilter == NULL)
	    {
	         tpid_sem = shim_vdmx[dmx_group_no].tpid_sem; //use this directly instead using another variable

	          OSSemPend(tpid_sem, 0, &os_err); //try to move this inside macro
	          DMX_ESF_FIND_FREE_ES_FILTER(dmx_group_no, esFilter);
	          OSSemPost(tpid_sem);

	          if(!esFilter)
	          {
	              DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR, "esFilter is not vaild");
	              DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_XIT, "returning NOT_OK");
	              //post semaphores here.. but move this return to bottom
	              OSSemPost(filter_sem);
	              retval=NOT_OK;
	              break;
	          }  //use else here

		  esFilter->fd  = esFilterParam->fd;

		  esFilter->consumer_type  = esFilterParam->consumer_type;
		  esFilter->filterMode  = esFilterParam->filterMode;
		  esFilter->streamType  = esFilterParam->streamType;
		  esFilter->mw_info  = esFilterParam->mw_info;
		  esFilter->Cons_RunStatus  = esFilterParam->Cons_RunStatus;

	         retval = dmx_es_filter_attach_tschannel(esFilter,tschannel_no);
		  //esFilter->tschannel_id
		  //esFilter->state

	         retval = dmx_es_filter_set_streamId(esFilter, streamId, cons_dev_path);
	        if(retval != OK)
	        {
	            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_set_streamId() FAILED");
	            if (retval =  dmx_es_filter_close (esFilter, -1) != OK )
	            {
	               DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_close() FAILED");
	            }
	            OSSemPost(filter_sem);
	            retval=NOT_OK;
	            break;
	        }

	         new_esFilter=1;
	    }

	    if(new_esFilter)
	    {
	         retval = dmx_tschannel_add_esFilter(tschannel, esFilter->esFilter_id, streamId);
	         if(retval != OK)
	         {
	            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_add_esFilter() FAILED");
	            OSSemPost(filter_sem);
	            return NOT_OK;
	         }
	    }

	    OSSemPost(filter_sem);
    }while(0);

    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_XIT,"returning retval %d",retval);
    return retval;

}

HDI_STATUS dmx_es_filter_attach_tschannel(SHIM_DMX_ESFILTER *filter, int tschannel_no)
{
    int      retval;
    uint8_t u8tschannel_no;

    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_NTRY, "device with fd %d tschannel_no %d",filter->fd, tschannel_no);

    u8tschannel_no =  (uint8_t)tschannel_no;

    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_MSG, "Attaching the es filter to tschannel no %d", tschannel_no);

    //attach the es fitler to tschannel
    retval = DEMUX_ES_IOCTL(filter->fd, DEMUX_ATTACH_TSCHANNEL, &u8tschannel_no);

    if(retval == -1){
        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR, "IOCTL DEMUX_ATTACH_TSCHANNEL failed err = %d", errno);

        if ((retval =  dmx_es_filter_close(filter, -1)) != OK )
        {
           DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_close() FAILED");
        }

        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_XIT, "returning NOT_OK");
        return SHIM_DMX_NOT_OK;
    }

    filter->tschannel_id = tschannel_no;
    filter->state = SHIM_DMX_FILTER_ATTACHED;

    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_MSG, "TPID filter move to attached state");
    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_XIT, "returning %d", retval);
    return retval;
}


HDI_STATUS dmx_es_filter_set_streamId(SHIM_DMX_ESFILTER *filter, USHORT streamId, char *cons_dev_path)
{
    int      retval;
   DemuxElementaryfilterPESSetFilter filterPES;

    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_NTRY, "device with fd %d tschannel_no %d",filter->fd, tschannel_no);

    filterPES.streamId = (uint8_t)streamId;
    filterPES.outputDevice.name = cons_dev_path;
    filterPES.outputDevice.length = strlen(cons_dev_path);

    retval = DEMUX_ES_IOCTL(filter->fd, DEMUX_ELEMENTARYFILTER_PES_SET_FILTER, &filterPES);
    if(retval == -1){
        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR, "IOCTL DEMUX_ELEMENTARYFILTER_PES_SET_FILTER failed err = %d", errno);
        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_XIT, "returning NOT_OK");
        return SHIM_DMX_NOT_OK;
    }

    filter->state = SHIM_DMX_FILTER_STOPPED;
    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_MSG, "TPID filter move to attached state");
    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_XIT, "returning %d", retval);
    return retval;
}

HDI_STATUS dmx_tschannel_get_esFilter_of_consumer_filter(SHIM_DMX_TSCHANNEL *tschannel, SHIM_DMX_FILTER_CONSUMER_TYPE filter_cons_type, int pes_data_filter_id, SHIM_DMX_ESFILTER **esfilter)
{
  SHIM_DMX_ES_FILTER_LIST *esFilter_list = NULL;
  int retval=OK;
  int found = 0;

  DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_NTRY," SHIM_DMX_FILTER_CONSUMER_TYPE=%d,pes_data_filter_id=%d",filter_cons_type,pes_data_filter_id);

  if (tschannel->ts_mode != DEMUX_TS_MODE_MPEG_PES)
 {
         DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "invalid Ts Mode");
 	return NOT_OK;
 }

  for(esFilter_list=tschannel->es_list; esFilter_list != NULL; esFilter_list=esFilter_list->next)
  {
       retval = dmx_es_filter_match_filter(*esfilter+esFilter_list->esFilterId, filter_cons_type, pes_data_filter_id, &found);
       if(retval != OK)
       {
         DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tpid_match_consumer_filter() FAILED");
       }

       if(found)
       {
         *esfilter = *esfilter+esFilter_list->esFilterId;
         break;
       }
  }

  if(esFilter_list == NULL)
  {
      *esfilter = NULL;
  }

  DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_XIT, "returning %d", retval);
  return retval;
}

#endif /* DEMUX_PES_INJECTION_SUPPORT */

HDI_STATUS dmx_es_filter_match_filter(SHIM_DMX_ESFILTER *es_filter, SHIM_DMX_FILTER_CONSUMER_TYPE cons_type, int pes_data_filter_id, int *found)
{
    int retval = OK;

    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_NTRY, "Consumer type = %d, Pes data filter id = %d",cons_type,pes_data_filter_id);

    if(es_filter)
    {
        *found=0;
        if(cons_type & es_filter->consumer_type)
        {
            if(pes_data_filter_id == -1 || pes_data_filter_id == es_filter->mw_info->pes_filter_id)
            {
                *found = 1;
            }
        }
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR, "NULL pointer");
        retval = NOT_OK;
    }
    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_XIT,"retval %d", retval);

    return retval;
}

HDI_STATUS dmx_es_filter_get_consumers(SHIM_DMX_ESFILTER *filter, SHIM_DMX_FILTER_CONSUMER_TYPE *cons_types)
{
    int retval = OK;
    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_NTRY, "");

    if(!filter)
    {
        retval = NOT_OK;
    }
    else
    {
        *cons_types = filter->consumer_type;
        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_MSG,"filter->consumer_type %d", filter->consumer_type);
    }
    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_XIT,"retval %d", retval);

    return retval;
}
HDI_STATUS dmx_es_filter_set_consumers(SHIM_DMX_ESFILTER *filter, SHIM_DMX_FILTER_CONSUMER_TYPE cons_types)
{
    int retval = OK;
    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_NTRY, "");

    if(!filter)
    {
        retval = NOT_OK;
    }
    else
    {
        filter->consumer_type = cons_types;
        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_MSG,"filter->consumer_type %d", filter->consumer_type);
    }
    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_XIT,"retval %d", retval);

    return retval;
}

/******************************************************************************
 * Function    :  dmx_es_filter_set_consumers_run_status
 * Description :  This api is for setting the consumer running status of the es filter
 *                and this will be useful to track of two consumer intereseted in same
 *                es filter.
 * Inputs      :  SHIM_DMX_ESFILTER *filter
 *                SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS *pcons_run_status
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS dmx_es_filter_set_consumers_run_status(SHIM_DMX_ESFILTER *filter, SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS cons_run_status)
{
    HDI_STATUS retval = OK;
    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_NTRY, "");

    if(!filter)
    {
        retval = NOT_OK;
    }
    else
    {
        filter->Cons_RunStatus = cons_run_status;
        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_MSG,"filter->Cons_RunStatus %d", filter->Cons_RunStatus);
    }
    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_XIT,"retval %d", retval);

    return retval;
}

/******************************************************************************
 * Function    :  dmx_es_filter_get_consumers_run_status
 * Description :  This api is for getting the consumer running status of the es filter
 *                and this will be useful to track of two consumer interested in same
 *                es filter.
 * Inputs      :  SHIM_DMX_ESFILTER *filter
 *                SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS *pcons_run_status
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS dmx_es_filter_get_consumers_run_status(SHIM_DMX_ESFILTER *filter, SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS *pcons_run_status)
{
    HDI_STATUS retval = OK;
    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_NTRY, "");

    if(!filter)
    {
        retval = NOT_OK;
    }
    else
    {
        *pcons_run_status = filter->Cons_RunStatus;
        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_MSG,"filter->Cons_RunStatus %d", filter->Cons_RunStatus);
    }
    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_XIT,"retval %d", retval);

    return retval;
}

HDI_STATUS dmx_es_filter_get_state(SHIM_DMX_ESFILTER *filter, SHIM_DMX_FILTER_STATE *state)
{
    int retval = OK;
    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_NTRY, "");

    if(filter && state)
    {
        *state = filter->state;
    }
    else
    {
        retval = NOT_OK;
    }
    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_XIT,"retval %d", retval);

    return retval;
}

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For SCD to set owning xconnection */
void dmx_es_filter_set_owning_xcon(SHIM_DMX_ESFILTER *p_esfilter, XCONNECTION xconnection)
{
   DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_IMP_MSG, "set owner XCON %u for p_esfilter %p with fd %d",
             xconnection, p_esfilter, p_esfilter->fd);

   p_esfilter->owning_xcon = xconnection;
}
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

HDI_STATUS dmx_es_filter_close(SHIM_DMX_ESFILTER *filter, int filter_cons_type)
{
    int retval=OK, close_anyway=0;
    HDI_STATUS status = OK;
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For SCD to handle closing of es filters */
    int tschannel_no = 0;
    int dmx_group_no = 0;
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
    UBYTE err;

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_NTRY, "about to close es filter %p", filter);

    if(!filter)
    {
        retval = NOT_OK;
    }
    else
    {
        if(filter_cons_type == -1)
        {
            close_anyway = 1;
        }

        if( close_anyway || filter->consumer_type == filter_cons_type)
        {
            if(filter->state != SHIM_DMX_FILTER_STOPPED)
            {
                retval = DEMUX_ES_IOCTL(filter->fd, DEMUX_STOP,NULL);
                if(retval < 0)
                {
                    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_MSG, "DEMUX_STOP FAILED with error %d",errno);
                    retval = NOT_OK;
                }
                else
                {
                    filter->state = SHIM_DMX_FILTER_STOPPED;
                }

                if ((filter->consumer_type &  SHIM_DMX_FILTER_CONSUMER_MW_CORE) \
                    || (filter->consumer_type &  SHIM_DMX_FILTER_CONSUMER_MW_SHIM)
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For SCD to configure es filter for CDI client type */
                    || (filter->consumer_type & SHIM_DMX_FILTER_CONSUMER_MW_CDI_CLIENT))
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

                {
                    shim_dmx_write_pes_fifo();
                    filter->Cons_RunStatus = SHIM_DMX_ESFILTER_CONSUMER_NOT_RUNNING;
                    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_MSG, "PES filter stopped and removed from polltable");
                }
            }
            retval = DEMUX_ES_CLOSE(filter->fd);
            if(retval == -1)
            {
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "CLOSE failed error no %d", errno);
                retval = NOT_OK;
            }
            else
            {
                if(filter->mw_info)
                {
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For SCD to handle es filter buffer size */
                    VALIDATE_DMX_TSCHANNEL_NO(filter->mw_info->demux_no);
                    DMX_MAIN_FORMULATE_TSCHANNEL_NO(filter->mw_info->demux_no, tschannel_no, dmx_group_no);

                    /* call to this function must be protected by shim_vdmx[dmx_group_no].ts_sem
                       in case mw_info member is set with valid info */

                    /* subtract from used pool since esfilter is going to be closed */
                    shim_vdmx[dmx_group_no].AllocatedelemenfilterBuffPoolsize -=
                                                            filter->mw_info->buffer_size;

                    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_IMP_MSG,
                              "ESFILTER MaxPoolSize %u, AllocatedPoolSize is %u after freeing %u bytes",
                              shim_vdmx[dmx_group_no].MaxelemenfilterBuffPoolsize,
                              shim_vdmx[dmx_group_no].AllocatedelemenfilterBuffPoolsize,
                              filter->mw_info->buffer_size);

                    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_MSG, "Freeing mw_info");
                    free(filter->mw_info);
                    filter->mw_info = NULL;
                }
                else
                {
                    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_LOW_MSG, "mw_info is NULL");
                }
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

                free(filter);
            }
        }
        else
        {
            if (filter_cons_type & SHIM_DMX_FILTER_CONSUMER_MW_CORE)
            {
                filter ->Cons_RunStatus &=(~SHIM_DMX_ESFILTER_CONSUMER_CORE_RUNNING);
                retval = dmx_es_filter_set_filterId_filterQualifier_vdemuxNo(filter, 0, 0, INVALID_VDEMUX_ID);
                if(retval != OK)
                {
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_es_filter_set_filterId_filterQualifier_vdemuxNo FAILED");
                }
                DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_MSG,"Middle ware info freed Cons run status changed:%d",filter ->Cons_RunStatus);
            }
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For SCD to update running status */
            else if (filter_cons_type & SHIM_DMX_FILTER_CONSUMER_MW_CDI_CLIENT)
            {
                filter->Cons_RunStatus &= (~SHIM_DMX_ESFILTER_CONSUMER_MW_RUNNING);
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MSG, "Cons run status changed:%d",
                          filter->Cons_RunStatus);
            }
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
            else if (filter_cons_type & SHIM_DMX_FILTER_CONSUMER_MW_SHIM)
            {
                filter ->Cons_RunStatus &=(~SHIM_DMX_ESFILTER_CONSUMER_SHIM_RUNNING);
                DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_MSG,"Cons run status changed:%d",filter ->Cons_RunStatus);
            }
            else
            {
                DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR,"filter_cons_type %d", filter_cons_type);
            }

            filter->consumer_type -= filter_cons_type;
            DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_MSG,"Consumer type changed:%d",filter->consumer_type);
        }

    }

    if ( OK != retval )
    {
        status = NOT_OK;
    }

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_XIT, "returning %d", status);
    return status;
}

extern HDI_STATUS HandleValidPesPackets(SHIM_DMX_ESFILTER   *pes_filter,
                                        UBYTE               *pes_buffer,
                                        uint32_t            read_data_length,
                                        int                 common_es_filter){
    ULONG packet_length=0;
    PACKET_TRANSFER_PARAMS bufferParams;
    int unread_data_length;
    UBYTE *esBuffer;
    int retval=NOT_OK, bufStatus;
    SHIM_DMX_ESFILTER_MW_INFO       *mw_info=pes_filter->mw_info;
    static BOOLEAN bSkipPESpacket = FALSE;
#ifdef HANDLE_PLAYBACK_BURST
    int count=0;
#endif
    uint32_t retry_count = 0;

#ifdef SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING
#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
    DEVICE_NO clkSyncIndex = 0xFF;
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
#endif /* SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING */

#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
    PRODUCER_DEV_TYPE prod_dev_type;
    PRODUCER_DEV_SUB_TYPE prod_sub_type;
#endif

    DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_FUNCTION_ENTRY, "PES : read data %d, remaining length %d, common filter %d, filter_qual = %d",
                            read_data_length,
                            mw_info->remaining_length,
                            common_es_filter,
                            mw_info->filter_qualifier);


    subtitle_filter_time = OSTimeGet();

    do
    {
        unread_data_length = read_data_length;
        esBuffer = pes_buffer;

        if( (mw_info->remaining_length != 0) \
            && ( bSkipPESpacket == TRUE ) )
        {
            if ( unread_data_length > mw_info->remaining_length )
            {
                unread_data_length -= mw_info->remaining_length;
                esBuffer += mw_info->remaining_length;
                mw_info->remaining_length = 0;
                mw_info->packet_length= 0;
                bSkipPESpacket = FALSE;
                DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_ERROR,"Clock not primed Skipping PES packet");
            }
            else
            {
                DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_ERROR,"Clock not primed Skipping PES packet");
                mw_info->remaining_length -= unread_data_length;
                unread_data_length = 0;
                retval=OK;
            }
        }
        else
        {
            if(mw_info->remaining_length != 0)
            {
                /*packet length is not available*/
                if(mw_info->remaining_length > -SHIM_PES_HEADER_LENGTH && mw_info->remaining_length < 0)
                {
                    int remaining_length = -mw_info->remaining_length;

                    unread_data_length += remaining_length;
                    esBuffer -= remaining_length;
                    memcpy(esBuffer, mw_info->buf,remaining_length);
                    mw_info->remaining_length = 0;
                }
                else
                {
                    if(mw_info->remaining_length > read_data_length)
                    {
                        if(read_data_length < mw_info->bufferParams.main_transfer_size){
                            memcpy(mw_info->bufferParams.write_p, esBuffer, read_data_length);
                            mw_info->bufferParams.write_p += read_data_length;
                            mw_info->bufferParams.main_transfer_size -= read_data_length;
                            mw_info->remaining_length -= read_data_length;
                        }
                        else
                        {
                            if(mw_info->bufferParams.main_transfer_size != 0)
                            {
                                memcpy(mw_info->bufferParams.write_p,
                                        esBuffer,
                                        mw_info->bufferParams.main_transfer_size);
                                esBuffer += mw_info->bufferParams.main_transfer_size;
                                read_data_length -= mw_info->bufferParams.main_transfer_size;
                                mw_info->remaining_length -= mw_info->bufferParams.main_transfer_size;
                                mw_info->bufferParams.main_transfer_size = 0;
                            }
                            if(mw_info->bufferParams.additional_transfer_size != 0 && read_data_length > 0){
                                DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_DEBUG_MSG,"additional_transfer_size=%d",mw_info->bufferParams.additional_transfer_size);
                                memcpy(mw_info->bufferParams.buffer_start_p,
                                        esBuffer,
                                        read_data_length);
                                mw_info->bufferParams.buffer_start_p+=read_data_length;
                                mw_info->remaining_length -= read_data_length;
                                mw_info->bufferParams.additional_transfer_size -= read_data_length;
                            }
                        }
                        unread_data_length = 0;
                        retval = OK;
                        break;
                    }
                    else
                    {
                        /*some data of the packet is in the buffer*/
                        if(mw_info->bufferParams.main_transfer_size !=0)
                        {
                            memcpy(mw_info->bufferParams.write_p,
                                    esBuffer,
                                    mw_info->bufferParams.main_transfer_size);
                            esBuffer+=mw_info->bufferParams.main_transfer_size;
                        }
                        if(mw_info->bufferParams.additional_transfer_size != 0)
                        {
                            memcpy(mw_info->bufferParams.buffer_start_p,
                                    esBuffer,
                                    mw_info->bufferParams.additional_transfer_size);
                            esBuffer+=mw_info->bufferParams.additional_transfer_size;
                        }

                        PostPesPacketToCore(mw_info);
#ifdef SHIM_TELETEXT_INSERTION_ON_VBI
                        if(common_es_filter)
                        {
                            if(mw_info->temp_bufferParams.main_transfer_size >= mw_info->packet_length)
                            {
                                DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_DEBUG_MSG,"packet length=%d, main transfer size=%d",mw_info->packet_length,mw_info->temp_bufferParams.main_transfer_size);
                                ProcessPesPacket(mw_info->buffer_start, mw_info->packet_length);
                            }
                            else
                            {
                                if(mw_info->packet_length > MAX_PES_PACKET_SIZE)
                                {
                                   DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_ERROR, "packet_length %d, is more than max PES packet size",
                                        mw_info->packet_length);
                                }
                                else
                                {
                                    DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_DEBUG_MSG,"packet length=%d , main transfer size=%d",mw_info->packet_length,mw_info->temp_bufferParams.main_transfer_size);
                                    if(mw_info->temp_bufferParams.main_transfer_size != 0)
                                    {
                                        memcpy(packet_buffer,
                                           mw_info->temp_bufferParams.write_p,
                                           mw_info->temp_bufferParams.main_transfer_size);
                                    }
                                    if(mw_info->temp_bufferParams.additional_transfer_size != 0)
                                    {
                                        memcpy(&packet_buffer[mw_info->temp_bufferParams.main_transfer_size],
                                            mw_info->temp_bufferParams.buffer_start_p,
                                            mw_info->temp_bufferParams.additional_transfer_size);
                                    }
                                    ProcessPesPacket(packet_buffer, mw_info->packet_length);
                                }
                            }
                        }
#endif/*SHIM_TELETEXT_INSERTION_ON_VBI*/


#ifdef HANDLE_PLAYBACK_BURST
                        count++;
                        if(count>=SHIM_PLAYBACK_BURST_HANDLE_COUNT)
                        {
                            OSTimeDly(SHIM_PLAYBACK_BURST_HANDLE_DELAY);
                            count=0;
                        }
#endif
                        unread_data_length -= mw_info->remaining_length;
                        mw_info->remaining_length = 0;
                    }
                }
            }
        }

        while(unread_data_length >= SHIM_PES_HEADER_LENGTH)
        {
            if((esBuffer[0]==0) && (esBuffer[1]==0) && ( esBuffer[2]==1)
            &&(esBuffer[3] == PES_SUB_STREAM_ID || esBuffer[3] == PES_PADDING_STREAM_ID ))
            {
                packet_length = ((esBuffer[4] << 8) | esBuffer[5]);
                packet_length=packet_length+6;
                mw_info->packet_length = packet_length;
                mw_info->remaining_length = 0;
                if(packet_length > MAX_PES_PACKET_SIZE )
                {
                    mw_info->packet_length = 0;
                    mw_info->remaining_length = 0;
                    retval = OK;
                    break;
                }

#if (defined(IP_FRONTEND_SUPPORTED)  || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
                DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_DEBUG_MSG,"mw_info->xconnection = %d",mw_info->xconnection);
                retval =  COREGetProducerDevInfo(
                        mw_info->xconnection,
                        &prod_dev_type,
                        &prod_sub_type);

                if (OK != retval )
                {
                    DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_ERROR, "COREGetProducerDevInfo failed xconnection %d", mw_info->xconnection);
                }
#endif/*#if (defined(IP_FRONTEND_SUPPORTED)  || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))*/

#ifdef SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING

#if (defined(IP_FRONTEND_SUPPORTED)  || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
                /* Some times, TTML subtitles for the entire content is delivered at the beginning itself and
                   SHIM_IsClockSyncPrimed check will not be true at that time. This was resulting in
                   skipping of TTML PES packets. because of this, subtitles for the entire content will be lost.
                   We should not skip PES packets for TTML subtitles since the entire subtitle can be delivered at the beginning itself. */
                if ((prod_dev_type == PDT_MEMORYFRONTEND )
                    && (prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS || prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS_SECURE))
                {
                    bSkipPESpacket = FALSE;
                }
                else
#endif /* #if (defined(IP_FRONTEND_SUPPORTED)  || defined(SHIM_MEMORY_FRONDEND_SUPPORTED)) */
                {

#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
                    clkSyncIndex =  SHIM_FetchClockSyncDeviceNr(mw_info->demux_no);
                    DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_DEBUG_MSG,"clkSyncIndex : %d",clkSyncIndex);

                    if (( clkSyncIndex != 0xFF) && (TRUE != SHIM_IsClockSyncPrimed ( (DEVICE_NO) clkSyncIndex ) ))
#else  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
                    if ( TRUE != SHIM_IsClockSyncPrimed ( 0 ) ) /* VEDHA : todo, change with clockSyncIndex */
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
                    {
                        bSkipPESpacket = TRUE;
                    }
                    else
                    {
                        bSkipPESpacket = FALSE;
                    }
                }
#endif /* SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING */

                if ( FALSE == bSkipPESpacket )
                {
                    bufStatus = CORERequestPesTransferXt(mw_info->demux_no, mw_info->pes_filter_id,
                    mw_info->filter_qualifier, packet_length, &bufferParams);

#if (defined(IP_FRONTEND_SUPPORTED)  || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
                    if(bufStatus == NO_SPACE)
                    {
                       if ((prod_dev_type == PDT_MEMORYFRONTEND )
                        && (prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS || prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS_SECURE))
                      {
                        do
                        {
                            DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_ERROR, "NO SPACE available in the buffer to copy the pes data, retry after %d ticks!!!", TTML_PES_WAIT_FOR_SPACE_DELAY);
                            OSTimeDly(TTML_PES_WAIT_FOR_SPACE_DELAY);

                            bufStatus = CORERequestPesTransferXt(mw_info->demux_no, mw_info->pes_filter_id,
                                mw_info->filter_qualifier, packet_length, &bufferParams);

                            retry_count++;
                            /* Adding a timeout check here..*/
                            if(retry_count >= TTML_PES_WAIT_FOR_SPACE_MAX_COUNT)
                            {
                                DEMUX_PES_DBG(FEATURE_PES_PROCESS, LOG_ERROR, "TTML_PES_WAIT_FOR_SPACE_MAX_COUNT(5) reached. Exiting from wait. Total retry_time = %lu ms. May cause problem for subtitle!!!", (retry_count * TTML_PES_WAIT_FOR_SPACE_DELAY * 10));
                                break;
                            }
                        } while( (bufStatus == NO_SPACE) && (false == HDISHIM_TTML_SUBTITLE_Get_Disable_Status()) );
                      }
                    }
#endif /* #if (defined(IP_FRONTEND_SUPPORTED)  || defined(SHIM_MEMORY_FRONDEND_SUPPORTED)) */

                    if(bufStatus == OK)
                    {
                        mw_info->bufferParams = mw_info->temp_bufferParams = bufferParams;
                        mw_info->buffer_start = bufferParams.write_p;

                        if(packet_length > unread_data_length)
                        {
                            //incomplete packet, but packet length is available
                            mw_info->remaining_length = packet_length - unread_data_length;
                            if(unread_data_length <= bufferParams.main_transfer_size)
                            {
                                memcpy(bufferParams.write_p, esBuffer, unread_data_length);
                                mw_info->bufferParams.write_p+=unread_data_length;
                                mw_info->bufferParams.main_transfer_size -= unread_data_length;
                            }
                            else
                            {
                                memcpy(bufferParams.write_p, esBuffer, bufferParams.main_transfer_size);
                                unread_data_length -= bufferParams.main_transfer_size;
                                esBuffer+= bufferParams.main_transfer_size;
                                memcpy(bufferParams.buffer_start_p, esBuffer, unread_data_length);
                                mw_info->bufferParams.main_transfer_size = 0;
                                mw_info->bufferParams.buffer_start_p+= unread_data_length;
                                mw_info->bufferParams.additional_transfer_size -= unread_data_length;
                            }
                            retval = OK;
                            break;
                        }
                        if(bufferParams.main_transfer_size != 0)
                        {
                            memcpy(bufferParams.write_p, esBuffer, bufferParams.main_transfer_size);
                            esBuffer+=bufferParams.main_transfer_size;
                        }
                        if(bufferParams.additional_transfer_size != 0)
                        {
                            memcpy(bufferParams.buffer_start_p, esBuffer, bufferParams.additional_transfer_size);
                            esBuffer+=bufferParams.additional_transfer_size;
                        }

                        PostPesPacketToCore(mw_info);

#ifdef SHIM_TELETEXT_INSERTION_ON_VBI
                        if(common_es_filter)
                        {
                            ProcessPesPacket(&esBuffer[-packet_length],packet_length);
                        }
#endif /* SHIM_TELETEXT_INSERTION_ON_VBI */


#ifdef HANDLE_PLAYBACK_BURST
                        count++;
                        if(count>=20)
                        {
                            OSTimeDly(4);
                            count=0;
                        }
#endif
                        unread_data_length -= packet_length;
                        mw_info->packet_length= 0;
                        mw_info->remaining_length = 0;

                    }
                    else
                    {
                        if(bufStatus == FILTER_ID_MISMATCH)
                        {
                            DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_ERROR, "Filter ID of this PES packet is not valid anymore..,mw_info->filter_qualifier = %d", mw_info->filter_qualifier);
                        }
                        else
                        {
                            DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_ERROR, "Buffer is not allocated by Core");
                        }
                        mw_info->remaining_length = 0;

                        DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_FUNCTION_EXIT, "returning NOT_OK");

                        return NOT_OK;
                    }
                }
                else
                {
                    if(packet_length < unread_data_length)
                    {
                        /*Skipping the PES packet*/
                        unread_data_length -= packet_length;
                        esBuffer += packet_length;
                        mw_info->packet_length= 0;
                        mw_info->remaining_length = 0;
                        bSkipPESpacket = FALSE;
                        DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_ERROR,"Clock Not Primed Skipping PES packet");
                    }
                    else
                    {
                        /*Partial PES packet moving to next data read*/
                        mw_info->remaining_length =     packet_length - unread_data_length;
                        retval = OK;
                        break;
                    }
                }

            }
            else
            {
                mw_info->remaining_length = 0;
                /*PostPesPacketCorruptEvent(mw_info->demux_no,
                        mw_info->pes_filter_id,mw_info->filter_qualifier);*/
                retval = OK;
                if(unread_data_length > SHIM_TS_PACKET_DATA_LENGTH)
                {
                    unread_data_length -= SHIM_TS_PACKET_DATA_LENGTH;
                    esBuffer+= SHIM_TS_PACKET_DATA_LENGTH;
                }
                else
                {
                    break;
                }
            }
        }
        if(retval != OK)
        {
            if(unread_data_length == 0)
            {
                retval = OK;
            }
            else
            {
                if(unread_data_length > 0 && unread_data_length < SHIM_PES_HEADER_LENGTH)
                {
                    memcpy(mw_info->buf, esBuffer, unread_data_length);
                    mw_info->remaining_length = -unread_data_length;
                    mw_info->packet_length = 0;
                    retval = OK;
                }
            }
        }
    }while(FALSE);

    DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_FUNCTION_EXIT, "status %d", retval);
    return retval;
}

static void PostPesPacketToCore(SHIM_DMX_ESFILTER_MW_INFO  *mw_info)
{

    HDI_PL_PES_PACKET_COMPLETE_XT pes_packet_complete_pl;
    DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_FUNCTION_ENTRY, "");


    DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_DEBUG_MSG, "Time[%d]--PES : Posting the packets to core",OSTimeGet());

    COREPesTransferredXt(mw_info->demux_no, mw_info->pes_filter_id, mw_info->filter_qualifier);
    pes_packet_complete_pl.device_no = mw_info->demux_no;
    pes_packet_complete_pl.filter_qualifier = mw_info->filter_qualifier;
    pes_packet_complete_pl.pes_data_filter_id = mw_info->pes_filter_id;
    pes_packet_complete_pl.transfer_start_p = mw_info->buffer_start;
    pes_packet_complete_pl.number_bytes_transferred= mw_info->packet_length;
    if(pes_packet_complete_pl.number_bytes_transferred != 0)
    {
        OSQPostToCore(HDI_EV_PES_PACKET_COMPLETE_XT, &pes_packet_complete_pl, sizeof(pes_packet_complete_pl));
    }
    DEMUX_PES_DBG(FEATURE_PES_PROCESS,LOG_FUNCTION_EXIT, "returning..");
    return;
}

/******************************************************************************
 * Function    :  SHIM_FreePesFilterBuffer
 * Description :  This api is for flushing the PES buffer collecting the data through the given PES filter.
 * Inputs      :  SHIM_DMX_ESFILTER   *pes_filter
 *
 * Ouputs      :  None
 * Returns     :  None
 ******************************************************************************/
void SHIM_FreePesFilterBuffer(SHIM_DMX_ESFILTER   *pes_filter)
{
    size_t buffer_level,read_length;
    SHIM_DMX_ESFILTER_MW_INFO       *mw_info=NULL;

    DEMUX_PES_DBG(FEATURE_PES_PROCESS,DMX_NTRY, "fd:%d",pes_filter ->fd);

    if ( NULL == pes_filter  )
    {
        DEMUX_PES_DBG(FEATURE_PES_PROCESS,DMX_XIT, "Invalid Parameter, pes_filter is null");
        return;
    }

    if(DEMUX_ES_IOCTL(pes_filter ->fd,DEMUX_ELEMENTARYFILTER_GET_BUFFER_STATE,&buffer_level) != -1)
    {
        DEMUX_PES_DBG(FEATURE_PES_PROCESS,DMX_MSG, "Flushing the PES buffer buffer_level:%d",buffer_level);
        while(buffer_level > 0 )
        {
            if(buffer_level >DMX_TTXT_SUBT_BUFFER_SIZE)
            {
                read_length=DMX_TTXT_SUBT_BUFFER_SIZE;
                buffer_level-=DMX_TTXT_SUBT_BUFFER_SIZE;
            }
            else
            {
                read_length=buffer_level;
                buffer_level=0;
            }
            read(pes_filter ->fd,&es_buffer[0],read_length);
        }
    }
    else
    {
        DEMUX_PES_DBG(FEATURE_PES_PROCESS,DMX_ERR, "FreePesFilterBuffer  DEMUX_ELEMENTARYFILTER_GET_BUFFER_STATE error=%d\n",errno);
    }

    mw_info=pes_filter->mw_info;

    if(NULL==mw_info)
    {
        DEMUX_PES_DBG(FEATURE_PES_PROCESS,DMX_ERR, "MW_Info is NULL");
    }
    else
    {
        if(mw_info->remaining_length)
        {
            DEMUX_PES_DBG(FEATURE_PES_PROCESS,DMX_MSG,"The PES packet read is incomplete while disabling PES. MW_Info->Remaining Length :%d Consumer Type: 0x%x",mw_info->remaining_length,pes_filter->consumer_type);
        }
        mw_info->remaining_length =0; /*Resetting the remaining length since ES filter has stopped*/
        mw_info->packet_length= 0;

        DEMUX_PES_DBG(FEATURE_PES_PROCESS,DMX_MSG, "Resetting the MW_Info Remaining Length");
    }

    DEMUX_PES_DBG(FEATURE_PES_PROCESS,DMX_XIT,"success");

    return;
}

