/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    : offer module                            *
*  File Name           :  offer.c                                            *
*  Author              :  amitg                                     *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with PPV offer                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:    $$Author:     $$Date:    $ *
*                                                                             *
******************************************************************************/
#include <string.h>
#include "type.h"
#ifdef FEATURE_MULTI_OFFER


/* XTV includes */
#include "xtvtypes.h"
#include "xtv1_037.h"
#ifdef FEATURE_MR_DVR_SERVER
#include "ara_server.h"
#endif

/* API includes */
#include "device.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisienq.h"
#include "apirtc.h"
#include "apigui.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apimodem.h"
#include "apidld.h"
#include "appmgr.h"
#include "apiprov.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine includes */
#include "appbase.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "favourites.h"
#include "onsim.h"
#include "dvbeim.h"
#include "system.h"
#include "xtvappinit.h"
#include "xtvappengclient.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "offer.h"
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_OFFER_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

static UBYTE f_offer_ca_ref[EPGE_PPV_MAX_NUMBER_OF_OFFERS][MAX_OFFER_REF_LENGTH];
static UBYTE f_offer_ca_ref_length[EPGE_PPV_MAX_NUMBER_OF_OFFERS];



/************************************************************************************************
* Function : ENGAPIOfferGetNumberOfOffers
* Description: This function gets the number of offers available based on a particular event.
* Parameters:
*           _in_ const DVB_EVENT_REF* : this is the input value of Event reference
*           _out_ USHORT* : this provides the output value of the number of offers available.
* Returns:
*       STATUS : returns the core status
*           OK : if the call is successful
*           ERROR : in case of failure
*************************************************************************************************/
STATUS ENGAPIOfferGetNumberOfOffers(_in_ const PPV_OFFER_FILTER *offer_filter, _out_ USHORT* numberOfOffers)
{
    STATUS status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    DVB_EVENT_REF event_reference = {0};
    XDATA               xoffer_data       = {0}           ;
    UBYTE               offer_ca_reference_collection[MAX_SIZE_MULTI_OFFER_METADATA] = {0};
    USHORT              data_index  = 0;
    USHORT              offer_ca_ref_length = 0;
    USHORT              len_index = 0;
    USHORT              ca_len_index = 0;

    EPGE_ENTRY_DBG(("ENGAPIOfferGetNumberOfOffers"));

    memset(f_offer_ca_ref_length, 0, EPGE_PPV_MAX_NUMBER_OF_OFFERS);

    memset(f_offer_ca_ref, 0, EPGE_PPV_MAX_NUMBER_OF_OFFERS * MAX_OFFER_REF_LENGTH);


    switch(offer_filter->loc.loc_type)
    {
        case LOCATOR_TYPE_DVB_EVENT:
            event_reference = offer_filter->loc.loc.evt_ref;
            status = APIGetNumberOfOffers(&event_reference, numberOfOffers);
            break;
        case LOCATOR_TYPE_XTV_EVENT:
                xoffer_data.data = (XUCHAR *)offer_ca_reference_collection;
                xoffer_data.length = MAX_SIZE_MULTI_OFFER_METADATA;
                xstatus = XTVEIM_GetMultiOfferMetaData((LOCATOR *)&offer_filter->loc,&xoffer_data);
                data_index = 0;
                if(xstatus == XSTATUS_OK)
                {
                    for(len_index = 0; len_index < xoffer_data.length; len_index++)
                    {
                        offer_ca_ref_length = offer_ca_reference_collection[len_index];

                        if(offer_ca_ref_length == 0 || data_index >= EPGE_PPV_MAX_NUMBER_OF_OFFERS)
                        {
                            break;
                        }
                        else
                        {
                            f_offer_ca_ref_length[data_index] = offer_ca_ref_length;
                            for(ca_len_index = 0; ca_len_index < offer_ca_ref_length; ca_len_index++)
                            {
                                ++len_index;
                                f_offer_ca_ref[data_index][ca_len_index] = offer_ca_reference_collection[len_index];
                            }
                            data_index++;
                        }
                    }

                    *numberOfOffers = data_index;
                    status = OK;
                }
                else
                {
                    EPGE_DBG(("could not get multi offer metadata from XTV"));
                }

            break;
        default:
            EPGE_DBG(("ENGAPIOfferGetNumberOfOffers: Invalid Locator type"));
            break;
    }



    EPGE_EXIT_DBG(("ENGAPIOfferGetNumberOfOffers : Status = %d", status));

    return status;
}

