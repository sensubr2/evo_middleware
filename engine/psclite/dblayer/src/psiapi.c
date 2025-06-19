/******************************************************************************
*           Copyright (c) 2014       : Cisco systems                          *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  PSCLITE                                             *
*  Task/Module Name    :  Booking module for Zapper Box                       *
*  File Name           :  psiapi.c                                            *
*  Author              :  Ravikumara Siddappa                                 *
*  Originated          :                                                      *
*                                                                             *
*  Description         : Si info properties from reminders will be queried from*
*                      : core and will be provided to PCDB                    *
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#ifdef FEATURE_LIVE_DB_SUPPORT
#include <string.h>
#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "xtvtypes.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"

/* App Engine specific headers */
#include "memcfg.h"

/*PSC Lite specific headers*/
#include "pscadapterinterface.h"
#include "p37_ctlg.h"
#include "psiapi.h"
#include "psclite_si_api.h"
#include "debuglog.h"

#define MAX_SYNOPSIS_SIZE   (255)

static PSC_SrvcTypeFrmSrvcRef f_servtype_callbck = NULL;

void PSCLITE_SI_INFO_RegisterServiceTypeClbk(_in_ PSC_SrvcTypeFrmSrvcRef callback)
{
    f_servtype_callbck = callback;
}


/*******************************************************************************
 *
 *  Function Name : PCATALOG_GetSIPropChar
 *  Description   :    Retrieves a byte property for the specified program from SI.
 *
 *  Parameters    :param[in] Xcat_handle       The handle for the pcdb catalog.
 *                :param[in] evt_ref           Event reference of the program.
 *                :param[in] prop_num      The property to get.
 *                :param[out] p_val         The value of the given property.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 *                :Other #XSTATUS value if an error occurred or unsuuported properties.
 *
 ******************************************************************************/
