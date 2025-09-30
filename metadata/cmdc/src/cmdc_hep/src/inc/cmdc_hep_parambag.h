/*****************************************************************************
*  Copyright (c) NDS Limited 2011
*
*  P R O P R I E T A R Y & C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the licence that you have entered into with NDS Limited.
*  Use of this material without an express licence from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name             :  CMDC
*  Task/Module Name         :  Param Bag
*  File Name                :  cmdc_hep_parambag.h
*  Author                   :  
*  Originated               :  
*
*  Description              :  Prototypes of the api for HEP Param Bag module
*
*****************************************************************************/


#ifndef _CMDC_HEP_PARAMBAG_API_H_
#define _CMDC_HEP_PARAMBAG_API_H_

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif


#include "system_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define CMDC_HEP_PARAMBAG_INVALID_HANDLE          (0U)               /*! @brief Value of Invalid Handle value */

/* @} */


/*! \file cmdc_parambag_api.h
 *  \brief function for CMDC ParamBag module.*/

typedef void * CMDC_HEP_PARAMBAG_PARAMETER_BAG;

typedef uint32_t CMDC_HEP_PARAMBAG_PARAM_ID;

/* @} */

/*****************************************************************************\
  \                                             Enumerations Section
\*****************************************************************************/

typedef enum _hep_parambag_param_TYPE
{
    CMDC_HEP_PARAMBAG_PARAM_TYPE_UNDEFINED,

    CMDC_HEP_PARAMBAG_PARAM_TYPE_FILTER_PARAM,
    CMDC_HEP_PARAMBAG_PARAM_TYPE_SORT_PARAM,

    CMDC_PHEP_ARAMBAG_PARAM_TYPE_LAST
}CMDC_HEP_ParamBag_Param_Type_t;


/*****************************************************************************\
  \                                             Enumerations Section End
\*****************************************************************************/


  /*****************************************************************************\
   \                                          Structures/Unions section Begin
 \*****************************************************************************/


/*! \brief  parameter bag  */
typedef struct _cmdc_hep_parambag_parameter
{
    CMDC_HEP_PARAMBAG_PARAM_ID        id;               /*!< @brief Filter/sort parameter id */
    Cmdc_Hep_Param_Datatype_t         data_type;        /*!< @brief Data type of the param */
    CMDC_HEP_ParamBag_Param_Type_t    type;             /*!< @brief Indicates whether it's a filter param or sort param */
    union
    {
        CMDC_HEP_API_Filter_Info_t  *filterInfo;      /*!< @brief The pointer to filterInfo */
        CMDC_HEP_API_Sort_Info_t    *sortInfo;        /*!< @brief The pointer to sortInfo */
    }data;
}CMDC_HEP_ParamBag_Parameter_t;

typedef enum _cmdc_hep_param_bag_state
{
    CMDC_HEP_PARAM_BAG_STATE_FREE = 0,
    CMDC_HEP_PARAM_BAG_STATE_ALLOCATED
}CMDC_HEP_ParamBag_State_t;

typedef struct _CMDC_HEP_PARAMBAG_parameter_bag_list
{
    CMDC_HEP_ParamBag_Parameter_t param;
    struct _CMDC_HEP_PARAMBAG_parameter_bag_list *next;
}CMDC_HEP_ParamBag_Parameter_Bag_List_t;

typedef struct _CMDC_HEP_PARAMBAG_internal_parameter_bag
{
    CMDC_HEP_ParamBag_State_t              state;
    CMDC_HEP_ParamBag_Parameter_Bag_List_t *currentNode;
    CMDC_HEP_ParamBag_Parameter_Bag_List_t *parameters;
    uint32_t                            number_of_parameters_in_bag;  /* indicates number of parameters present in parameter bag */
    uint32_t                            reference_count;
}CMDC_HEP_ParamBag_Internal_Parameter_Bag_t;


  /*****************************************************************************\
   \                                          Structures/Unions section End
 \*****************************************************************************/


 /**************
 *  Protos    *
 **************/



 /*---------------------------------------------------------------------------------
                               Parameter Bag APIs
 ----------------------------------------------------------------------------------*/



/******************************************************************************
*
*  Function Name : CMDC_HEP_ParamBag_Create
*
******************************************************************************/
 /*!
  *   \brief Creates a Parameter Bag.
  *
  *   This function is used to create a Parameter Bag. A handle to the
  *   bag is retuned on successful execution of the function.
  *
  *
  *   \param[out] pParam_bag Pointer to the Parameter Bag handle.
  *
  *   \return #CMDC_HEP_API_STATUS_OK on successful execution.
  *   \return Other #CMDC_HEP_API_STATUS_FAILED value if an error occured.
  *   \return #CMDC_HEP_API_STATUS_INVALID_PARAMETER, invalid parameters
  *
 ******************************************************************************/
