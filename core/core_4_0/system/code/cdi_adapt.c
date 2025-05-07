
/************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : CORE
*  Task/Module Name    : SYSTEM
*  File Name           :    cdi_adapt.c
*  Author              :      prathima
*  Originated          :
*
*  Description          : Adaptation file for CDI platform.
*                         Respective shim related interfaces will be called here
*
******************************************************************************/

#ifdef CDI

#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* HDI includes */
#include "hditype.h"
#include "hdidemux.h"
#include "hdisectn.h"

/* HDI_SHIM includes */
#include "hdishim_demux.h"
#include "hdishim_common.h"

/* API includes */
#include "apitype.h"

/* Intramodule includes */
#include "drv_adapt.h"

#include "apixdbg.h"
#include "coredbg.h"
#include "private_data.h"



void SetFilterParams(SECTION_FILTER_PARAMS *filter_params,
                                                ACQUISITION_PARAMS *acquisition_params,
                                                SUB_TABLE_PARAMS *sub_table_params);

static BOOLEAN IsCRCCheckRequired(UBYTE tableId);

extern HDI_STATUS HDISHIM_RequestSectionAcquisitionXtEx
                                (
                                    DEVICE_NO          device_no,
                                    XCONNECTION        xconnection,
                                    SUB_TABLE_PARAMS   *sub_table_filter_params_p,
                                    ACQUISITION_PARAMS *acquisition_filter_params_p,
                                    USHORT             event_qualifier,
                                    TAG                request_tag,
                                    TAG                *acquisition_tag_p
                                );


/*******************************************************************************
 *
 *  Function Name : DemuxRoute
 *  Description      : This functions inform  the driver to start routing the data
 *                  from source to destination .

 *
 *  Parameters    :
 *      DEVICE_NO *: demux device number.
 *      XCONNECTION : xconection number for which disassociation is needed
 *      PRODUCER_DEV_TYPE : producer type
 *      DEVICE_NO : producer device number
 *           CONSUMER_DEV_TYPE : consumer type
 *           DEVICE_NO : consumer device number
 *  Changes       :
 *      None.
 *  Returns       :
 *      HDI_STATUS - OK or NOT_OK
 *
 ******************************************************************************/
STATUS DemuxRoute(DEVICE_NO demux_device,
                                      XCONNECTION xconnection,
                                      PRODUCER_DEV_TYPE prod_type,
                                      DEVICE_NO prod_device,
                                      CONSUMER_DEV_TYPE cons_type,
                                      DEVICE_NO cons_device)
{

    return (HDISHIM_DemuxRouteXt (demux_device, xconnection,
                                    prod_type, prod_device,
                                    cons_type, cons_device));
}

/*******************************************************************************
 *
 *  Function Name : DemuxUnRoute
 *  Description   :  This funciton disassociates the xconnection from demux
 *
 *  Parameters    :
 *      DEVICE_NO *: demux device number.
        XCONNECTION - xconection number for which disassociation is needed
        For HDI - xconnection is not required, as xconnection will come into picture
        only if the demux is shared across the resource.
 *  Changes       :
 *      None.
 *  Returns       :
 *      HDI_STATUS - OK or NOT_OK
 *
 ******************************************************************************/
 STATUS DemuxUnroute(DEVICE_NO demux_device, XCONNECTION xconnection)
{
    xconnection = xconnection;

    return (HDISHIM_DemuxUnrouteXt (demux_device, xconnection));
}

/*******************************************************************************
 *
 *  Function Name : SetConsumerPids
 *  Description   : This funtion calls the CDI interface to set the audio, video, teletext pids etc
 *                        for pid filtering.
 *
 *  Parameters    :
 *              DEVICE_NO *: demux device number.
 *              XCONNECTION : xconnection number
 *              num_components : number of component or PIDs in list
 *              ESDESC : pointer to the pid list.
 *  Changes       :  None.
 *  Returns         :
 *      HDI_STATUS - OK or NOT_OK
 ******************************************************************************/
