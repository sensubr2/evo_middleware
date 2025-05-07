/*****************************************************************************
 *  Copyright (c) 2001  : NDS
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS . without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        	: XTV
 *  Task/Module Name   	    :
 *  File Name           	: cridsrs.h
 *  Author              	: NDS
 *  Creation Date       	:
 *
 *  Description         	: Defines API's for the Content Reference Identifier
 *                        	: Search Request Store.
 *
 ******************************************************************************
 *
 *  Modification History
 *  --------------------
 *
 *  $Revision:   1.0  $$Author:   pramodm  $$Date:   Oct 25 2005 16:16:12  $
 *
 ******************************************************************************/

#ifndef _CRIDSRS_H
#define _CRIDSRS_H


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*
 * The following error code is used when an attempt is made to store a matched
 * event for a searchId that nolonger exists.
 */
#define CRIDSRS_ITEM_NOT_FOUND  (15)

/*
 * The maximum number of crid unique ids increased to 75 from 64,
 * it may get increased so made as cofigurable
 */
#ifndef    CORE_MAX_UNIQUE_CRID_IDS
#define MAX_UNIQUE_CRID_IDS	(75)
#else
#define MAX_UNIQUE_CRID_IDS	(CORE_MAX_UNIQUE_CRID_IDS)
#endif

#if defined (ENABLE_MHSI_SUPPORT) || defined (SKEVT_B_SCHEDULE)
#define NO_SEARCH_MASK      (0x00)
#define IMM_SEARCH_MASK     (0x01)
#define BACK_SEARCH_MASK    (0x02)
#define PUSH_SEARCH_MASK    (0x03)
#define ALL_SEARCH_MASK     (0xFF)

typedef struct cr_matching_event_store_item
{
    BOOLEAN                  used;               /* Is this item used to hold current data? */
    CR_SEARCH_ID         search_id;          /* Search id which this event matched */
    CR_EVENT_DATA       event_data;         /* Event data for matched event */
    TIME_STAMP              last_time_stamp;    /* Last timestamp when this matching event
                                                                     was found */
    BOOLEAN             bsent_to_cri;
} CR_MATCHING_EVENT_STORE_ITEM;

/* Type for push CRID store item */
typedef struct cr_pushcrid_store_item
{
    BOOLEAN                 used;               /* Is this item used to hold current data? */
    ULONG              push_crid;       /* pushcrid  */
	XTIME 				exp_time;
    DVB_EVENT_REF  dvb_event_ref;  /* event ref Pushcrid */
    XTIME             start_time;         /* Pushcrid event start time */
    XULONG            	duration;           /* Pushcrid event duration */
    TIME_STAMP   last_time_stamp;    /* Last timestamp when this Pushcrid
                                                  was found */
} CR_PUSHCRID_STORE_ITEM;
#endif

typedef struct _unique_search_handle
{
    XCRID_HANDLE    handle;     /* unique CRID handle */
    XUSHORT         searchTag; /* unique Search TAG */
    CR_SEARCH_TYPE  cridType;  /* CRID search Type */
    XULONG          crid_id;    /*Series_Id*/
    ULONG           search_mask;
    BOOLEAN sentInfo;        /* Has the information been requested. */
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
   SERVICE_REF      service;
   XULONG          start_time;
   XULONG          duration;
   XULONG          start_guard_duration;
   XULONG          end_guard_duration;
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/
}UNIQUE_SEARCH_HANDLE;


/* CRS event Q full issue */
#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)

typedef struct _cri_node
{
    XCRID_HANDLE handle;
    XULONG crid_id;             /* Series_Id*/
    CR_SEARCH_TYPE cridType;
    struct _cri_node *next;
}CRI_NODE;

#endif


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
STATUS CridSRSfind( const CR_SEARCH_ID searchID, SRS_REQUEST_ITEM * requestItem);
/*!<
  \Description: Returns a search request item based on a unique search ID.
  \Parameters:
      \- searchID : unique search identifier
	  \- requestItem : matched item to be returned.
	  \- preambleReq : Should the CRID preamble string be returned.
   \Returns: unique search item or null.
\*===========================================================================*/

void CridSRSbegin( const CR_SEARCH_TYPE searchType );
/*!<
  \Description: Forces retrieval of get next item to start from the first item
                in the search request store, for any or a particular crid type
  \Parameters:
      \- searchType : CRID type to return on a get next request.
\*===========================================================================*/

XULONG CridSRSsize( void );
/*!<
  \Description: Returns the number of items stored in the search request store.

   \Returns: The number of items stored
\*===========================================================================*/

STATUS CridSRSinsert( CRI_PL_ADD_CRID * cridItem, CR_SEARCH_ID * searchID );
/*!<
  \Description: Stores a new search string within the search request store
  \Parameters:
      \- cridString : CRID search string to erase.
	  \- searchID:	New search ID for item.
   \Returns: Returns OK, if successfully added.
\*===========================================================================*/