SYSTEM_STATUS CMDC_HEP_ParamBag_Create(CMDC_HEP_PARAMBAG_PARAMETER_BAG *param_bag);

 /******************************************************************************
*
*  Function Name : CMDC_HEP_ParamBag_GetParameter
*
******************************************************************************/
/*!
  *  \brief Retrieves the required parameter from the parameter bag.
  *
  *       This function can be used to retrieve values of the required parameters
  *       in a Parameter Bag. It DOESN'T copy the data, just passes reference to
  *       original data.
  *
  *  \param[in] param_bag The handle to the parameter bag from which the parameter
  *                       values need to be read.
  *  \param[in] param_id id of the parameter requested.
  *  \param[out] pParam The pointer in which address the required parameter will be set.
  *
  *  \return #CMDC_HEP_API_STATUS_OK on successful execution.
  *  \return Other #CMDC_HEP_API_STATUS_FAILED value if an error occured.
  *  \return #CMDC_HEP_API_STATUS_INVALID_PARAMETER, invalid parameters
  *
 ******************************************************************************/

SYSTEM_STATUS CMDC_HEP_ParamBag_GetParameter(CMDC_HEP_PARAMBAG_PARAMETER_BAG    param_bag,
                                         CMDC_HEP_PARAMBAG_PARAM_ID         param_id,
                                         CMDC_HEP_ParamBag_Parameter_t**    pParam);

 /******************************************************************************
*
*  Function Name : CMDC_HEP_ParamBag_CopyParameter
*
******************************************************************************/
/*!
  *  \brief Retrieves the required parameter from the parameter bag.
  *
  *  This function can be used to retrieve values of the required parameters
  *  in a Parameter Bag. It copies values into new parameter.
  *
  *  \param[in] param_bag The handle to the parameter bag from which the parameter
  *                       values need to be read.
  *  \param[in] param_id id of the parameter requested.
  *  \param[in] number_of_values number of values to be copied
  *  \param[in] uiIndex index from which of values to be copied
  *  \param[out] values The param values will be set into this.

  *
  *  \return #CMDC_HEP_API_STATUS_OK on successful execution.
  *  \return Other #CMDC_HEP_API_STATUS_FAILED value if an error occured.
  *  \return #CMDC_HEP_API_STATUS_INVALID_PARAMETER, invalid parameters
  *
 ******************************************************************************/

SYSTEM_STATUS CMDC_HEP_ParamBag_CopyParameterValues(CMDC_HEP_PARAMBAG_PARAMETER_BAG param_bag,
                                                CMDC_HEP_PARAMBAG_PARAM_ID      param_id,
                                                uint32_t                        number_of_values,
                                                uint32_t                        uiIndex,
                                                CMDC_HEP_API_Filter_Sort_Value_t*   values);

/*******************************************************************************
*
*  Function Name : CMDC_ParamBag_GetParameterCount
*
******************************************************************************/
/*!
*  \brief  - This function is used to get the number of paramters set in the given paramter bag.
*
*  \param[in] param_bag - unique handle to the param bag for which the parameter count needs
*                                      to be retrieved.
*  \param[in] num_of_params - address where the retrieved count needs to be stored.
*
*  \return   #CMDC_HEP_API_STATUS_OK - If succesful in retriving the count.
*            #CMDC_HEP_API_STATUS_INVALID_PARAMETER - If input parameter is NULL.
*
******************************************************************************/

SYSTEM_STATUS CMDC_HEP_ParamBag_GetParameterCount(CMDC_HEP_PARAMBAG_PARAMETER_BAG   param_bag,
                                              uint32_t*                         num_of_params);

