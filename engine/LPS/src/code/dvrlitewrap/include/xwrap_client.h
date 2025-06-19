/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file xwrap_client.h
 *  \brief XWRAP Client config.
 *
 *  Wrapper Interfaces to XTV CLIENT config
 *
 *  $$Author: $
 *
 */

#ifndef _XWRAP_CLIENT_H_
#define _XWRAP_CLIENT_H_ 
/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/

/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/
#if ((defined FEATURE_USB_XTVLITE) && (defined FEATURE_BOOKED_PROGRAMS_IN_NVRAM)) || (defined FEATURE_DAI_ZAPPER)
#define XWRAP_CLIENT_Add DVR_CLIENT_Add
#define XWRAP_CLIENT_Delete DVR_CLIENT_Delete
#define XWRAP_CLIENT_FindByName DVR_CLIENT_FindByName
#define XWRAP_CLIENT_Open DVR_CLIENT_Open
#define XWRAP_CLIENT_Close DVR_CLIENT_Close
#define XWRAP_CLIENT_IsOpen DVR_CLIENT_IsOpen
#define XWRAP_CLIENT_SetPropNumber DVR_CLIENT_SetPropNumber
#define XWRAP_CLIENT_GetPropNumber DVR_CLIENT_GetPropNumber
#define XWRAP_CLIENT_SetPropString DVR_CLIENT_SetPropString
#define XWRAP_CLIENT_GetPropString DVR_CLIENT_GetPropString
#define XWRAP_CLIENT_SetPropData DVR_CLIENT_SetPropData
#define XWRAP_CLIENT_GetPropData DVR_CLIENT_GetPropData
#define XWRAP_CLIENT_Lock DVR_CLIENT_Lock
#define XWRAP_CLIENT_Unlock DVR_CLIENT_Unlock
#define XWRAP_CLIENT_GetPropertyInfo DVR_CLIENT_GetPropertyInfo

#else

#define XWRAP_CLIENT_Add XCLIENT_Add
#define XWRAP_CLIENT_Delete XCLIENT_Delete
#define XWRAP_CLIENT_FindByName XCLIENT_FindByName
#define XWRAP_CLIENT_Open XCLIENT_Open
#define XWRAP_CLIENT_Close XCLIENT_Close
#define XWRAP_CLIENT_IsOpen XCLIENT_IsOpen
#define XWRAP_CLIENT_SetPropNumber XCLIENT_SetPropNumber
#define XWRAP_CLIENT_GetPropNumber XCLIENT_GetPropNumber
#define XWRAP_CLIENT_SetPropString XCLIENT_SetPropString
#define XWRAP_CLIENT_GetPropString XCLIENT_GetPropString
#define XWRAP_CLIENT_SetPropData XCLIENT_SetPropData
#define XWRAP_CLIENT_GetPropData XCLIENT_GetPropData
#define XWRAP_CLIENT_Lock XCLIENT_Lock
#define XWRAP_CLIENT_Unlock XCLIENT_Unlock
#define XWRAP_CLIENT_GetPropertyInfo XCLIENT_GetPropertyInfo

#endif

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


#endif /* _XWRAP_CLIENT_H_ */