STATUS SetConsumerPids (DEVICE_NO device_no,
                                                  XCONNECTION xconnection,
                                                  UBYTE num_components,
                                                  ESDESC *es_desc)
{
    STATUS status = OK;

    IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 16", "SetConsumerPids called for Xconnection %u", xconnection));
    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 16", "SetConsumerPids called for Xconnection %u", xconnection));

    /*
     *  In case of pmt update(DASH multi period with no codec change) for the network file playback xconnection,
     * update only pids in MS. Otherwise, reconfigure the decodres with normal HDISHIM_SetConsumerPidsXt.
     */

    if(XCIsNWFilePlaybackXConnection(xconnection) && IsNWFilePbkPMTUpdated(xconnection)
       && !IsNWFilePlaybackCodecChangeDetected(xconnection))
    {
        if(es_desc->es_pid != ESD_CLEAR_PID)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetConsumerPids",
                                           "[multiperiod_dbg] Only adaptation/order change, just update pids to MS pid = %d",
                                           es_desc->es_pid));
            status = HDISHIM_SetConsumerPidsOnPmtUpdate (xconnection, num_components, es_desc);
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetConsumerPids",
                                           "[multiperiod_dbg] Resetting the pids to -1 is not required, in case of period change"));
        }
    }
    else
    {
        status = HDISHIM_SetConsumerPidsXt (device_no, xconnection, num_components, es_desc);
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : SetTTMLSubtitleConsumerPid
 *  Description   : This funtion calls the CDI interface to set the audio, video, teletext pids etc
 *                        for pid filtering.
 *
 *  Parameters    :
 *              XCONNECTION : xconnection number
 *              pid : PIDs for the selected subtitle
 *  Changes       :  None.
 *  Returns         :
 *      HDI_STATUS - OK or NOT_OK
 ******************************************************************************/
STATUS SetTTMLSubtitleConsumerPid (XCONNECTION xconnection,
                                                  USHORT pid)
{
    ESDESC es_desc;
    STATUS status = OK;

    IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 16", "SetTTMLSubtitleConsumerPid called for Xconnection %u pid=%d", xconnection,pid));
    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 16", "SetTTMLSubtitleConsumerPid called for Xconnection %u pid =%d", xconnection,pid));

    if(XCIsNWFilePlaybackXConnection(xconnection) && IsNWFilePbkPMTUpdated(xconnection))
    {
        es_desc.es_pid = pid;
        es_desc.type = ESD_SUBTITLE;
        status = HDISHIM_SetConsumerPidsOnPmtUpdate (xconnection,1, &es_desc);
    }
    else
    {
        status = HDISHIM_SetTTMLConsumerPid (xconnection,pid);
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : IsCRCCheckRequired
 *  Description   : checks whehter CRC check by drivers is needed or not for requested table
 *
 *  Parameters    :
 *              tableId [IN]  : table id
 *  Changes       :  None.
 *  Returns         :
 *      TRUE or FALSE
 ******************************************************************************/
static BOOLEAN IsCRCCheckRequired(UBYTE tableId)
{
    BOOLEAN crcEnabled=FALSE;

    switch(tableId)
    {
        case 0x70: /*TDT*/
                  /*lint -fallthrough*/
        case 0x71: /*RST*/
        case 0x72: /*ST*/
        case 0x73: /*TOT*/
        case 0x7E: /*DST*/
            crcEnabled= FALSE;
            break;
        default:
            crcEnabled= TRUE;
            break;
    }
    return crcEnabled;
}

/*******************************************************************************
 *
 *  Function Name : SetFilterParams
 *  Description   : sets the filters params needed for section filtering
 *
 *  Parameters    :
 *              SECTION_FILTER_PARAMS [OUT]  : filter params
 *               ACQUISITION_PARAMS[IN] : acquisition params of the table
*                SUB_TABLE_PARAMS[IN] : sub table parameters
 *  Changes       :  None.
 *  Returns         :
 *      TRUE or FALSE
 ******************************************************************************/
 void SetFilterParams(SECTION_FILTER_PARAMS *filter_params,
                                            ACQUISITION_PARAMS *acquisition_params,
                                            SUB_TABLE_PARAMS *sub_table_params)

{
    UBYTE MSB_BYTE, LSB_BYTE;


    if(IsCRCCheckRequired(sub_table_params->table_id))
    {
        filter_params->control_word = DEMUX_SECT_FILTER_CW_IS_CRC_REQUIRED;
    }

    filter_params->pid = acquisition_params->pid;

   /* Only in case of Section acquisition we should set the first section number. */
    if((acquisition_params->acquisition_mask == ACQUIRE_SECTIONS) ||
       (acquisition_params->acquisition_mask == ACQUIRE_SECTIONS_VERSION)){
        filter_params->mask[4]    = 0xFF;
        filter_params->value[4]   = acquisition_params->first_section_number;
    }
    if ((acquisition_params->acquisition_mask != ACQUIRE_SUB_TABLE) &&
            (acquisition_params->acquisition_mask != ACQUIRE_SECTIONS))
    {
        filter_params->mask[3]=0x3e;
        filter_params->mode[3]=0x3e;
        filter_params->value[3]=acquisition_params->version_number;
        /*version number is 3rd to 7th bit of 3rd byte*/
        filter_params->value[3]= (filter_params->value[3]) <<1;
    }
    /*lint -e616 -e825*/
    switch (sub_table_params->sub_table_id_mask)
    {
        case EXTENSIONS_123:
            filter_params->mask[8] = 0xFF;
            filter_params->mask[9] = 0xFF;
            MSB_BYTE=sub_table_params->table_id_extension_3>>8;
            LSB_BYTE=sub_table_params->table_id_extension_3 & 0x00FF;
            memcpy(&(filter_params->value[8]),&MSB_BYTE,1);
            memcpy(&(filter_params->value[9]),&LSB_BYTE,1);
        case EXTENSIONS_12:
            filter_params->mask[6] = 0xFF;
            filter_params->mask[7] = 0xFF;
            MSB_BYTE=sub_table_params->table_id_extension_2>>8;
            LSB_BYTE=sub_table_params->table_id_extension_2 & 0x00FF;
            memcpy(&(filter_params->value[6]),&MSB_BYTE,1);
            memcpy(&(filter_params->value[7]),&LSB_BYTE,1);
        case EXTENSIONS_1:
            MSB_BYTE=sub_table_params->table_id_extension_1>>8;
            LSB_BYTE=sub_table_params->table_id_extension_1 & 0x00FF;
            memcpy(&(filter_params->value[1]),&MSB_BYTE,1);
            memcpy(&(filter_params->value[2]),&LSB_BYTE,1);
            filter_params->mask[1] = 0xFF;
            filter_params->mask[2] = 0xFF;
        case EXTENSIONS_NONE:
            filter_params->value[0]  = sub_table_params->table_id;
            filter_params->mask[0] = 0xFF;
            break;

        default:
            break;
    }
       /*lint +e616 +e825*/
}

/*******************************************************************************
 *
 *  Function Name : SetFilterParams
 *  Description      : sets the filters params needed for section filtering
 *
 *  Parameters    :
 *              SECTION_FILTER_PARAMS [OUT]  : filter params
 *              ACQUISITION_PARAMS[IN] : acquisition params of the table
 *              SUB_TABLE_PARAMS[IN] : sub table parameters
 *  Changes       :  None.
 *  Returns         :
 *      TRUE or FALSE
 ******************************************************************************/
STATUS RequestSectionAcquisition ( DEVICE_NO device_no,
                                                                    XCONNECTION xconnection,
                                                                    SUB_TABLE_PARAMS   *sub_table_params,
                                                                    ACQUISITION_PARAMS *acquisition_params,
                                                                    USHORT  event_qualifier,
                                                                    TAG request_tag,
                                                                    TAG  *acquisition_tag)
{

    HDI_STATUS status = NOT_OK;
    /* As part of CQ1484712, this piece of code is commented. As a temporary fix SHIM
       has exposed HDISHIM_RequestSectionAcquisitionXtEx API for Requesting section acquistion.*/
#if 0
    SECTION_FILTER_PARAMS filter_params = {0};

    SetFilterParams (&filter_params,  acquisition_params, sub_table_params);

    status = HDISHIM_RequestSectionAcquisitionXt(device_no,
                                                                                xconnection,
                                                                                &filter_params,
                                                                                event_qualifier,
                                                                                request_tag,
                                                                                acquisition_tag);
#else
    status = HDISHIM_RequestSectionAcquisitionXtEx( device_no,
                                                            xconnection,
                                                            sub_table_params,
                                                            acquisition_params,
                                                            event_qualifier,
                                                            request_tag,
                                                            acquisition_tag);

#endif
    return status;

}

#endif/*CDI*/
