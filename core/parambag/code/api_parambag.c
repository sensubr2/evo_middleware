/*****************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Media Extender
*  Task/Module Name    : API Implementation
*  File Name           :  api_parambag.c
*  Author              :   Chandrashekar D kadlajji
*  Originated          :
*
*  Description         : This contains the API implementations of the ParamBag module. 
*
*                      : 
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#include <stdio.h>
#include <string.h>

#include "parambagtypes.h"
#include "parambagapi.h"
#include "parambag_port.h"
#include "parambag_mgr.h"
#include "parambag_internal.h"

/*
*! breief -  API function defenitions
*/
extern char * PARAMBAG_GetVersion ();

/****************************************************************************
*
*  Function Name : PARAMBAG_API_Create
*
******************************************************************************/
/*!
*  \brief     This API is used to create a Parameter Bag for specifying various parameters 
*               for the Navigator device discovery and catalogue browsing.
* 
*
*  \param[out]      param_bag   The handle to the parameter bag created.
*  \return         PARAMBAG_STATUS_OK - If succesful in creating the parameter bag. 
*                     PARAMBAG_STATUS_INVALID_PARAMS - if input paramaeter is null. 
*    
******************************************************************************/

PARAMBAG_API_STATUS PARAMBAG_API_Create(PARAMBAG_PARAMETER_BAG *param_bag)
{
    PARAMBAG_API_STATUS return_status = PARAMBAG_STATUS_INVALID_PARAMS;
    static PARAMBAG_BOOL versionDisplay = PARAMBAG_TRUE;
	
    PARAMBAG_LOG_DECLARE_FUNCTION("PARAMBAG_API_Create");
    PARAMBAG_LOG_ENTRY();

    if(versionDisplay)
    {
	 PARAMBAG_LOG_LOW_REPORT((PARAMBAG_TRACE_INFO_LOW_REPORT,
            						        " PARAMBAG Version : %s", PARAMBAG_GetVersion ())); 

	 versionDisplay = PARAMBAG_FALSE;
    }
   
    if( param_bag != NULL )
    {
        return_status = PARAMBAG_ParameterBagCreate(param_bag);
    }

    PARAMBAG_LOG_LOW_REPORT((PARAMBAG_TRACE_INFO_LOW_REPORT,
                "exit status = %x",return_status));
    PARAMBAG_LOG_EXIT();
    
    return return_status;
   
}


/*******************************************************************************
*
*  Function Name : PARAMBAG_API_SetParameter
*
******************************************************************************/
/*!
*  \brief - This API is used to set the parameter of the Navigator parameter bag. 
*
*  \param[in] param_bag - unique handle to the param bag where the parameter 
*                                         needs to be set
*  \param[in] param - paramter to be set. 
*  \param[in] num_of_params - number of paramters to be set. 
*
*  \return PARAMBAG_STATUS_OK - If succesful in deleting the parameter bag. 
*             PARAMBAG_STATUS_INVALID_PARAMS - If input parameter is NULL. 
*
******************************************************************************/


 PARAMBAG_API_STATUS PARAMBAG_API_SetParameter
                                                      ( PARAMBAG_IN PARAMBAG_PARAMETER_BAG param_bag,
                                                        PARAMBAG_IN PARAMBAG_BAG_PARAMETER *pParam,
                                                        PARAMBAG_IN PARAMBAG_ULONG num_of_params )
 {

    PARAMBAG_API_STATUS return_status = PARAMBAG_STATUS_INVALID_PARAMS;

    PARAMBAG_LOG_DECLARE_FUNCTION("PARAMBAG_API_SetParameter");
    PARAMBAG_LOG_ENTRY();

   if (pParam!=NULL)
   {
       return_status = PARAMBAG_SetParameter(param_bag,pParam,num_of_params);
   }

    PARAMBAG_LOG_LOW_REPORT((PARAMBAG_TRACE_INFO_LOW_REPORT,
                "exit status = %x",return_status));
    PARAMBAG_LOG_EXIT();
    
    return return_status;

 }


/*******************************************************************************
*
*  Function Name : PARAMBAG_API_ParameterBagGetParameter
*
******************************************************************************/
/*!
*  \brief   - This API is used to get the a parameter set in the parameter bag. 
*
*  \param[in] param_bag - unique handle to the param bag where the parameter 
*                                         needs to be retrived. 
*  \param[in] param - address where the retrived paramter needs to be stored. 
*
*  \return PARAMBAG_STATUS_OK - If succesful in deleting the parameter bag. 
*             PARAMBAG_STATUS_INVALID_PARAMS - If input parameter is NULL. 
*
******************************************************************************/

