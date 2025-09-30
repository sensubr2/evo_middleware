/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Netfront Plugin
*  File Name           :  nfp_utility.h
*  Author              :
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef NFP_UTILITY_H_
#define NFP_UTILITY_H_

/*****************************************************************************
* Function Name :   NFUtility_GetComponents
* Description   :   Method for getting list of available Audio/Video/Subtitle components
* Parameters    :   NPP            instance    : instance of plugin
*                   TNDCObjectInfo *obj_info    : object information
*                   TNDCMethodInfo *method_info : method information
*                   slim_int       argc        : number of argument
*                   slim_char      **argv      : argumnet list
*                   TNDCValue      *result     : return value of API
* Changes       :
* Returns       :   SLIM_E_OK      : if succesfully handle request
*                   SLIM_E_GENERIC : otherwise
*****************************************************************************/
slim_int NFUtility_GetComponents(NPP instance, TNDCObjectInfo *in_obj, 
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, 
    TNDCValue *out_result);

/*****************************************************************************
* Function Name :   NFUtility_GetCurrentActiveComponents
* Description   :   Method for getting currently selected/active Audio/Video/Subtitle component
* Parameters    :   NPP            instance    : instance of plugin
*                   TNDCObjectInfo *obj_info    : object information
*                   TNDCMethodInfo *method_info : method information
*                   slim_int       argc        : number of argument
*                   slim_char      **argv      : argumnet list
*                   TNDCValue      *result     : return value of API
* Changes       :
* Returns       :   SLIM_E_OK      : if succesfully handle request
*                   SLIM_E_GENERIC : otherwise
*****************************************************************************/
slim_int NFUtility_GetCurrentActiveComponents(NPP instance, 
    TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, 
    slim_char **in_argv, TNDCValue *out_result);

/*****************************************************************************
* Function Name :   NFUtility_SelectComponent
* Description   :   Method for selecting a Audio/Video/Subtitle component
* Parameters    :   NPP            instance    : instance of plugin
*                   TNDCObjectInfo *obj_info    : object information
*                   TNDCMethodInfo *method_info : method information
*                   slim_int       argc        : number of argument
*                   slim_char      **argv      : argumnet list
*                   TNDCValue      *result     : return value of API
* Changes       :
* Returns       :   SLIM_E_OK      : if succesfully handle request
*                   SLIM_E_GENERIC : otherwise
*****************************************************************************/
slim_int NFUtility_SelectComponent(NPP instance, TNDCObjectInfo *in_obj, 
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, 
    TNDCValue *out_result);

/*****************************************************************************
* Function Name :   NFUtility_UnselectComponent
* Description   :   Method for unselecting the selected Audio/Video/Subtitle component
* Parameters    :   NPP            instance    : instance of plugin
*                   TNDCObjectInfo *obj_info    : object information
*                   TNDCMethodInfo *method_info : method information
*                   slim_int       argc        : number of argument
*                   slim_char      **argv      : argumnet list
*                   TNDCValue      *result     : return value of API
* Changes       :
* Returns       :   SLIM_E_OK      : if succesfully handle request
*                   SLIM_E_GENERIC : otherwise
*****************************************************************************/
slim_int NFUtility_UnselectComponent(NPP instance, TNDCObjectInfo *in_obj, 
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, 
    TNDCValue *out_result);

#endif /*NFP_UTILITY_H_*/

