/*
   Copyright (c) Cisco Video Technologies Limited 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   Cisco Video Technologies Limited and
   may not be used except in accordance with the terms
   of the licence that you have entered into with Cisco Video Technologies Limited.
   Use of this material without an express licence from
   Cisco Video Technologies Limited shall be an infringement
   of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#include <string.h>

#include "cmdc_hep_api.h"
#include "cmdc_hep_internal.h"
#include "cmdc_hep_filter_sort.h"
#include "cmdc_hep_parambag.h"

static SYSTEM_STATUS Cmdc_Hep_ParamBag_AllocMemoryForValues(
                                                        Cmdc_Hep_Param_Datatype_t data_type,
                                                        uint32_t numOfValues,
                                                        CMDC_HEP_API_Filter_Sort_Value_t *value);

static SYSTEM_STATUS Cmdc_Hep_ParamBag_CopyValues(
                                              Cmdc_Hep_Param_Datatype_t data_type,
                                              uint32_t numOfValues,
                                              uint32_t uiIndex,
                                              CMDC_HEP_API_Filter_Sort_Value_t *newValue,
                                              const CMDC_HEP_API_Filter_Sort_Value_t *oldValue);

static SYSTEM_STATUS Cmdc_Hep_ParamBag_CopyData(CMDC_HEP_ParamBag_Parameter_t *newParam,
                                            const CMDC_HEP_ParamBag_Parameter_t *param);

static SYSTEM_STATUS Cmdc_Hep_ParamBag_DeleteData(const CMDC_HEP_ParamBag_Parameter_t *param);

/******************************************************************************
*
*  Function Name : CMDC_HEP_ParamBag_Create
*
******************************************************************************/
 /*!
  *   \brief Creates a Parameter Bag.
  *
  *    This function is used to create a Parameter Bag. A handle to the
  *    bag is retuned on successful execution of the API.
  *    This function creates a parameter bag on the api request and also allocates
  *    a unique handle for the bag created. Returns the unique handle for the bag
  *    created as an output parameter.
  *
  *   \param[out] pParam_bag Pointer to the Parameter Bag handle.
  *
  *   \return #CMDC_HEP_API_STATUS_OK on successful execution.
  *   \return Other #CMDC_HEP_API_STATUS_FAILED value if an error occured.
  *   \return #CMDC_HEP_API_STATUS_INVALID_PARAMETER, invalid parameters
  *
 ******************************************************************************/
