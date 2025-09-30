/*****************************************************************************
*  Copyright (c) 2005  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y		C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name 	   :  NDS Core EPG Engine
*  Task/Module Name    :  Interface to EPG Engine
*  File Name		   :  WishList.h
*  Author			   :  Sunil Kumar R
*  Originated		   :
*
*  Description		   :  AppEngine header file for Wish List.
*
*****************************************************************************/
#ifdef FEATURE_WISHLIST
#ifndef _WISHLIST_H_
#define _WISHLIST_H_

/************************Structures of WishList *****************************/

/* Wish List Item structure to hold the content id's */
typedef struct _WISH_LIST_ITEM
{
    UBYTE content_identifier[EPGE_NV_MAX_LOCATOR_URI_LENGTH + PREFIX_AND_TER_LEN]; /* content Identifier */
} WISH_LIST_ITEM;

/********************Function prototypes ************************************/

/****************External Functions Exposed *********************************/

/*****************************************************************************
*
* Function Name :   ENGAPIWishListGetListSize
* Description   :   Function to Get the number of wish list items
*                       stored in NVRAM.
* Parameters    :   _out_ USHORT *list_size - number of wish list items stored
*                                             in NVRAM.
*
* Returns       :   STATUS - ERROR if input parameters is NULL else OK
*
*****************************************************************************/
STATUS ENGAPIWishListGetListSize (_out_ USHORT *list_size);

/*****************************************************************************
*
* Function Name :   ENGAPIWishListGetList
* Description   :   Function to Get the Persisted wish list items
*                       from NVRAM.
* Parameters    :   _out_ WISH_LIST_ITEM *wish_list_item - Wish List Item.
*
* Returns       :   STATUS - ERROR if input parameters is NULL or
*                            NVRAM read failed else OK.
*
*****************************************************************************/
STATUS ENGAPIWishListGetList(_out_ WISH_LIST_ITEM *wish_list_item);

/*****************************************************************************
*
* Function Name :   ENGAPIWishListSetList
* Description   :   Function to Persist the wish list items
*                       in NVRAM.
* Parameters    :   _in_ WISH_LIST_ITEM *wish_list_item - Wish List Item.
*                   _in_ USHORT wl_size - size of wish list.
*
* Returns       :   STATUS - OK if wish list items are stored in NVRAM.
*                            ERROR if input parameters are invalid or
*                            all the wish list items are not stored in NVRAM.
*
*****************************************************************************/
STATUS ENGAPIWishListSetList(_in_ WISH_LIST_ITEM *wish_list_item, _in_ USHORT wl_size);

/*****************************************************************************
*
* Function Name :   ENGAPIWishListGetLocatorTypes
* Description   :   Function to get the locator types sroted in NVRAM to
*                       loc_type array.
* Parameters    :   _out_ LOCATOR_TYPE *loc_type - Locator type array.
*                   _in_ USHORT loc_size - size of locator types..
*
* Returns       :   STATUS - OK if wish list items are stored in NVRAM.
*                            ERROR if input parameters are invalid or
*                            all the wish list items are not stored in NVRAM.
*
*****************************************************************************/
STATUS ENGAPIWishListGetLocatorTypes(_out_ LOCATOR_TYPE *loc_type_array, _in_ USHORT loc_size);

/*****************************************************************************
*
* Function Name :   ENGAPIWishListRemoveAll
* Description   :   Function to remove all the wishlist items stored in NVRAM.
*
* Returns       :   STATUS - OK if all the wish list items are removed from NVRAM.
*                            ERROR if wishlist items is not removed from NVRAM.
*
*****************************************************************************/
STATUS ENGAPIWishListRemoveAll(void);

#endif /* _WISHLIST_H_ */
#endif /* FEATURE_WISHLIST */

