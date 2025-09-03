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
*  File Name           : shim_iris_data_remux.c
*  Author              : Karthikeyan
*  Originated          :
*
*  Description         : Implementation of SHIM IRIS DATA remux model
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */

#include "shim_iris_data_remux.h"
#include "shim_dmx_interface.h"

#if !defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
static DEVICE_NO f_reserved_scd_demux = INVALID_VDEMUX_ID;
#endif

/* ========================================================================= */
/*                         SHIM IRIS DATA API FUNCTIONS                        */
/* ========================================================================= */

/*============================================================================*/


extern HDI_STATUS shim_record_device_open(DEVICE_NO vdemux_id,
                                          bool is_remux_reuse,
                                          bool use_cmchannel_lower_path);
extern HDI_STATUS shim_config_remux_tpid(DEVICE_NO device_no,uint32_t tpid);
extern HDI_STATUS shim_get_remux_tpid_config_list(DEVICE_NO demux_no, int* no_components, ESDESC *pid_list);
extern HDI_STATUS shim_record_device_prepare(DEVICE_NO vdemux_id);
extern HDI_STATUS shim_deallocate_record_device(DEVICE_NO demux_no);

static HDI_STATUS shim_iris_remove_remux_tpid (DEVICE_NO device_no, uint32_t tpid);


/******************************************************************************
 * Function:       shim_iris_remove_remux_tpid
 * Inputs:         device_no, tpid
 * Ouputs:
 * Returns:        valid status
 * Description:
 ******************************************************************************/
HDI_STATUS shim_iris_remove_remux_tpid (DEVICE_NO device_no, uint32_t tpid)
{
    HDI_STATUS status = OK;
    SHIM_DMX_REMUX *remuxDev = NULL;
    int rv=-1;
    int remux_no=SHIM_INVALID_REMUX_ID;
    int dmx_group_no=0;
    int tschannel_no=0;

    DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);
    remux_no = shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no;
    if (SHIM_INVALID_REMUX_ID == remux_no)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"Invalid Remux Id: %d for TSChannel :%d and Demux Group :%d",remux_no,tschannel_no,dmx_group_no);
        return NOT_OK;
    }
    remuxDev = shim_vdmx[dmx_group_no].remux_data + remux_no;

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Demux No: %d, TPID  :%d",device_no,tpid);


    if((rv=REMUX_IOCTL(remuxDev->fd,DEMUX_REMUX_REMOVE_TPID,&tpid)) == -1)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR," IOCTL DEMUX_REMUX_REMOVE_TPID failed for PID = %d x-connection = %d errno = %d ",tpid,shim_vdmx[dmx_group_no].ts_channel[tschannel_no].xconn,errno);
        status= NOT_OK;
    }
    else
    {
        REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Pid = %d   xconnection = %d  removed from the remux Tpid list successfully ",tpid,shim_vdmx[dmx_group_no].ts_channel[tschannel_no].xconn);
    }

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status : %d ",status);
    return status;
}




/******************************************************************************
 * Function    : HDISHIM_DEMUX_OpenConfigTsFilter
 * Description : This API will open and configure an CDI remux device
 *               for SCD with provided params and returns
 *               the posix fd remux and dmx output buffer
 *
 * Inputs      : xconnection - xconnection no
 *               p_tsfilter_params - params to configure remux/output buffer
 *
 * Ouputs      : p_dmx_output_posix_fd - fd of dmx output
 *             : p_dmx_remux_posix_fd - fd of remux device
 *
 * Returns     : OK on Success
 *               NO_SPACE on failure to set demux output size
 *               NOT_OK on other failures
 ******************************************************************************/