/************************************************************************************************
* Function : ENGAPIOfferGetOfferList
* Description: This function gets the list of offers available based on a particular event.
* Parameters:
*           _in_ const DVB_EVENT_REF* : this is the input value of Event reference
*           _in_out_ USHORT* : this provides the actual output value of the number of offers retrieved.
*           _out_ PPV_MULTIOFFER_INFO * : contains the list of offers
* Returns:
*       STATUS : returns the core status
*           OK : if the call is successful
*           ERROR : in case of failure
*************************************************************************************************/
STATUS ENGAPIOfferGetOfferList(const PPV_OFFER_FILTER *offer_filter, USHORT *num_of_offers, PPV_MULTIOFFER_INFO *offer_info_list)
{
    STATUS status = ERROR;
    DVB_EVENT_REF event_reference = {0};

    USHORT offer_index = 0;
    USHORT num_offers = 0;

    EPGE_ENTRY_DBG(("ENGAPIOfferGetOfferList"));
    switch(offer_filter->loc.loc_type)
    {
        case LOCATOR_TYPE_DVB_EVENT:
            event_reference = offer_filter->loc.loc.evt_ref;
            status = APIGetOffers ( &event_reference, num_of_offers, offer_info_list );
            break;
        case LOCATOR_TYPE_XTV_EVENT:
            num_offers = *num_of_offers;

            for(offer_index = 0; offer_index < num_offers; offer_index++)
            {

                status = APIGetOffersByCAReferenceCode(f_offer_ca_ref[offer_index], f_offer_ca_ref_length[offer_index], num_of_offers, offer_info_list);
                if(*num_of_offers > 0)
                {
                    break;
                }
            }

            break;
        default:
            EPGE_DBG(("ENGAPIOfferGetOfferList invalid locator"));
            break;

    }
    EPGE_EXIT_DBG(("ENGAPIOfferGetOfferList   status=%d",status));
    return status;
}

/************************************************************************************************
* Function : ENGAPIOfferGetProgramOffersInPackage
* Description: This function gets the list of program offers available in a package offer based on
*              package offer id.
* Parameters:
*           _in_ const USHORT : this is the input value of package offer id.
*           _in_out_ USHORT* :  this provides the actual output value of the number of
*                               programoffers retrieved.
*           _out_ PPV_MULTIOFFER_INFO * : contains the list of program offers
* Returns:
*       STATUS : returns the core status
*           OK : if the call is successful
*           ERROR : in case of failure
*************************************************************************************************/
STATUS ENGAPIOfferGetProgramOffersInPackage( const USHORT offer_id,  USHORT *num_of_offers,  PPV_MULTIOFFER_INFO *offer_info_list)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIOfferGetProgramOffersInPackage"));

    status = APIGetProgramOffersInPackage(offer_id, num_of_offers, offer_info_list);

    EPGE_EXIT_DBG(("ENGAPIOfferGetProgramOffersInPackage   status=%d",status));

    return status;
}

STATUS ENGAPIGetNumberOfItemsInThisOffer(USHORT offer_id, USHORT start_index, USHORT *num_of_events, GENRE_SCH_GRID_LIST* event_list)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIGetNumberOfItemsInThisOffer"));

    status = APIGetEventsInOffer (offer_id, start_index, num_of_events,(MAX_EVENT_NAME_LENGTH +1), event_list);

    EPGE_EXIT_DBG(("ENGAPIGetNumberOfItemsInThisOffer   status=%d",status));

    return status;

}

STATUS ENGAPIGetPackageOffers(const USHORT program_offer_id, USHORT* num_of_offers, PPV_MULTIOFFER_INFO * offer_info_list)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIGetPackageOffers"));

    status = APIGetPackageOffers(program_offer_id, num_of_offers, offer_info_list);
    EPGE_DBG(("ENGAPIGetPackageOffers num-offers=%d, status=%d",*num_of_offers, status));
    EPGE_EXIT_DBG(("ENGAPIGetPackageOffers"));
    return status;
}

STATUS ENGAPIGetProgramOffers(const USHORT page_size, const USHORT page_num, const UBYTE genre_id, USHORT * num_offers_retrieved, PPV_MULTIOFFER_INFO * offer_info_list)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIGetProgramOffers"));
    status = APIGetProgramOffers(page_size, page_num, genre_id, num_offers_retrieved, offer_info_list);
    EPGE_DBG(("ENGAPIGetProgramOffers num_offers=%d, status=%d",*num_offers_retrieved, status));
    EPGE_EXIT_DBG(("ENGAPIGetProgramOffers"));
    return status;
}

#endif /* FEATURE_MULTI_OFFER */


