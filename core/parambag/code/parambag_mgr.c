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
*  Task/Module Name    : Parameter bag manager module
*  File Name                  : parambag_param_mgr.c
*  Author                      :  Chandrashekar D kadlajji
*  Originated                 :
*
*  Description                :  This file contains the implementation of the parameter bag manager. 
*
*                      : 
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/


#include <stdio.h>
#include <string.h>

#include "ucos.h"

#include "parambagtypes.h"
#include "parambagapi.h"
#include "parambag_port.h"
#include "parambag_internal.h"
#include "parambag_mgr.h"


PARAMBAG_ULONG g_PARAMBAG_logging_id = ((PARAMBAG_ULONG)0x67) ;

/* ! @ static variables*/

static OS_EVENT *f_parambag_sem = NULL;

static PARAMBAG_INTERNAL_PARAMETER_BAG f_ParamBagPool[PARAMBAG_MAX_PARAM_BAGS]; 
static PARAMBAG_UNIQUE_HANDLE f_parambag_handle_list[PARAMBAG_MAX_UNIQUE_HANDLES];


/* ! @ static functions*/

static PARAMBAG_API_STATUS PARAMBAG_SemLock(void); /* Refer CQ 1142780 */

static PARAMBAG_API_STATUS PARAMBAG_SemUnlock(void); /* Refer CQ 1142780 */

static PARAMBAG_API_STATUS PARAMBAG_INT_CreateUniqueHandle (PARAMBAG_IN void      *real_handle,
                                                               PARAMBAG_OUT PARAMBAG_ULONG *unique_handle );

static void* PARAMBAG_INT_DecodeUniqueHandle ( PARAMBAG_IN PARAMBAG_ULONG unique_handle );

static PARAMBAG_API_STATUS PARAMBAG_INT_DestroyUniqueHandle ( PARAMBAG_IN PARAMBAG_PARAMETER_BAG unique_handle );

static PARAMBAG_API_STATUS PARAMBAG_INT_GetParameter
                                            (PARAMBAG_INTERNAL_PARAMETER_BAG* l_param_bag, 
                                            PARAMBAG_BAG_PARAMETER* param);

static PARAMBAG_API_STATUS PARAMBAG_INT_SetParameter
                                            (PARAMBAG_INTERNAL_PARAMETER_BAG* l_param_bag, 
                                            PARAMBAG_BAG_PARAMETER* param);

static PARAMBAG_API_STATUS PARAMBAG_ClearParamaeter(
                                               PARAMBAG_IN PARAMBAG_BAG_PARAMETER parameter);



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


PARAMBAG_API_STATUS PARAMBAG_ParameterBagCreate(PARAMBAG_OUT PARAMBAG_PARAMETER_BAG *param_bag)
{

    PARAMBAG_API_STATUS status = PARAMBAG_STATUS_INVALID_PARAMS;
    PARAMBAG_ULONG parambag_index;

    PARAMBAG_LOG_DECLARE_FUNCTION("PARAMBAG_ParameterBagCreate");
    PARAMBAG_LOG_ENTRY();


    PARAMBAG_SemLock();

    for( parambag_index = 0; parambag_index < PARAMBAG_MAX_PARAM_BAGS; parambag_index++ )
    {
        if( f_ParamBagPool[parambag_index].state == PARAM_BAG_FREE )
        {
            status = PARAMBAG_INT_CreateUniqueHandle( &(f_ParamBagPool[parambag_index]) ,
                                                              (PARAMBAG_ULONG*)param_bag);

            if(PARAMBAG_STATUS_OK == status)
            {

                f_ParamBagPool[parambag_index].state = PARAM_BAG_ALLOCATED;  /* Mark allocated */
                f_ParamBagPool[parambag_index].reference_count++;            /* Increment the reference count */
                f_ParamBagPool[parambag_index].parameters = NULL;

                status = PARAMBAG_STATUS_OK;
            }
            else 
            {
                PARAMBAG_LOG_HIGH_REPORT((PARAMBAG_TRACE_INFO_HIGH_REPORT,
                                                "Navigator create unique handle for parameter bag failed", status, *param_bag));
            }                
                break;
        }
    }
    if(parambag_index>=PARAMBAG_MAX_PARAM_BAGS)
    {
        status = PARAMBAG_STATUS_OUT_OF_RESOURCE;
    }

    PARAMBAG_SemUnlock();

    PARAMBAG_LOG_LOW_REPORT((PARAMBAG_TRACE_INFO_LOW_REPORT,
                "[Output] Status = %d", status));
    PARAMBAG_LOG_EXIT();

    return status;
}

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
PARAMBAG_API_STATUS PARAMBAG_SetParameter(  PARAMBAG_PARAMETER_BAG param_bag,
                                                         PARAMBAG_BAG_PARAMETER *param,
                                                         PARAMBAG_USHORT num_of_params )
{

    PARAMBAG_API_STATUS status = PARAMBAG_STATUS_INVALID_PARAMS;
    PARAMBAG_INTERNAL_PARAMETER_BAG *l_param_bag = NULL;
    PARAMBAG_ULONG parambag_index;

    PARAMBAG_LOG_DECLARE_FUNCTION("PARAMBAG_SetParameter");
    PARAMBAG_LOG_ENTRY();
    
    l_param_bag = (PARAMBAG_INTERNAL_PARAMETER_BAG *)PARAMBAG_INT_DecodeUniqueHandle(param_bag);   /* Get the real handle */
    
    if(l_param_bag != NULL)
    {
        for(parambag_index = 0; parambag_index < num_of_params; parambag_index++)
        {
            /* I think no need of range checking here, we can do it initially.  */
            if( (param[parambag_index].data_type >= PARAMBAG_PARAM_DATATYPE_INT) &&
                (param[parambag_index].data_type <= PARAMBAG_PARAM_DATATYPE_AGGREGATE) )
            {
                 /* This is the range of the search criteria, string or non-string
                   criteria */
                   status = PARAMBAG_INT_SetParameter( l_param_bag,&param[parambag_index] );                        
            }
        }    
    }

    PARAMBAG_LOG_EXIT();

    return status;
}



