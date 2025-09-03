/*****************************************************************************
*  Copyright (c) 2023  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS SHIM DATA_IMPLEMENTATION
*  Task/Module Name    : SHIM_IRIS_WRAPPER
*  File Name           : shim_iris_data_pes.c
*  Author              : Karthikeyan
*  Originated          :
*
*  Description         : Implementation of SHIM IRIS DATA PES model
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */

#include "shim_iris_data_pes.h"
#include "shim_dmx_interface.h"

/* ========================================================================= */
/*                         SHIM IRIS DATA API FUNCTIONS                        */
/* ========================================================================= */

extern HDI_STATUS dmx_es_filter_get_consumers_run_status(SHIM_DMX_ESFILTER *filter, SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS *pcons_run_status);
static HDI_STATUS dmx_tschannel_find_tpid_by_esfilter_fd(SHIM_DMX_GROUP* p_demux_group,
                                                  SHIM_DMX_TSCHANNEL* p_tschannel,
                                                  int esfilter_posix_fd,
                                                  SHIM_DMX_TPID_FILTER** pp_tpidfilter);


/*============================================================================*/


/******************************************************************************
 * Function:      dmx_tschannel_find_tpid_by_esfilter_fd()
 *
 * Inputs:        p_demux_group     : point to the demux group instance
 *                p_tschannel       : pointer to the tschannel instance
 *                esfilter_posix_fd : posix fd of elementaryfilter instance
 *
 * Outputs:       pp_tpidfilter     : pointer to tpidfilter instance
 *
 * Returns:       OK if tpidfilter instance found
 *                NOT_OK if not found
 *
 * Description:   This function finds the tpidfilter instance which is attached
 *                the elementaryfilter instance with the given posix fd.
 ******************************************************************************/
static HDI_STATUS dmx_tschannel_find_tpid_by_esfilter_fd(SHIM_DMX_GROUP* p_demux_group,
                                                  SHIM_DMX_TSCHANNEL* p_tschannel,
                                                  int esfilter_posix_fd,
                                                  SHIM_DMX_TPID_FILTER** pp_tpidfilter)
{
    HDI_STATUS retval = NOT_OK;

    if (p_tschannel->tpid_list_es_clock)
    {
        SHIM_DMX_TPID_FILTER_LIST *list = p_tschannel->tpid_list_es_clock;
        SHIM_DMX_TPID_FILTER *p_tpidfilter;

        for(list = p_tschannel->tpid_list_es_clock; list != NULL; list = list->next)
        {
            p_tpidfilter = p_demux_group->tpid_data + list->_tpid_id;

            if ((p_tpidfilter->filter_type == SHIM_DMX_FILTER_TYPE_ES_FILTER) &&
                (p_tpidfilter->es_filter->fd == esfilter_posix_fd))
            {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_MSG, "found esfilter with given fd");
                *pp_tpidfilter = p_tpidfilter;
                retval = OK;
                break;
            }
        }
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "tschannel has no attached esfilter");
        retval = NOT_OK;
    }

    return retval;
}


/******************************************************************************
 * Function    : HDISHIM_DEMUX_OpenConfigEsFilter
 * Description : This API will open and configure an CDI elementaryfilter device
 *               instance in buffer output mode with provided params and returns
 *               the posix fd of the esfilter device.
 *               This API is intended to be used by CDI aware clients for which
 *               HDIConfigurePesFilterXt is not suitable.
 *
 * Inputs      : xconnection - xconnection no
 *               p_esfilter_params - params to configure esfilter
 *
 * Ouputs      : p_esfilter_posix_fd - fd of elementary stream filter
 *
 * Returns     : OK on Success
 *               NO_SPACE on failure to set esfilter buffer size
 *               NOT_OK on other failures
 ******************************************************************************/
