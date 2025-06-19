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
*  Task/Module Name    :  offerModule                             *
*  File Name           :  offer.h                                            *
*  Author              : amitg                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with PPV Offer         *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:    $$Author:     $$Date:     $ *
*                                                                             *
******************************************************************************/

#ifdef FEATURE_MULTI_OFFER

#ifndef _OFFER_H_
#define _OFFER_H_

#define PACKAGE_OFFER			0
#define PROGRAM_OFFER			1

typedef struct
    _PPV_OFFER_FILTER
    {
	    USHORT offer_filter_type;
        LOCATOR loc;
        USHORT offer_id;
        USHORT page_num;
        UBYTE genre_id;
    } PPV_OFFER_FILTER;



/*******************External Functions Exposed************************/

/************************************************************************************************
* Function : ENGAPIOfferGetNumberOfOffers
* Description: This function gets the number of offers available based on a particular event.
* Parameters:
*           _in_ const PPV_OFFER_FILTER * : this is the input value of Event reference
*           _out_ USHORT* : this provides the output value of the number of offers available.
* Returns:
*       STATUS : returns the core status
*           OK : if the call is successful
*           ERROR : in case of failure
*************************************************************************************************/
STATUS ENGAPIOfferGetNumberOfOffers(_in_ const PPV_OFFER_FILTER *offer_filter, _out_ USHORT* numberOfOffers);


/************************************************************************************************
* Function : ENGAPIOfferGetOfferList
* Description: This function gets the list of offers available based on a particular event.
* Parameters:
*           _in_ const PPV_OFFER_FILTER * : this is the input value of Event reference
*           _in_out_ USHORT* : this provides the actual output value of the number of offers retrieved.
*           _out_ PPV_MULTIOFFER_INFO * : contains the list of offers
* Returns:
*       STATUS : returns the core status
*           OK : if the call is successful
*           ERROR : in case of failure
*************************************************************************************************/
STATUS ENGAPIOfferGetOfferList( const PPV_OFFER_FILTER *offer_filter,  USHORT *num_of_offers,  PPV_MULTIOFFER_INFO *offer_info_list);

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
STATUS ENGAPIOfferGetProgramOffersInPackage( const USHORT offer_id,  USHORT *num_of_offers,  PPV_MULTIOFFER_INFO *offer_info_list);

/************************************************************************************************
* Function : ENGAPIGetNumberOfItemsInThisOffer
* Description: This function gets the list of all the events associated with  the offer
*              
* Parameters:
*           _in_  USHORT : this is the input value of package offer id.
*           _in_  USHORT : this is the start index or offset to get the events
*           _in_out_ USHORT* :  this provides the actual output value of the number of 
*                               programoffers retrieved.
*           _out_ GENRE_SCH_GRID_EVENT * : contains the list of events
* Returns:
*       STATUS : returns the core status
*           OK : if the call is successful
*           ERROR : in case of failure
*************************************************************************************************/
STATUS ENGAPIGetNumberOfItemsInThisOffer(USHORT offer_id, USHORT start_index, USHORT *num_of_events, GENRE_SCH_GRID_LIST* event_list);

/************************************************************************************************
* Function : ENGAPIGetPackageOffers
* Description: This function gets the list of all the package offers associated with a program offer
*              
* Parameters:
*           _in_  USHORT : this is the input value of program offer id.
*           _in_out_  USHORT* : number of offers retrieved
*           _out_ PPV_MULTIOFFER_INFO * : contains the list of package offers
* Returns:
*       STATUS : returns the core status
*           OK : if the call is successful
*           ERROR : in case of failure
*************************************************************************************************/
STATUS ENGAPIGetPackageOffers(const USHORT program_offer_id, USHORT* num_of_offers, PPV_MULTIOFFER_INFO * offer_info_list);

/************************************************************************************************
* Function : ENGAPIGetProgramOffers
* Description: This function gets the list of all the program offers available
*              
* Parameters:
*           _in_  USHORT : this is the page size to contain maximum number of 
*                           offers in a page
*           _in_  USHORT : the number of page being retrieved
*           _in_  UBYTE : genre id as a filter
*           _out_ PPV_MULTIOFFER_INFO * : contains the list of package offers
* Returns:
*       STATUS : returns the core status
*           OK : if the call is successful
*           ERROR : in case of failure
*************************************************************************************************/
STATUS ENGAPIGetProgramOffers(const USHORT page_size, const USHORT page_num, const UBYTE genre_id, USHORT * num_offers_retrieved, PPV_MULTIOFFER_INFO * offer_info_list);

#endif /*_OFFER_H_ */

#endif /* FEATURE_MULTI_OFFER */


