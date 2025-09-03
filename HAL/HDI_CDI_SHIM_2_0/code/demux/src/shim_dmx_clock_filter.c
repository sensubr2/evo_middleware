/*
CQ=>ULive00692978 - Demux code error handling v1.37
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00863867 -Compatibility of SHIM code for both Little and big endian v.175
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284
CQ=>ULive01715865-[PIP] - Audio loss is seen on catch upto live when PIP is in progress CI_344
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
#include "ucos.h"
#include "demuxcommon.h"
#include "demuxclockfilter.h"
#include "shim_dmx_priv.h"


#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY_DRIVER_BUG
#define DMX_TPID_FIND_FREE_CLOCK_FILTER(dmx_grp_no, result, clockSyncIndex)                         \
{                                                                                                   \
    int loop = 0;                                                                                   \
    /*
        DBS Driver issue in 7242 &7449:
        If video decoder 1  is attached to clock filter 0, driver is returning wrong PCR values
                            resulting in early display of subtitle.
        If video decoder 1  is attached to clock filter 0, We are not receiving primed events
                            from driver & hence, PES packets are discarded resulting in non-recoverable
                            subtitle loss
        As a workaround until driver fixes the issue, we will first check if we could first attach
                            clock filter based on "clockSyncIndex" else, we will try to find free clock filter.
    */                                                                                              \
    if ((clockSyncIndex < MAX_NUM_CLOCK_FILTERS) && (shim_vdmx[dmx_grp_no].clock_filter_data[clockSyncIndex].state == SHIM_DMX_FILTER_CLOSED))      \
    {                                                                                               \
        shim_vdmx[dmx_grp_no].clock_filter_data[clockSyncIndex].filter_id = clockSyncIndex;         \
        result = ( shim_vdmx[dmx_grp_no].clock_filter_data + clockSyncIndex );                      \
    }                                                                                               \
    else                                                                                            \
    {                                                                                               \
        while(loop < MAX_NUM_CLOCK_FILTERS){                                                        \
            if(shim_vdmx[dmx_grp_no].clock_filter_data[loop].state == SHIM_DMX_FILTER_CLOSED)       \
            {                                                                                       \
                shim_vdmx[dmx_grp_no].clock_filter_data[loop].filter_id = loop;                     \
                result = ( shim_vdmx[dmx_grp_no].clock_filter_data + loop );                        \
                break;                                                                              \
            }                                                                                       \
            loop++;                                                                                 \
        }                                                                                           \
    }                                                                                               \
}

#else /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY_DRIVER_BUG */

#define DMX_TPID_FIND_FREE_CLOCK_FILTER(dmx_grp_no, result)                         \
{                                                                                   \
    int loop = 0;                                                                   \
    while(loop < MAX_NUM_CLOCK_FILTERS){                                            \
        if(shim_vdmx[dmx_grp_no].clock_filter_data[loop].state == SHIM_DMX_FILTER_CLOSED){  \
            shim_vdmx[dmx_grp_no].clock_filter_data[loop].filter_id = loop;         \
            result = ( shim_vdmx[dmx_grp_no].clock_filter_data + loop );            \
            break;                                                                  \
        }                                                                           \
        loop++;                                                                     \
    }                                                                               \
}

#endif /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY_DRIVER_BUG */