HDI_STATUS HDISHIM_DEMUX_OpenConfigEsFilter(XCONNECTION xconnection,
                                            HDISHIM_DEMUX_ESFILTER_PARAMS *p_esfilter_params,
                                            int *p_esfilter_posix_fd)
{
    HDI_STATUS            retval;
    UBYTE                 err;
    DEVICE_NO             vdemux_no;
    PRODUCER_DEV_TYPE     x_prod_type;
    DEVICE_NO             x_prod_dev_no;
    CONSUMER_DEV_TYPE     x_cons_type;
    DEVICE_NO             x_cons_dev_no;
    int                   tschannel_no = 0, dmx_group_no = 0;
    SHIM_DMX_TSCHANNEL*   p_tschannel = NULL;
    SHIM_DMX_TPID_FILTER* p_tpidfilter = NULL;
    SHIM_DMX_ESFILTER*    p_esfilter = NULL;
    OS_EVENT*             filter_sem;
    ULONG                 tempelemfilterbuffsize = 0u;
#ifdef IRIS_DATA_USE_PRIVATE_STREAM
    uint32_t streamtype = MPEG_PRIVATE_STREAM_TYPE;
#else
    uint32_t streamtype = DEMUX_STREAM_TYPE_UNDEFINED;
#endif /* IRIS_DATA_USE_PRIVATE_STREAM */

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, LOG_FUNCTION_ENTRY, "XCONN %u, tpid %u, buffer_size %u",
              xconnection, p_esfilter_params->tpid, p_esfilter_params->buffer_size);

    /* initialize to return -1 incase configuration fails */
    *p_esfilter_posix_fd = -1;

    retval = COREResolveXconnectionXt(xconnection, &vdemux_no, &x_prod_type, &x_prod_dev_no,
                                      &x_cons_type, &x_cons_dev_no);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, LOG_ERROR, "COREResolveXconnectionXt returned %u", retval);
        return  NOT_OK;
    }

    VALIDATE_DMX_TSCHANNEL_NO(vdemux_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(vdemux_no, tschannel_no, dmx_group_no);

    if (!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, LOG_ERROR, "Tschannel for %d demux id is not initialised, "
                  "Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, LOG_FUNCTION_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }

    OSSemPend(shim_vdmx[dmx_group_no].ts_sem, 0, &err);

    retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no, &p_tschannel);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return NOT_OK;
    }

    retval = dmx_tschannel_get_sem(p_tschannel, SHIM_DMX_FILTER_TYPE_ES_FILTER, &filter_sem);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_sem() FAILED");
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return NOT_OK;
    }

    /* check if enough freespace available in esfilter pool */

    /* If a platform exposes DemuxControlv2 capability, then MaxelemenfilterBuffPoolsize
     * is not provided by drivers and will be set to 0. In those cases, we keep the value
     * of tempelemfilterbuffsize as 0 so the next buffer size check will not fail */
    if (shim_vdmx[dmx_group_no].MaxelemenfilterBuffPoolsize)
    {
        tempelemfilterbuffsize = shim_vdmx[dmx_group_no].AllocatedelemenfilterBuffPoolsize +
                                        p_esfilter_params->buffer_size;
    }

    /* Only checking is done for elementary buff size capability */
    if (tempelemfilterbuffsize > shim_vdmx[dmx_group_no].MaxelemenfilterBuffPoolsize)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "Trying to allocate more elem buff size:%lu Max;%lu",
                  tempelemfilterbuffsize, shim_vdmx[dmx_group_no].AllocatedelemenfilterBuffPoolsize);
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return NO_SPACE;
    }

    /* open the esfilter */
    retval = dmx_es_filter_open(dmx_group_no, &p_esfilter, SHIM_DMX_FILTER_CONSUMER_MW_CDI_CLIENT);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_esfilter_open() FAILED");
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return NOT_OK;
    }

    /* pes_data_filter_id and filter_qualifier are unused in this usage so set to -1 */
    if (OK != dmx_es_filter_set_filterId_filterQualifier_vdemuxNo(p_esfilter, -1, -1, vdemux_no))
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,
                  "dmx_es_filter_set_filterId_filterQualifier_vdemuxNo() FAILED");
        retval = NOT_OK;
    }
    /* set buffer size */
    else if (OK != dmx_es_filter_set_bufSize(p_esfilter, p_esfilter_params->buffer_size))
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_esfilter_setBufSize() FAILED");
        retval = NOT_OK;
    }
    /* open configure tpidfilter and attach to esfilter */
    else if (OK != dmx_tpid_open_to_configure_and_attach_filter(dmx_group_no, tschannel_no,
                                                                p_esfilter_params->tpid,
                                                                SHIM_DMX_FILTER_TYPE_ES_FILTER,
                                                                p_esfilter, NULL,
                                                                xconnection))
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tpid_open_to_configure_and_attach_filter() FAILED");
        retval = NOT_OK;
    }
    else
    {
        OSSemPend(filter_sem, 0, &err);

        /* Find the newly configured tpid filter instance */
        if (OK != dmx_tschannel_find_tpid_by_esfilter_fd(&shim_vdmx[dmx_group_no],
                                                         p_tschannel,
                                                         p_esfilter->fd,
                                                         &p_tpidfilter))
        {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_find_tpid_by_esfilter_fd() FAILED");
            retval = NOT_OK;
        }
        /* configure the esfilter in buffer output mode */
        else if (OK != dmx_es_filter_set_filter(p_esfilter, streamtype,
                                                DEMUX_ELEMENTARYFILTER_MODE_PES,
                                                "" /*consumer_device_path */))
        {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_set_filter FAILED");
            retval = NOT_OK;
        }
        else
        {
            /* esfilter configured successfully, update pool and return esfilter fd */
            shim_vdmx[dmx_group_no].AllocatedelemenfilterBuffPoolsize +=
                                                        p_esfilter_params->buffer_size;

            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_IMP_MSG,
                      "ESFILTER MaxPoolSize %u, AllocatedPoolSize is %u after allocating %u bytes",
                      shim_vdmx[dmx_group_no].MaxelemenfilterBuffPoolsize,
                      shim_vdmx[dmx_group_no].AllocatedelemenfilterBuffPoolsize,
                      p_esfilter_params->buffer_size);

            *p_esfilter_posix_fd = p_esfilter->fd;
        }

        OSSemPost(filter_sem);
    }

    /* If there is an error, free up allocated resources */
    if (retval != OK)
    {
        /* If tpidfilter is opened, close tpidfilter and esfilter */
        if (NULL != p_tpidfilter)
        {
            OSSemPend(filter_sem, 0, &err);

            if (OK != dmx_tschannel_remove_tpid(p_tschannel, p_tpidfilter->_tpid_id,
                                                SHIM_DMX_FILTER_TYPE_ES_FILTER))
            {
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_remove_tpid() FAILED");
            }

            OSSemPost(filter_sem);

            /* close the tpidfilter (attached esfilter will be closed internally) */
            if (OK != dmx_tpid_close(p_tpidfilter))
            {
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tpid_close() FAILED");
            }
        }
        else
        {
            if (OK != dmx_es_filter_close(p_esfilter, -1))
            {
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_close() FAILED");
            }
        }
    }

    OSSemPost(shim_vdmx[dmx_group_no].ts_sem);

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_XIT, "XCONN %u, retval %u, esfilter_posix_fd %d",
              xconnection, retval, *p_esfilter_posix_fd);
    return retval;
}