XSTATUS PCATALOG_GetSIPropChar( _in_  XCATHANDLE cat_handle, _in_ DVB_EVENT_REF *evt_ref,
                             _in_ XCATALOG_PROP prop_num, _out_ XUCHAR *p_val)
{
    XSTATUS status = XSTATUS_ERROR;
    UBYTE event_synposis[MAX_SYNOPSIS_SIZE + 1] = {0};
    UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0};
    UBYTE ev_content = 0;
    UBYTE ev_nibbles = 0;
    SERVICE_REF serv_ref = {0};
    UBYTE serv_type =0;
    EXTENDED_EVENT_INFO event_extended_info = {0};

    PSC_ENTRY_DBG((" ENTERING PCATALOG_GetSIPropChar prop_num=%d",prop_num));

    if((evt_ref != NULL) && (p_val != NULL))
    {
        if(cat_handle != XCATHANDLE_ILLEGAL)
        {
            switch(prop_num)
            {
            case E_XCATALOG_PROP_GENRE:
                serv_ref.original_network_id = evt_ref->original_network_id;
                serv_ref.transport_stream_id = evt_ref->transport_stream_id;
                serv_ref.service_id = evt_ref->service_id;

                event_extended_info.event_synopsis = event_synposis;
                event_extended_info.event_title = event_title;
                event_extended_info.event_title_length = EPGE_NV_MAX_EVENT_NAME_SIZE + 1;
                event_extended_info.event_synopsis_length = MAX_SYNOPSIS_SIZE;

                APIPfCommenceEventPFEnquiry();
                status = APIPfEventContent(evt_ref, &ev_content, &ev_nibbles);

                if(status == XSTATUS_OK)
                {
                    event_extended_info.event_genre = ev_content;
                }

                APIPfFinishEventPFEnquiry();

                PSC_DEBUG_DBG((" PCATALOG_GetSIPropChar::APIPfEventContent::ev_content = %d, ev_nibbles= %d status = %d ",ev_content,ev_nibbles, status));

                if(status != XSTATUS_OK)
                {
                    status = APIGetExtendedEventInfo(&serv_ref, evt_ref->event_id, &event_extended_info);
                }

                if(status == XSTATUS_OK)
                {
                    *p_val  = event_extended_info.event_genre;
                }
                else
                {
                    status = XSTATUS_OK;
                    *p_val = 0;
                }
                break;

            case E_XCATALOG_PROP_STREAM_DEFINITION_TYPE:

                serv_ref.original_network_id = evt_ref->original_network_id;
                serv_ref.transport_stream_id = evt_ref->transport_stream_id;
                serv_ref.service_id = evt_ref->service_id;

                if (f_servtype_callbck)
                {
                    status = f_servtype_callbck(&serv_ref, &serv_type);
                }
                if (status == XSTATUS_OK)
                {
                    if (serv_type == SRVC_TYPE_AVC_HD_DIGITAL_TV)
                    {
                        *p_val = XSTREAM_DEFINITION_TYPE_VIDEO_HD;
                    }
                    else if (serv_type ==  SRVC_TYPE_3D_HD_DIGITAL_TV)
                    {
                        *p_val = XSTREAM_DEFINITION_TYPE_VIDEO_3D;
                    }
                    else
                    {
                        *p_val = XSTREAM_DEFINITION_TYPE_VIDEO_SD;
                    }
                }
                break;

                default:
                    PSC_DEBUG_DBG((" PCATALOG_GetSIPropChar : Property Not Supported : prop_num = %d",prop_num));
                    break;
            }
        }
    }
    PSC_EXIT_DBG(("EXITING PCATALOG_GetSIPropChar status = %d ",status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : PCATALOG_GetSIPropNumber
 *  Description   :    Retrieves a numeric property for the specified program from SI.
 *
 *  Parameters    :param[in] Xcat_handle       The handle for the pcdb catalog.
 *                :param[in] evt_ref           Event reference of the program.
 *                :param[in] prop_num      The property to get.
 *                :param[out] p_val         The value of the given property.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 * 			  :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/
XSTATUS PCATALOG_GetSIPropNumber(_in_ XCATHANDLE cat_handle, _in_ DVB_EVENT_REF *evt_ref,
                    _in_ XCATALOG_PROP prop_num, _out_ XULONG *p_val)
{
    XSTATUS status = XSTATUS_ERROR;
    SERVICE_REF serv_ref = {0};
    UBYTE serv_type =0;

    PSC_ENTRY_DBG((" ENTERING PCATALOG_GetSIPropNumber prop=%d",prop_num));

    if((evt_ref != NULL) && (p_val != NULL))
    {
        if(cat_handle != XCATHANDLE_ILLEGAL)
        {
            switch(prop_num)
            {
            case E_XCATALOG_PROP_SERVICE_TYPE:
                serv_ref.original_network_id = evt_ref->original_network_id;
                serv_ref.transport_stream_id = evt_ref->transport_stream_id;
                serv_ref.service_id = evt_ref->service_id;

                if (f_servtype_callbck)
                {
                    status = f_servtype_callbck(&serv_ref, &serv_type);
                }
                if (status == XSTATUS_OK)
                {
                    *p_val = (XULONG)serv_type;
                }
                break;

            default:
                PSC_DEBUG_DBG((" PCATALOG_GetSIPropNumber : Property Not Supported : prop_num = %d",prop_num));
                break;
            }
        }
    }

    PSC_EXIT_DBG(("EXITING PCATALOG_GetSIPropNumber status = %d ",status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : PCATALOG_GetSIPropData
 *  Description   :    Retrieves a data property for the specified program.
 *
 *  Parameters    :param[in] cat_handle       The handle for the  pcdb catalog.
 *                :param[in] evt_ref   event ref of item to be interested.
 *                :param[in] prop_num      The property to get.
 *                :param[in,out] pData     The current data for that property.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 *                :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/
XSTATUS PCATALOG_GetSIPropData(_in_  XCATHANDLE cat_handle, _in_ DVB_EVENT_REF *evt_ref,
                                _in_  XCATALOG_PROP prop_num,_in_out_ XDATA *p_data)
{
    XSTATUS status = XSTATUS_ERROR;
    STATUS ret_status = ERROR;
    SERVICE_REF service_ref =   {0};
    CONTENT_IDENTIFIER  content_id = {{0}};

    PSC_ENTRY_DBG((" ENTERING PCATALOG_GetSIPropData prop=%d",prop_num));

    if((evt_ref != NULL) && (p_data != NULL))
    {
        if(cat_handle != XCATHANDLE_ILLEGAL)
        {
            switch(prop_num)
            {
                case E_XCATALOG_PROP_OPPV_OPCODE:
                    service_ref.original_network_id = evt_ref->original_network_id;
                    service_ref.service_id          = evt_ref->service_id;
                    service_ref.transport_stream_id = evt_ref->transport_stream_id;
                    ret_status = APISchGetContentIdentifier(evt_ref->event_id,
                                    service_ref, OPPV_CONTENT_IDENTIFIER, &content_id);
                    if (ret_status == OK)
                    {
                        memcpy(p_data->data,content_id.oppv_content_identifier,p_data->length);
                    }
                    status = ((ret_status == OK)? XSTATUS_OK : XSTATUS_ERROR);
                    break;

                case E_XCATALOG_PROP_EPG_PRIVATE_DATA:
                    service_ref.service_id          = evt_ref->service_id;
                    service_ref.original_network_id = evt_ref->original_network_id;
                    service_ref.transport_stream_id = evt_ref->transport_stream_id;
                    ret_status = APIGetSchEpgInformation(service_ref, evt_ref->event_id, (UBYTE *)p_data->data,(UBYTE)p_data->length);
                    status = ((ret_status == OK)? XSTATUS_OK : XSTATUS_ERROR);
                    break;

            default:
                PSC_DEBUG_DBG((" Pcatalog_GetSIPropData : Property Not Supported : prop_num = %d",prop_num));
                break;
            }
        }
    }
    PSC_EXIT_DBG(("EXITING PCATALOG_GetSIPropData status = %d ",status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : PCATALOG_GetSIPropString
 *  Description   :    Retrieves a data property for the specified program.
 *
 *  Parameters    :param[in] cat_handle       The handle for the pcdb catalog.
 *                :param[in] evt_ref   event ref of item to be interested.
 *                :param[in] prop_num      The property to get.
 *                :param[in,out] pData     TThe string contained in the property.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 *                :Other #XSTATUS value if an error occurred or unsupported properties.
 *
 ******************************************************************************/
XSTATUS PCATALOG_GetSIPropString(_in_ XCATHANDLE cat_handle,_in_ DVB_EVENT_REF *evt_ref,
                            _in_ XCATALOG_PROP prop_num, _out_ XUCHAR *str)
{
    XSTATUS status = XSTATUS_ERROR;
    USHORT length  = MAX_SYNOPSIS_SIZE;
    UBYTE event_synposis[MAX_SYNOPSIS_SIZE + 1] = {0};
    UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0};
    UBYTE ev_nibbles = 0;
    SERVICE_REF serv_ref = {0};
    EXTENDED_EVENT_INFO event_extended_info = {0};

    PSC_ENTRY_DBG((" ENTERING PCATALOG_GetSIPropString prop=%d",prop_num));

    if((evt_ref != NULL) && (str != NULL))
    {
        if(cat_handle != XCATHANDLE_ILLEGAL)
        {
            switch(prop_num)
            {
            case E_XCATALOG_PROP_EXT_EVENT_DESCR:

                serv_ref.original_network_id = evt_ref->original_network_id;
                serv_ref.transport_stream_id = evt_ref->transport_stream_id;
                serv_ref.service_id = evt_ref->service_id;

                event_extended_info.event_synopsis = event_synposis;
                event_extended_info.event_title = event_title;
                event_extended_info.event_title_length = EPGE_NV_MAX_EVENT_NAME_SIZE + 1;
                event_extended_info.event_synopsis_length = MAX_SYNOPSIS_SIZE;

                APIPfCommenceEventPFEnquiry();
                status = APIPfEventDescription(evt_ref, event_synposis, MAX_SYNOPSIS_SIZE);
                APIPfFinishEventPFEnquiry();

                if(status != XSTATUS_OK)
                {
                    status = APIGetExtendedEventInfo(&serv_ref, evt_ref->event_id, &event_extended_info);
                }

                if(status == XSTATUS_OK)
                {
                    APIStrLen(event_synposis, &(length));
                    if(length > MAX_SYNOPSIS_SIZE)
                    {
                        length = MAX_SYNOPSIS_SIZE;
                    }
                    memcpy(str,&(event_synposis),length);
                }
                break;

            default:
                PSC_DEBUG_DBG((" Pcatalog_GetSIPropData : Property Not Supported : prop_num = %d",prop_num));
                break;
            }
        }
    }
    PSC_EXIT_DBG(("EXITING PCATALOG_GetSIPropString status = %d ",status));
    return status;
}
#endif

