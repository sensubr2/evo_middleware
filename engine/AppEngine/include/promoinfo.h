/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L
********************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  Project Name     :  AppEngine
*  Task/Module Name :
*  File Name        :  promoinfo.h
*  Author           :  Mohan T
*  Originated       :
*
*  Description      : Interface for promoinfo module.
*
*******************************************************************************/

#ifndef _PROMO_INFO_H_
#define _PROMO_INFO_H_

typedef enum _PROMO_UPDATE_EVENT_MASK
{
    PROMO_NONE_MASK = 0x00,
    PROMO_GLOBAL_RECEIVED_MASK = 0x01,
    PROMO_LIST_RECEIVED_MASK = 0x02,
    PROMO_SERVICE_RECEIVED_MASK = 0x04,
    PROMO_POSTER_ACQUIRED_MASK = 0x08
}PROMO_UPDATE_EVENT_MASK;

typedef struct _PROMO_NOTIFY_PAYLOAD
{
    ULONG event;
    USHORT poster_index;
    USHORT list_type;
    PROMO_UPDATE_EVENT_MASK update;
}PROMO_NOTIFY_PAYLOAD;

typedef enum _PROMO_NOTIFY_EVENT
{
    PROMO_NOTIFY_APP
}PROMO_NOTIFY_EVENT;

typedef struct _EPG_PROMO_INFO
{
    UBYTE portal_url[EPGE_MAX_PROMO_URL_LEN_STORED + 1];
    UBYTE poster_url[EPGE_MAX_PROMO_URL_LEN_STORED + 1];
    UBYTE poster_path[EPGE_MAX_PROMO_URL_LEN_STORED + 1];
    UBYTE type;
    ULONG index;
    LONG poster_error;
}EPG_PROMO_INFO;

typedef enum _POSTER_IMAGE_STATUS
{
    POSTER_IMAGE_AVAILABLE,
    POSTER_IMAGE_URL_NOT_AVAILABLE,
    POSTER_IMAGE_NOT_DOWNLOADED
} POSTER_IMAGE_STATUS;

typedef enum _PROMO_LIST_TYPE
{
    PROMO_LIST_TYPE_NONE = 0x00,
    PROMO_LIST_TYPE_HOME_SCREEN = 0x01
} PROMO_LIST_TYPE;


#ifdef FEATURE_PROMO_EX_SUPPORT

typedef void (*PromoStatusCB)(PROMO_UPDATE_EVENT_MASK status, USHORT poster_index,
    USHORT list_type);

/*******************************************************************************
 *  Function Name : ENGAPIPromoInfoRegisterCallbackHandler
 *  Description   : API to register the callback function to notify the updates
 *                  on promotional information.
 *  Arguments In  : PromoInfoStatusCB *fp - callback function pointer
 *  Returns       : void
 *******************************************************************************/
void ENGAPIPromoInfoRegisterCallbackHandler(_in_ PromoStatusCB callback);

/*******************************************************************************
 *  Function Name : ENGAPIPromoInfoGetIPortalURL
 *  Description   : API to get the global portal URL. This URL is associated
 *                  with iTV key.
 *  Arguments In  : UBYTE *url - pointer to get the URL
 *                : USHORT url_max_size - max size allocated by the user for URL
 *  Returns       : STATUS
 *******************************************************************************/
STATUS ENGAPIPromoInfoGetIPortalURL(_in_ UBYTE *url, _in_ USHORT url_max_size);

/*******************************************************************************
 *  Function Name : ENGAPIPromoInfoGetServicePromoURL
 *  Description   : API to get the Service specific URL
 *  Arguments In  : _in_ SERVICE_REF *serv_ref - service info
 *                : UBYTE *url - pointer to get the URL
 *                : USHORT url_max_size - max size allocated by the user for URL
 *  Returns       : STATUS: OK / ERROR
 *******************************************************************************/
STATUS ENGAPIPromoInfoGetServicePromoURL(_in_ SERVICE_REF *serv_ref, _out_ UBYTE *url, _in_ USHORT url_max_size);

/*******************************************************************************
 *  Function Name : ENGAPIGetEPGPromoInfo
 *  Description   : API to get the  poster Path and portal url amd
 *                  other epg promo details from promolist
 *  Arguments In  : _in_ ULONG promoIndex - home screen promo index
 *                : _in_ ULONG listType - promo type
 *                : _out_ EPG_PROMO_INFO *epgPromo - epg promo info to be populated
 *  Returns       : STATUS
 *******************************************************************************/
STATUS  ENGAPIGetEPGPromoInfo(_in_ ULONG promo_index, _in_ UBYTE type, _out_ EPG_PROMO_INFO *epg_promo);

/*******************************************************************************
 *  Function Name : ENGAPIPromoInfoGetEPGPromoListSize
 *  Description   : API to get the EPG Promo list size
 *  Arguments In  : _in_ ULONG listType - promo list type
 *  Returns       : STATUS
 *******************************************************************************/
STATUS ENGAPIPromoInfoGetEPGPromoListSize(_in_ UBYTE type, _out_ ULONG * size);

/*******************************************************************************
 *  Function Name : PROMOINFO_Init
 *  Description   : Function to initialise the promo info. Tried start the
 *                  random timer after bootup to download the posters which is
 *                  not downloded last time.
 *  Arguments In  : void
 *  Returns       : OK - on successful initialisation
 *                  ERROR - if unsuccessful
 *******************************************************************************/
STATUS PROMOINFO_Init(void);

/*******************************************************************************
 *  Function Name : PROMOINFO_ProcessPromoBmail
 *  Description   : To parse and update the promo cache
 *  Arguments In  : UBYTE *mailtext - pointer to PromoBmail text.
 *  Returns       : OK - if Bmail text processed successfully
 *                  ERROR - if failed to
 *******************************************************************************/
STATUS PROMOINFO_ProcessPromoBmail(_in_ UBYTE *mailtext);

/*******************************************************************************
 *  Function Name : PROMOINFO_StorePromoInfo
 *  Description   :  Function to store the updated promo info cache.
 *  Arguments In  : void
 *  Returns       : OK - if promo info is stored successfully
 *                  ERROR - if failed to store
 *******************************************************************************/
STATUS PROMOINFO_StorePromoInfo(void);

/*******************************************************************************
 *  Function Name : PROMOINFO_Handler
 *
 *  Description   : Function to handle events posted for PromoInfo module.
 *
 *  Arguments In  : _in_ ULONG event,_in_ void *payload
 *
 *  Returns       : STATUS
 *
 *******************************************************************************/
STATUS PROMOINFO_Handler(_in_ ULONG event, _in_ void *payload);

/*******************************************************************************
 *  Function Name : PROMOINFO_OFSHandler
 *
 *  Description   : Function to handle events
                    EV_OFS_OBJECT_ACQUIRED/EV_OFS_OBJECT_NOT_ACQUIRED posted
                    from core.
 *
 *  Arguments In  : _in_ ULONG event,_in_ void *payload
 *
 *  Returns       : STATUS
 *
 *******************************************************************************/
STATUS PROMOINFO_OFSHandler(_in_ ULONG event, _in_ void *payload);

#endif /*FEATURE_PROMO_EX_SUPPORT*/

#endif /*_PROMO_INFO_H_*/