/******************************************************************************
 * Function     : HDISHIM_DEMUX_StartEsFilter
 * Description  : This API will start the elementary filter with given posix file
 *                descriptor and associated xconnection.
 *                This ensures that SHIM is aware of the current device state.
 *                This API is intended to be used by CDI aware clients for which
 *                HDIConfigurePesFilterXt is not suitable.
 *                Client should not be doing any operations such as ioctl/read on
 *                esfilter_fd when calling this API since CDI requires single
 *                threaded access.
 *
 * Precondition : esfilter configured by HDISHIM_DEMUX_OpenConfigEsFilter call
 *
 * Inputs       : xconnection - xconnection no
 *                esfilter_posix_fd - posix fd of elementary stream filter
 *
 * Returns      : OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISHIM_DEMUX_StartEsFilter(XCONNECTION xconnection,
                                       int esfilter_posix_fd)
{
    HDI_STATUS            retval;
    UBYTE                 err;
    DEVICE_NO             vdemux_no;
    PRODUCER_DEV_TYPE     x_prod_type;
    DEVICE_NO             x_prod_dev_no;
    CONSUMER_DEV_TYPE     x_cons_type;
    DEVICE_NO             x_cons_dev_no;
    int                   tschannel_no = 0, dmx_group_no = 0;
    SHIM_DMX_TSCHANNEL*   p_tschannel = NULL;
    SHIM_DMX_TPID_FILTER* p_tpidfilter = NULL;
    OS_EVENT*             filter_sem;
    SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS cons_run_status;

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_NTRY, "XCONN %u, esfilter_posix_fd %d",
              xconnection, esfilter_posix_fd);

    retval = COREResolveXconnectionXt(xconnection, &vdemux_no, &x_prod_type, &x_prod_dev_no,
                                      &x_cons_type, &x_cons_dev_no);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "COREResolveXconnectionXt returned %u", retval);
        return NOT_OK;
    }

    VALIDATE_DMX_TSCHANNEL_NO(vdemux_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(vdemux_no, tschannel_no, dmx_group_no);

    if (!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "Tschannel for %d demux id is not initialised, "
                  "Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_XIT, "Returning NOT_OK");
        return NOT_OK;
    }

    OSSemPend(shim_vdmx[dmx_group_no].ts_sem, 0, &err);

    retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no, &p_tschannel);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return NOT_OK;
    }

    retval = dmx_tschannel_get_sem(p_tschannel, SHIM_DMX_FILTER_TYPE_ES_FILTER, &filter_sem);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_sem() FAILED");
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return NOT_OK;
    }

    OSSemPend(filter_sem, 0, &err);

    /* Find the tpidfilter instance associated with esfilter having given fd */
    if (OK != dmx_tschannel_find_tpid_by_esfilter_fd(&shim_vdmx[dmx_group_no],
                                                     p_tschannel,
                                                     esfilter_posix_fd,
                                                     &p_tpidfilter))
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_find_tpid_by_esfilter_fd() FAILED");
        retval = NOT_OK;
    }
    /* Start the esfilter. Note that dmx_tschannel_find_tpid_by_esfilter_fd returning
       OK means that p_tpidfilter->es_filter should be valid */
    else if (OK != dmx_es_filter_start_stop_filter(p_tpidfilter->es_filter, 1))
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_start_stop_filter() FAILED");
        retval = NOT_OK;
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MIL, "XCONN %u: Started esfilter with posix_fd %d",
                  xconnection, esfilter_posix_fd);

        /* Update consumer run status to add CORE_RUNNING */
        retval = dmx_es_filter_get_consumers_run_status(p_tpidfilter->es_filter,
                                                        &cons_run_status);
        if (OK != retval)
        {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_get_consumers_run_status() FAILED");
        }
        else
        {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MSG, "current consumers_run_status 0x%X",
                      cons_run_status);

            cons_run_status |= SHIM_DMX_ESFILTER_CONSUMER_MW_RUNNING;
            retval = dmx_es_filter_set_consumers_run_status(p_tpidfilter->es_filter,
                                                            cons_run_status);
            if (OK != retval)
            {
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_set_consumers_run_status FAILED");
            }
        }
    }

    OSSemPost(filter_sem);
    OSSemPost(shim_vdmx[dmx_group_no].ts_sem);

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_XIT, "XCONN %u: retval %u", xconnection, retval);
    return retval;
}