SYSTEM_STATUS CMDC_HEP_ParamBag_Create(CMDC_HEP_PARAMBAG_PARAMETER_BAG *param_bag)
{
    SYSTEM_STATUS                               lStatus = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_ParamBag_Internal_Parameter_Bag_t* l_param_bag = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_ParamBag_Create");
    param_bag = param_bag;

    do
    {
        l_param_bag = (CMDC_HEP_ParamBag_Internal_Parameter_Bag_t *)CMDC_HEP_MALLOC(sizeof(CMDC_HEP_ParamBag_Internal_Parameter_Bag_t));
        if(NULL == l_param_bag)
        {
            lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
            CMDC_HEP_LOG_ERROR(("Memory aloocation for Paramabag failed"));
            break;
        }

        /*intializing a temperary node and assigning memory to it this will be  created as node and passed back(out) from the function.*/
        l_param_bag->state = CMDC_HEP_PARAM_BAG_STATE_ALLOCATED;  /* Mark allocated */
        l_param_bag->reference_count = 1U;                       /* Increment the reference count */
        l_param_bag->parameters = NULL;
        l_param_bag->currentNode = NULL;
        l_param_bag->number_of_parameters_in_bag = 0U;

        *param_bag = (CMDC_HEP_PARAMBAG_PARAMETER_BAG)l_param_bag;
        lStatus = CMDC_HEP_API_STATUS_OK;

    }while(0);

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

/*******************************************************************************
*
*  Function Name : Cmdc_Hep_ParamBag_SetParameter
*
******************************************************************************/
/*!
*  \brief - This internal function is used to set the parameter of the Navigator parameter bag.
*              This is the function where the actual memcpy of the param to be set happens.
*
*  \param[in] l_param_bag - real handle to the param bag where the parameter
*                                         needs to be set
*  \param[in] param - paramtere to be set.
*
*  \return CMDC_HEP_API_STATUS_OK - If succesful in deleting the parameter bag.
*             CMDC_HEP_API_STATUS_INVALID_PARAMETER - If input parameter is NULL.
*
******************************************************************************/
SYSTEM_STATUS Cmdc_Hep_ParamBag_SetParameter(
                                            CMDC_HEP_ParamBag_Internal_Parameter_Bag_t *l_param_bag,
                                            const CMDC_HEP_ParamBag_Parameter_t *param)
{
    SYSTEM_STATUS lStatus = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_ParamBag_Parameter_Bag_List_t *param_list_next = NULL;
    CMDC_HEP_ParamBag_Parameter_Bag_List_t *param_list_prev = NULL;
    CMDC_HEP_ParamBag_Parameter_Bag_List_t *l_new_node      = NULL;

    CMDC_HEP_FN_ENTRY("Cmdc_Hep_ParamBag_SetParameter");

    do
    {
        if((NULL == param) || (NULL == l_param_bag))
        {
            lStatus = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
            CMDC_HEP_LOG_ERROR(("Invalid param"));
            break;
        }
        param_list_next = l_param_bag->parameters;

        /* Traverse to the end of the list */
        while(NULL != param_list_next)
        {
            if(param_list_next->param.id  == param->id)
            {
                /* check if the given datatype is already set, 
                 * if so break the loop and overwrite the prev data 
                 */
                CMDC_HEP_LOG_INFO(("Node is already there need to update the data: ---params --> %p",param_list_next->next));
                break;
            }

            param_list_prev = param_list_next;
            param_list_next = param_list_next->next;
        }

        if(NULL == param_list_next)    
        {
            l_new_node = (CMDC_HEP_ParamBag_Parameter_Bag_List_t *)CMDC_HEP_MALLOC(sizeof(CMDC_HEP_ParamBag_Parameter_Bag_List_t));
            if(NULL == l_new_node)
            {
                lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
                CMDC_HEP_LOG_ERROR(("CMDC_HEP_MALLOC failed"));
                break;
            }

            l_new_node->next = NULL;
            l_new_node->param.id = param->id;
            l_new_node->param.type = param->type;
            l_new_node->param.data_type = param->data_type;

            if(CMDC_HEP_API_STATUS_OK != Cmdc_Hep_ParamBag_CopyData(&l_new_node->param, param))
            {
                CMDC_HEP_FREE(l_new_node);
                l_new_node = NULL;
                break;
            }

            /*Adding the new node to the list*/
            if (NULL == l_param_bag->parameters)
            {
                l_param_bag->parameters = l_new_node;
            }
            else
            {
                param_list_prev->next = l_new_node;
            }
            (l_param_bag->number_of_parameters_in_bag)++;           /*for a new variable added Increment the count for number of parameters in the bag*/
        }
        else
        {
        
            if(CMDC_HEP_API_STATUS_OK != Cmdc_Hep_ParamBag_DeleteData(&param_list_next->param))
            {
                CMDC_HEP_LOG_ERROR(("Cmdc_Hep_ParamBag_DeleteData failed"));
                break;
            }
            else if(CMDC_HEP_API_STATUS_OK != Cmdc_Hep_ParamBag_CopyData(&param_list_next->param, param))
            {
                CMDC_HEP_LOG_ERROR(("Cmdc_Hep_ParamBag_CopyData failed"));
                break;
            }
            else
            {
               CMDC_HEP_LOG_INFO(("param data has been updated succesfully"));
            }
        }
        lStatus = CMDC_HEP_API_STATUS_OK;
    }while(0);

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

/*******************************************************************************
*
*  Function Name : CMDC_HEP_ParamBag_GetParameterCount
*
******************************************************************************/
/*!
*  \brief  - This function is used to get the number of paramters set in the given paramter bag.
*
*  \param[in] param_bag - unique handle to the param bag for which the parameter count needs
*                                      to be retrieved.
*  \param[in] num_of_params - address where the retrieved count needs to be stored.
*
*  \return   #CMDC_API_STATUS_OK - If succesful in retriving the count.
*            #CMDC_API_STATUS_INVALID_PARAMETER - If input parameter is NULL.
*
******************************************************************************/

SYSTEM_STATUS CMDC_HEP_ParamBag_GetParameterCount(
                                                CMDC_HEP_PARAMBAG_PARAMETER_BAG param_bag,
                                                uint32_t *num_of_params)
{
    SYSTEM_STATUS                          lStatus = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    CMDC_HEP_ParamBag_Internal_Parameter_Bag_t *l_param_bag = 
                (CMDC_HEP_ParamBag_Internal_Parameter_Bag_t *)param_bag;

    if((NULL != num_of_params) && (NULL != l_param_bag))
    {
        *num_of_params = l_param_bag->number_of_parameters_in_bag;
        lStatus = CMDC_HEP_API_STATUS_OK;
    }

    return lStatus;
}

/*******************************************************************************
*
*  Function Name : CMDC_HEP_ParamBag_ParameterBagDestroy
*
******************************************************************************/
/*!
*  \brief - This internal function is used to destroy the param bag
*
*  \param[in] param_bag - real handle to the param bag that needs to be destroyed
*
*  \return CMDC_HEP_API_STATUS_OK - If succesful in deleting the parameter bag.
*             CMDC_HEP_API_STATUS_INVALID_PARAMETER - If input parameter is NULL.
*
******************************************************************************/
SYSTEM_STATUS CMDC_HEP_ParamBag_ParameterBagDestroy(CMDC_HEP_PARAMBAG_PARAMETER_BAG param_bag)
{
    SYSTEM_STATUS                               lStatus = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    CMDC_HEP_ParamBag_Internal_Parameter_Bag_t  *l_param_bag = 
                (CMDC_HEP_ParamBag_Internal_Parameter_Bag_t *)param_bag;
    CMDC_HEP_ParamBag_Parameter_Bag_List_t      *l_param_hdl = NULL;
    CMDC_HEP_ParamBag_Parameter_Bag_List_t      *temp_ptr = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_ParamBag_ParameterBagDestroy");
    CMDC_HEP_LOG_INFO(("[Input] param_bag = 0x%X ", param_bag));

    if(NULL == l_param_bag)
    {
        CMDC_HEP_LOG_ERROR(("Invalid l_param_bag"));
    }
    else
    {
        (l_param_bag->reference_count)--;          /*Decrement the reference count*/

        if(0U == l_param_bag->reference_count)
        {
            /*i.e none of the clients are referring to this param baf, needs to be freed*/
            if (l_param_bag->state == CMDC_HEP_PARAM_BAG_STATE_ALLOCATED)
            {
                l_param_hdl = l_param_bag->parameters;
                /* Traverse entire list and free all the nodes DEEP CLEANING*/
                while(NULL != l_param_hdl)
                {
                    temp_ptr = l_param_hdl;
                    if(Cmdc_Hep_ParamBag_DeleteData(&temp_ptr->param) != CMDC_HEP_API_STATUS_OK)
                    {
                        CMDC_HEP_LOG_ERROR(("Cmdc_Hep_ParamBag_DeleteData failed"));
                        lStatus = CMDC_HEP_API_STATUS_FAILED;
                    }
                    l_param_hdl = l_param_hdl->next;
                    CMDC_HEP_FREE(temp_ptr);
                    temp_ptr = NULL;
                }
                CMDC_HEP_FREE(l_param_bag);
                l_param_bag = NULL;

            /* All the params set are released NOT REQUIRED*/
            }
        }
        lStatus = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

/*******************************************************************************
*
*  Function Name : Cmdc_Hep_ParamBag_CopyData
*
******************************************************************************/
/*!
*  \brief - This internal function is used to copy the data into param
*
*  \param[out] newParam - handle of new parameter
*  \param[in] param - handle of old parameter
*  \param[in] number_of_values - number values to be copied
*  \param[in] uiIndex - index from which values should be copied
*
*  \return CMDC_HEP_API_STATUS_OK - If succesful in deleting the parameter bag.
*             CMDC_HEP_API_STATUS_INVALID_PARAMETER - If input parameter is NULL.
*
******************************************************************************/
static SYSTEM_STATUS Cmdc_Hep_ParamBag_CopyData(CMDC_HEP_ParamBag_Parameter_t *newParam,
                                            const CMDC_HEP_ParamBag_Parameter_t *param)
{
    SYSTEM_STATUS                lStatus = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_Filter_Sort_Value_t *newValue = NULL;
    CMDC_HEP_API_Filter_Sort_Value_t *oldValue = NULL;
    uint32_t                     numOfValues = 0U;

    CMDC_HEP_FN_ENTRY("Cmdc_Hep_ParamBag_CopyData");
    do
    {
        if((NULL == newParam) || (NULL == param))
        {
            CMDC_HEP_LOG_ERROR(("Invalid param"));
            break;
        }

        if(CMDC_HEP_PARAMBAG_PARAM_TYPE_FILTER_PARAM == param->type)
        {
            newParam->data.filterInfo = (CMDC_HEP_API_Filter_Info_t  *)CMDC_HEP_MALLOC(sizeof(CMDC_HEP_API_Filter_Info_t));
            if(NULL == newParam->data.filterInfo)
            {
                lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
                CMDC_HEP_LOG_ERROR(("Memory allocation failed"));
                break;
            }
            memcpy(newParam->data.filterInfo, param->data.filterInfo, sizeof(CMDC_HEP_API_Filter_Info_t));
            newValue = &newParam->data.filterInfo->value;
            oldValue = &param->data.filterInfo->value;
            numOfValues = param->data.filterInfo->num_of_values;
        }
        else
        {
            newParam->data.sortInfo = (CMDC_HEP_API_Sort_Info_t  *)CMDC_HEP_MALLOC(sizeof(CMDC_HEP_API_Sort_Info_t));
            if(NULL == newParam->data.sortInfo)
            {
                lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
                CMDC_HEP_LOG_ERROR(("Memory allocation failed"));
                break;
            }
            memcpy(newParam->data.sortInfo, param->data.sortInfo, sizeof(CMDC_HEP_API_Sort_Info_t));
            newValue = &newParam->data.sortInfo->value;
            oldValue = &param->data.sortInfo->value;
            numOfValues = param->data.sortInfo->num_of_values;
        }

        if(0U == numOfValues)
        {
            if((CMDC_HEP_PARAMBAG_PARAM_TYPE_SORT_PARAM == param->type) || (CMDC_HEP_PARAM_DATATYPE_NO_VALUE == param->data_type))
            {
                lStatus = CMDC_HEP_API_STATUS_OK;
            }
            break;
        }
        if(CMDC_HEP_API_STATUS_OK != Cmdc_Hep_ParamBag_AllocMemoryForValues(
                                                                    param->data_type,
                                                                    numOfValues,
                                                                    newValue))
        {
            CMDC_HEP_LOG_ERROR(("Cmdc_Hep_ParamBag_AllocMemoryForValues failed"));
                (void)Cmdc_Hep_ParamBag_DeleteData(newParam);
            break;
        }

        if(CMDC_HEP_API_STATUS_OK != Cmdc_Hep_ParamBag_CopyValues(
                                                          param->data_type,
                                                          numOfValues,
                                                          0U,
                                                          newValue,
                                                          oldValue))
        {
            CMDC_HEP_LOG_ERROR(("Cmdc_Hep_ParamBag_CopyValues failed"));
            (void)Cmdc_Hep_ParamBag_DeleteData(newParam);
            break;
        }

        lStatus = CMDC_HEP_API_STATUS_OK;
    }while(0);

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS Cmdc_Hep_ParamBag_AllocMemoryForValues(
                                                        Cmdc_Hep_Param_Datatype_t data_type,
                                                        uint32_t numOfValues,
                                                        CMDC_HEP_API_Filter_Sort_Value_t *value)
{
    SYSTEM_STATUS lStatus = CMDC_HEP_API_STATUS_FAILED;
    uint32_t      uiSize = 0U;

    CMDC_HEP_FN_ENTRY("Cmdc_Hep_ParamBag_AllocMemoryForValues");

    switch(data_type)
    {
#if 0
        case CMDC_HEP_PARAM_DATATYPE_BOOL:
            uiSize = (numOfValues * sizeof(CMDC_HEP_API_BooleanType_t));
            break;
#endif

        case CMDC_HEP_PARAM_DATATYPE_INT:
            uiSize = (numOfValues * sizeof(uint32_t));
            break;

         case CMDC_HEP_PARAM_DATATYPE_SYSTEMSTRING:
            uiSize = (numOfValues * sizeof(SYSTEMSTRING_Handle));
            break;
#if 0
        case CMDC_HEP_PARAM_DATATYPE_SYSTEMLOCATOR:
            uiSize = (numOfValues * sizeof(SYSTEMLOCATOR_Handle));
            break;

        case CMDC_HEP_PARAM_DATATYPE_SYSTEMLANG:
            uiSize = (numOfValues * sizeof(SYSTEMLANG_ISO639));
            break;
#endif

        case CMDC_HEP_PARAM_DATATYPE_SYSTEMTIME:
            uiSize = (numOfValues * sizeof(SYSTEMTIME_TIMEDATE));
            break;
#if 0
        case CMDC_HEP_PARAM_DATATYPE_INT64:
            uiSize = (numOfValues * sizeof(xint64_t));
            break;
#endif
        default:
            break;
    }

    if(uiSize > 0U)
    {
        value->int64_value = (xint64_t  *)CMDC_HEP_MALLOC(uiSize);
        lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
        if(NULL != value->int64_value)
        {
            memset(value->int64_value, 0, (size_t )uiSize);
            lStatus = CMDC_HEP_API_STATUS_OK;
        }
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

 /******************************************************************************
 *
 *  Function Name : CMDC_HEP_ParamBag_GetFirstParameter
 *
 ******************************************************************************/
 /*!
   *  \brief Retrieves the first parameter's address from the parameter bag and moves
   *         the iterator to first uiIndex
   *
   *  \param[in] param_bag The handle to the parameter bag from which the parameter
   *                       values need to be read.
   *  \param[out] pParam Address of parameter through which the data can be accessed
   *
   *  \return #CMDC_API_STATUS_OK on successful execution.
   *  \return Other #CMDC_API_STATUS_FAILED value if an error occured.
   *  \return #CMDC_API_STATUS_INVALID_PARAMETER, invalid parameters
   *
  ******************************************************************************/
 SYSTEM_STATUS CMDC_HEP_ParamBag_GetFirstParameter(CMDC_HEP_PARAMBAG_PARAMETER_BAG param_bag,
                                               CMDC_HEP_ParamBag_Parameter_t **pParam)
{
    SYSTEM_STATUS                          lStatus = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_ParamBag_Internal_Parameter_Bag_t *l_param_bag = 
                            (CMDC_HEP_ParamBag_Internal_Parameter_Bag_t *)param_bag;

    if((NULL == pParam) || (NULL == l_param_bag))
    {
        lStatus = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if(l_param_bag->number_of_parameters_in_bag > 0U)
        {
            *pParam = &l_param_bag->parameters->param;
            l_param_bag->currentNode = l_param_bag->parameters;
            lStatus = CMDC_HEP_API_STATUS_OK;
        }
    }

    return lStatus;
}

 /******************************************************************************
 *
 *  Function Name : CMDC_HEP_ParamBag_GetNextParameter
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
   *  \return #CMDC_API_STATUS_OK on successful execution.
   *  \return Other #CMDC_API_STATUS_FAILED value if an error occured.
   *  \return #CMDC_API_STATUS_INVALID_PARAMETER, invalid parameters
   *
  ******************************************************************************/

SYSTEM_STATUS CMDC_HEP_ParamBag_GetNextParameter(CMDC_HEP_PARAMBAG_PARAMETER_BAG param_bag,
                                             CMDC_HEP_ParamBag_Parameter_t **pParam)
{
    SYSTEM_STATUS                          lStatus      = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_ParamBag_Internal_Parameter_Bag_t *l_param_bag = 
                                (CMDC_HEP_ParamBag_Internal_Parameter_Bag_t *)param_bag;

    *pParam = NULL;

    if((NULL == pParam) || (NULL == l_param_bag))
    {
        lStatus = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else if((NULL != l_param_bag)
        && (NULL != l_param_bag->currentNode)
        && (0U < l_param_bag->number_of_parameters_in_bag))
    {
        *pParam = &l_param_bag->currentNode->next->param;
        if(*pParam != NULL)
        {
            l_param_bag->currentNode = l_param_bag->currentNode->next;
            lStatus = CMDC_HEP_API_STATUS_OK;
        }
    }
    else
    {
        /*Misra*/
    }

    return lStatus;
}

static SYSTEM_STATUS Cmdc_Hep_ParamBag_CopyValues(
                                              Cmdc_Hep_Param_Datatype_t data_type,
                                              uint32_t numOfValues,
                                              uint32_t uiIndex,
                                              CMDC_HEP_API_Filter_Sort_Value_t *newValue,
                                              const CMDC_HEP_API_Filter_Sort_Value_t *oldValue)
{
    SYSTEM_STATUS lStatus = CMDC_HEP_API_STATUS_OK;
    uint32_t      uiCounter;
    void          *pTempPtr;

    CMDC_HEP_FN_ENTRY("Cmdc_Hep_ParamBag_CopyValues");

    newValue = newValue; /* MISRA */

    switch(data_type)
    {
#if 0
        case CMDC_HEP_PARAM_DATATYPE_BOOL:
            pTempPtr = (oldValue->bool_value + (uiIndex * sizeof(CMDC_HEP_API_BooleanType_t)));
            memcpy(newValue->bool_value, pTempPtr, (size_t)(numOfValues * sizeof(CMDC_HEP_API_BooleanType_t)));
            break;
#endif

        case CMDC_HEP_PARAM_DATATYPE_INT:
            pTempPtr = (oldValue->int_value + (uiIndex * sizeof(uint32_t)));
            memcpy(newValue->int_value, pTempPtr, (size_t)(numOfValues * sizeof(uint32_t)));
            break;

         case CMDC_HEP_PARAM_DATATYPE_SYSTEMSTRING:
            for(uiCounter = 0U; uiCounter < numOfValues; uiCounter++)
            {
                if(SYSTEMSTRING_Clone(oldValue->str_handle[uiIndex], &(newValue->str_handle[uiCounter])) != SYSTEMSTRING_STATUS_OK)
                {
                    CMDC_HEP_LOG_ERROR(("SYSTEMSTRING_Clone failed"));
                    newValue->str_handle[uiCounter] = SYSTEMSTRING_NULL_HANDLE;
                    lStatus = CMDC_HEP_API_STATUS_FAILED;
                    break;
                }
                uiIndex++;
            }
            break;
#if 0
        case CMDC_HEP_PARAM_DATATYPE_SYSTEMLOCATOR:
            for(uiCounter = 0U; uiCounter < numOfValues; uiCounter++)
            {
                if(SYSTEMLOCATOR_Clone(oldValue->sysloc_handle[uiIndex], &(newValue->sysloc_handle[uiCounter])) != SYSTEMLOCATOR_STATUS_OK)
                {
                    CMDC_HEP_LOG_ERROR(("SYSTEMLOCATOR_Clone failed"));
                    newValue->sysloc_handle[uiCounter] = SYSTEMLOCATOR_NULL_HANDLE;
                    lStatus = CMDC_HEP_API_STATUS_FAILED;
                    break;
                }
                uiIndex++;
            }
            break;

        case CMDC_HEP_PARAM_DATATYPE_SYSTEMLANG:
            pTempPtr = (oldValue->syslang_handle + (uiIndex * sizeof(SYSTEMLANG_ISO639)));
            memcpy(newValue->syslang_handle, pTempPtr, (size_t)(numOfValues * sizeof(SYSTEMLANG_ISO639)));
            break;
#endif

        case CMDC_HEP_PARAM_DATATYPE_SYSTEMTIME:
            pTempPtr = (oldValue->time_value + (uiIndex * sizeof(SYSTEMTIME_TIMEDATE)));
            memcpy(newValue->time_value, pTempPtr, (size_t)(numOfValues * sizeof(SYSTEMTIME_TIMEDATE)));
            break;
#if 0
        case CMDC_HEP_PARAM_DATATYPE_INT64:
            pTempPtr = (oldValue->int64_value + (uiIndex * sizeof(xint64_t)));
            memcpy(newValue->int64_value, pTempPtr, (size_t)(numOfValues * sizeof(xint64_t)));
            break;
#endif
        default:
            break;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

/*******************************************************************************
*
*  Function Name : Cmdc_Hep_ParamBag_DeleteData
*
******************************************************************************/
/*!
*  \brief - This internal function is used to copy the data into param
*
*  \param[in] param - handle of parameter whose data to be freed
*
*  \return CMDC_HEP_API_STATUS_OK - If succesful in deleting the parameter bag.
*             CMDC_HEP_API_STATUS_INVALID_PARAMETER - If input parameter is NULL.
*
******************************************************************************/
static SYSTEM_STATUS Cmdc_Hep_ParamBag_DeleteData(const CMDC_HEP_ParamBag_Parameter_t *param)
{
    SYSTEM_STATUS                lStatus = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_Filter_Sort_Value_t *value;
    uint32_t                     numOfValues = 0U;
    uint32_t                     uiIndex = 0U;

    CMDC_HEP_FN_ENTRY("Cmdc_Hep_ParamBag_DeleteData");

    do
    {
        if(NULL == param)
        {
            CMDC_HEP_LOG_ERROR(("Invalid Param "));
            break;
        }
        if(CMDC_HEP_PARAMBAG_PARAM_TYPE_FILTER_PARAM == param->type)
        {
            value = &(param->data.filterInfo->value);
            numOfValues = param->data.filterInfo->num_of_values;
        }
        else
        {
            value = &(param->data.sortInfo->value);
            numOfValues = param->data.sortInfo->num_of_values;
        }

        if((NULL == value->str_handle) || (0U == numOfValues))
        {
           if((CMDC_HEP_PARAMBAG_PARAM_TYPE_SORT_PARAM == param->type) || (CMDC_HEP_PARAM_DATATYPE_NO_VALUE == param->data_type))
           {
              lStatus = CMDC_HEP_API_STATUS_OK;
           }
           else
           {
             CMDC_HEP_LOG_ERROR(("either num of values zero or pointer is null for FILTER_PARAM"));
           }
           break;
        }

        switch(param->data_type)
        {
            case CMDC_HEP_PARAM_DATATYPE_SYSTEMSTRING:
            {
                for(uiIndex = 0U; uiIndex < numOfValues; uiIndex++)
                {
                    if(value->str_handle[uiIndex] != SYSTEMSTRING_NULL_HANDLE)
                    {
                        if(SYSTEMSTRING_Destroy(value->str_handle[uiIndex]) != SYSTEMSTRING_STATUS_OK)
                        {
                            CMDC_HEP_LOG_ERROR(("SYSTEMSTRING_Destroy failed"));
                            lStatus = CMDC_HEP_API_STATUS_FAILED;
                        }
                    }
                }
                CMDC_HEP_FREE(value->str_handle);
                value->str_handle = NULL;

                break;
            }
#if 0
            case CMDC_HEP_PARAM_DATATYPE_SYSTEMLOCATOR:
            {
                for(uiIndex = 0U; uiIndex < numOfValues; uiIndex++)
                {
                    if(value->sysloc_handle[uiIndex] != SYSTEMLOCATOR_NULL_HANDLE)
                    {
                        if(SYSTEMLOCATOR_Delete(value->sysloc_handle[uiIndex])!= SYSTEMLOCATOR_STATUS_OK)
                        {
                            CMDC_HEP_LOG_ERROR(("SYSTEMLOCATOR_Delete failed"));
                            lStatus = CMDC_HEP_API_STATUS_FAILED;
                        }
                    }
                }
                CMDC_HEP_FREE(value->sysloc_handle);
                value->sysloc_handle = NULL;
                break;
            }
#endif

            /* Since a union, it doesnt matter what we free */
            case CMDC_HEP_PARAM_DATATYPE_BOOL:
            case CMDC_HEP_PARAM_DATATYPE_INT:
            case CMDC_HEP_PARAM_DATATYPE_SYSTEMLANG:
            case CMDC_HEP_PARAM_DATATYPE_SYSTEMTIME:
            case CMDC_HEP_PARAM_DATATYPE_INT64:
            {
                CMDC_HEP_FREE(value->str_handle);
                value->str_handle = NULL;
                break;
            }

            default:
            {
                break;
            }
        }

        lStatus = CMDC_HEP_API_STATUS_OK;
    }while(0);

    if(CMDC_HEP_PARAMBAG_PARAM_TYPE_FILTER_PARAM == param->type)
    {
        if(NULL != param->data.filterInfo)
        {
            CMDC_HEP_FREE(param->data.filterInfo);
        }
    }
    else
    {
        if( NULL != param->data.sortInfo )
        {
            CMDC_HEP_FREE(param->data.sortInfo);
        }
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

/******************************************************************************
 *
 *  Function Name : CMDC_HEP_ParamBag_ClearParameters
 *
 ******************************************************************************/
 /*!
   *  \brief deletes the parameters speciefied in the rwuest from the parameter bag.
   *
   *  \param[in]  param_bag The handle to the parameter bag from which the parameter
   *                       values need to be read.
   *  \param[in]  param_ids Array of parameter types to be cleared
   *  \param[in]  num_of_params Number of parameters in the given array
   *
   *  \return #CMDC_HEP_API_STATUS_OK on successful execution.
   *  \return Other #CMDC_HEP_API_STATUS_FAILED value if an error occured.
   *  \return #CMDC_HEP_API_STATUS_INVALID_PARAMETER, invalid parameters
   *
******************************************************************************/
SYSTEM_STATUS CMDC_HEP_ParamBag_ClearParameters(
                                            CMDC_HEP_PARAMBAG_PARAMETER_BAG param_bag,
                                            CMDC_HEP_PARAMBAG_PARAM_ID *param_ids,
                                            uint32_t                    num_of_params)
{
    SYSTEM_STATUS                          lStatus = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    CMDC_HEP_ParamBag_Internal_Parameter_Bag_t *l_param_bag = 
                                (CMDC_HEP_ParamBag_Internal_Parameter_Bag_t *)param_bag;
    CMDC_HEP_ParamBag_Parameter_Bag_List_t     *l_param_hdl = NULL;
    CMDC_HEP_ParamBag_Parameter_Bag_List_t     *l_prev_param_hdl = NULL;
    uint32_t                               parambag_index;
    uint32_t                               isCleared = 0U;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_ParamBag_ClearParameters");
    CMDC_HEP_LOG_INFO(("[Input] param_bag = 0x%X [Input] param_ids = 0x%X [Input] num_of_params = 0%d",
                             param_bag, *param_ids, num_of_params));

    param_ids = param_ids; /* MISRA */

    if((NULL == l_param_bag) || (NULL == param_ids))
    {
        CMDC_HEP_LOG_ERROR(("Invalid param_bag or param_ids"));
    }
    else if((NULL == l_param_bag))
    {
        CMDC_HEP_LOG_ERROR(("Invalid parambag"));
    }
    else
    {
        for(parambag_index = 0U; parambag_index < num_of_params; parambag_index++)
        {
            l_param_hdl = l_param_bag->parameters;

            while(NULL != l_param_hdl)
            {
                if(param_ids[parambag_index] == l_param_hdl->param.id)
                {
                    lStatus = Cmdc_Hep_ParamBag_DeleteData(&l_param_hdl->param);
                    /*deleting first node */
                    if(l_param_bag->parameters == l_param_hdl)
                    {
                        l_param_bag->parameters = l_param_hdl->next;
                    }
                    else
                    {
                        /* NULL check was done to avoid MISRA */
                        if(NULL != l_prev_param_hdl)
                        {
                            l_prev_param_hdl->next = l_param_hdl->next;
                        }
                    }
                    CMDC_HEP_FREE(l_param_hdl);
                    l_param_hdl = NULL;
                    l_param_bag->number_of_parameters_in_bag = l_param_bag->number_of_parameters_in_bag - 1U;
                    isCleared = 1U;
                    CMDC_HEP_LOG_INFO(("Param ID [0x%x] cleared", param_ids[parambag_index]));
                    break;
                }

                l_prev_param_hdl = l_param_hdl;
                l_param_hdl = l_param_hdl->next;
            }
        }

        /*None of the params could be found */
        if(!isCleared)
        {
            lStatus = CMDC_HEP_API_STATUS_FAILED;
            CMDC_HEP_LOG_ERROR(("Clearing filter parameters failed"));
        }
        else
        {
            lStatus = CMDC_HEP_API_STATUS_OK;
        }
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