STATUS CridSRSerase( const CRI_PL_DELETE_CRID * cridItem, CR_SEARCH_ID * searchID);
/*!<
  \Description: Remove a CRID search string from the store
  \Parameters:
      \- cridItem : CRID handle string to be removed.
	  \- searchID : Search ID of the item deleted.
  \Returns: Returns OK, if successfuly deleted.
\*===========================================================================*/

void CridSRSreleaseInfo( const XCRID_HANDLE * handle );
/*!<
  \Description: Remove a CRID handle from the store
  \Parameters:
      \- handle : unique crid handle to match against
  \Returns: N/A
\*===========================================================================*/

void CridSRSreleaseResult( const XCRIDRES_HANDLE handle );
/*!<
  \Description: Removes a specific CRID from the staore
  \Parameters:
      \- handle : relating to the stored CRID item
  \Returns: N/A
\*===========================================================================*/

void CridSRSclear( const CR_SEARCH_TYPE cridType );
/*!<
  \Description: Clears all the items within the search request store for a
  				specific crid type.
  \Parameters:
		\- cridType : The type of CRID in the store to clear.
\*===========================================================================*/
#if defined (ENABLE_MHSI_SUPPORT)
STATUS CridSRSgetNextForSearchType( SRS_REQUEST_ITEM * requestItem, ULONG search_mask);
/*!<
  \Description: Returns the next search item within the store. Will return a
  				NULL pointer when at the end of the store or the store is empty.
  \Parameters:
      \- requestItem : Returns pointer to the next search item or null when
                       no items are present or at the end of the store.
      \- preambleReq : Should the CRID preamble string be returned.

  \Returns: Returns OK, if an item was found, otherwise an error
\*===========================================================================*/
#else
STATUS CridSRSgetNext( SRS_REQUEST_ITEM * requestItem);
/*!<
  \Description: Returns the next search item within the store. Will return a
  				NULL pointer when at the end of the store or the store is empty.
  \Parameters:
      \- requestItem : Returns pointer to the next search item or null when
                       no items are present or at the end of the store.
      \- preambleReq : Should the CRID preamble string be returned.

  \Returns: Returns OK, if an item was found, otherwise an error
\*===========================================================================*/
#endif
#ifdef ENHANCED_DB_CRID_SEARCH
STATUS CridSRSgetNextSeriesCrid( SRS_REQUEST_ITEM * requestItem,USHORT *crid_index,CR_SEARCH_TYPE  cridType);
#endif
STATUS CridSRSgetInfo( const XCRIDRES_HANDLE handle, XRESOLVE_INFO * info );
/*!<
  \Description: Returns the Xresolve information associated with a handle.
  \Parameters:
      \- handle : unique search identifier
      \- info: Xresolve information to pass back

  \Returns: Returns OK if the data is present otherwise an error.
\*===========================================================================*/

STATUS CridSRSaddMatchedItem( CR_MATCHED_EVENT matchedInfo,
								   XCRIDRES_HANDLE * item_handle );
/*!<
  \Description: Stores a matched item against a CRID handle
  \Parameters:
      \- matchedInfo: matched item information
      \- item_handle: unique crid handle

  \Returns: Returns OK if the data was added otherwise an error.
\*===========================================================================*/

BOOLEAN CridSRSactive( void );
/*!<
  \Description: Check if a CRID string has already been stored.

  \Returns: Returns True if the SRS is ready for use else returns false.
\*===========================================================================*/

void CridSRSactivated(  void );
/*!<
  \Description: Marks the SRS as being ready to use.

  \Returns: N/A
\*===========================================================================*/


BOOLEAN CridSRSexist( const XCRID_HANDLE * crid_handle );
/*!<
  \Description: Check if a CRID string has already been stored.
  \Parameters:
      \- crid_handle: unique crid handle

  \Returns: Returns True if the crid string already exist else false.
\*===========================================================================*/

CR_SEARCH_TYPE CridSRSgetCridType( const XCRID_HANDLE * cridHandle );
/*!<
  \Description: Returns the CRID type for a specific search ID.
  \Parameters:
      \- cridHandle :CRID handle to return crid type against

  \Returns: Returns CRID type, or CR_NOT_SET if no match found.
\*===========================================================================*/

CR_SEARCH_ID CridSRSgetSearchID( const XCRID_HANDLE * cridHandle );
/*!<
  \Description: Returns the search identification for a specific crid handle.
  \Parameters:
      \- cridHandle :CRID handle to return search identification against

  \Returns: Returns search identification.
\*===========================================================================*/

void InitialiseStores(void);

#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
STATUS GetSearchTagByCridHandle(CRI_NODE *cri_node, CR_SEARCH_ID *search_id);
#endif

#endif