/******************************************************************************
 * Function     : HDISHIM_DEMUX_StopEsFilter
 * Description  : This API will stop the elementary filter with given posix file
 *                descriptor and associated xconnection.
 *                This ensures that SHIM is aware of the current device state.
 *                This API is intended to be used by CDI aware clients for which
 *                HDIConfigurePesFilterXt is not suitable.
 *                Client should not be doing any operations such as ioctl/read on
 *                esfilter_fd when calling this API since CDI requires single
 *                threaded access.
 *
 * Precondition : esfilter started by HDISHIM_DEMUX_StartEsFilter call
 *
 * Inputs       : xconnection - xconnection no
 *                esfilter_posix_fd - posix fd of elementary stream filter
 *
 * Returns      : OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISHIM_DEMUX_StopEsFilter(XCONNECTION xconnection,
                                      int esfilter_posix_fd)
{
    HDI_STATUS            retval;
    UBYTE                 err;
    DEVICE_NO             vdemux_no;
    PRODUCER_DEV_TYPE     x_prod_type;
    DEVICE_NO             x_prod_dev_no;
    CONSUMER_DEV_TYPE     x_cons_type;
    DEVICE_NO             x_cons_dev_no;
    int                   tschannel_no = 0, dmx_group_no = 0;
    SHIM_DMX_TSCHANNEL*   p_tschannel = NULL;
    SHIM_DMX_TPID_FILTER* p_tpidfilter = NULL;
    OS_EVENT*             filter_sem;
    SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS cons_run_status;

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_NTRY, "XCONN %u, esfilter_posix_fd %d",
              xconnection, esfilter_posix_fd);

    retval = COREResolveXconnectionXt(xconnection, &vdemux_no, &x_prod_type, &x_prod_dev_no,
                                      &x_cons_type, &x_cons_dev_no);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "COREResolveXconnectionXt returned %u", retval);
        return  NOT_OK;
    }

    VALIDATE_DMX_TSCHANNEL_NO(vdemux_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(vdemux_no, tschannel_no, dmx_group_no);

    if (!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "Tschannel for %d demux id is not initialised, "
                  "Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_XIT, "Returning NOT_OK");
        return NOT_OK;
    }

    OSSemPend(shim_vdmx[dmx_group_no].ts_sem, 0, &err);

    retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no, &p_tschannel);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return NOT_OK;
    }

    retval = dmx_tschannel_get_sem(p_tschannel, SHIM_DMX_FILTER_TYPE_ES_FILTER, &filter_sem);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_sem() FAILED");
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return NOT_OK;
    }

    OSSemPend(filter_sem, 0, &err);

    /* Find the tpidfilter instance associated with esfilter having given fd */
    if (OK != dmx_tschannel_find_tpid_by_esfilter_fd(&shim_vdmx[dmx_group_no],
                                                     p_tschannel,
                                                     esfilter_posix_fd,
                                                     &p_tpidfilter))
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_find_tpid_by_esfilter_fd() FAILED");
        retval = NOT_OK;
    }
    /* Stop the esfilter. Note that dmx_tschannel_find_tpid_by_esfilter_fd returning
       OK means that p_tpidfilter->es_filter should be valid */
    else if (OK != dmx_es_filter_start_stop_filter(p_tpidfilter->es_filter, 0))
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_start_stop_filter() FAILED");
        retval = NOT_OK;
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MIL, "XCONN %u: Stopped esfilter with posix_fd %d",
                  xconnection, esfilter_posix_fd);

        /* Update consumer run status to remove CORE_RUNNING */
        retval = dmx_es_filter_get_consumers_run_status(p_tpidfilter->es_filter,
                                                        &cons_run_status);
        if (OK != retval)
        {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_es_filter_get_consumers_run_status() FAILED");
        }
        else
        {
            /* This interface is currently used only for private PES data filtering so only
               middleware CDI client can start or stop the esfilter no one else uses it */
            if (cons_run_status != SHIM_DMX_ESFILTER_CONSUMER_MW_RUNNING)
            {
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "unexpected consumers_run_status 0x%X",
                          cons_run_status);
            }

            cons_run_status &= (~SHIM_DMX_ESFILTER_CONSUMER_MW_RUNNING);
            retval = dmx_es_filter_set_consumers_run_status(p_tpidfilter->es_filter,
                                                            cons_run_status);
            if (OK != retval)
            {
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_set_consumers_run_status FAILED");
            }
        }
    }

    OSSemPost(filter_sem);
    OSSemPost(shim_vdmx[dmx_group_no].ts_sem);

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_XIT, "XCONN %u: retval %u", xconnection, retval);
    return retval;
}