HDI_STATUS dmx_clock_filter_open_attach_clock(int clockSyncIndex, int   dmx_group_no,
                                          SHIM_DMX_CLOCK_FILTER   **clockfilter)
{
    SHIM_DMX_CLOCK_FILTER   *clock_filter = NULL;
    char                    clock_filter_path[NDS_MAX_DEV_LENGTH];
    int                     retval = OK, rv;
    uint8_t clockSyncFound = FALSE;
    uint8_t clksyncIndex;

    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_NTRY, "dmx_group_no = %d ",
                        dmx_group_no);

    do
    {
#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY_DRIVER_BUG
        DMX_TPID_FIND_FREE_CLOCK_FILTER(dmx_group_no, clock_filter, clockSyncIndex);
#else  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY_DRIVER_BUG */
        DMX_TPID_FIND_FREE_CLOCK_FILTER(dmx_group_no, clock_filter);
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY_DRIVER_BUG */
        if(!clock_filter)
        {
            DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_ERR, "Looks like no filters are available as of now");
            retval = NOT_OK;
        }
        else
        {
            sprintf(clock_filter_path, "%s%d%s%d", DEMUX_DEVICE_NAME, dmx_group_no,
                                   CLOCK_FILTER, clock_filter->filter_id);
            DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_MSG, "Opening a Clock FILTER device at %s", clock_filter_path);

            clock_filter->fd  = DEMUX_CF_OPEN(clock_filter_path, O_RDWR);
            if(clock_filter->fd < 0)
            {
                DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR,"Opening of clock filter %s failed with %d",clock_filter_path, errno);
                retval  = NOT_OK;
                break;
            }
            clock_filter->state         = SHIM_DMX_FILTER_OPENED;
            DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_MSG, "Clock filter move to opened state");

			DEMUX_CF_IOCTL(clock_filter->fd,DEMUX_CLOCKFILTER_GET_CAPS,&clock_filter->numClockSyncConnections);

			if (!clock_filter->numClockSyncConnections)
			{
                DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR,"DEMUX_CLOCKFILTER_GET_CAPS returns numClockSyncConnections is zero for clock filter %s failed with %d",clock_filter_path, errno);
                retval  = NOT_OK;
                break;
			}

			clock_filter->pClockSyncConnectionIds = (int*) malloc (sizeof(int) * clock_filter->numClockSyncConnections);
			if(clock_filter->pClockSyncConnectionIds == NULL)
			{
                DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR,"allocation failed!");
				dmx_clock_filter_close(clock_filter);
                retval  = NOT_OK;
                break;
			}

			DEMUX_CF_IOCTL(clock_filter->fd,DEMUX_CLOCKFILTER_GET_CLOCK_SYNC_CONNECTION_IDS,clock_filter->pClockSyncConnectionIds);

			for(clksyncIndex = 0; clksyncIndex < clock_filter->numClockSyncConnections; clksyncIndex++)
			{
				DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_IMP_MSG,"clock_filter->filter_id:%d clksyncIndex:%d\n",
				clock_filter->filter_id, clock_filter->pClockSyncConnectionIds[clksyncIndex]);
			}

			for(clksyncIndex = 0; clksyncIndex < clock_filter->numClockSyncConnections; clksyncIndex++)
			{
				if(clock_filter->pClockSyncConnectionIds[clksyncIndex] == clockSyncIndex)
				{
					clock_filter->clock_sync_id = clockSyncIndex;
					clockSyncFound = TRUE;
					break;
				}
			}

			if (clockSyncFound != TRUE) /* for backward compatibility */
			{
				DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_MSG, "Clock sync not found from connection IDs!!");
				clock_filter->clock_sync_id = clock_filter->filter_id;
			}

				DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_MSG, "Attaching the Clock filter_id:%d to clock_sync_id:%d",
									clock_filter->filter_id, clock_filter->clock_sync_id);

            rv = DEMUX_CF_IOCTL(clock_filter->fd,
                     DEMUX_CLOCKFILTER_ATTACH_CLOCK_SYNC,
                     &clock_filter->clock_sync_id);
            if(rv == -1)
            {
                DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_ERR, "IOCTL DEMUX_CLOCKFILTER_ATTACH_CLOCK_SYNC failed err = %d", errno);
					DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_MSG, "Attach clock filter sync device failed so closing the clock filter:%d",clock_filter->filter_id);
                if (( retval = dmx_clock_filter_close(clock_filter) ) != OK )
                {
                  DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_ERR, "dmx_clock_filter_close failed");
                }
                retval = NOT_OK;
                break;
            }

        clock_filter->state = SHIM_DMX_FILTER_ATTACHED;
				DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_IMP_MSG, "Clock filter move to ATTACHED state");

        *clockfilter = clock_filter;
        }
   }while (0);

   DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_XIT, "retval= %d ", retval);
   return retval;
}

