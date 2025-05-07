/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  Core version 4.0
*  Task/Module Name    :  DBMAN
*  File Name           :  nwplbsi.c
*  Author              :  Srinivasar / Rohit / Srikantaa
*  Originated          :  20-April-2011
*
*  Description         :  Contains the SI related function implementation for
*                      :  Network playback, mainly ABR, HTTP TS Playback and
*                         HTTP Non TS Playback.
******************************************************************************
*
*
******************************************************************************/

#include <string.h>
#include "type.h"
#include "xtvtypes.h"
#include "device.h"

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Inter includes */
#include "nwplbsi.h"
#include "coredbg.h"



/*MAX_NTW_PB_SERVICES :- This depends on numbewr of network playback type we support
    As of now we support only one HTTP_TS and HTTP_NON_TS playback types at a time
    Incase of ABR we support more services. This makro is used for reserving space
    for storage of delivery properties.*/

#if  defined(ENABLE_IP_MULTICAST_STREAMING) || defined(ENABLE_ABR_LIVE_STREAMING) || defined(ENABLE_HTTP_PLAYER)  ||  defined(ENABLE_HTTP_NONTS_PLAYBACK) || defined(ENABLE_IP_UDP_PLAYBACK)  || defined(CABLE_VOD_PLAYER_USED)    || defined(IP_VOD_PLAYER_USED)
#ifdef CORE_CONFIG_MAX_NW_SERVICES
#define MAX_NTW_PB_SERVICES (CORE_CONFIG_MAX_NW_SERVICES)
#else
#define MAX_NTW_PB_SERVICES 1
#endif
#else
#define MAX_NTW_PB_SERVICES 1
#endif
/* CQ899404: STBS build was failing due to MAX_NTW_PB_SERVICES becoming 0, this will happen in the projects
which doesn't have any one of the NTW_PB_SERVICES defined above enabled. Hence by default f_ip_service_list_table
will have atleast one entry.
*/

OS_EVENT* g_nwf_list_sem = NULL;

static IP_SERVICE_LIST_TABLE f_ip_service_list_table[MAX_NTW_PB_SERVICES];

#ifdef ENABLE_EMD_SUPPORT
extern STATUS DBUTIL_GetCMDCService_DeliveryParams(_in_ SERVICE_REF *service_ref,
                                _out_ IP_DELIVERY_DESC_EX *ip_delivery_params);
#endif

/*********************************************************************
 *
 *  Function Name : GetNwfDeliveryParams
 *  Description   : Seraches the given service reference in the global data
 *                  base and copies the corresponding delivery descriptor in
 *                  the given memory.
 *
 *  Parameters    : [IN]  SERVICE_REF: service reference for which delivery parameter
 *                        is required.
 *                  [OUT] IP_DELIVERY_DESC_EX* : Location to which delivery parameters
 *                        needs to be copied.
 *  Changes       : None
 *  Returns       : OK     : If we find the service reference in global database
 *                  NOT_OK : If we dont find the service reference in global
 *                           database.
 *
 **********************************************************************/
STATUS GetNwfDeliveryParams(const SERVICE_REF *this_service_ref, IP_DELIVERY_DESC_EX *this_delivery_params)
{
/*ULive02224614: [Evolution : Live streaming] : Changes for getting the event list from CMDC for the bouquet services. (without checking for network delivery parameters)*/
#if defined(ENABLE_MEDIA_GATEWAY_CLIENT)
    STATUS ret_status = OK;

#else
    STATUS ret_status = NOT_OK;
    ULONG iterator;
    IP_SERVICE_LIST_TABLE *ip_service_list_vector = f_ip_service_list_table;
    UBYTE err = OS_TIMEOUT;

#ifdef ENABLE_EMD_SUPPORT
    if((this_service_ref->service_id != IP_VOD_DEFAULT_SERVICE_ID) &&
        (this_service_ref->original_network_id != IP_VOD_DEFAULT_NETWORK_ID) &&
        (this_service_ref->transport_stream_id != IP_VOD_DEFAULT_TRANSPORT_STREAM_ID))
    {
        ret_status = DBUTIL_GetCMDCService_DeliveryParams((SERVICE_REF *)this_service_ref,this_delivery_params);
    }
    else
#endif
    {
        /*ULive01728230*/
        NWF_LIST_SEM_PEND(err);

        if (OS_NO_ERR == err)
        {
            if(DO_NULL_SANITY(this_service_ref)&& DO_NULL_SANITY(this_delivery_params)) /*Some low level sanity for NULL*/
            {
                if(this_service_ref->service_id != 0)
                {
                    for(iterator = 0; iterator < MAX_NTW_PB_SERVICES ;iterator++)
                    {
                        if((this_service_ref->service_id == ip_service_list_vector->this_service_ref.service_id)&&
                             (this_service_ref->original_network_id == ip_service_list_vector->this_service_ref.original_network_id)&&
                              (this_service_ref->transport_stream_id == ip_service_list_vector->this_service_ref.transport_stream_id) &&
                                (ip_service_list_vector->nwf_service_delivery_param.del_type != HTTP_INVALID_TYPE))
                        {
                            /*Alas we found the service copy the things to user provided space and just break from this loop*/
                            memcpy(this_delivery_params,ip_service_list_vector,sizeof(IP_DELIVERY_DESC_EX));
                            ret_status = OK;
                            break;
                        }
                        ip_service_list_vector++;
                    }
                }
            }

            NWF_LIST_SEM_POST();
        }
    }
#endif

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : IPServicesInit
 *  Description       : Initializes all the internal data structures for IP si to
 *                             their default values.
 *
 *  Parameters      : None
 *  Changes            : None
 *  Returns             : None
 *
 ******************************************************************************/
void IPServicesInit(void)
{
    ULONG iterator = 0;
    /* CQ899404 */
    USHORT num_max_services = MAX_NTW_PB_SERVICES;

    /*Create the semaphore CR 1728230*/
    g_nwf_list_sem = OSSemCreate(1);

    if (NULL == g_nwf_list_sem)
    {
        CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "IPServicesInit", "NWF List Sem Creation failed"));
    }

    if ( 0 == num_max_services )
    {
        /* If num_max_services is 0 then MAX_NTW_PB_SERVICES is 0, set num_max_services to 1,
               because by default f_ip_service_list_table will have atleast one entry.
              */
        num_max_services = 1;
    }

    memset((void *)&f_ip_service_list_table[0],0x0,sizeof(IP_SERVICE_LIST_TABLE)* num_max_services );
    for(iterator = 0; iterator < MAX_NTW_PB_SERVICES; iterator++)
    {
        f_ip_service_list_table[iterator].nwf_service_delivery_param.del_type = HTTP_INVALID_TYPE;
    }
}