/******************************************************************************
 * Function     : HDISHIM_DEMUX_CloseEsFilter
 * Description  : This API will close the elementary filter with given posix file
 *                descriptor and associated xconnection.
 *                This will internally free the attached tpidfilter also.
 *                This API is intended to be used by CDI aware clients for which
 *                HDIConfigurePesFilterXt is not suitable.
 *                Client should not be doing any operations such as ioctl/read on
 *                esfilter_fd when calling this API since CDI requires single
 *                threaded access.
 *
 * Precondition : esfilter configured by HDISHIM_DEMUX_OpenConfigEsFilter call
 *
 * Inputs       : xconnection - xconnection no
 *                esfilter_posix_fd - posix fd of elementary stream filter
 *
 * Returns      : OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISHIM_DEMUX_CloseEsFilter(XCONNECTION xconnection,
                                       int esfilter_posix_fd)
{
    HDI_STATUS            retval;
    UBYTE                 err;
    DEVICE_NO             vdemux_no;
    PRODUCER_DEV_TYPE     x_prod_type;
    DEVICE_NO             x_prod_dev_no;
    CONSUMER_DEV_TYPE     x_cons_type;
    DEVICE_NO             x_cons_dev_no;
    int                   tschannel_no = 0, dmx_group_no = 0;
    SHIM_DMX_TSCHANNEL*   p_tschannel = NULL;
    SHIM_DMX_TPID_FILTER* p_tpidfilter = NULL;
    OS_EVENT*             filter_sem;

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_NTRY, "XCONN %u, esfilter_posix_fd %d",
              xconnection, esfilter_posix_fd);

    retval = COREResolveXconnectionXt(xconnection, &vdemux_no, &x_prod_type, &x_prod_dev_no,
                                      &x_cons_type, &x_cons_dev_no);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "COREResolveXconnectionXt returned %u", retval);
        return  NOT_OK;
    }

    VALIDATE_DMX_TSCHANNEL_NO(vdemux_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(vdemux_no, tschannel_no, dmx_group_no);

    if (!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "Tschannel for %d demux id is not initialised, "
                  "Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_XIT, "Returning NOT_OK");
        return NOT_OK;
    }

    OSSemPend(shim_vdmx[dmx_group_no].ts_sem, 0, &err);

    retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no, &p_tschannel);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return NOT_OK;
    }

    retval = dmx_tschannel_get_sem(p_tschannel, SHIM_DMX_FILTER_TYPE_ES_FILTER, &filter_sem);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_sem() FAILED");
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return NOT_OK;
    }

    OSSemPend(filter_sem, 0, &err);

    /* Find the tpidfilter instance associated with esfilter having given fd */
    if (OK != dmx_tschannel_find_tpid_by_esfilter_fd(&shim_vdmx[dmx_group_no],
                                                     p_tschannel,
                                                     esfilter_posix_fd,
                                                     &p_tpidfilter))
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_find_tpid_by_esfilter_fd() FAILED");
        retval = NOT_OK;
    }
    else if (OK != dmx_tschannel_remove_tpid(p_tschannel, p_tpidfilter->_tpid_id,
                                             SHIM_DMX_FILTER_TYPE_ES_FILTER))
    {
       DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_remove_tpid() FAILED");
       retval = NOT_OK;
    }
    else
    {
        /* close the tpidfilter. Attached esfilter will be closed internally.
           dmx_es_filter_close will also subtract the used buffer size from
           AllocatedelemenfilterBuffPoolsize member variable in shim_vdmx */
        retval = dmx_tpid_close(p_tpidfilter);
        if (retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tpid_close() FAILED");
        }
    }

    OSSemPost(filter_sem);
    OSSemPost(shim_vdmx[dmx_group_no].ts_sem);

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_XIT, "XCONN %u: retval %u", xconnection, retval);
    return retval;
}


