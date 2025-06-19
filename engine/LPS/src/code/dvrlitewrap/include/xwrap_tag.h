/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file xwrap_tag.h
 *  \brief XWRAP Tag for folder support.
 *
 *  Wrapper Interfaces to XTV TAG module
 *
 *  $$Author: pranayj $
 *
 */

#ifndef _XWRAP_TAG_H_
#define _XWRAP_TAG_H_

#ifdef FEATURE_FOLDER_SUPPORT
/*******************************************************************************
 *                               Includes                                      *
 *******************************************************************************/

/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/
#ifdef FEATURE_USB_XTVLITE
#define XWRAP_TAG_Open DVR_TAG_Open
#define XWRAP_TAG_Close DVR_TAG_Close
#define XWRAP_TAG_TagEvent DVR_TAG_TagEvent
#define XWRAP_TAG_TagSelectedEvents DVR_TAG_TagSelectedEvents
#define XWRAP_TAG_UntagEvent DVR_TAG_UntagEvent
#define XWRAP_TAG_UnTagAllEvents DVR_TAG_UnTagAllEvents
#define XWRAP_TAG_Lock DVR_TAG_Lock
#define XWRAP_TAG_Unlock DVR_TAG_Unlock
#define XWRAP_TAG_HasLockEvents DVR_TAG_HasLockEvents
#define XWRAP_TAG_DeleteItem DVR_TAG_DeleteItem
#define XWRAP_TAG_GetNumItems DVR_TAG_GetNumItems
#define XWRAP_TAG_GetItem DVR_TAG_GetItem
#define XWRAP_TAG_AddItem DVR_TAG_AddItem
#define XWRAP_TAG_IsEventAssociated DVR_TAG_IsEventAssociated
#define XWRAP_TAG_FilterSortType DVR_TAG_FilterSortType
#define XWRAP_TAG_SetPropData DVR_TAG_SetPropData
#define XWRAP_TAG_SetPropString DVR_TAG_SetPropString
#define XWRAP_TAG_SetPropNumberShort DVR_TAG_SetPropNumberShort
#define XWRAP_TAG_SetPropNumberLong DVR_TAG_SetPropNumberLong
#define XWRAP_TAG_SetPropBool DVR_TAG_SetPropBool
#define XWRAP_TAG_GetPropData DVR_TAG_GetPropData
#define XWRAP_TAG_GetPropString DVR_TAG_GetPropString
#define XWRAP_TAG_GetPropNumberShort DVR_TAG_GetPropNumberShort
#define XWRAP_TAG_GetPropNumberLong DVR_TAG_GetPropNumberLong
#define XWRAP_TAG_GetPropBool DVR_TAG_GetPropBool

#else

#define XWRAP_TAG_Open XTAG_Open
#define XWRAP_TAG_Close XTAG_Close
#define XWRAP_TAG_TagEvent XTAG_TagEvent
#define XWRAP_TAG_TagSelectedEvents XTAG_TagSelectedEvents
#define XWRAP_TAG_UntagEvent XTAG_UntagEvent
#define XWRAP_TAG_UnTagAllEvents XTAG_UnTagAllEvents
#define XWRAP_TAG_Lock XTAG_Lock
#define XWRAP_TAG_Unlock XTAG_UnLock
#define XWRAP_TAG_HasLockEvents XTAG_HasLockEvents
#define XWRAP_TAG_DeleteItem XTAG_DeleteItem
#define XWRAP_TAG_GetNumItems XTAG_GetNumItems
#define XWRAP_TAG_GetItem XTAG_GetItem
#define XWRAP_TAG_AddItem XTAG_AddItem
#define XWRAP_TAG_IsEventAssociated XTAG_IsEventAssociated
#define XWRAP_TAG_FilterSortType XTAG_FilterSortType
#define XWRAP_TAG_SetPropData XTAG_SetPropData
#define XWRAP_TAG_SetPropString XTAG_SetPropString
#define XWRAP_TAG_SetPropNumberShort XTAG_SetPropNumberShort
#define XWRAP_TAG_SetPropNumberLong XTAG_SetPropNumberLong
#define XWRAP_TAG_SetPropBool XTAG_SetPropBool
#define XWRAP_TAG_GetPropData XTAG_GetPropData
#define XWRAP_TAG_GetPropString XTAG_GetPropString
#define XWRAP_TAG_GetPropNumberShort XTAG_GetPropNumberShort
#define XWRAP_TAG_GetPropNumberLong XTAG_GetPropNumberLong
#define XWRAP_TAG_GetPropBool XTAG_GetPropBool

#endif /* FEATURE_USB_XTVLITE */
#endif /* FEATURE_FOLDER_SUPPORT */

/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */

 /*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */

#endif /* _XWRAP_TAG_H_ */