HDI_STATUS HDISHIM_DEMUX_OpenConfigTsFilter(XCONNECTION xconnection,
                                            HDISHIM_DEMUX_TSFILTER_PARAMS *p_tsfilter_params,
                                            int *p_dmx_output_posix_fd,
                                            int *p_dmx_remux_posix_fd )
{
    HDI_STATUS            retval;
    UBYTE                 err;
    DEVICE_NO             vdemux_no;
    PRODUCER_DEV_TYPE     x_prod_type;
    DEVICE_NO             x_prod_dev_no;
    CONSUMER_DEV_TYPE     x_cons_type;
    DEVICE_NO             x_cons_dev_no;
    int                   tschannel_no = 0, dmx_group_no = 0;
    int                   remux_posix_fd = 0;
    char device_path[NDS_MAX_DEV_LENGTH] = { 0 };
    size_t      tuner_dmxout_buffer_size = 0;
    char        tuner_path[NDS_MAX_DEV_LENGTH] = "\0";
    DeviceName  source;


    DEMUX_DBG(FEATURE_PVR_RECORD, LOG_FUNCTION_ENTRY, "XCONN %u, tpid %u, buffer_size %u",
              xconnection, p_tsfilter_params->tpid, p_tsfilter_params->buffer_size);

    /* initialize to return -1 incase configuration fails */
    *p_dmx_output_posix_fd = -1;
    *p_dmx_remux_posix_fd = -1;

    retval = COREResolveXconnectionXt(xconnection, &vdemux_no, &x_prod_type, &x_prod_dev_no,
                                      &x_cons_type, &x_cons_dev_no);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "COREResolveXconnectionXt returned %u", retval);
        return  NOT_OK;
    }

    /* In SCD XCON based IRIS Data Filtering mode, TSCHANNEL will be configured
     * by CORE as part XCON Configure. */
#if !defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
    if ( f_reserved_scd_demux != INVALID_VDEMUX_ID )
    {
        vdemux_no = f_reserved_scd_demux;
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "scd demux is not allocated %d",dmx_group_no);
        return NOT_OK;
    }
#endif

    VALIDATE_DMX_TSCHANNEL_NO(vdemux_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(vdemux_no, tschannel_no, dmx_group_no);

    if (!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "Tschannel for %d demux id is not initialised, "
                  "Check for initialisation errors", dmx_group_no);
        return NOT_OK;
    }

    /* In SCD XCON based IRIS Data Filtering mode, TSCHANNEL will be configured
     * by CORE as part XCON Configure. */
#if !defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
    sprintf(tuner_path, "%s%d", DMX_TUNER_PATH, x_prod_dev_no );
    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG, "attaching tschannel to %s", tuner_path);

    /* Open and attach the ts channel */
    source.name            = tuner_path;
     /* device name length should be  passed always including null character as per CDI spec*/
    source.length          = strlen(tuner_path) + 1;

    if(dmx_tschannel_open_attach(dmx_group_no, tschannel_no, xconnection, DEMUX_TS_MODE_MPEG,
                                    &source) != SHIM_DMX_OK)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Error in opening and configuring the TSChannel");
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning NOT_OK");
        retval = NOT_OK;
    }