/*******************************************************************************
*
*  Function Name : PARAMBAG_INT_SetParameter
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
*  \return PARAMBAG_STATUS_OK - If succesful in deleting the parameter bag. 
*             PARAMBAG_STATUS_INVALID_PARAMS - If input parameter is NULL. 
*
******************************************************************************/
static PARAMBAG_API_STATUS PARAMBAG_INT_SetParameter
                                            (PARAMBAG_INTERNAL_PARAMETER_BAG* l_param_bag, 
                                            PARAMBAG_BAG_PARAMETER* param)
{
    PARAMBAG_PARAMETER_BAG_LIST *param_list_next = (PARAMBAG_PARAMETER_BAG_LIST *)l_param_bag->parameters;
    PARAMBAG_PARAMETER_BAG_LIST *param_list_prev = NULL;
    PARAMBAG_PARAMETER_BAG_LIST *l_new_node        = (PARAMBAG_PARAMETER_BAG_LIST *)NULL;
    PARAMBAG_API_STATUS status = PARAMBAG_STATUS_OK;

    PARAMBAG_LOG_DECLARE_FUNCTION("PARAMBAG_INT_SetParameter");
    PARAMBAG_LOG_ENTRY();

    do
    {
        /* Traverse to the end of the list */
        while( NULL != param_list_next)
        {

            if(param_list_next->param.type  == param->type)
            {/* check if the given datatype is already set, if so break the loop
                and overwrite the prev data */
                break;
            }
            param_list_prev = param_list_next;
            param_list_next = param_list_next->next;
        }

        if (NULL == param_list_next)    /*i.e this param type is set for the first time*/
        {
            l_new_node = (PARAMBAG_PARAMETER_BAG_LIST *)PARAMBAG_PORT_malloc(sizeof(PARAMBAG_PARAMETER_BAG_LIST));
            if(NULL == l_new_node)
            {
                status = PARAMBAG_STATUS_OUT_OF_RESOURCE;
                PARAMBAG_LOG_CRITICAL(( PARAMBAG_TRACE_INFO_CRITICAL, 
                            "PARAMBAG_PORT_malloc failed \n"));
                break;
            }
            l_new_node->next = NULL;   
            l_new_node->param.type = param->type;
            l_new_node->param.data_type =param->data_type;

            /*Initialise befoe accesing*/
            l_new_node->param.data.string_data.string = NULL;
            l_new_node->param.data.aggr_data.data    = NULL;


            if((param->data_type == PARAMBAG_PARAM_DATATYPE_STRING) && ((param->data.string_data.string)!=NULL))
            {
                /* The given param is a string param, copy accordingly */
                l_new_node->param.data.string_data.string_len = param->data.string_data.string_len +1;/*+1 is Safe check for string to ensure TERM char */
                l_new_node->param.data.string_data.string       = (PARAMBAG_UBYTE *)PARAMBAG_PORT_malloc(l_new_node->param.data.string_data.string_len) ;
                if(NULL == l_new_node->param.data.string_data.string)
                {
                    status = PARAMBAG_STATUS_OUT_OF_RESOURCE;
                    PARAMBAG_LOG_CRITICAL(( PARAMBAG_TRACE_INFO_CRITICAL, 
                             "PARAMBAG_PORT_malloc failed \n"));
                    break;
                }
                PARAMBAG_PORT_StringCopy(l_new_node->param.data.string_data.string, 
                                                    param->data.string_data.string,
                                                    param->data.string_data.string_len);
            }
            else if(param->data_type == PARAMBAG_PARAM_DATATYPE_INT)
            {
                /* Given param is a int param, copy accordingly */
                l_new_node->param.data.int_value = param->data.int_value;
            }
            
            else if((param->data_type == PARAMBAG_PARAM_DATATYPE_AGGREGATE) && ((param->data.aggr_data.data)!=NULL))
            {
                /* The given param is a string param, copy accordingly */
                l_new_node->param.data.aggr_data.data_len = param->data.aggr_data.data_len;
                l_new_node->param.data.aggr_data.data       = (void *)PARAMBAG_PORT_malloc(param->data.aggr_data.data_len);
                if(NULL == l_new_node->param.data.aggr_data.data)
                {
                    status = PARAMBAG_STATUS_OUT_OF_RESOURCE;
                    PARAMBAG_LOG_CRITICAL(( PARAMBAG_TRACE_INFO_CRITICAL, 
                             "PARAMBAG_PORT_malloc failed \n"));
                    break;
                }
                PARAMBAG_PORT_memcpy(l_new_node->param.data.aggr_data.data  , 
                                                    param->data.aggr_data.data,
                                                    param->data.aggr_data.data_len);    
            }
            else
            {
                status = PARAMBAG_STATUS_INVALID_PARAMS;
            }

            /*Adding the new node to the list*/
            if (l_param_bag->parameters == NULL)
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
            /*Need to over ride the data because its already set prviously*/    
            if((param->data_type == PARAMBAG_PARAM_DATATYPE_STRING) && (param->data.string_data.string!=NULL))
            {
                /*Clear the previous data*/
                PARAMBAG_PORT_free(param_list_next->param.data.string_data.string);    

                param_list_next->param.data.string_data.string_len = param->data.string_data.string_len + 1; /*+1 is Safe check for string to ensure TERM char */
                param_list_next->param.data.string_data.string     = (PARAMBAG_UBYTE *)PARAMBAG_PORT_malloc(param_list_next->param.data.string_data.string_len);
                    if(NULL == param_list_next->param.data.string_data.string)
                    {
                        status = PARAMBAG_STATUS_OUT_OF_RESOURCE;
                        PARAMBAG_LOG_CRITICAL(( PARAMBAG_TRACE_INFO_CRITICAL, 
                              "PARAMBAG_PORT_malloc failed \n"));
                        break;
                    }

                PARAMBAG_PORT_StringCopy(param_list_next->param.data.string_data.string, 
                                        param->data.string_data.string,
                                        param->data.string_data.string_len);
                
            }
            else if(param->data_type == PARAMBAG_PARAM_DATATYPE_INT)
            {
                /* Given param is a int param, copy accordingly */
                param_list_next->param.data.int_value = param->data.int_value;
            }        
            else if((param->data_type == PARAMBAG_PARAM_DATATYPE_AGGREGATE) && ((param->data.aggr_data.data)!=NULL))
            {
                /*Clear the previous data*/
                PARAMBAG_PORT_free(param_list_next->param.data.aggr_data.data);         

                    /*Allocate for the new one*/
                param_list_next->param.data.aggr_data.data_len = param->data.aggr_data.data_len;
                param_list_next->param.data.aggr_data.data       = (PARAMBAG_UBYTE *)PARAMBAG_PORT_malloc(param->data.aggr_data.data_len);     
                    if(NULL == param_list_next->param.data.aggr_data.data)
                    {
                        /*memory check*/
                        status = PARAMBAG_STATUS_OUT_OF_RESOURCE;
                        PARAMBAG_LOG_CRITICAL(( PARAMBAG_TRACE_INFO_CRITICAL, 
                              "PARAMBAG_PORT_malloc failed \n"));
                        break;
                    }

                PARAMBAG_PORT_memcpy(param_list_next->param.data.aggr_data.data, 
                                        param->data.aggr_data.data,
                                        param->data.aggr_data.data_len);            
            }
            else
            {
                status = PARAMBAG_STATUS_INVALID_PARAMS;
            }        
        }
    }while(PARAMBAG_FALSE);
   
    PARAMBAG_LOG_EXIT();
     return status;
}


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
PARAMBAG_API_STATUS PARAMBAG_GetParameter
                                                        (  PARAMBAG_PARAMETER_BAG param_bag,
                                                           PARAMBAG_BAG_PARAMETER *param,
                                                           PARAMBAG_USHORT num_of_params)
{

    PARAMBAG_API_STATUS status = PARAMBAG_STATUS_INVALID_PARAMS;
    PARAMBAG_INTERNAL_PARAMETER_BAG *l_param_bag = NULL;
    PARAMBAG_ULONG parambag_index;

    PARAMBAG_LOG_DECLARE_FUNCTION("PARAMBAG_GetParameter");
    PARAMBAG_LOG_LOW_REPORT((PARAMBAG_TRACE_INFO_LOW_REPORT,
                            "[Input] param_bag = 0x%X [Input] param = 0x%X [Input] num_of_params = 0%d", 
                             param_bag,param,num_of_params));

    l_param_bag = PARAMBAG_INT_DecodeUniqueHandle(param_bag);   /* Get the real handle */
    if((l_param_bag != NULL) && (param!=NULL))
    {
        for(parambag_index = 0; parambag_index < num_of_params; parambag_index++)
        {
            status = PARAMBAG_INT_GetParameter( l_param_bag,&param[parambag_index] );                        
        }
    }
    
    PARAMBAG_LOG_LOW_REPORT((PARAMBAG_TRACE_INFO_LOW_REPORT,
                "return status = %x", status));   
   return status;
}

