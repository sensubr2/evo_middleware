/*
   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#include <string.h>

#include "cmdc_api_pb.h"
#include "cmdc_internal.h"
#include "cmdc_parambag.h"

#define CMDC_PARAMBAG_MAX_PARAM_BAGS             (400U) /*todo: Try to add dynamic pool increment at the real/run time of the box*/
                                                        /* (f_rcm_requestList + f_rcm_requestListDelay) = 200 , each request 2 params*/
typedef enum _cmdc_param_bag_state
{
    CMDC_PARAM_BAG_STATE_FREE = 0,
    CMDC_PARAM_BAG_STATE_ALLOCATED
}CMDC_ParamBag_State_t;

typedef enum _cmdc_parambag_int_availability
{
    CMDC_PARAMBAG_FREE        = 0,
    CMDC_PARAMBAG_ALLOCATED   = 1
}CMDC_ParamBag_Int_Availability;

typedef struct _CMDC_PARAMBAG_parameter_bag_list
{
    CMDC_ParamBag_Parameter_t param;
    struct _CMDC_PARAMBAG_parameter_bag_list *next;
}CMDC_ParamBag_Parameter_Bag_List_t;

typedef struct _CMDC_PARAMBAG_internal_parameter_bag
{
    CMDC_PARAMBAG_PARAMETER_BAG        param_handle;     /*!< @brief - Filter parambag handle for the request */
    CMDC_ParamBag_State_t              state;
    CMDC_ParamBag_Parameter_Bag_List_t *currentNode;
    CMDC_ParamBag_Parameter_Bag_List_t *parameters;
    uint32_t                            number_of_parameters_in_bag;  /* indicates number of parameters present in parameter bag */
    /* Reference count will tell how many are referring to this ParamBag, and will destroy
       this bag only when it reached 0 */
    uint32_t                            reference_count;
}CMDC_ParamBag_Internal_Parameter_Bag_t;

extern SYSTEMUTIL_CTX_Context cmdcSysUtilCtx;
extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;

/* ! @ static variables*/
static SYSTEMUTIL_DLIST_List_t f_ParamBag_List = NULL;
static SYSTEMUTIL_THR_Mutex_t  f_Cmdc_ParamBagMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;




/*-------------------------------*/

/* ! @ static functions*/


static SYSTEM_STATUS Cmdc_ParamBag_SetParameter(CMDC_ParamBag_Internal_Parameter_Bag_t *l_param_bag,
                                                const CMDC_ParamBag_Parameter_t *param);

static SYSTEM_STATUS Cmdc_ParamBag_DeleteData(CMDC_ParamBag_Parameter_t *param);

static SYSTEM_STATUS Cmdc_ParamBag_CopyData(CMDC_ParamBag_Parameter_t *newParam,
                                            const CMDC_ParamBag_Parameter_t *param);

static SYSTEM_STATUS Cmdc_ParamBag_AllocMemoryForValues(Cmdc_Param_Datatype_t data_type,
                                                        uint32_t numOfValues,
                                                        CMDC_API_Filter_Sort_Value_t *value);

static SYSTEM_STATUS Cmdc_ParamBag_CopyValues(Cmdc_Param_Datatype_t data_type,
                                              uint32_t numOfValues,
                                              uint32_t uiIndex,
                                              CMDC_API_Filter_Sort_Value_t *newValue,
                                              const CMDC_API_Filter_Sort_Value_t *oldValue);

static int32_t       Cmdc_ParamBag_CompareHandle(const void *node, const void *value);

static SYSTEM_STATUS Cmdc_ParamBag_GetParamBag(CMDC_PARAMBAG_PARAMETER_BAG param_bag,CMDC_ParamBag_Internal_Parameter_Bag_t**pParam);

static SYSTEM_STATUS Cmdc_ParamBag_DestroyParamBagNode(CMDC_PARAMBAG_PARAMETER_BAG pParam);

static SYSTEM_STATUS CMDC_ParamBag_DeleteNodes_Int(CMDC_ParamBag_Internal_Parameter_Bag_t *l_param_bag);

/*
*! brief -  API function defenitions
*/

/******************************************************************************
*
*  Function Name : CMDC_ParamBag_Create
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
  *   \return #CMDC_API_STATUS_OK on successful execution.
  *   \return Other #CMDC_API_STATUS_FAILED value if an error occured.
  *   \return #CMDC_API_STATUS_INVALID_PARAMETER, invalid parameters
  *
 ******************************************************************************/