/******************************************************************************
 *
 *  Function Name : SetNwfDeliveryParams
 *  Description       : Sets the IP delivery parameters for network file playback
 *
 *  Parameters    : [IN] SERVICE_REF * : service reference corresponding to which delivery
 *                                                                 parameter needs to be added
 *                           [IN] IP_DELIVERY_DESC_EX * : ip delivery parameters for the service reference
 *
 *  Changes       : NONE
 *  Returns        : OK            : If we are able to find a suitable free slot to store this delivery
 *                         NOT_OK   : If we are not able to find a free slot or invalid
 *                                             parameters are set.
 *
 ******************************************************************************/
STATUS SetNwfDeliveryParams(SERVICE_REF *this_service_ref, IP_DELIVERY_DESC_EX *this_delivery_params)
{
    STATUS ret_status = NOT_OK;
    ULONG iterator;
    IP_SERVICE_LIST_TABLE *ip_service_list_vector = f_ip_service_list_table;


    /*Some Low level sanities*/
    if(DO_NULL_SANITY(this_service_ref)&& DO_NULL_SANITY(this_delivery_params))
    {

        NWF_SI_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "SetNwfDeliveryParams",
                    "del_type %d", this_delivery_params->del_type));

        /*Find one place to store, store the things by user and just come out*/
        for(iterator = 0; iterator < MAX_NTW_PB_SERVICES;iterator++)
        {
            if(HTTP_INVALID_TYPE == ip_service_list_vector->nwf_service_delivery_param.del_type)
            {
                /*We found one place to store this service and delivery.*/
                (void)memcpy((void *)&ip_service_list_vector->nwf_service_delivery_param,
                                          (void *)this_delivery_params,
                                          sizeof(IP_DELIVERY_DESC_EX));

               (void) memcpy((void*)&ip_service_list_vector->this_service_ref,
                                          (void*)this_service_ref,
                                          sizeof(SERVICE_REF));

                ret_status = OK;

                /*Now just break from the loop as we dont have much to do*/
                break;
            }
            /*Not an empty entry lets check the next one*/
            ip_service_list_vector++;
        }
    }

    NWF_SI_MSG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "SetNwfDeliveryParams",
                "ret_status %d", ret_status));

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : ClearNwfDeliveryParams
 *  Description   : Removes the delivery parameter from the global structure
 *                  and frees the slot for further use.
 *
 *  Parameters    : SERVICE_REF * this_service_ref :- service reference to be
 *                  removed from the global structure.
 *
 *  Changes       : None
 *
 *  Returns       : OK :- If the given service reference is found in the global
 *                  list and removed.
 *                  NOT_OK :- If the given service reference is not found in the
 *                  global list.
 *
 ******************************************************************************/
/* CQ982191: this_service_ref should be pointer to constant object */
STATUS ClearNwfDeliveryParams(const SERVICE_REF *this_service_ref)
{
    STATUS ret_status = NOT_OK;
    ULONG iterator;
    IP_SERVICE_LIST_TABLE *ip_service_list_vector = f_ip_service_list_table;

    if(DO_NULL_SANITY(this_service_ref)) /*Some low level sanity for NULL*/
    {
        for(iterator = 0; iterator < MAX_NTW_PB_SERVICES;iterator++)
        {

            if((this_service_ref->service_id == ip_service_list_vector->this_service_ref.service_id)&&
               (this_service_ref->original_network_id == ip_service_list_vector->this_service_ref.original_network_id)&&
               (this_service_ref->transport_stream_id == ip_service_list_vector->this_service_ref.transport_stream_id))
            {
                /*Alas we found the service copy the things to user provided space and just break from this loop*/
                memset(ip_service_list_vector,0,sizeof(IP_SERVICE_LIST_TABLE));
                ip_service_list_vector->nwf_service_delivery_param.del_type = HTTP_INVALID_TYPE;

                ret_status = OK;
                break;
            }
            ip_service_list_vector++;
        }
    }

    NWF_SI_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "ClearNwfDeliveryParams",
                    "ret_status %d", ret_status));


    return ret_status;
}