/*******************************************************************************
*
*  Function Name : PARAMBAG_INT_PARAMMGR_ParameterBagGetParameter
*
******************************************************************************/
/*!
*  \brief - This internal function is used to get the parameter from the Navigator parameter bag. 
*          
*  \param[in] l_param_bag - real handle to the param bag where the parameter 
*                                         needs to be set
*  \param[in] param - paramter to be set. 
*
*  \return PARAMBAG_STATUS_OK - If succesful in deleting the parameter bag. 
*             PARAMBAG_STATUS_INVALID_PARAMS - If invalid param type is requested. 
*
******************************************************************************/
static PARAMBAG_API_STATUS PARAMBAG_INT_GetParameter
                                            (PARAMBAG_INTERNAL_PARAMETER_BAG* l_param_bag, 
                                            PARAMBAG_BAG_PARAMETER* param)
{
    PARAMBAG_PARAMETER_BAG_LIST * l_param_hdl = NULL;
    PARAMBAG_API_STATUS status = PARAMBAG_STATUS_OK;

    PARAMBAG_LOG_DECLARE_FUNCTION("PARAMBAG_INT_GetParameter");
    PARAMBAG_LOG_ENTRY();

    do
    {
        l_param_hdl = l_param_bag->parameters;

        param->validity = PARAMBAG_PARAMETER_INVALID;    
    
        while( NULL != l_param_hdl )
        {
            if(param->type == l_param_hdl->param.type )
            {
                param->validity = PARAMBAG_PARAMETER_VALID;
                break;
            }
            l_param_hdl = l_param_hdl->next;
        }

        if(PARAMBAG_PARAMETER_VALID == param->validity)
        {
            param->data_type = l_param_hdl->param.data_type;
            /* If the status is changed then we have got a hit, copy the reqd data */ 
            if(l_param_hdl->param.data_type == PARAMBAG_PARAM_DATATYPE_STRING)
            {
                /* This is a string type data, copy the reqd string */
                /* NOTE : HERE ITS ASSUMED THAT THE CLIENT HAS ALLOCATED REQD MEMORY,
                          IF NOT, TOO BAD, I WILL BE KILLED HERE */
                    if(NULL == param->data.string_data.string)
                    {
                        status = PARAMBAG_STATUS_INVALID_PARAMS;
                        PARAMBAG_LOG_CRITICAL(( PARAMBAG_TRACE_INFO_CRITICAL, 
                              "Null pointer \n"));
                        break;
                    }
                param->data.string_data.string_len = l_param_hdl->param.data.string_data.string_len;

                PARAMBAG_PORT_StringCopy( param->data.string_data.string, 
                                     l_param_hdl->param.data.string_data.string, 
                                     param->data.string_data.string_len + 1);   /* Extra space for the NULL */
            }
            else if(l_param_hdl->param.data_type == PARAMBAG_PARAM_DATATYPE_INT)
            {
                /* Its integer type data, copy it... */
                param->data.int_value   = l_param_hdl->param.data.int_value;
            }
            
            else if(l_param_hdl->param.data_type == PARAMBAG_PARAM_DATATYPE_AGGREGATE)
            {
                    if(NULL == param->data.aggr_data.data)
                    {
                        status = PARAMBAG_STATUS_INVALID_PARAMS;
                        PARAMBAG_LOG_CRITICAL(( PARAMBAG_TRACE_INFO_CRITICAL, 
                              "Null pointer \n"));
                        break;
                    }
                param->data.aggr_data.data_len = l_param_hdl->param.data.aggr_data.data_len;

                PARAMBAG_PORT_memcpy( param->data.aggr_data.data, 
                                     l_param_hdl->param.data.aggr_data.data, 
                                     param->data.aggr_data.data_len);   /* Extra space for the NULL */            
            }
            else
            {
                param->validity = PARAMBAG_PARAMETER_INVALID;
                status = PARAMBAG_STATUS_INVALID_PARAMS;
            }
        }
    }while(PARAMBAG_FALSE);
    
    PARAMBAG_LOG_EXIT();
    
    return status;
}