/******************************************************************************
 *
 *  Function Name : CMDC_ParamBag_GetFirstParameter
 *
 ******************************************************************************/
 /*!
   *  \brief Retrieves the first parameter's address from the parameter bag and moves
   *         the iterator to first index
   *
   *  \param[in] param_bag The handle to the parameter bag from which the parameter
   *                       values need to be read.
   *  \param[out] pParam Address of parameter through which the data can be accessed
   *
   *  \return #CMDC_HEP_API_STATUS_OK on successful execution.
   *  \return Other #CMDC_HEP_API_STATUS_FAILED value if an error occured.
   *  \return #CMDC_HEP_API_STATUS_INVALID_PARAMETER, invalid parameters
   *
  ******************************************************************************/
 SYSTEM_STATUS CMDC_HEP_ParamBag_GetFirstParameter(CMDC_HEP_PARAMBAG_PARAMETER_BAG param_bag,
                                               CMDC_HEP_ParamBag_Parameter_t **pParam);

 /******************************************************************************
 *
 *  Function Name : CMDC_ParamBag_GetNextParameter
 *
 ******************************************************************************/
 /*!
   *  \brief Retrieves the next parameters address from the parameter bag and moves the
   *         iterator by 1
   *
   *  \param[in] param_bag The handle to the parameter bag from which the parameter
   *                       values need to be read.
   *  \param[out] pParam_arr Array of parameter through which the corresponding values will be
   *                         with the validity of each parameter.
   *
   *  \return #CMDC_HEP_API_STATUS_OK on successful execution.
   *  \return Other #CMDC_HEP_API_STATUS_FAILED value if an error occured.
   *  \return #CMDC_HEP_API_STATUS_INVALID_PARAMETER, invalid parameters
   *
  ******************************************************************************/
 SYSTEM_STATUS CMDC_HEP_ParamBag_GetNextParameter(CMDC_HEP_PARAMBAG_PARAMETER_BAG param_bag,
                                              CMDC_HEP_ParamBag_Parameter_t **pParam);

 /*******************************************************************************
  *
  *  Function Name : CMDC_ParamBag_CopyParameterBag
  *
  ******************************************************************************/
  /*!
  *  \brief   - This function is used to copy the given source bag to a destination param bag
  *                specified.
  *
  *  \param[in]  src_param_bag - source param bag
  *  \param[out] dest_param_bag - destination param bag
  *
  *  \return   CMDC_HEP_API_STATUS_OK - If succesful in copying the param bag.
  *               CMDC_HEP_API_STATUS_INVALID_PARAMETER - If input parameter is NULL.
  *
  ******************************************************************************/
  SYSTEM_STATUS CMDC_HEP_ParamBag_CopyParameterBag(CMDC_HEP_PARAMBAG_PARAMETER_BAG src_param_bag,
                                               CMDC_HEP_PARAMBAG_PARAMETER_BAG *dest_param_bag);

/******************************************************************************
 *
 *  Function Name : CMDC_ParamBag_ClearParameters
 *
 ******************************************************************************/
 /*!
   *  \brief deletes the parameters speciefied in the rwuest from the parameter bag.
   *
   *  \param[in]  param_bag The handle to the parameter bag from which the parameter
   *                       values need to be read.
   *  \param[in]  param_ids Array of parameter ids to be cleared
   *  \param[in]  num_of_params Number of parameters in the given array
   *
   *  \return #CMDC_HEP_API_STATUS_OK on successful execution.
   *  \return Other #CMDC_HEP_API_STATUS_FAILED value if an error occured.
   *  \return #CMDC_HEP_API_STATUS_INVALID_PARAMETER, invalid parameters
   *
******************************************************************************/
 SYSTEM_STATUS CMDC_HEP_ParamBag_ClearParameters(CMDC_HEP_PARAMBAG_PARAMETER_BAG param_bag,
                                             CMDC_HEP_PARAMBAG_PARAM_ID *param_ids,
                                             uint32_t num_of_params);

 /*******************************************************************************
 *
 *  Function Name : CMDC_HEP_ParamBagMgr_ParameterBagDestroy
 *
 ******************************************************************************/
 /*!
 *  \brief   - This function is used to destroy parameter bag, inturn it will all the params contianed in it.
 *
 *  \param[in]  param_bag - param bag to be deleted
 *
 *  \return   CMDC_HEP_API_STATUS_OK - If succesful in deleting the param bag.
 *               CMDC_HEP_API_STATUS_INVALID_PARAMETER - If input parameter is NULL.
 *
 ******************************************************************************/
 SYSTEM_STATUS CMDC_HEP_ParamBag_ParameterBagDestroy(CMDC_HEP_PARAMBAG_PARAMETER_BAG param_bag);

 SYSTEM_STATUS Cmdc_Hep_ParamBag_SetParameter(
                                            CMDC_HEP_ParamBag_Internal_Parameter_Bag_t *l_param_bag,
                                            const CMDC_HEP_ParamBag_Parameter_t *param);


#ifdef __cplusplus
}
#endif
/* @} */


#endif /* _CMDC_HEP_PARAMBAG_API_H_*/

