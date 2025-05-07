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
*  Project Name             : MH Core
*  Task/Module Name    :  Param Bag
*  File Name                  : parambag_mgr.h
*  Author                       : Chandrashekar D kadlajji
*  Originated               :
*
*  Description         : The include file for parameter manager module.
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef _PARAMBAG_PARAMMGR_H_
#define _PARAMBAG_PARAMMGR_H_

#define PARAMBAG_PARAMETER_BAG_INVALID   (0xFFFFFFFF)

#ifdef ENABLE_NAVIGATOR_SUPPORT
#ifdef NAV_PROJ_MAX_NUM_PARAMBAGS
#define NAVIGATOR_MAX_NUM_PARAMBAGS          (NAV_PROJ_MAX_NUM_PARAMBAGS)
#else
#define NAVIGATOR_MAX_NUM_PARAMBAGS          10
#endif
#define NAVIGATOR_MAX_NUM_UNIQUE_HANDLES     30
#else
#define NAVIGATOR_MAX_NUM_PARAMBAGS          0
#define NAVIGATOR_MAX_NUM_UNIQUE_HANDLES     0
#endif

#define PARAMBAG_MAX_PARAM_BAGS                 NAVIGATOR_MAX_NUM_PARAMBAGS

#define PARAMBAG_MAX_UNIQUE_HANDLES         NAVIGATOR_MAX_NUM_UNIQUE_HANDLES

typedef enum _param_bag_state
{
    PARAM_BAG_FREE,
    PARAM_BAG_ALLOCATED
}PARAM_BAG_STATE;

typedef enum _parambag_int_availability
{
    PARAMBAG_FREE        = 0,
    PARAMBAG_ALLOCATED   = 1
}PARAMBAG_INT_AVAILABILITY;

/* Structure used for Unique ID handling */
typedef struct _parambag_unique_handle
{
    PARAMBAG_INT_AVAILABILITY state;
    PARAMBAG_ULONG             unique_handle;     /* Unique handle associated - To help verify */
    void                 *real_handle;                  /* Real handle - This will be returned after decoding */
}PARAMBAG_UNIQUE_HANDLE;

typedef struct _PARAMBAG_parameter_bag_list
{
    PARAMBAG_BAG_PARAMETER param;
    struct _PARAMBAG_parameter_bag_list *next;
}PARAMBAG_PARAMETER_BAG_LIST;

typedef struct _PARAMBAG_internal_parameter_bag
{
    PARAM_BAG_STATE state;
    PARAMBAG_PARAMETER_BAG_LIST *parameters;
    PARAMBAG_USHORT number_of_parameters_in_bag;  /* indicates number of parameters present in parameter bag */
    /* Reference count will tell how many are referring to this ParamBag, and will destroy
        this bag only when it reached 0 */
    PARAMBAG_USHORT reference_count;
}PARAMBAG_INTERNAL_PARAMETER_BAG;


/* Functions which are set as static will be declared in parammgr.c file */

/****************************************************************************
*
*  Function Name : PARAMBAG_ParameterBagCreate
*
******************************************************************************/
/*!
*  \brief   : This function creates a parameter bag on the api request and also allocates
*               a unique handle for the bag created. Returns the unique handle for the bag
*               created as an output parameter.
*
*
*  \param[in]    void
*  \param[out]  param_bag - unique handle for the param bag created.
*  \return         PARAMBAG_STATUS_OK - If succesful in creating the parameter bag.
*                     PARAMBAG_STATUS_INVALID_PARAMS - if input paramaeter is null.
*
******************************************************************************/
PARAMBAG_API_STATUS PARAMBAG_ParameterBagCreate(   PARAMBAG_PARAMETER_BAG *param_bag);


/*******************************************************************************
*
*  Function Name : PARAMBAG_SetParameter
*
******************************************************************************/
/*!
*  \brief - This function is used to set the parameter of the parameter bag.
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
PARAMBAG_API_STATUS PARAMBAG_SetParameter(    PARAMBAG_PARAMETER_BAG param_bag,
                                                           PARAMBAG_BAG_PARAMETER *param,
                                                           PARAMBAG_USHORT num_of_params );


/*******************************************************************************
*
*  Function Name : PARAMBAG_GetParameterCount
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
PARAMBAG_API_STATUS PARAMBAG_GetParameterCount
                                                       (PARAMBAG_PARAMETER_BAG param_bag,
                                                        PARAMBAG_USHORT *num_of_params);


/*******************************************************************************
*
*  Function Name : PARAMBAG_ParameterBagGetParameter
*
******************************************************************************/
/*!
*  \brief   - This function is used to get the a parameter set in the parameter bag.
*
*  \param[in] param_bag - unique handle to the param bag where the parameter
*                                         needs to be retrived.
*  \param[in] param - address where the retrived paramter needs to be stored.
*
*  \return PARAMBAG_STATUS_OK - If succesful in deleting the parameter bag.
*             PARAMBAG_STATUS_INVALID_PARAMS - If input parameter is NULL.
*
******************************************************************************/
PARAMBAG_API_STATUS PARAMBAG_GetParameter(    PARAMBAG_PARAMETER_BAG param_bag,
                                                           PARAMBAG_BAG_PARAMETER *param,
                                                            PARAMBAG_USHORT num_of_params);


/*******************************************************************************
*
*  Function Name : PARAMBAG_CopyParamBag
*
******************************************************************************/
/*!
*  \brief   - This function is used to copy the given source bag to a destination param bag
*                specified.
*
*  \param[in]  dest_param_bag - address of the destination parameter bag where the bag needs to
*                    be copied.
*  \param[in]  source_param_bag - unique handle for the source param bag.
*
*  \return   PARAMBAG_STATUS_OK - If succesful in copying the param bag.
*               PARAMBAG_STATUS_INVALID_PARAMS - If input parameter is NULL.
*
******************************************************************************/
PARAMBAG_API_STATUS PARAMBAG_ParameterBagCopy(    PARAMBAG_PARAMETER_BAG *dest_param_bag,
                                                PARAMBAG_PARAMETER_BAG source_param_bag );


/*******************************************************************************
*
*  Function Name : PARAMBAG_CopyParamBag
*
******************************************************************************/
/*!
*  \brief   - This function is used to copy the given source bag to a destination param bag
*                specified.
*
*  \param[in]  dest_param_bag - address of the destination parameter bag where the bag needs to
*                    be copied.
*  \param[in]  source_param_bag - unique handle for the source param bag.
*
*  \return   PARAMBAG_STATUS_OK - If succesful in copying the param bag.
*               PARAMBAG_STATUS_INVALID_PARAMS - If input parameter is NULL.
*
******************************************************************************/
PARAMBAG_API_STATUS PARAMBAG_ParameterBagDestroy(   PARAMBAG_PARAMETER_BAG param_bag);


#endif