/*******************************************************************************
*
*  Function Name : PARAMBAG_ParameterBagGetParameterCount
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
                                                       (  PARAMBAG_PARAMETER_BAG param_bag,
                                                          PARAMBAG_USHORT *num_of_params)
{

    PARAMBAG_API_STATUS status = PARAMBAG_STATUS_INVALID_PARAMS;
    PARAMBAG_INTERNAL_PARAMETER_BAG *l_param_bag = NULL;

    PARAMBAG_LOG_DECLARE_FUNCTION("PARAMBAG_ParameterBagGetParameterCount");
    PARAMBAG_LOG_LOW_REPORT((PARAMBAG_TRACE_INFO_LOW_REPORT,
                   "[Input] param_bag = 0x%X [Input] address of num_of_params = 0%X", 
                    param_bag,num_of_params));

    *num_of_params = 0;                                                      /*Initialise the count*/
    
    l_param_bag = PARAMBAG_INT_DecodeUniqueHandle(param_bag);   /* Get the real handle */
    if((l_param_bag != NULL) && (num_of_params!=NULL))
    {
        status = PARAMBAG_STATUS_OK;
        *num_of_params = l_param_bag->number_of_parameters_in_bag; 
    }

    PARAMBAG_LOG_LOW_REPORT((PARAMBAG_TRACE_INFO_LOW_REPORT,
                   "num_of_params = %d and return status = %d", 
                    num_of_params,status));    
   return status;

}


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
PARAMBAG_API_STATUS PARAMBAG_ParameterBagCopy( PARAMBAG_PARAMETER_BAG *dest_param_bag,
                                              PARAMBAG_PARAMETER_BAG source_param_bag )
{

    PARAMBAG_API_STATUS status = PARAMBAG_STATUS_INVALID_PARAMS;
    PARAMBAG_INTERNAL_PARAMETER_BAG *l_in_param_bag = NULL;

    PARAMBAG_LOG_DECLARE_FUNCTION("PARAMBAG_CopyParamBag");
    PARAMBAG_LOG_LOW_REPORT((PARAMBAG_TRACE_INFO_LOW_REPORT,
                   "[Input] pointer to destination param_bag = 0x%X [Input] source_param_bag = 0%X", 
                    dest_param_bag,source_param_bag));

   
    l_in_param_bag = PARAMBAG_INT_DecodeUniqueHandle(source_param_bag);   /* Get the real handle */
    if(( NULL != l_in_param_bag ) &&
        ( NULL != dest_param_bag ))
    {
        PARAMBAG_SemLock();     

        status = PARAMBAG_INT_CreateUniqueHandle( (void *)l_in_param_bag,
                                                                      (PARAMBAG_ULONG *)dest_param_bag);
        if (PARAMBAG_STATUS_OK == status)
        {
            /* Increase the reference count as we will be refering to the same param_bag */
            (l_in_param_bag->reference_count)++; 
        }
        else
        {
                PARAMBAG_LOG_HIGH_REPORT((PARAMBAG_TRACE_INFO_HIGH_REPORT,
                   "Paramter bag copy failed!! reason  =%d",status));
        }

        PARAMBAG_SemUnlock();    
    }
   return status;
}

