/******************************************************************************
 *                                                                            *
 * Copyright (c) Synamedia Limited 2020                                       *
 *                                                                            *
 * P R O P R I E T A R Y & C O N F I D E N T I A L                            *
 *                                                                            *
 * The copyright of this code and related documentation together with         *
 * any other associated intellectual property rights are vested in            *
 * Synamedia Limited and may not be used except in accordance with the terms  *
 * of the licence that you have entered into with Synamedia Limited.          *
 * Use of this material without an express license from Synamedia Limited     *
 * shall be an infringement of copyright and any other intellectual           *
 * property rights that may be incorporated with this material.               *
 *                                                                            *
 ******************************************************************************
 *
 *  Project Name               :  AppEngine
 *  Task/Module Name           :  Pre-integrated OTT Application util
 *  File Name                  :  preintottapputil.c
 *  Author                     :  smarudhachalam
 *  Originated                 :
 *
 *  Description                : App Engine interface for Pre-Integrated OTT App
 *                               Utility Functionalities
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $ Revision:   1.0 $Author:  smarudhachalam  $Date: 21-May-2020 $
 *
 *****************************************************************************/

#ifndef _PREINTOTTAPPUTIL_H_
#define _PREINTOTTAPPUTIL_H_


/*********************External Functions Exposed******************************/

/******************************************************************************
 *  Function    : ENGAPIPreIntOTTAppUtilGetPreIntOTTAppCount
 *
 *  Description : Get the Pre-Integrated OTT Application Count
 *
 *  Parameters  : [OUT] p_ottapps_count: Indicates Pre-Integrated OTT App Count
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIPreIntOTTAppUtilGetPreIntOTTAppCount(_out_ UBYTE* p_ottapps_count);

/******************************************************************************
 *  Function    : ENGAPIPreIntOTTAppUtilGetPreIntOTTAppDiagInfo
 *
 *  Description : Get the Pre-Integrated OTT Application Diagnostics info
 *
 *  Parameters  : [IN]  ottapp_index: Indicates Index of Pre-Integrated OTT App
 *              : [OUT] p_ottapps_diag_info: Indicates Pre-Integrated OTT App Diagnostics Info
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIPreIntOTTAppUtilGetPreIntOTTAppDiagInfo(_in_ UBYTE ottapp_index,
                                                     _out_ PREINTOTTAPPS_DIAG_INFO* p_ottapps_diag_info);

/******************************************************************************
 *  Function    : ENGAPIPreIntOTTAppUtilSetPreIntOTTAppCount
 *
 *  Description : Set the Pre-Integrated OTT Application Count
 *
 *  Parameters  : [IN]  ottapps_count: Indicates Pre-Integrated OTT App Count
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIPreIntOTTAppUtilSetPreIntOTTAppCount(_in_ UBYTE ottapps_count);

/******************************************************************************
 *  Function    : ENGAPIPreIntOTTAppUtilSetPreIntOTTAppDiagInfo
 *
 *  Description : Set the Pre-Integrated OTT Application Diagnostics info
 *
 *  Parameters  : [IN] ottapp_index: Indicates Index of Pre-Integrated OTT App
 *              : [IN] p_ottapp_diag_info: Indicates Pointer to Pre-Integrated OTT App Diagnostics Info
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIPreIntOTTAppUtilSetPreIntOTTAppDiagInfo(_in_ UBYTE ottapp_index,
                                                     _in_ const PREINTOTTAPPS_DIAG_INFO *const p_ottapp_diag_info);


#endif /*_PREINTOTTAPPUTIL_H_*/