SYSTEM_STATUS CMDC_ParamBag_Create(CMDC_PARAMBAG_PARAMETER_BAG *param_bag)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    CMDC_ParamBag_Internal_Parameter_Bag_t *l_param_bag = NULL;
    SYSTEMUTIL_DLIST_ListNode_t     lNode     = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    CMDC_FN_ENTRY("CMDC_ParamBag_Create");
    param_bag = param_bag;

    if(SYSTEMUTIL_THR_MutexLock(&f_Cmdc_ParamBagMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock mutex"));
    }
    else
    {
        do
        {
            if(NULL == param_bag)
            {
                lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
                CMDC_LOG_ERROR(("Invalid Param_bag"));
                break;
            }

            l_param_bag = (CMDC_ParamBag_Internal_Parameter_Bag_t *)CMDC_MALLOC(sizeof(CMDC_ParamBag_Internal_Parameter_Bag_t));
            if(NULL == l_param_bag)
            {
                lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                CMDC_LOG_ERROR(("CMDC_MALLOC failed for Paramabag"));
                break;
            }

            /*intializing a temperary node and assigning memory to it this will be  created as node and passed back(out) from the function.*/
            l_param_bag->state = CMDC_PARAM_BAG_STATE_ALLOCATED;  /* Mark allocated */
            l_param_bag->reference_count = 1U;                       /* Increment the reference count */
            l_param_bag->parameters = NULL;
            l_param_bag->currentNode = NULL;
            l_param_bag->number_of_parameters_in_bag = 0U;
            l_param_bag->param_handle = CMDC_PARAMBAG_INVALID_HANDLE;

            if(CMDC_API_STATUS_OK != Cmdc_HandleCreate(l_param_bag, &l_param_bag->param_handle))
            {
                CMDC_LOG_ERROR(("Cmdc_HandleCreate failed"));
                CMDC_FREE(l_param_bag);
                l_param_bag = NULL;
                break;
            }

            /*A system Util DLIST node has been created with the parambag pool*/
            if( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_NodeCreate(&lNode, cmdcSysUtilCtx, l_param_bag))
            {
                CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate failed"));
                (void)Cmdc_HandleDestroy(l_param_bag->param_handle);
                CMDC_FREE(l_param_bag);
                l_param_bag = NULL;
                break;
            }

            /*A system Util DLIST node has been added/appended to the list for the parambag pool*/
            if(SYSTEMUTIL_DLIST_Append(f_ParamBag_List, lNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Append failed"));

                (void)Cmdc_HandleDestroy(l_param_bag->param_handle);

                CMDC_FREE(l_param_bag);
                l_param_bag = NULL;

                if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_NodeDestroy(lNode))
                {
                    CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
                }
                break;
            }

            *param_bag = l_param_bag->param_handle;
            lStatus = CMDC_API_STATUS_OK;

        }while(0);

        if(SYSTEMUTIL_THR_MutexUnlock(&f_Cmdc_ParamBagMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to unlock mutex"));
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


/******************************************************************************
*
*  Function Name : CMDC_ParamBag_SetParameter
*
******************************************************************************/
/*!
  *  \brief Sets the required parameters to the Parameter Bag.
  *
  *   This function is used to set parameters in a Parameter Bag by passing
  *   an array of parameters. All required parameters could be either
  *   set in one call or multiple calls to this function.
  *
  *
  *  \param[in] param_bag The handle to the parameter bag to which the parameters need to be set.
  *  \param[in] pParam Array of parameters that need to be set in the Param Bag.
  *  \param[in] num_of_params Number of elements in the parameter array.
  *
  *  \return #CMDC_API_STATUS_OK on successful execution.
  *  \return Other #CMDC_API_STATUS_FAILED value if an error occured.
  *  \return #CMDC_API_STATUS_INVALID_PARAMETER, invalid parameters
  *
 ******************************************************************************/
SYSTEM_STATUS CMDC_ParamBag_SetParameter(CMDC_PARAMBAG_PARAMETER_BAG param_bag,
                                         CMDC_ParamBag_Parameter_t *pParam,
                                         uint32_t num_of_params)
{
    uint32_t      parambag_index    = 0U;
    SYSTEM_STATUS lStatus           = CMDC_API_STATUS_INVALID_PARAMETER;
    CMDC_ParamBag_Internal_Parameter_Bag_t  *l_param_bag = NULL;

    CMDC_FN_ENTRY("CMDC_ParamBag_SetParameter");

    pParam= pParam; /* MISRA */

    do
    {
        if((NULL == pParam) || (CMDC_PARAMBAG_INVALID_HANDLE == param_bag))
        {
            break;
        }

        if(CMDC_API_STATUS_OK != Cmdc_ParamBag_GetParamBag(param_bag, &l_param_bag))
        {
           CMDC_LOG_ERROR(("Cmdc_ParamBag_Get failed"));
           break;
        }

        for(parambag_index = 0U; parambag_index < num_of_params; parambag_index++)
        {
            lStatus = Cmdc_ParamBag_SetParameter(l_param_bag, (CMDC_ParamBag_Parameter_t *)&(pParam[parambag_index]));

            /*check all paramaeters get set properly else break*/
            if(CMDC_API_STATUS_OK != lStatus)
            {
                CMDC_LOG_INFO(("Cmdc_ParamBag_SetParameter failed, breaking out"));
                break;
            }
        }
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


 /******************************************************************************
*
*  Function Name : CMDC_ParamBag_GetParameter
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
  *  \return #CMDC_API_STATUS_OK on successful execution.
  *  \return Other #CMDC_API_STATUS_FAILED value if an error occured.
  *  \return #CMDC_API_STATUS_INVALID_PARAMETER, invalid parameters
  *
 ******************************************************************************/

 SYSTEM_STATUS CMDC_ParamBag_GetParameter(CMDC_PARAMBAG_PARAMETER_BAG param_bag,
                                          CMDC_PARAMBAG_PARAM_ID param_id,
                                          CMDC_ParamBag_Parameter_t **pParam)
{
    SYSTEM_STATUS                          lStatus = CMDC_API_STATUS_FAILED;
    CMDC_ParamBag_Internal_Parameter_Bag_t *l_param_bag = NULL;
    CMDC_ParamBag_Parameter_Bag_List_t     *l_param_hdl = NULL;

    CMDC_FN_ENTRY("CMDC_ParamBag_GetParameter");

    /*Take the ParamBagNode created in the DLIST*/
    do
    {
        if((CMDC_PARAMBAG_INVALID_HANDLE == param_bag) || (pParam == NULL))
        {
            lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            break;
        }

        *pParam = NULL;
        if(CMDC_API_STATUS_OK != Cmdc_ParamBag_GetParamBag(param_bag, &l_param_bag))
        {
            CMDC_LOG_INFO(("Cmdc_ParamBag_GetParamBag failed"));
            break;
        }

        l_param_hdl = l_param_bag->parameters;

        /*Check for the param.id*/
        while(NULL != l_param_hdl)
        {
            if(param_id == l_param_hdl->param.id)
            {
                *pParam = &(l_param_hdl->param);
                lStatus = CMDC_API_STATUS_OK;
                break;
            }
            l_param_hdl = l_param_hdl->next;
        }

    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

  /******************************************************************************
*
*  Function Name : CMDC_ParamBag_CopyParameter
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
  *  \param[out] values The param values will be set into this.
  *
  *  \return #CMDC_API_STATUS_OK on successful execution.
  *  \return Other #CMDC_API_STATUS_FAILED value if an error occured.
  *  \return #CMDC_API_STATUS_INVALID_PARAMETER, invalid parameters
  *
 ******************************************************************************/
SYSTEM_STATUS CMDC_ParamBag_CopyParameterValues(CMDC_PARAMBAG_PARAMETER_BAG param_bag,
                                                CMDC_PARAMBAG_PARAM_ID param_id,
                                                uint32_t number_of_values,
                                                uint32_t uiIndex,
                                                CMDC_API_Filter_Sort_Value_t *values)
{
    SYSTEM_STATUS                          lStatus = CMDC_API_STATUS_FAILED;
    CMDC_ParamBag_Internal_Parameter_Bag_t *l_param_bag = NULL;
    CMDC_ParamBag_Parameter_Bag_List_t     *l_param_hdl = NULL;

    CMDC_FN_ENTRY("CMDC_ParamBag_CopyParameterValues");

    do
    {
        if((CMDC_PARAMBAG_INVALID_HANDLE == param_bag) || (NULL == values))
        {
            lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if(Cmdc_ParamBag_GetParamBag(param_bag, &l_param_bag) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_ParamBag_GetParamBag failed"));
            break;
        }

        if(NULL == l_param_bag) /*MISRA*/
        {
            CMDC_LOG_ERROR(("l_param_bag == NULL"));
            break;
        }

        l_param_hdl = l_param_bag->parameters;

        while(NULL != l_param_hdl)
        {
            if(param_id == l_param_hdl->param.id)
            {
                if(CMDC_PARAMBAG_PARAM_TYPE_FILTER_PARAM == l_param_hdl->param.type)
                {
                    if((number_of_values + uiIndex) > l_param_hdl->param.data.filterInfo->num_of_values)
                    {
                        CMDC_LOG_ERROR(("requesting more elements than present"));
                        break;
                    }

                    if(Cmdc_ParamBag_CopyValues(l_param_hdl->param.data_type, number_of_values, uiIndex, values, &l_param_hdl->param.data.filterInfo->value) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Cmdc_ParamBag_CopyValues failed"));
                        break;
                    }
                }
                else if(CMDC_PARAMBAG_PARAM_TYPE_SORT_PARAM == l_param_hdl->param.type)
                {
                    if((number_of_values + uiIndex) > l_param_hdl->param.data.sortInfo->num_of_values)
                    {
                        CMDC_LOG_ERROR(("requesting more elements than present"));
                        break;
                    }

                    if(Cmdc_ParamBag_CopyValues(l_param_hdl->param.data_type, number_of_values, uiIndex, values, &l_param_hdl->param.data.sortInfo->value) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Cmdc_ParamBag_CopyValues failed"));
                        break;
                    }
                }
                else
                {
                    CMDC_LOG_ERROR(("Invalid Param type"));
                    break;
                }
                lStatus = CMDC_API_STATUS_OK;
                break;
            }
            l_param_hdl = l_param_hdl->next;
        }

        if(NULL ==l_param_hdl)
        {
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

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
*  \return   #CMDC_API_STATUS_OK - If succesful in retriving the count.
*            #CMDC_API_STATUS_INVALID_PARAMETER - If input parameter is NULL.
*
******************************************************************************/

SYSTEM_STATUS CMDC_ParamBag_GetParameterCount(CMDC_PARAMBAG_PARAMETER_BAG param_bag,
                                              uint32_t *num_of_params)
{
    SYSTEM_STATUS                          lStatus = CMDC_API_STATUS_FAILED;
    CMDC_ParamBag_Internal_Parameter_Bag_t *l_param_bag = NULL;

    CMDC_FN_ENTRY("CMDC_ParamBag_GetParameterCount");
    do
    {
        if(NULL == num_of_params)
        {
            lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            CMDC_LOG_ERROR(("Invalid params passed"));
            break;
        }

        *num_of_params = 0U;         /*Initialise the count*/

        if(CMDC_PARAMBAG_INVALID_HANDLE == param_bag)
        {
            lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if(CMDC_API_STATUS_OK != Cmdc_ParamBag_GetParamBag(param_bag, &l_param_bag))
        {
            CMDC_LOG_ERROR(("Cmdc_ParamBag_GetParamBag failed"));
        }

        *num_of_params = l_param_bag->number_of_parameters_in_bag;

        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

 /******************************************************************************
 *
 *  Function Name : CMDC_ParamBag_GetFirstParameter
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

 SYSTEM_STATUS CMDC_ParamBag_GetFirstParameter(CMDC_PARAMBAG_PARAMETER_BAG param_bag,
                                               CMDC_ParamBag_Parameter_t **pParam)
{
    SYSTEM_STATUS                          lStatus = CMDC_API_STATUS_FAILED;
    CMDC_ParamBag_Internal_Parameter_Bag_t *l_param_bag = NULL;

    CMDC_FN_ENTRY("CMDC_ParamBag_GetFirstParameter");

    do
    {
        if((NULL == pParam) || (CMDC_PARAMBAG_INVALID_HANDLE == param_bag))
        {
            lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if(Cmdc_ParamBag_GetParamBag(param_bag, &l_param_bag) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_ParamBag_GetParamBag failed"));
            break;
        }

        if(l_param_bag->number_of_parameters_in_bag > 0U)
        {
            *pParam = &l_param_bag->parameters->param;
            l_param_bag->currentNode = l_param_bag->parameters;
            lStatus = CMDC_API_STATUS_OK;
        }
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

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
   *  \return #CMDC_API_STATUS_OK on successful execution.
   *  \return Other #CMDC_API_STATUS_FAILED value if an error occured.
   *  \return #CMDC_API_STATUS_INVALID_PARAMETER, invalid parameters
   *
  ******************************************************************************/

SYSTEM_STATUS CMDC_ParamBag_GetNextParameter(CMDC_PARAMBAG_PARAMETER_BAG param_bag,
                                             CMDC_ParamBag_Parameter_t **pParam)
{
    SYSTEM_STATUS                          lStatus      = CMDC_API_STATUS_FAILED;
    CMDC_ParamBag_Internal_Parameter_Bag_t *l_param_bag = NULL;

    CMDC_FN_ENTRY("CMDC_ParamBag_GetNextParameter");

    do
    {
        if((NULL == pParam) || (CMDC_PARAMBAG_INVALID_HANDLE == param_bag))
        {
            lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            break;
        }

        *pParam = NULL;

        if(Cmdc_ParamBag_GetParamBag(param_bag, &l_param_bag) != CMDC_API_STATUS_OK)
        {
           CMDC_LOG_ERROR(("Cmdc_ParamBag_GetParamBag failed"));
           break;
        }

        if((NULL != l_param_bag)
            && (NULL != l_param_bag->currentNode)
            && (0U < l_param_bag->number_of_parameters_in_bag))
        {
           *pParam = &l_param_bag->currentNode->next->param;
            if(*pParam == NULL)
            {
                break;
            }
           l_param_bag->currentNode = l_param_bag->currentNode->next;
        }
        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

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
 *  \return   CMDC_API_STATUS_OK - If succesful in copying the param bag.
 *               CMDC_API_STATUS_INVALID_PARAMETER - If input parameter is NULL.
 *
 ******************************************************************************/
 SYSTEM_STATUS CMDC_ParamBag_CopyParameterBag(CMDC_PARAMBAG_PARAMETER_BAG src_param_bag,
                                              CMDC_PARAMBAG_PARAMETER_BAG *dest_param_bag)
{
    SYSTEM_STATUS                           lStatus              = CMDC_API_STATUS_FAILED;
    CMDC_ParamBag_Internal_Parameter_Bag_t  *l_src_param_bag     = NULL;
    CMDC_ParamBag_Internal_Parameter_Bag_t  *l_dest_param_bag    = NULL;
    CMDC_ParamBag_Parameter_Bag_List_t      *l_param_hdl         = NULL;

    CMDC_FN_ENTRY("CMDC_ParamBag_CopyParameterBag");

    do
    {
        if((NULL == dest_param_bag) || (CMDC_PARAMBAG_INVALID_HANDLE == src_param_bag))
        {
            lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if(CMDC_API_STATUS_OK != Cmdc_ParamBag_GetParamBag(src_param_bag, &l_src_param_bag))
        {
            CMDC_LOG_ERROR(("Cmdc_ParamBag_GetParamBag failed"));
            break;
        }

        if(NULL == l_src_param_bag)
        {
            CMDC_LOG_INFO(("Cmdc_ParamBag_DecodeUniqueHandle for src_param_bag failed"));
            break;
        }

        if(CMDC_API_STATUS_OK != CMDC_ParamBag_Create(dest_param_bag))
        {
            CMDC_LOG_INFO(("CMDC_ParamBag_Create failed"));
            break;
        }

        if(CMDC_API_STATUS_OK != Cmdc_ParamBag_GetParamBag(*dest_param_bag, &l_dest_param_bag))
        {
            CMDC_LOG_ERROR(("Cmdc_ParamBag_GetParamBag failed"));
            break;
        }

        if(NULL == l_dest_param_bag)
        {
            CMDC_LOG_INFO(("Cmdc_ParamBag_DecodeUniqueHandle for dest_param_bag failed"));
            break;
        }

        l_param_hdl = l_src_param_bag->parameters;

        while(NULL != l_param_hdl)
        {
            if(CMDC_API_STATUS_OK != (lStatus = Cmdc_ParamBag_SetParameter(l_dest_param_bag,
                                                                          (CMDC_ParamBag_Parameter_t *)l_param_hdl)))
            {
                CMDC_LOG_WARN(("Cmdc_ParamBag_SetParameter failed"));
                break;
            }
            l_param_hdl = l_param_hdl->next;
            lStatus = CMDC_API_STATUS_FAILED;
        }

        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    if( CMDC_API_STATUS_OK != lStatus )
    {
        CMDC_LOG_WARN(("CMDC_ParamBag_CopyParameterBag failed"));
    }


    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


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
   *  \param[in]  param_ids Array of parameter types to be cleared
   *  \param[in]  num_of_params Number of parameters in the given array
   *
   *  \return #CMDC_API_STATUS_OK on successful execution.
   *  \return Other #CMDC_API_STATUS_FAILED value if an error occured.
   *  \return #CMDC_API_STATUS_INVALID_PARAMETER, invalid parameters
   *
******************************************************************************/

SYSTEM_STATUS CMDC_ParamBag_ClearParameters(CMDC_PARAMBAG_PARAMETER_BAG param_bag,
                                            CMDC_PARAMBAG_PARAM_ID *param_ids,
                                            uint32_t num_of_params)
{
    SYSTEM_STATUS                          lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    SYSTEM_STATUS                          retStatus = CMDC_API_STATUS_FAILED;
    CMDC_ParamBag_Internal_Parameter_Bag_t *l_param_bag = NULL;
    CMDC_ParamBag_Parameter_Bag_List_t     *l_param_hdl = NULL;
    CMDC_ParamBag_Parameter_Bag_List_t     *l_prev_param_hdl = NULL;
    uint32_t                               parambag_index;
    uint32_t                               numClearedParams = 0U;

    CMDC_FN_ENTRY("CMDC_ParamBag_ClearParameters");
    CMDC_LOG_INFO(("param_bag = 0x%0x param_ids = 0x%0x num_of_params = %d", param_bag, param_ids, num_of_params));

    param_ids = param_ids; /* MISRA */

    do
    {
        if(CMDC_PARAMBAG_INVALID_HANDLE == param_bag)
        {
            /*we are here because client called "Clear filter", without setting
             any filters, in this case we should retrun ok, as this is similar to clearing the filter
             which is not set earlier */
            retStatus = CMDC_API_STATUS_OK;
            break;
        }

        if(CMDC_API_STATUS_OK != Cmdc_ParamBag_GetParamBag(param_bag, &l_param_bag))
        {
            CMDC_LOG_ERROR(("Cmdc_ParamBag_GetParamBag failed"));
            break;
        }

        for(parambag_index = 0U; parambag_index < num_of_params; parambag_index++)
        {
            l_param_hdl = l_param_bag->parameters;
            lStatus = CMDC_API_STATUS_OK;

            while(NULL != l_param_hdl)
            {
                if(param_ids[parambag_index] == l_param_hdl->param.id)
                {
                    lStatus = Cmdc_ParamBag_DeleteData(&l_param_hdl->param);
                    if(lStatus != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Cmdc_ParamBag_DeleteData failed, probable memory leak"));
                    }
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
                    CMDC_FREE(l_param_hdl);
                    l_param_hdl = NULL;
                    l_param_bag->number_of_parameters_in_bag = l_param_bag->number_of_parameters_in_bag - 1U;
                    break;
                }

                l_prev_param_hdl = l_param_hdl;
                l_param_hdl = l_param_hdl->next;
            }

            if(CMDC_API_STATUS_OK == lStatus)
            {
                numClearedParams++;
                CMDC_LOG_INFO(("Param ID [%d] cleared", param_ids[parambag_index]));
            }
        }

        /*TODO: if num_of_params is zero we should clear all the filter params*/
        if((0U != num_of_params) && (numClearedParams == num_of_params))
        {
            retStatus = CMDC_API_STATUS_OK;
        }
        else
        {
            retStatus = CMDC_API_STATUS_FAILED;
            CMDC_LOG_ERROR(("Clearing All filter parameters failed"));
        }

    }while(0);

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}

static SYSTEM_STATUS CMDC_ParamBag_DeleteNodes_Int(CMDC_ParamBag_Internal_Parameter_Bag_t *l_param_bag)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    CMDC_ParamBag_Parameter_Bag_List_t      *l_param_hdl = NULL;
    CMDC_ParamBag_Parameter_Bag_List_t      *temp_ptr = NULL;

    CMDC_FN_ENTRY("CMDC_ParamBag_DeleteNodes_Int");

    l_param_hdl = l_param_bag->parameters;
    /* Traverse entire list and free all the nodes DEEP CLEANING*/
    while(NULL != l_param_hdl)
    {
        temp_ptr = l_param_hdl;

        if(Cmdc_ParamBag_DeleteData(&temp_ptr->param) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_ParamBag_DeleteData failed"));
        }

        lStatus = CMDC_API_STATUS_OK;
        l_param_hdl = l_param_hdl->next;
        CMDC_FREE(temp_ptr);
        temp_ptr = NULL;
        l_param_bag->parameters = NULL;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

/*******************************************************************************
 *
 *  Function Name : CMDC_ParamBagMgr_ParameterBagDestroy
 *
 ******************************************************************************/
 /*!
 *  \brief   - This function is used to copy the given source bag to a destination param bag
 *                specified.
 *
 *  \param[in]  param_bag - param bag to be deleted
 *
 *  \return   CMDC_API_STATUS_OK - If succesful in copying the param bag.
 *               CMDC_API_STATUS_INVALID_PARAMETER - If input parameter is NULL.
 *
 ******************************************************************************/
SYSTEM_STATUS CMDC_ParamBag_ParameterBagDestroy(CMDC_PARAMBAG_PARAMETER_BAG param_bag)
{
    SYSTEM_STATUS                           lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    CMDC_ParamBag_Internal_Parameter_Bag_t  *l_param_bag = NULL;

    CMDC_FN_ENTRY("CMDC_ParamBag_ParameterBagDestroy");

    if(SYSTEMUTIL_THR_MutexLock(&f_Cmdc_ParamBagMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to unlock mutex"));
    }
    else
    {
        do
        {
            if(CMDC_PARAMBAG_INVALID_HANDLE == param_bag)
            {
                break;
            }

            if(Cmdc_ParamBag_GetParamBag(param_bag, &l_param_bag) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_ParamBag_GetParamBag failed"));
            }

            if(NULL == l_param_bag)
            {
                CMDC_LOG_ERROR(("Invalid l_param_bag"));
                break;
            }

            (l_param_bag->reference_count)--;          /*Decrement the reference count*/

            if(0U == l_param_bag->reference_count)
            {
                /*i.e none of the clients are referring to this param baf, needs to be freed*/
                if (l_param_bag->state == CMDC_PARAM_BAG_STATE_ALLOCATED)
                {
                    lStatus = CMDC_ParamBag_DeleteNodes_Int(l_param_bag);
                /* All the params set are released NOT REQUIRED*/
                }

                if(CMDC_API_STATUS_OK != Cmdc_ParamBag_DestroyParamBagNode(param_bag))
                {
                    CMDC_LOG_ERROR(("Failed to Destroy Cmdc_ParamBag_DestroyParamBagNode"));
                    lStatus = CMDC_API_STATUS_FAILED;
                    break;
                }
            }

            lStatus = CMDC_API_STATUS_OK;
        }while(0);

        if(SYSTEMUTIL_THR_MutexUnlock(&f_Cmdc_ParamBagMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to unlock mutex"));
        }
    }
/*Just to check about test cases :*/
    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

/*******************************************************************************
*
*  Function Name : CMDC_ParamBag_Initialze
*
******************************************************************************/
/*!
*  \brief   - This function is used to initialize parameter bag module.
*
*  \return   CMDC_API_STATUS_OK - If succesful in initializing the param bag module.
*               CMDC_API_STATUS_FAILED - If fails in initializing the param bag module.
*
******************************************************************************/
SYSTEM_STATUS CMDC_ParamBag_Initialze(void)
{
    SYSTEM_STATUS                lStatus = CMDC_API_STATUS_FAILED;
    CMDC_FN_ENTRY("CMDC_ParamBag_Initialze");

    do
    {
        if(CMDC_API_STATUS_OK != Cmdc_ListCreate(&f_ParamBag_List, CMDC_PARAMBAG_MAX_PARAM_BAGS))
        {
            CMDC_LOG_ERROR(("Cmdc_ListCreate failed"));
        }

        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}
/*******************************************************************************
*
*  Function Name : CMDC_ParamBag_Destroy
*
******************************************************************************/
/*!
*  \brief   - This function is used to destroy param bag module.
*
*  \return   CMDC_API_STATUS_OK - If succesful in deleting the param bag module.
*               CMDC_API_STATUS_FAILED - If fails in deleting the param bag module.
*
******************************************************************************/
SYSTEM_STATUS CMDC_ParamBag_Destroy(void)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_ParamBag_Destroy");

    lStatus = Cmdc_ListDestroy(f_ParamBag_List);
    if(lStatus != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_ListDestroy failed"));
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


/*******************************************************************************
*
*  Function Name : Cmdc_ParamBag_CopyData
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
*  \return CMDC_API_STATUS_OK - If succesful in deleting the parameter bag.
*             CMDC_API_STATUS_INVALID_PARAMETER - If input parameter is NULL.
*
******************************************************************************/
static SYSTEM_STATUS Cmdc_ParamBag_CopyData(CMDC_ParamBag_Parameter_t *newParam,
                                            const CMDC_ParamBag_Parameter_t *param)
{
    SYSTEM_STATUS                lStatus = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Sort_Value_t *newValue;
    CMDC_API_Filter_Sort_Value_t *oldValue;
    uint32_t                     numOfValues = 0U;

    CMDC_FN_ENTRY("Cmdc_ParamBag_CopyData");
    do
    {
        if((NULL == newParam) || (NULL == param))
        {
            CMDC_LOG_ERROR(("Invalid param"));
            break;
        }

        if(CMDC_PARAMBAG_PARAM_TYPE_FILTER_PARAM == param->type)
        {
            newParam->data.filterInfo = (CMDC_API_Filter_Info_t  *)CMDC_MALLOC(sizeof(CMDC_API_Filter_Info_t));
            if(NULL == newParam->data.filterInfo)
            {
                lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                CMDC_LOG_ERROR(("Memory allocation failed"));
                break;
            }
            memcpy(newParam->data.filterInfo, param->data.filterInfo, sizeof(CMDC_API_Filter_Info_t));
            newValue = &newParam->data.filterInfo->value;
            oldValue = &param->data.filterInfo->value;
            numOfValues = param->data.filterInfo->num_of_values;
        }
        else
        {
            newParam->data.sortInfo = (CMDC_API_Sort_Info_t  *)CMDC_MALLOC(sizeof(CMDC_API_Sort_Info_t));
            if(NULL == newParam->data.sortInfo)
            {
                lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                CMDC_LOG_ERROR(("Memory allocation failed"));
                break;
            }
            memcpy(newParam->data.sortInfo, param->data.sortInfo, sizeof(CMDC_API_Sort_Info_t));
            newValue = &newParam->data.sortInfo->value;
            oldValue = &param->data.sortInfo->value;
            numOfValues = param->data.sortInfo->num_of_values;
        }

        if(0U == numOfValues)
        {
            if((CMDC_PARAMBAG_PARAM_TYPE_SORT_PARAM == param->type) || (CMDC_PARAM_DATATYPE_NO_VALUE == param->data_type))
            {
                lStatus = CMDC_API_STATUS_OK;
            }
            break;
        }

        if(CMDC_API_STATUS_OK != Cmdc_ParamBag_AllocMemoryForValues(param->data_type,
                                                                    numOfValues,
                                                                    newValue))
        {
            CMDC_LOG_ERROR(("Cmdc_ParamBag_AllocMemoryForValues failed"));
            break;
        }

        if(CMDC_API_STATUS_OK != Cmdc_ParamBag_CopyValues(param->data_type,
                                                          numOfValues,
                                                          0U,
                                                          newValue,
                                                          oldValue))
        {
            (void)Cmdc_ParamBag_DeleteData(newParam);
            break;
        }

        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


static SYSTEM_STATUS Cmdc_ParamBag_AllocMemoryForValues(Cmdc_Param_Datatype_t data_type,
                                                        uint32_t numOfValues,
                                                        CMDC_API_Filter_Sort_Value_t *value)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    uint32_t      uiSize = 0U;

    CMDC_FN_ENTRY("Cmdc_ParamBag_AllocMemoryForValues");

    switch(data_type)
    {
        case CMDC_PARAM_DATATYPE_BOOL:
            uiSize = (numOfValues * sizeof(CMDC_API_Boolean_Type_t));
            break;

        case CMDC_PARAM_DATATYPE_INT:
            uiSize = (numOfValues * sizeof(uint32_t));
            break;

         case CMDC_PARAM_DATATYPE_SYSTEMSTRING:
            uiSize = (numOfValues * sizeof(SYSTEMSTRING_Handle));
            break;

        case CMDC_PARAM_DATATYPE_SYSTEMLOCATOR:
            uiSize = (numOfValues * sizeof(SYSTEMLOCATOR_Handle));
            break;

        case CMDC_PARAM_DATATYPE_SYSTEMLANG:
            uiSize = (numOfValues * sizeof(SYSTEMLANG_ISO639));
            break;

        case CMDC_PARAM_DATATYPE_SYSTEMTIME:
            uiSize = (numOfValues * sizeof(SYSTEMTIME_TIMEDATE));
            break;

        case CMDC_PARAM_DATATYPE_INT64:
            uiSize = (numOfValues * sizeof(xint64_t));
            break;

        default:
            break;
    }

    if(uiSize > 0U)
    {
        value->int64_value = (xint64_t  *)CMDC_MALLOC(uiSize);
        if(value->int64_value == NULL)
        {
            CMDC_LOG_ERROR(("Memory allocation failed"));
            lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
        }
        else
        {
            memset(value->int64_value, 0, (size_t )uiSize);
            lStatus = CMDC_API_STATUS_OK;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS Cmdc_ParamBag_CopyValues(Cmdc_Param_Datatype_t data_type,
                                              uint32_t numOfValues,
                                              uint32_t uiIndex,
                                              CMDC_API_Filter_Sort_Value_t *newValue,
                                              const CMDC_API_Filter_Sort_Value_t *oldValue)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    uint32_t      uiCounter;
    void          *pTempPtr;

    CMDC_FN_ENTRY("Cmdc_ParamBag_CopyValues");

    newValue = newValue; /* MISRA */

    switch(data_type)
    {
        case CMDC_PARAM_DATATYPE_BOOL:
            pTempPtr = (oldValue->bool_value + (uiIndex * sizeof(CMDC_API_Boolean_Type_t)));
            memcpy(newValue->bool_value, pTempPtr, (size_t)(numOfValues * sizeof(CMDC_API_Boolean_Type_t)));
            break;

        case CMDC_PARAM_DATATYPE_INT:
            pTempPtr = (oldValue->int_value + (uiIndex * sizeof(uint32_t)));
            memcpy(newValue->int_value, pTempPtr, (size_t)(numOfValues * sizeof(uint32_t)));
            break;

         case CMDC_PARAM_DATATYPE_SYSTEMSTRING:
            for(uiCounter = 0U; uiCounter < numOfValues; uiCounter++)
            {
                if(SYSTEMSTRING_Clone(oldValue->str_handle[uiIndex], &(newValue->str_handle[uiCounter])) != SYSTEMSTRING_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMSTRING_Clone failed"));
                    newValue->str_handle[uiCounter] = SYSTEMSTRING_NULL_HANDLE;
                    lStatus = CMDC_API_STATUS_FAILED;
                    break;
                }
                uiIndex++;
            }
            break;

        case CMDC_PARAM_DATATYPE_SYSTEMLOCATOR:
            for(uiCounter = 0U; uiCounter < numOfValues; uiCounter++)
            {
                if(SYSTEMLOCATOR_Clone(oldValue->sysloc_handle[uiIndex], &(newValue->sysloc_handle[uiCounter])) != SYSTEMLOCATOR_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMLOCATOR_Clone failed"));
                    newValue->sysloc_handle[uiCounter] = SYSTEMLOCATOR_NULL_HANDLE;
                    lStatus = CMDC_API_STATUS_FAILED;
                    break;
                }
                uiIndex++;
            }
            break;

        case CMDC_PARAM_DATATYPE_SYSTEMLANG:
            pTempPtr = (oldValue->syslang_handle + (uiIndex * sizeof(SYSTEMLANG_ISO639)));
            memcpy(newValue->syslang_handle, pTempPtr, (size_t)(numOfValues * sizeof(SYSTEMLANG_ISO639)));
            break;

        case CMDC_PARAM_DATATYPE_SYSTEMTIME:
            pTempPtr = (oldValue->time_value + (uiIndex * sizeof(SYSTEMTIME_TIMEDATE)));
            memcpy(newValue->time_value, pTempPtr, (size_t)(numOfValues * sizeof(SYSTEMTIME_TIMEDATE)));
            break;

        case CMDC_PARAM_DATATYPE_INT64:
            pTempPtr = (oldValue->int64_value + (uiIndex * sizeof(xint64_t)));
            memcpy(newValue->int64_value, pTempPtr, (size_t)(numOfValues * sizeof(xint64_t)));
            break;

        default:
            break;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

/*******************************************************************************
*
*  Function Name : Cmdc_ParamBag_DeleteData
*
******************************************************************************/
/*!
*  \brief - This internal function is used to delete the data inside param
*
*  \param[in] param - handle of parameter whose data to be freed
*
*  \return CMDC_API_STATUS_OK - If succesful in deleting the parameter bag.
*          CMDC_API_STATUS_INVALID_PARAMETER - If input parameter is NULL.
*
******************************************************************************/
static SYSTEM_STATUS Cmdc_ParamBag_DeleteData( CMDC_ParamBag_Parameter_t *param)
{
    SYSTEM_STATUS                lStatus = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Sort_Value_t *value = NULL;
    uint32_t                     numOfValues = 0U;
    uint32_t                     uiIndex = 0U;

    CMDC_FN_ENTRY("Cmdc_ParamBag_DeleteData");

    do
    {
        if(NULL == param)
        {
            CMDC_LOG_ERROR(("Invalid Param "));
            break;
        }
        if(CMDC_PARAMBAG_PARAM_TYPE_FILTER_PARAM == param->type)
        {
            if(NULL != param->data.filterInfo)
            {
                value = &(param->data.filterInfo->value);
                numOfValues = param->data.filterInfo->num_of_values;
            }
        }
        else
        {
            if(NULL != param->data.sortInfo)
            {
                value = &(param->data.sortInfo->value);
                numOfValues = param->data.sortInfo->num_of_values;
            }
        }
       
        if((0U == numOfValues) ||  (NULL == value->str_handle))
        {
           if((CMDC_PARAMBAG_PARAM_TYPE_SORT_PARAM == param->type) || (CMDC_PARAM_DATATYPE_NO_VALUE == param->data_type))
           {
              lStatus = CMDC_API_STATUS_OK;
           }
           else
           {
             CMDC_LOG_ERROR(("either num of values zero or pointer is null for FILTER_PARAM"));
           }
           break;
        }

        /* Ideally we are not expecting any failures to happen from here.
           If it happens we are resetting the status to failed */
        lStatus = CMDC_API_STATUS_OK;

        switch(param->data_type)
        {
            case CMDC_PARAM_DATATYPE_SYSTEMSTRING:
            {
                for(uiIndex = 0U; uiIndex < numOfValues; uiIndex++)
                {
                    if(value->str_handle[uiIndex] != SYSTEMSTRING_NULL_HANDLE)
                    {
                        if(SYSTEMSTRING_Destroy(value->str_handle[uiIndex]) != SYSTEMSTRING_STATUS_OK)
                        {
                            CMDC_LOG_ERROR(("SYSTEMSTRING_Destroy failed"));
                            lStatus = CMDC_API_STATUS_FAILED;
                        }
                    }
                }
                CMDC_FREE(value->str_handle);
                value->str_handle = NULL;

                break;
            }
            case CMDC_PARAM_DATATYPE_SYSTEMLOCATOR:
            {
                for(uiIndex = 0U; uiIndex < numOfValues; uiIndex++)
                {
                    if(value->sysloc_handle[uiIndex] != SYSTEMLOCATOR_NULL_HANDLE)
                    {
                        if(SYSTEMLOCATOR_Delete(value->sysloc_handle[uiIndex])!= SYSTEMLOCATOR_STATUS_OK)
                        {
                            CMDC_LOG_ERROR(("SYSTEMLOCATOR_Delete failed"));
                            lStatus = CMDC_API_STATUS_FAILED;
                        }
                    }
                }
                CMDC_FREE(value->sysloc_handle);
                value->sysloc_handle = NULL;
                break;
            }

            /* Since a union, it doesnt matter what we free */
            case CMDC_PARAM_DATATYPE_BOOL:
            case CMDC_PARAM_DATATYPE_INT:
            case CMDC_PARAM_DATATYPE_SYSTEMLANG:
            case CMDC_PARAM_DATATYPE_SYSTEMTIME:
            case CMDC_PARAM_DATATYPE_INT64:
            {
                CMDC_FREE(value->str_handle);
                value->str_handle = NULL;
                break;
            }

            default:
            {
                /* may be new datatype got added and we are not handling the deletion part of that
                   So throwing an error here will help to find the issue earlier */
                CMDC_LOG_ERROR(("Unhandled data-type for filter/sort parameter"));
                lStatus = CMDC_API_STATUS_FAILED;
                break;
            }
        }

    }while(0);

    if(CMDC_PARAMBAG_PARAM_TYPE_FILTER_PARAM == param->type)
    {
        if(NULL != param->data.filterInfo)
        {
            CMDC_FREE(param->data.filterInfo);
            param->data.filterInfo = NULL;
        }
    }
    else
    {
        if( NULL != param->data.sortInfo )
        {
            CMDC_FREE(param->data.sortInfo);
            param->data.sortInfo = NULL;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


/*******************************************************************************
*
*  Function Name : Cmdc_ParamBag_SetParameter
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
*  \return CMDC_API_STATUS_OK - If succesful in deleting the parameter bag.
*             CMDC_API_STATUS_INVALID_PARAMETER - If input parameter is NULL.
*
******************************************************************************/
static SYSTEM_STATUS Cmdc_ParamBag_SetParameter(CMDC_ParamBag_Internal_Parameter_Bag_t *l_param_bag,
                                                const CMDC_ParamBag_Parameter_t *param)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    CMDC_ParamBag_Parameter_Bag_List_t *param_list_next = NULL;
    CMDC_ParamBag_Parameter_Bag_List_t *param_list_prev = NULL;
    CMDC_ParamBag_Parameter_Bag_List_t *l_new_node      = NULL;

    CMDC_FN_ENTRY("Cmdc_ParamBag_SetParameter");

    do
    {
        if((NULL == param) || (NULL == l_param_bag))
        {
            lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            CMDC_LOG_ERROR(("Invalid Handle"));
            break;
        }
        param_list_next = l_param_bag->parameters;

        /* Traverse to the end of the list */
        while(NULL != param_list_next)
        {
            if(param_list_next->param.id  == param->id)
            {/* check if the given datatype is already set, if so break the loop
                and overwrite the prev data */
                CMDC_LOG_INFO(("Node is already there need to update the data: l_param_bag %p---params --> %p",l_param_bag->param_handle,param_list_next->next));
                break;
            }

            param_list_prev = param_list_next;
            param_list_next = param_list_next->next;
        }

        if(NULL == param_list_next)    /*i.e this param type is set for the first time*/
        {
            l_new_node = (CMDC_ParamBag_Parameter_Bag_List_t *)CMDC_MALLOC(sizeof(CMDC_ParamBag_Parameter_Bag_List_t));
            if(NULL == l_new_node)
            {
                lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                break;
            }

            l_new_node->next = NULL;
            l_new_node->param.id = param->id;
            l_new_node->param.type = param->type;
            l_new_node->param.data_type = param->data_type;

            if(CMDC_API_STATUS_OK != Cmdc_ParamBag_CopyData(&l_new_node->param, param))
            {
                CMDC_FREE(l_new_node);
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
            if(CMDC_API_STATUS_OK != Cmdc_ParamBag_DeleteData(&param_list_next->param))
            {
                CMDC_LOG_ERROR(("Cmdc_ParamBag_DeleteData failed"));
                break;
            }
            else if(CMDC_API_STATUS_OK != Cmdc_ParamBag_CopyData(&param_list_next->param, param))
            {
                CMDC_LOG_ERROR(("Cmdc_ParamBag_CopyData failed"));
                break;
            }
            else
            {
               CMDC_LOG_INFO(("param data has been updated succesfully"));
            }
        }
        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


static int32_t Cmdc_ParamBag_CompareHandle(const void *node, const void *value)
{
    int32_t                                returnVal    = 1;
    CMDC_PARAMBAG_PARAMETER_BAG            *paramHandle = NULL;
    CMDC_ParamBag_Internal_Parameter_Bag_t *l_param_bag = NULL;

    CMDC_FN_ENTRY("Cmdc_ParamBag_CompareHandle");

    /*l_param_bag ie present in parambag DLIST, and value sent by caller functions*/
    do{
        if((NULL == node) || (NULL == value))
        {
            break;
        }

        l_param_bag  = (CMDC_ParamBag_Internal_Parameter_Bag_t *)value;
        paramHandle = (CMDC_PARAMBAG_PARAMETER_BAG *)node;

        if (l_param_bag->param_handle == *paramHandle)
        {
            returnVal = 0;
            break;
        }
    }while(0);

    CMDC_FN_EXIT(returnVal);
    return returnVal;
}


static SYSTEM_STATUS Cmdc_ParamBag_GetParamBag(CMDC_PARAMBAG_PARAMETER_BAG param_bag, CMDC_ParamBag_Internal_Parameter_Bag_t **pParam)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t lNode   = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    CMDC_FN_ENTRY("Cmdc_ParamBag_GetParamBag");

    do
    {
        *pParam = NULL;

        if((lNode = SYSTEMUTIL_DLIST_Find(f_ParamBag_List, (const void *)&param_bag, Cmdc_ParamBag_CompareHandle)) == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
            break;
        }

        if (NULL == (*pParam = (CMDC_ParamBag_Internal_Parameter_Bag_t *)SYSTEMUTIL_DLIST_NodeGet(lNode)))
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
            break;
        }

        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS Cmdc_ParamBag_DestroyParamBagNode(CMDC_PARAMBAG_PARAMETER_BAG pParam)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t lNode   = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_ParamBag_Internal_Parameter_Bag_t *paramNode = NULL;

    CMDC_FN_ENTRY("Cmdc_ParamBag_DestroyParamBagNode");
    do
    {
        if((lNode = SYSTEMUTIL_DLIST_Find(f_ParamBag_List, (const void *)&pParam, Cmdc_ParamBag_CompareHandle)) == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
            break;
        }

        paramNode = (CMDC_ParamBag_Internal_Parameter_Bag_t*)SYSTEMUTIL_DLIST_NodeGet(lNode);

        if(NULL == paramNode)
        {
            CMDC_LOG_ERROR(("Param Node Destroy failed"));
            break;
        }

        if(CMDC_API_STATUS_OK != Cmdc_HandleDestroy(paramNode->param_handle))
        {
            CMDC_LOG_ERROR(("Cmdc_HandleDestroy failed"));/*Should be removed from DLIST*/
        }

        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_Remove(f_ParamBag_List, lNode))
        {
            CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_Remove failed"));
        }

        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_NodeDestroy(lNode))
        {
            CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
        }

        CMDC_FREE(paramNode); /*Free the ParamBag memory*/
        paramNode = NULL;

        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

/********************************************************************************************
 *
 *  Function Name : CMDC_ParamBag_DeleteAllNodes
 *
 ********************************************************************************************/
 /*!
 *  \brief     - This function is used to delete the nodes inside the parambag.
 *
 *  \param[in] - param_bag - param bag whose nodes needs to be deleted.
 *
 *  \return    - CMDC_API_STATUS_OK - If succesful in deleting the nodes inside the param bag.
 *               CMDC_API_STATUS_INVALID_PARAMETER - If input parameter is NULL.
 *
 ********************************************************************************************/
SYSTEM_STATUS CMDC_ParamBag_DeleteAllNodes(CMDC_PARAMBAG_PARAMETER_BAG param_bag)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    CMDC_ParamBag_Internal_Parameter_Bag_t  *l_param_bag = NULL;

    CMDC_FN_ENTRY("CMDC_ParamBag_DeleteAllNodes");
    CMDC_LOG_INFO(("[Input] param_bag = 0x%X ", param_bag));


    if(CMDC_PARAMBAG_INVALID_HANDLE == param_bag)
    {
        CMDC_LOG_INFO(("Invalid param_bag"));
    }
    else if(Cmdc_ParamBag_GetParamBag(param_bag, &l_param_bag) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_ParamBag_GetParamBag failed"));
    }
    else
    {
        lStatus = CMDC_ParamBag_DeleteNodes_Int(l_param_bag);
    }

/*Just to check about test cases :*/
    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