#endif

    OSSemPend(shim_vdmx[dmx_group_no].ts_sem, 0, &err);

    if( (retval = shim_record_device_open(vdemux_no, FALSE, FALSE))!= OK)
    {
        PVR_DBG(FEATURE_PVR_RECORD, SHIM_LOG_ERROR, "Record device open not successfull");
        DEMUX_DBG(FEATURE_PVR_RECORD, LOG_FUNCTION_EXIT, "Returning NOT_OK");
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return NOT_OK;
    }

    if (0 != (retval = iMDM_DEVICE_ResolveNameForSCD (xconnection, vdemux_no,MDM_DEVICE_DEMUX_OUTPUT, device_path)))
    {
        DEMUX_DBG(FEATURE_PVR_RECORD, DMX_ERR, "iMDM_DEVICE_ResolveNameForSCD failed");
    }
    else
    {
        DEMUX_DBG(FEATURE_PVR_RECORD, DMX_MSG, "Demux Output device_path %s", device_path);
        *p_dmx_output_posix_fd = DEMUX_OPEN (device_path, O_RDWR);
        if (*p_dmx_output_posix_fd == -1)
        {
            retval = NOT_OK;
            DEMUX_DBG(FEATURE_PVR_RECORD, DMX_ERR, "TUNER_DMXOUT: Device open failed");
        }
    }

    if (0 != (retval = iMDM_DEVICE_ResolveNameForSCD (xconnection, vdemux_no, MDM_DEVICE_DEMUX_REMUX, device_path)))
    {
        DEMUX_DBG(FEATURE_PVR_RECORD, DMX_ERR, "iMDM_DEVICE_ResolveNameForSCD failed");
    }
    else
    {
        DEMUX_DBG(FEATURE_PVR_RECORD, DMX_MSG, "ReMuxer device_path %s", device_path);

       /* Remux device opened in shim_record_device_open itself, This extra call to
        * iCDIP_open api will reference count and get remux fd of already opened
        * remux device. To avoid extern fd this extra call is used
        */
        remux_posix_fd = MUXER_OPEN (device_path, O_RDWR);
        if (remux_posix_fd == -1)
        {
            retval = NOT_OK;
            DEMUX_DBG(FEATURE_PVR_RECORD, DMX_ERR, "DEMUX_REMUX: device open failed");
        }

        *p_dmx_remux_posix_fd = remux_posix_fd;
    }

    tuner_dmxout_buffer_size = p_tsfilter_params->buffer_size;
    /* set the demux output buffer size */
    if ((DEMUX_CONFIG_IOCTL (*p_dmx_output_posix_fd, DEMUX_SET_BUFFER_SIZE, &tuner_dmxout_buffer_size)) < 0)
    {
        retval = NO_SPACE;
        DEMUX_DBG(FEATURE_PVR_RECORD, DMX_ERR, "TUNER_DMXOUT: DEMUX_SET_BUFFER_SIZE Failed");
    }

    if( (retval = shim_record_device_prepare(vdemux_no))!= OK)
    {
        retval = NOT_OK;
        DEMUX_DBG(FEATURE_PVR_RECORD, DMX_ERR, "shim_record_device_prepare Failed");
    }

    if ((shim_config_remux_tpid (vdemux_no, p_tsfilter_params->tpid)) != OK)
    {
        retval = NOT_OK;
        DEMUX_DBG(FEATURE_PVR_RECORD, DMX_ERR, "shim_config_remux_tpid Failed for pid %d", p_tsfilter_params->tpid );
    }

    OSSemPost(shim_vdmx[dmx_group_no].ts_sem);

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_XIT, "XCONN %u, retval %u, esfilter_posix_fd %d",
              xconnection, retval, *p_dmx_output_posix_fd);
    return retval;
}