HDI_STATUS dmx_clock_filter_start(SHIM_DMX_CLOCK_FILTER *clockfilter)
{
   int retval=OK, rv;

    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_NTRY, "");
    if(clockfilter->state != SHIM_DMX_FILTER_RUNNING)
    {
        rv = DEMUX_CF_IOCTL(clockfilter->fd, DEMUX_START,NULL);
        if(rv == -1)
        {
            DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_ERR, "IOCTL DEMUX_START failed err = %d", errno);
            retval = NOT_OK;
        }
        else
        {
            clockfilter->state = SHIM_DMX_FILTER_RUNNING;
        }
    }

   DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_XIT, "retval= %d \n", retval);
   return retval;
}
HDI_STATUS dmx_clock_filter_stop(SHIM_DMX_CLOCK_FILTER *clockfilter)
{
   int retval=OK, rv;

    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_NTRY, "");
    if(clockfilter->state == SHIM_DMX_FILTER_RUNNING)
    {
        rv = DEMUX_CF_IOCTL(clockfilter->fd, DEMUX_STOP,NULL);
        if(rv == -1)
        {
            DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_ERR, "IOCTL DEMUX_STOP failed err = %d\n", errno);
            retval = NOT_OK;
        }
   }

   clockfilter->state = SHIM_DMX_FILTER_STOPPED;
   DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_XIT, "retval= %d \n", retval);
   return retval;
}

HDI_STATUS dmx_clock_filter_attach_tpid(SHIM_DMX_CLOCK_FILTER *filter, uint8_t tpid_id)
{
   int rv, retval=OK;

    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_NTRY,"device with fd %d tpid_id %d\n", filter->fd, tpid_id);
    rv = DEMUX_CF_IOCTL(filter->fd, DEMUX_ATTACH_TPIDFILTER,&tpid_id);
    if(rv == -1)
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_ERR, "IOCTL DEMUX_ATTACH_TPIDFILTER failed err = %d\n", errno);
        retval = NOT_OK;
    }
    else
    {
        filter->state = SHIM_DMX_FILTER_ATTACHED;

        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_IMP_MSG, "\n DEVICE_CHAIN - dmx_clock_filter_attach_tpid: clock_sync_id[%d],filterId[%d] tpid_id[%d] \n",
			filter->clock_sync_id,filter->filter_id, tpid_id);
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_IMP_MSG, "Clock filter move to attached state\n");
    }
    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_XIT,"retval %d\n", retval);

    return retval;
}
HDI_STATUS dmx_clock_filter_close(SHIM_DMX_CLOCK_FILTER *filter)
{
    int retval=OK;

    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_NTRY,"about to close clock_filter:%d", filter->filter_id);
    if(filter)
    {
        retval = dmx_clock_filter_stop(filter);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "clock filter stop failed with error no %d\n", errno);
        }

		if (filter->pClockSyncConnectionIds)
		{
			free(filter->pClockSyncConnectionIds);
			filter->pClockSyncConnectionIds = NULL;
		}

        retval = DEMUX_CF_CLOSE(filter->fd);
        if(retval == -1)
        {
            DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "error no %d\n", errno);
        }
        filter->state = SHIM_DMX_FILTER_CLOSED;
    }
    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_XIT, "returning OK");
    return retval;
}

HDI_STATUS dmx_clock_filter_get_filter_id(SHIM_DMX_CLOCK_FILTER *filter, int *filter_id)
{
    int retval = OK;
    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_NTRY,"about to get clock filter id");
    if(!filter || !filter_id)
    {
        retval = NOT_OK;
    }
    else
    {
        *filter_id = filter->filter_id;
    }
    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_XIT, "returning retval");
    return retval;
}