/*******************************************************************************
*
*  Function Name : PARAMBAG_ParameterBagDestroy
*
******************************************************************************/
/*!
*  \brief    - This function is used to destroy a parameter bag specified. 
*
*  \param[in]  param_bag - unique handle for the param bag. 
*
*  \return   PARAMBAG_STATUS_OK - If succesful in copying the param bag.
*               PARAMBAG_STATUS_INVALID_PARAMS - If input parameter is NULL. 
*
******************************************************************************/
PARAMBAG_API_STATUS PARAMBAG_ParameterBagDestroy(PARAMBAG_IN PARAMBAG_PARAMETER_BAG param_bag)
{

    PARAMBAG_API_STATUS status = PARAMBAG_STATUS_INVALID_PARAMS;
    PARAMBAG_INTERNAL_PARAMETER_BAG *l_param_bag = NULL;
    PARAMBAG_PARAMETER_BAG_LIST* l_param_hdl=NULL;
    PARAMBAG_PARAMETER_BAG_LIST* temp_ptr=NULL;

    PARAMBAG_LOG_DECLARE_FUNCTION("PARAMBAG_ParameterBagDestroy");
    PARAMBAG_LOG_LOW_REPORT((PARAMBAG_TRACE_INFO_LOW_REPORT,
                   "[Input] param_bag = 0x%X ", param_bag));

   
    l_param_bag = PARAMBAG_INT_DecodeUniqueHandle(param_bag);   /* Get the real handle */

    if( NULL != l_param_bag )
    {
        status = PARAMBAG_STATUS_OK;
        PARAMBAG_SemLock();     
        
        (l_param_bag->reference_count)--;          /*Decrement the reference count*/

        if( 0 == l_param_bag->reference_count )
        {
            /*i.e none of the clients are referring to this param baf, needs to be freed*/
            if (l_param_bag->state == PARAM_BAG_ALLOCATED)
            {
                l_param_hdl = l_param_bag->parameters;
                /* Traverse entire list and free all the nodes */
                while( NULL != l_param_hdl )
                {
                    temp_ptr = l_param_hdl;
                    PARAMBAG_ClearParamaeter(temp_ptr->param);
                    l_param_hdl = l_param_hdl->next;
                    PARAMBAG_PORT_free(temp_ptr);                              /* Remove previous node */
                }
            }

            /* All the params set are released */
            PARAMBAG_PORT_memset( l_param_bag, 
                             0, 
                             sizeof(PARAMBAG_INTERNAL_PARAMETER_BAG));
            l_param_bag->state = PARAM_BAG_FREE;
        }

        PARAMBAG_INT_DestroyUniqueHandle(param_bag);
        PARAMBAG_SemUnlock();    
    }

    PARAMBAG_LOG_LOW_REPORT((PARAMBAG_TRACE_INFO_LOW_REPORT,
                   "return status = 0x%X ", status));    
    return status;

}