/******************************************************************************
 * Function     : HDISHIM_DEMUX_StartTsFilter
 * Description  : This API will start the remux device with given posix file
 *                descriptor and associated xconnection.
 *
 * Precondition : remux configured by HDISHIM_DEMUX_OpenConfigTsFilter call
 *
 * Inputs       : xconnection - xconnection no
 *                remux_posix_fd - posix fd of remux
 *
 * Returns      : OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISHIM_DEMUX_StartTsFilter(XCONNECTION xconnection,
                                       int remux_posix_fd)
{
    HDI_STATUS            retval;

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_NTRY, "XCONN %u, remux_posix_fd %d",
              xconnection, remux_posix_fd);

    retval = iCDIP_ioctl_wait(remux_posix_fd, DEMUX_START, NULL);
    if( retval != 0 )
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"remux start failed" );
    }
    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_XIT, "XCONN %u: retval %u", xconnection, retval);
    return retval;
}

/******************************************************************************
 * Function     : HDISHIM_DEMUX_StopTsFilter
 * Description  : This API will stop the remux device with given posix file
 *                descriptor and associated xconnection.
 *
 * Precondition : remux started by HDISHIM_DEMUX_StartTsFilter call
 *
 * Inputs       : xconnection - xconnection no
 *                remux_posix_fd - posix fd of remux
 *
 * Returns      : OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISHIM_DEMUX_StopTsFilter(XCONNECTION xconnection,
                                      int remux_posix_fd)
{
    HDI_STATUS            retval;

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_NTRY, "XCONN %u, remux_posix_fd %d",
              xconnection, remux_posix_fd);

    retval = iCDIP_ioctl_wait(remux_posix_fd, DEMUX_STOP, NULL);
    if( retval != 0 )
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"shim_config_remux_tpid failed for pid %d", remux_posix_fd);
    }
    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_XIT, "XCONN %u: retval %u", xconnection, retval);
    return retval;
}


/******************************************************************************
 * Function     : HDISHIM_DEMUX_CloseTsFilter
 * Description  : This API will close the remux and demx output buffer with given posix file
 *                descriptor and associated xconnection.
 *
 * Precondition : remux configured by HDISHIM_DEMUX_OpenConfigTsFilter call
 *
 * Inputs       : xconnection - xconnection no
 *                dmx_output_posix_fd - posix fd of dmx output
 *                dmx_remux_posix_fd  - posix fd of remux device
 *                scd_pid             - scd pid to remove
 *
 * Returns      : OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISHIM_DEMUX_CloseTsFilter(XCONNECTION xconnection,
                                       int dmx_output_posix_fd,
                                       int dmx_remux_posix_fd,
                                       int scd_pid)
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
    int                   posix_retval = -1;
    SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS cons_run_status;

    DEMUX_DBG(FEATURE_PVR_RECORD, DMX_NTRY, "XCONN %u, dmx_output_posix_fd %d",
              xconnection, dmx_output_posix_fd);

    retval = COREResolveXconnectionXt(xconnection, &vdemux_no, &x_prod_type, &x_prod_dev_no,
                                      &x_cons_type, &x_cons_dev_no);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "COREResolveXconnectionXt returned %u", retval);
        return  NOT_OK;
    }

#if !defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
    if ( f_reserved_scd_demux != INVALID_VDEMUX_ID )
    {
        vdemux_no = f_reserved_scd_demux;
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "scd demux is not allocated %d",dmx_group_no);
        return NOT_OK;
    }
#endif
    VALIDATE_DMX_TSCHANNEL_NO(vdemux_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(vdemux_no, tschannel_no, dmx_group_no);

    shim_iris_remove_remux_tpid(vdemux_no, scd_pid);

    if ((retval = shim_deallocate_record_device(vdemux_no)) != OK)
    {
        DEMUX_DBG(FEATURE_PVR_RECORD, DMX_ERR, "Live Record device deallocate is failed");
    }
    /* Remux close is handled in shim_deallocate_record_device
     * Extra remux close to clear reference count of extra remux
     * opened for to get remux fd
     */
    posix_retval = REMUX_CLOSE(dmx_remux_posix_fd);
    if (0 != posix_retval)
    {
        DEMUX_DBG(FEATURE_DMX_CONFIG, DMX_ERR, "REMUX_CLOSE failed err = %d", errno);
        retval = NOT_OK;
    }
    posix_retval = DEMUX_CLOSE(dmx_output_posix_fd);
    if (0 != posix_retval)
    {
        DEMUX_DBG(FEATURE_DMX_CONFIG, DMX_ERR, "DEMUX_CLOSE failed err = %d", errno);
        retval = NOT_OK;
    }
    retval = shim_remux_release (tschannel_no, dmx_group_no);
    if (OK != retval)
    {
        DEMUX_DBG(FEATURE_PVR_RECORD,DMX_ERR,"shim_remux_release failed. tschannel_no:%d dmx_group_no:%d", tschannel_no, dmx_group_no);
    }

    /* In SCD XCON based IRIS Data Filtering mode, TSCHANNEL will be freed by
     * CORE as part XCON Free. */
#if !defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
    if(dmx_tschannel_close(vdemux_no,xconnection) != SHIM_DMX_OK)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Error returned from dmx_tschannel_close");
        return NOT_OK;
    }
#endif

    DEMUX_DBG(FEATURE_PVR_RECORD, DMX_XIT, "XCONN %u: retval %u", xconnection, retval);
    return retval;
}


/*************************************************************************************************/
/*  FUNCTION    :   SHIM_SetReservedDemuxForSCDRemux()                                           */
/*  DESCRIPTION :   return internally reserved demux device used for scd via remux  .            */
/*  INPUTS      :   Demux device id reserved for scd via remux                                   */
/*  OUTPUTS     :                                                                                */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
void SHIM_SetReservedDemuxForSCDRemux(DEVICE_NO reserved_scd_demux )
{
#if !defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
    f_reserved_scd_demux = reserved_scd_demux;
#endif
}