PARAMBAG_API_STATUS PARAMBAG_API_GetParameter
                                            (  PARAMBAG_IN        PARAMBAG_PARAMETER_BAG param_bag,
                                               PARAMBAG_IN_OUT PARAMBAG_BAG_PARAMETER *pParam,
                                               PARAMBAG_IN        PARAMBAG_ULONG num_of_params)
 {

    PARAMBAG_API_STATUS return_status;

    PARAMBAG_LOG_DECLARE_FUNCTION("PARAMBAG_API_GetParameter");
    PARAMBAG_LOG_ENTRY();


    return_status = PARAMBAG_GetParameter(param_bag,pParam,num_of_params);

    PARAMBAG_LOG_LOW_REPORT((PARAMBAG_TRACE_INFO_LOW_REPORT,
                "exit status = %x",return_status));    
    PARAMBAG_LOG_EXIT();
    
    return return_status;

 }

/*******************************************************************************
*
*  Function Name : PARAMBAG_API_GetParameterCount
*
******************************************************************************/
/*!
*  \brief  - This function is used to get the number of paramters set in the given paramter bag. 
*
*  \param[in] param_bag - unique handle to the param bag for which the parameter count needs
*                                      to be retrieved. 
*  \param[in] num_of_params - address where the retrieved count needs to be stored. 
*
*  \return   PARAMBAG_STATUS_OK - If succesful in retriving the count.
*               PARAMBAG_STATUS_INVALID_PARAMS - If input parameter is NULL. 
*
******************************************************************************/

PARAMBAG_API_STATUS PARAMBAG_API_GetParameterCount
                                                       ( PARAMBAG_IN PARAMBAG_PARAMETER_BAG param_bag,
                                                        PARAMBAG_OUT PARAMBAG_USHORT *num_of_params)
 {

    PARAMBAG_API_STATUS return_status = PARAMBAG_STATUS_INVALID_PARAMS;

    PARAMBAG_LOG_DECLARE_FUNCTION("PARAMBAG_API_GetParameterCount");
    PARAMBAG_LOG_ENTRY();

    if (num_of_params!= NULL)
    {
        return_status = PARAMBAG_GetParameterCount(param_bag,num_of_params);
    }

    PARAMBAG_LOG_LOW_REPORT((PARAMBAG_TRACE_INFO_LOW_REPORT,
                "exit status = %x",return_status));
    PARAMBAG_LOG_EXIT();
    
    return return_status;

 }

/*******************************************************************************
*
*  Function Name : PARAMBAG_API_CopyParamBag
*
******************************************************************************/
/*!
*  \brief   - This API is used to copy a parameter to a specified destination parameter bag. 
*
*  \param[in] source_param_bag - unique handle to the source param bag. 
*  \param[in] dest_param_bag - address to the destination param bag. 
*
*  \return PARAMBAG_STATUS_OK - If succesful in deleting the parameter bag. 
*             PARAMBAG_STATUS_INVALID_PARAMS - If input parameter is NULL. 
*
******************************************************************************/

PARAMBAG_API_STATUS PARAMBAG_API_CopyParamBag
                                                        ( PARAMBAG_OUT PARAMBAG_PARAMETER_BAG *dest_param_bag,
                                                           PARAMBAG_IN  PARAMBAG_PARAMETER_BAG source_param_bag )
 {

    PARAMBAG_API_STATUS return_status;

    PARAMBAG_LOG_DECLARE_FUNCTION("PARAMBAG_API_CopyParamBag");
    PARAMBAG_LOG_ENTRY();


    return_status = PARAMBAG_ParameterBagCopy(dest_param_bag,source_param_bag);

    PARAMBAG_LOG_LOW_REPORT((PARAMBAG_TRACE_INFO_LOW_REPORT,
                "exit status = %x",return_status));
    PARAMBAG_LOG_EXIT();
    
    return return_status;

 }

/*******************************************************************************
*
*  Function Name : PARAMBAG_API_ParameterBagDestroy
*
******************************************************************************/
/*!
*  \brief    - This API is used to destroy a parameter bag specified. 
*
*  \param[in]  param_bag - unique handle for the param bag. 
*
*  \return   PARAMBAG_STATUS_OK - If succesful in copying the param bag.
*               PARAMBAG_STATUS_INVALID_PARAMS - If input parameter is NULL. 
*
******************************************************************************/
PARAMBAG_API_STATUS PARAMBAG_API_ParameterBagDestroy
                                                                 (PARAMBAG_IN PARAMBAG_PARAMETER_BAG param_bag)
{

    PARAMBAG_API_STATUS return_status;

    PARAMBAG_LOG_DECLARE_FUNCTION("PARAMBAG_API_ParameterBagDestroy");
    PARAMBAG_LOG_ENTRY();


    return_status = PARAMBAG_ParameterBagDestroy(param_bag);

    PARAMBAG_LOG_LOW_REPORT((PARAMBAG_TRACE_INFO_LOW_REPORT,
                "PARAMBAG_API_ParameterBagCreate," "exit status = %x",return_status));
    PARAMBAG_LOG_EXIT();
    
    return return_status;

 }