/*******************************************************************************
*
*  Function Name : PARAMBAG_ClearParamaeter
*
******************************************************************************/
/*!
*  \brief    - This function is used to clear/free the specified parameter. 
*
*  \param[in]  param_bag - unique handle for the param bag. 
*
*  \return   PARAMBAG_STATUS_OK - If succesful.
*               PARAMBAG_STATUS_NOT_OK - If ifailed. 
*
******************************************************************************/
static PARAMBAG_API_STATUS PARAMBAG_ClearParamaeter(PARAMBAG_IN PARAMBAG_BAG_PARAMETER parameter)
{

    PARAMBAG_API_STATUS status = PARAMBAG_STATUS_NOT_OK;

    PARAMBAG_LOG_DECLARE_FUNCTION("PARAMBAG_ClearParamaeter");
    PARAMBAG_LOG_ENTRY();

    switch (parameter.data_type)
    {
        case PARAMBAG_PARAM_DATATYPE_INT:
            /*do nothing*/
           break;
        case PARAMBAG_PARAM_DATATYPE_STRING:
            if (parameter.data.string_data.string)
            {                
                PARAMBAG_PORT_free(parameter.data.string_data.string);
                status = PARAMBAG_STATUS_OK;
            }
            break;
        case PARAMBAG_PARAM_DATATYPE_AGGREGATE:
            if (parameter.data.aggr_data.data)
            {                
                PARAMBAG_PORT_free(parameter.data.aggr_data.data);
                status = PARAMBAG_STATUS_OK;
            }
            break;
        default:
            break;
    }

    PARAMBAG_LOG_EXIT();

    return status;
}

