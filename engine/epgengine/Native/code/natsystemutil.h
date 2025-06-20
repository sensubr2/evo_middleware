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
*  Project Name        :  EPGEngine                                           *
*  Task/Module Name    :  Native System Util module                           *
*  File Name           :  natsystemutil.h                                     *
*  Author              :  Sunil Kumar R                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  System Utilities for the Native interface           *
*                      :                                                      *
*                                                                             *
******************************************************************************/

#ifndef _NAT_SYSTEMUTIL_H_
#define _NAT_SYSTEMUTIL_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

/*****************************************************************************
*
* Function Name :   JavaStringFromSysString
* Description   :   Function to return a Java String object from a
*                        System String Handle.
* Parameters    :   _in_ NatEnv *env - Environment for Native
*                   _in_ SYSTEMSTRING_Encoding encoding - The System String encoding type
*                   _in_ SYSTEMSTRING_Handle data - The handle of System String
*
* Returns       :   jstring - String got from system string handle.
*
*****************************************************************************/
jstring JavaStringFromSystemString(_in_ NatEnv *env, _in_ SYSTEMSTRING_Encoding encoding,
    _in_ SYSTEMSTRING_Handle data);

/*****************************************************************************
*
* Function Name :   JavaByteArrayFromSystemString
* Description   :   Function to return a Java Byte array object from a
*                        System String Handle.
* Parameters    :   _in_ NatEnv *env - Environment for Native
*                   _in_ SYSTEMSTRING_Encoding encoding - The System String encoding type
*                   _in_ SYSTEMSTRING_Handle data - The handle of System String
*
* Returns       :   jstring - String got from system string handle.
*
*****************************************************************************/
jbyteArray JavaByteArrayFromSystemString(_in_ NatEnv *env,
    _in_ SYSTEMSTRING_Encoding encoding, _in_ SYSTEMSTRING_Handle data);

/*****************************************************************************
*
* Function Name :   JavaStringFromSystemLocator
* Description   :   Function to return a Java String object from a
*                        System Locator Handle.
* Parameters    :   _in_ NatEnv *env - Environment for Native
*                   _in_ SYSTEMLOCATOR_Handle sys_loc_handle - The System Locator
*                   _in_ ULONG locator_property_id - Locator Property Id
*
* Returns       :   jstring - String got from system locator handle.
*
*****************************************************************************/
jstring JavaStringFromSystemLocator(_in_ NatEnv *env, _in_ SYSTEMLOCATOR_Handle sys_loc_handle,
    _in_ ULONG locator_property_id);

/*****************************************************************************
*
* Function Name :   JavaStringToSystemString
* Description   :   Function to return a Java String object to a
*                        System string .
* Parameters    :   _in_ NatEnv *env - Environment for Native
*                   _in_ jstring javaString
*                   _out_ SYSTEMSTRING_Handle *string_handle
*
* STATUS       :   MDM_STATUS_OK if success else ERROR
*
*****************************************************************************/
 STATUS JavaStringToSystemString(_in_ NatEnv *env,
    _in_ jstring javaString, _out_ SYSTEMSTRING_Handle *string_handle);
#endif /*_NAT_SYSTEMUTIL_H_*/

