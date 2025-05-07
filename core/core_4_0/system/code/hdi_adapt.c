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
*  File Name           :    hdi_adapt.c
*  Author                 :      prathima
*  Originated          :
*
*  Description         :  Calls HDI interfaces for driver related activity.
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.54  $$Author:   dharmendrap  $$Date:   Jul 06 2007 15:47:12  $
*
******************************************************************************/

#ifndef CDI

#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* HDI includes */
#include "hditype.h"
#include "hdidemux.h"
#include "hdisectn.h"

/* API includes */
#include "apitype.h"

/* Intramodule includes */
#include "drv_adapt.h"
/*******************************************************************************
 *
 *  Function Name : DemuxRoute
 *  Description      : This functions inform the driver to start routing the data
 *                            from source to destination .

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
 STATUS DemuxRoute (DEVICE_NO demux_device,
                                             XCONNECTION xconnection,
                                             PRODUCER_DEV_TYPE prod_type,
                                             DEVICE_NO prod_device,
                                             CONSUMER_DEV_TYPE cons_type,
                                             DEVICE_NO cons_device)
{

    return (HDIDemuxRouteXt (demux_device, xconnection,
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
 STATUS DemuxUnroute (DEVICE_NO demux_device, XCONNECTION xconnection)
{
    xconnection = xconnection;

    return (HDIDemuxUnrouteXt(demux_device));
}


/*******************************************************************************
 *
 *  Function Name : SetConsumerPids
 *  Description   : This funtion calls the HDI interface to set the audio, video, teletext pids etc
 *                        for pid filtering.
 *
 *  Parameters    :
 *      DEVICE_NO *: demux device number.
 *      XCONNECTION : xconnection number
 *      num_components : number of component or PIDs in list
 *      ESDESC : pointer to the pid list.
 *  Changes       :
 *      None.
 *  Returns       :
 *      HDI_STATUS - OK or NOT_OK
 ******************************************************************************/
STATUS SetConsumerPids (DEVICE_NO device_no,
                                   XCONNECTION xconnection,
                                   UBYTE num_components,
                                   ESDESC *es_desc)
{
    xconnection = xconnection;/* to remove lint warning */

    return ( HDISetConsumerPidsXt (device_no, num_components, es_desc));
}

/*******************************************************************************
 *
 *  Function Name : RequestSectionAcquisition
 *  Description      : Requests for tables by calling HDI_SHIM interface
 *
 *  Parameters    :
 *              DEVICE_NO[IN] - device no of demux
 *              XCONNECTION[IN] - xconnection number
 *              SECTION_FILTER_PARAMS [OUT]  : filter params
 *              ACQUISITION_PARAMS[IN] : acquisition params of the table
 *              SUB_TABLE_PARAMS[IN] : sub table parameters
 *              TAG [IN]- acquisition filter control tag
 *              TAG[OUT] - acquisition_tag- unique tag returned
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
    xconnection = xconnection; /* to remove lint warning */
    return (HDIRequestSectionAcquisitionXt (device_no,
                                                                sub_table_params,
                                                                acquisition_params,
                                                                event_qualifier,
                                                                request_tag,
                                                                acquisition_tag));

}

#endif