/****************************************************************************
*
*  Function Name : PARAMBAG_INT_CreateUniqueHandle 
*
******************************************************************************/
/*!
*  \brief      This function creates a unique handle for the actual handle of the parameter bag. 
* 
*
*  \param[in]     real_handle     - pointer to the parameter bag. 
*  \param[out]   unique_handle - a unique hanlde/id for the parameter bag.  
*
*  \return           PARAMBAG_STATUS_OK - If succesful in creating a unique handle for the param bag. 
*                       PARAMBAG_STATUS_OUT_OF_RESOURCE - If all the handles are allocated. 
*                       PARAMBAG_STATUS_INVALID_PARAMS - If any input params are NULL.
* 
******************************************************************************/

static PARAMBAG_API_STATUS PARAMBAG_INT_CreateUniqueHandle 
                                                                    (   void      *real_handle,
                                                                       PARAMBAG_OUT PARAMBAG_ULONG *unique_handle )
{

    static PARAMBAG_BOOL first_call = PARAMBAG_TRUE;  
    static PARAMBAG_ULONG unique_num = 0;     /* Well, practically */
    PARAMBAG_ULONG parambag_index;
    PARAMBAG_API_STATUS return_status = PARAMBAG_STATUS_OUT_OF_RESOURCE;

    PARAMBAG_LOG_DECLARE_FUNCTION("PARAMBAG_INT_CreateUniqueHandle");
    PARAMBAG_LOG_ENTRY();
    
    if( PARAMBAG_TRUE == first_call )
    {
       /* Its the first call, lets initialize */
        for( parambag_index = 0; parambag_index < PARAMBAG_MAX_UNIQUE_HANDLES; parambag_index++ )
        {
            f_parambag_handle_list[parambag_index].state           = PARAMBAG_FREE;
            f_parambag_handle_list[parambag_index].real_handle = (void*)NULL;
        }
        first_call = PARAMBAG_FALSE;
    }

    if( (NULL != unique_handle) &&
        (NULL != real_handle) )
    {
        for(parambag_index = 0; parambag_index < PARAMBAG_MAX_UNIQUE_HANDLES; parambag_index++)
        {
            if( PARAMBAG_FREE == f_parambag_handle_list[parambag_index].state )
            {
                return_status = PARAMBAG_STATUS_OK;
                unique_num++;
                
                *unique_handle = (((unique_num<<8)&0xFFFFFF00) | (parambag_index & 0x000000FF));
                                
                f_parambag_handle_list[parambag_index].state               = PARAMBAG_ALLOCATED;
                f_parambag_handle_list[parambag_index].real_handle     = real_handle;
                f_parambag_handle_list[parambag_index].unique_handle = *unique_handle;
                break;
            }
        }
    }
    else
    {
        return_status = PARAMBAG_STATUS_INVALID_PARAMS;
    }

    PARAMBAG_LOG_EXIT();
    
    return return_status;

}



/****************************************************************************
*
*  Function Name : PARAMBAG_INT_DecodeUniqueHandle 
*
******************************************************************************/
/*!
*  \brief    This function is used to decode the unique handle to get the actual handle for the 
*              parameter bag. i.e the pointer to the parameter bag. 
* 
*
*  \param[in]  unique_handle - the unique handle to be decoded. 
*  \param[out]  none
*  \return     ret_handle - actual handle of the parameter bag. 
*    
******************************************************************************/
static void* PARAMBAG_INT_DecodeUniqueHandle ( PARAMBAG_IN PARAMBAG_ULONG unique_handle )
{
    PARAMBAG_ULONG parambag_index;
    void *ret_handle = NULL;
    
    parambag_index = unique_handle & 0x000000FF;     /* Lot of unnecessary zeroes? To stress the bit positions */

    PARAMBAG_LOG_DECLARE_FUNCTION("PARAMBAG_INT_DecodeUniqueHandle");
    PARAMBAG_LOG_ENTRY();


    if(parambag_index < PARAMBAG_MAX_UNIQUE_HANDLES)
    {
        /* Bound checking */
        if( (f_parambag_handle_list[parambag_index].state == PARAMBAG_ALLOCATED) && 
            (f_parambag_handle_list[parambag_index].unique_handle == unique_handle) )
        {
            ret_handle = f_parambag_handle_list[parambag_index].real_handle;
        }
        else
        {
                PARAMBAG_LOG_HIGH_REPORT((PARAMBAG_TRACE_INFO_HIGH_REPORT,
                     "Unable to decode the handle. MSG:: %s", 
                     ( PARAMBAG_ALLOCATED == f_parambag_handle_list[parambag_index].state ) ? "Id verify mismatch":"Unallocated handle or freed handle"));
        }
    }
    else
    {
        PARAMBAG_LOG_HIGH_REPORT((PARAMBAG_TRACE_INFO_HIGH_REPORT,
                              "Out of range. Bound checking failed, parambag_index = %d", parambag_index));
    }

    PARAMBAG_LOG_EXIT();

    return ret_handle;

}

/****************************************************************************
*
*  Function Name : PARAMBAG_INT_DestroyUniqueHandle 
*
******************************************************************************/
/*!
*  \brief       - This function is used to destroy the given unique handle of a param bag. 
* 
*
*  \param[in]    unique_handle - the unique handle to be destroyed. 
*  \param[out]  none 
*
*  \return   PARAMBAG_STATUS_OK - If succesful in destroying the param bag.
*               PARAMBAG_STATUS_NOT_OK - If input parameter is NULL. 
*  \return     
*    
******************************************************************************/
/* Making not to return status to make its usage easy */
static PARAMBAG_API_STATUS PARAMBAG_INT_DestroyUniqueHandle ( PARAMBAG_PARAMETER_BAG unique_handle )
{
    PARAMBAG_ULONG parambag_index = 0;
    PARAMBAG_API_STATUS status = PARAMBAG_STATUS_NOT_OK;
    
    PARAMBAG_LOG_DECLARE_FUNCTION("PARAMBAG_INT_DecodeUniqueHandle");
    PARAMBAG_LOG_ENTRY();

    parambag_index = unique_handle & 0x000000FF;     /* Lot of unnecessary zeroes? To stress the bit positions */

    if( PARAMBAG_ALLOCATED == f_parambag_handle_list[parambag_index].state )
    {
        status = PARAMBAG_STATUS_OK;
        f_parambag_handle_list[parambag_index].state               = PARAMBAG_FREE;
        f_parambag_handle_list[parambag_index].unique_handle  = PARAMBAG_INVALID_HANDLE;
        f_parambag_handle_list[parambag_index].real_handle     = PARAMBAG_INVALID_HANDLE;
    }

    PARAMBAG_LOG_EXIT();

    return status;
}


/****************************************************************************
*
*  Function Name : PARAMBAG_SemLock 
*
******************************************************************************/
/*!
*  \brief      
* 
*
*  \param[in]  
*  \param[out] 
*  \return     
*    
******************************************************************************/

static PARAMBAG_API_STATUS PARAMBAG_SemLock(void)
{
    PARAMBAG_UBYTE err;
    PARAMBAG_API_STATUS status = PARAMBAG_STATUS_NOT_OK;

    PARAMBAG_LOG_DECLARE_FUNCTION("PARAMBAG_SemLock");
    PARAMBAG_LOG_ENTRY();

    if (NULL == f_parambag_sem)
    {
           f_parambag_sem = OSSemCreate(1);
    }
    
    if(NULL != f_parambag_sem)
    {
        OSSemPend(f_parambag_sem, 0, &err);
        if(err)
        {
            PARAMBAG_LOG_CRITICAL(( PARAMBAG_TRACE_INFO_CRITICAL, 
                      "Pending on f_parambag_sem returned error = %d\n", err));
        }
        else
        {
            status = PARAMBAG_STATUS_OK;
        }
    }
    else
    {
            PARAMBAG_LOG_CRITICAL(( PARAMBAG_TRACE_INFO_CRITICAL, 
                      "Navigator param manager semaphore not initialised"));
        
    }

    PARAMBAG_LOG_EXIT();

    return status;
}


/****************************************************************************
*
*  Function Name : PARAMBAG_SemUnlock 
*
******************************************************************************/
/*!
*  \brief      
* 
*
*  \param[in]  
*  \param[out] 
*  \return     
*    
******************************************************************************/

static PARAMBAG_API_STATUS PARAMBAG_SemUnlock(void)
{
    PARAMBAG_API_STATUS status = PARAMBAG_STATUS_NOT_OK;
    OS_STATUS ret;

    PARAMBAG_LOG_DECLARE_FUNCTION("PARAMBAG_SemUnLock");
    PARAMBAG_LOG_ENTRY();

    
    if(NULL != f_parambag_sem)
    {
        ret = OSSemPost(f_parambag_sem);
        if(OS_NO_ERR != ret)
        {
            PARAMBAG_LOG_CRITICAL(( PARAMBAG_TRACE_INFO_CRITICAL, 
                      "Posting of f_parambag_sem returned error = %d\n", ret));
        }
        else
        {
            status = PARAMBAG_STATUS_OK;
        }
    }
    else
    {
            PARAMBAG_LOG_CRITICAL(( PARAMBAG_TRACE_INFO_CRITICAL, 
                      "Navigator param manager semaphore not initialised"));
        
    }

    PARAMBAG_LOG_EXIT();
    return status;
}




