/****************************Copyright (c) 2010  : NDS********************
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name      :   DROID
*  Task/Module Name  :   Media-share
*  File Name         :   parambag_testcase.c
*  Author            :   Manjunath B
*  Originated        :   25/01/2011
*  Description       :   Parameter bag TestCases
*
**************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "coredbg.h"

/* Parambag includes*/
#include "parambagtypes.h"
#include "parambagapi.h"
#include "parambag_mgr.h"

/* Droid include */
#include "suite_parambag.h"

#define     MAX_PARAMBAG_CREATE_COUNT   (35)      /* Maximum number of parambag creation */
#define     INTEGER_TYPE                (1)       /* some ID for integer data type*/
#define     STRING_TYPE                 (2)       /* some ID for string data type */
#define     AGGREGATE_TYPE              (3)       /* some ID for Aggregate datatype */
#define     INTEGER_VALUE               (500)     /* Some integer value */
#define     NUM_OF_PARAMETER            (1)       /* number of parameter */


/*******************************************************************************
*
*  Function Name   : PARAMBAG_TestCase_1
*
*  Description     : Create the parameter Bag with valid parameters
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives PARAMBAG_TestCase_1 id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS PARAMBAG_TestCase_1(ULONG testcase_id)
{
    STATUS                      status              =   NOT_OK;
    PARAMBAG_API_STATUS         parambag_status     =   PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PARAMBAG_TestCase_1",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* API to create a parameter bag */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_1",
                     "PARAMBAG_API_Create, parambag_status:[%u]", parambag_status));

    if(PARAMBAG_STATUS_OK == parambag_status)
    {
        /* API to destroy the created parameter bag */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_1",
                         "PARAMBAG_API_ParameterBagDestroy, parambag_status:[%u]", parambag_status));

        status = ((PARAMBAG_STATUS_OK == parambag_status) ? OK : NOT_OK);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PARAMBAG_TestCase_1",
                     "Returning the status:[%u]", status));
    return status;
}


/*******************************************************************************
*
*  Function Name   : PARAMBAG_TestCase_2
*
*  Description     : Create the parambag with NULL parameter
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives PARAMBAG_TestCase_2 id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS PARAMBAG_TestCase_2(ULONG testcase_id)
{
    STATUS                      status              =   NOT_OK;
    PARAMBAG_API_STATUS         parambag_status     =   PARAMBAG_STATUS_NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PARAMBAG_TestCase_2",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* API to create a parameter bag with parameter as NULL*/
    parambag_status = PARAMBAG_API_Create(NULL);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_2",
                     "PARAMBAG_API_Create, parambag_status:[%u]", parambag_status));

    status = ((PARAMBAG_STATUS_INVALID_PARAMS == parambag_status) ? OK : NOT_OK);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PARAMBAG_TestCase_2",
                     "Returning the status:[%u]", status));
    return status;
}


/*******************************************************************************
*
*  Function Name   : PARAMBAG_TestCase_3
*
*  Description     : Test to check the parambag set parameter for integer data type
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives PARAMBAG_TestCase_3 id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS PARAMBAG_TestCase_3(ULONG testcase_id)
{
    STATUS                  status              =   NOT_OK;
    PARAMBAG_API_STATUS     parambag_status     =   PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER  set_parameter;
    PARAMBAG_BAG_PARAMETER  get_parameter;
    PARAMBAG_PARAMETER_BAG  param_bag;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PARAMBAG_TestCase_3",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_3",
                     "PARAMBAG_API_Create, parambag_status:[%u]", parambag_status));

    if(PARAMBAG_STATUS_OK == parambag_status)
    {
        set_parameter.type              =   INTEGER_TYPE;
        set_parameter.data_type         =   PARAMBAG_PARAM_DATATYPE_INT;
        set_parameter.data.int_value    =   INTEGER_VALUE;

        /* API to set the paremeter */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_parameter, NUM_OF_PARAMETER);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_3",
                         "PARAMBAG_API_SetParameter, parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK == parambag_status)
        {
            get_parameter.type              =   INTEGER_TYPE;
            get_parameter.data.int_value    =   0;

            /* API to get the paremeters */
            parambag_status = PARAMBAG_API_GetParameter(param_bag, &get_parameter, NUM_OF_PARAMETER);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_3",
                             "PARAMBAG_API_GetParameter, validity = %u, parambag_status:[%u]", get_parameter.validity, parambag_status));

            if((PARAMBAG_STATUS_OK == parambag_status) && (PARAMBAG_PARAMETER_VALID == get_parameter.validity))
            {
                if((set_parameter.type == get_parameter.type)           &&
                   (set_parameter.data_type == get_parameter.data_type) &&
                   (set_parameter.data.int_value == get_parameter.data.int_value))
                {
                    status = OK;
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_3",
                                     "!!!!! SetParameter & GetParameter matches successfully"));
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_3",
                                     "!!!!! SetParameter & GetParameter doesn't matches"));
                }
            }
        }
        /* API to destroy the parambag */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_3",
                         "PARAMBAG_API_ParameterBagDestroy, parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK != parambag_status)
            status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PARAMBAG_TestCase_3",
                     "Returning the status:[%u]", status));
    return status;
}


/*******************************************************************************
*
*  Function Name   : PARAMBAG_TestCase_4
*
*  Description     : Test to check the parambag set parameter for string data type
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives PARAMBAG_TestCase_4 id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS PARAMBAG_TestCase_4(ULONG testcase_id)
{
    STATUS                  status              =   NOT_OK;
    PARAMBAG_API_STATUS     parambag_status     =   PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER  set_parameter;
    PARAMBAG_BAG_PARAMETER  get_parameter;
    PARAMBAG_PARAMETER_BAG  param_bag;
    PARAMBAG_UBYTE          string_data[]       =   "PARAMETER BAG TESTING";

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PARAMBAG_TestCase_4",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_4",
                     "PARAMBAG_API_Create, parambag_status:[%u]", parambag_status));

    if(PARAMBAG_STATUS_OK == parambag_status)
    {
        set_parameter.type                          =   STRING_TYPE;
        set_parameter.data_type                     =   PARAMBAG_PARAM_DATATYPE_STRING;
        set_parameter.data.string_data.string       =   string_data;
        set_parameter.data.string_data.string_len   =   sizeof(string_data);

        /* API to set the paremeters */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_parameter, NUM_OF_PARAMETER);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_4",
                         "PARAMBAG_API_SetParameter, parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK == parambag_status)
        {
            get_parameter.type                      =   STRING_TYPE;
            get_parameter.data.string_data.string   =   PARAMBAG_PORT_malloc(sizeof(string_data));

            if(NULL != (get_parameter.data.string_data.string))
            {
                /* API to get the parameters */
                parambag_status = PARAMBAG_API_GetParameter(param_bag, &get_parameter, NUM_OF_PARAMETER);
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_4",
                                 "PARAMBAG_API_GetParameter, validity = %u, parambag_status:[%u]", get_parameter.validity, parambag_status));

                if((PARAMBAG_STATUS_OK == parambag_status) && (PARAMBAG_PARAMETER_VALID == get_parameter.validity))
                {
                    if((set_parameter.type == get_parameter.type)           &&
                       (set_parameter.data_type == get_parameter.data_type) &&
                       (!strcmp (set_parameter.data.string_data.string, get_parameter.data.string_data.string)))
                    {
                        status = OK;
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_4",
                                         "!!!!! SetParameter & GetParameter matches successfully"));
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_4",
                                         "!!!!! SetParameter & GetParameter doesn't matches"));
                    }
                }
                PARAMBAG_PORT_free(get_parameter.data.string_data.string);
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_4",
                                 "!!!!! Memory Allocation Failed"));
            }
        }
        /* API to destroy the parambag */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_4",
                         "PARAMBAG_API_ParameterBagDestroy, parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK != parambag_status)
            status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PARAMBAG_TestCase_4",
                     "Returning the status:[%u]", status));
    return status;
}


/*******************************************************************************
*
*  Function Name   : PARAMBAG_TestCase_5
*
*  Description     : Test to check the parambag set parameter for aggrigate data
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives PARAMBAG_TestCase_5 id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS PARAMBAG_TestCase_5(ULONG testcase_id)
{
    STATUS                  status              =   NOT_OK;
    PARAMBAG_API_STATUS     parambag_status     =   PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER  set_parameter;
    PARAMBAG_BAG_PARAMETER  get_parameter;
    PARAMBAG_PARAMETER_BAG  param_bag;
    PARAMBAG_UBYTE aggr_data[]= "!@#$%^&*()_#$%^&*()_$%^&*()_@#$%^&*()_ASDFGHJK#$%^&*(RFC#WSX)OL)PL>{:?+";

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PARAMBAG_TestCase_5",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_5",
                     "PARAMBAG_API_Create, parambag_status:[%u]", parambag_status));

    if(PARAMBAG_STATUS_OK == parambag_status)
    {
        set_parameter.type                          =   AGGREGATE_TYPE;
        set_parameter.data_type                     =   PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        set_parameter.data.aggr_data.data           =   aggr_data;
        set_parameter.data.aggr_data.data_len       =   sizeof(aggr_data);

        /* API to set the paremeters */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_parameter, NUM_OF_PARAMETER);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_5",
                         "PARAMBAG_API_SetParameter, parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK == parambag_status)
        {
            get_parameter.type                  =   AGGREGATE_TYPE;
            get_parameter.data.aggr_data.data   =   PARAMBAG_PORT_malloc(sizeof(aggr_data));

            if(NULL != (get_parameter.data.aggr_data.data))
            {
                /* API to get the parameters */
                parambag_status = PARAMBAG_API_GetParameter(param_bag, &get_parameter, NUM_OF_PARAMETER);
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_5",
                                 "PARAMBAG_API_GetParameter, validity = %u, parambag_status:[%u]", get_parameter.validity, parambag_status));

                if((PARAMBAG_STATUS_OK == parambag_status) && (PARAMBAG_PARAMETER_VALID == get_parameter.validity))
                {

                    if((set_parameter.type == get_parameter.type)           &&
                       (set_parameter.data_type == get_parameter.data_type) &&
                       (!strcmp (set_parameter.data.aggr_data.data, get_parameter.data.aggr_data.data)))
                    {
                        status = OK;
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_5",
                                         "!!!!! SetParameter & GetParameter matches successfully"));
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_5",
                                         "!!!!! SetParameter & GetParameter doesn't matches"));
                    }
                }
                PARAMBAG_PORT_free(get_parameter.data.aggr_data.data);
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_5",
                                 "!!!!! Memory Allocation Failed"));
            }
        }
        /* API to destroy the parameter bag */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_5",
                         "PARAMBAG_API_ParameterBagDestroy, parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK != parambag_status)
            status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PARAMBAG_TestCase_5",
                     "Returning the status:[%u]", status));
    return status;
}


/*******************************************************************************
*
*  Function Name   : PARAMBAG_TestCase_6
*
*  Description     : Test to check the NULL handle in parambag set parameter
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives PARAMBAG_TestCase_6 id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS PARAMBAG_TestCase_6(ULONG testcase_id)
{
    STATUS                  status              =   NOT_OK;
    PARAMBAG_API_STATUS     parambag_status     =   PARAMBAG_STATUS_OK;
    PARAMBAG_PARAMETER_BAG  param_bag;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PARAMBAG_TestCase_6",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_6",
                     "PARAMBAG_API_Create, parambag_status:[%u]", parambag_status));

    if(PARAMBAG_STATUS_OK == parambag_status)
    {
        /* API to set the parameter with parameter as NULL */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, NULL, NUM_OF_PARAMETER);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_6",
                         "PARAMBAG_API_SetParameter, parambag_status:[%u]", parambag_status));

        status = ((PARAMBAG_STATUS_INVALID_PARAMS == parambag_status) ? OK : NOT_OK);

        /* API to destroy the parambag */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_6",
                         "PARAMBAG_API_ParameterBagDestroy, parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK != parambag_status)
            status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PARAMBAG_TestCase_6",
                     "Returning the status:[%u]", status));
    return status;
}


/*******************************************************************************
*
*  Function Name   : PARAMBAG_TestCase_7
*
*  Description     : Test to check the NULL handle in string and aggrigate data
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives PARAMBAG_TestCase_7 id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS PARAMBAG_TestCase_7(ULONG testcase_id)
{
    STATUS                  status              =   NOT_OK;
    PARAMBAG_API_STATUS     parambag_status     =   PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER  set_parameter;
    PARAMBAG_PARAMETER_BAG  param_bag;
    ULONG                   data_size           =   1024;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PARAMBAG_TestCase_7",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_7",
                     "PARAMBAG_API_Create, parambag_status:[%u]", parambag_status));

    if(PARAMBAG_STATUS_OK == parambag_status)
    {
        set_parameter.type                          =   STRING_TYPE;
        set_parameter.data_type                     =   PARAMBAG_PARAM_DATATYPE_STRING;
        set_parameter.data.string_data.string       =   NULL;
        set_parameter.data.string_data.string_len   =   sizeof(data_size);

        /* API to set the paremeters */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_parameter, NUM_OF_PARAMETER);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_7",
                         "PARAMBAG_API_SetParameter, parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_INVALID_PARAMS == parambag_status)
        {
            set_parameter.type                          =   AGGREGATE_TYPE;
            set_parameter.data_type                     =   PARAMBAG_PARAM_DATATYPE_AGGREGATE;
            set_parameter.data.aggr_data.data           =   NULL;
            set_parameter.data.aggr_data.data_len       =   sizeof(data_size);

            /* API to set the paremeters */
            parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_parameter, NUM_OF_PARAMETER);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_7",
                             "PARAMBAG_API_SetParameter, parambag_status:[%u]", parambag_status));

            status = ((PARAMBAG_STATUS_INVALID_PARAMS == parambag_status) ? OK : NOT_OK);
        }
        /* API to destroy the parambag */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_7",
                         "PARAMBAG_API_ParameterBagDestroy, parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK != parambag_status)
            status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PARAMBAG_TestCase_7",
                     "Returning the status:[%u]", status));
    return status;
}


/*******************************************************************************
*
*  Function Name   : PARAMBAG_TestCase_8
*
*  Description     : Test to check the invalid parameter for parambag set parameter
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives PARAMBAG_TestCase_8 id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS PARAMBAG_TestCase_8(ULONG testcase_id)
{
    STATUS                  status              =   NOT_OK;
    PARAMBAG_API_STATUS     parambag_status     =   PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER  set_parameter;
    PARAMBAG_PARAMETER_BAG  param_bag;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PARAMBAG_TestCase_8",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_8",
                     "PARAMBAG_API_Create, parambag_status:[%u]", parambag_status));

    if(PARAMBAG_STATUS_OK == parambag_status)
    {
        /* API to destroy the created parambag  */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_8",
                         "PARAMBAG_API_ParameterBagDestroy, parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK == parambag_status)
        {
            set_parameter.type              =   INTEGER_TYPE;
            set_parameter.data_type         =   PARAMBAG_PARAM_DATATYPE_INT;
            set_parameter.data.int_value    =   INTEGER_VALUE;

            /* API to set the paremeter with invalid parambag  */
            parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_parameter, NUM_OF_PARAMETER);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_8",
                             "PARAMBAG_API_SetParameter, parambag_status:[%u]", parambag_status));

            status = ((PARAMBAG_STATUS_INVALID_PARAMS == parambag_status) ? OK : NOT_OK);
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PARAMBAG_TestCase_8",
                     "Returning the status:[%u]", status));
    return status;
}


/*******************************************************************************
*
*  Function Name   : PARAMBAG_TestCase_9
*
*  Description     : Test to check the NULL handle in parambag get parameter
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives PARAMBAG_TestCase_9 id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS PARAMBAG_TestCase_9(ULONG testcase_id)
{
    STATUS                  status              =   NOT_OK;
    PARAMBAG_API_STATUS     parambag_status     =   PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER  set_parameter;
    PARAMBAG_PARAMETER_BAG  param_bag;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PARAMBAG_TestCase_9",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_9",
                     "PARAMBAG_API_Create, parambag_status:[%u]", parambag_status));

    if(PARAMBAG_STATUS_OK == parambag_status)
    {
        set_parameter.type              =   INTEGER_TYPE;
        set_parameter.data_type         =   PARAMBAG_PARAM_DATATYPE_INT;
        set_parameter.data.int_value    =   INTEGER_VALUE;

        /* API to set the paremeters */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_parameter, NUM_OF_PARAMETER);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_9",
                         "PARAMBAG_API_SetParameter, parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK == parambag_status)
        {
            /* check the NULL handle in parambag get parameter */
            parambag_status = PARAMBAG_API_GetParameter(param_bag, NULL, NUM_OF_PARAMETER);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_9",
                             "PARAMBAG_API_SetParameter, parambag_status:[%u]", parambag_status));

            status = ((PARAMBAG_STATUS_INVALID_PARAMS == parambag_status) ? OK : NOT_OK);

        }
        /* API to detroy the parambag */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_9",
                         "PARAMBAG_API_ParameterBagDestroy, parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK != parambag_status)
            status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PARAMBAG_TestCase_9",
                     "Returning the status:[%u]", status));
    return status;
}


/*******************************************************************************
*
*  Function Name   : PARAMBAG_TestCase_10
*
*  Description     : Test to check the invalid parameter for parambag get parameter
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives PARAMBAG_TestCase_10 id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS PARAMBAG_TestCase_10(ULONG testcase_id)
{
    STATUS                  status              =   NOT_OK;
    PARAMBAG_API_STATUS     parambag_status     =   PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER  set_parameter;
    PARAMBAG_BAG_PARAMETER  get_parameter;
    PARAMBAG_PARAMETER_BAG  param_bag;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PARAMBAG_TestCase_10",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_10",
                     "PARAMBAG_API_Create, parambag_status:[%u]", parambag_status));

    if(PARAMBAG_STATUS_OK == parambag_status)
    {
        set_parameter.type              =   INTEGER_TYPE;
        set_parameter.data_type         =   PARAMBAG_PARAM_DATATYPE_INT;
        set_parameter.data.int_value    =   INTEGER_VALUE;

        /* API to set the paremeters */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_parameter, NUM_OF_PARAMETER);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_10",
                         "PARAMBAG_API_SetParameter, parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK == parambag_status)
        {
            /* destroy the created parambag */
            parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_10",
                             "PARAMBAG_API_ParameterBagDestroy, parambag_status:[%u]", parambag_status));

            if(PARAMBAG_STATUS_OK == parambag_status)
            {
                get_parameter.type              =   INTEGER_TYPE;
                get_parameter.data.int_value    =   0;

                /* API to get the paremeters with invalid parambag */
                parambag_status = PARAMBAG_API_GetParameter(param_bag, &get_parameter, NUM_OF_PARAMETER);
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_10",
                                 "PARAMBAG_API_GetParameter, parambag_status:[%u]", parambag_status));

                status = ((PARAMBAG_STATUS_INVALID_PARAMS == parambag_status) ? OK : NOT_OK);
            }
        }
        else
        {
            parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_10",
                             "PARAMBAG_API_ParameterBagDestroy, parambag_status:[%u]", parambag_status));
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PARAMBAG_TestCase_10",
                     "Returning the status:[%u]", status));
    return status;
}


/*******************************************************************************
*
*  Function Name   : PARAMBAG_TestCase_11
*
*  Description     : Test to check the parameter count with valid parameter
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives PARAMBAG_TestCase_11 id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS PARAMBAG_TestCase_11(ULONG testcase_id)
{
    STATUS                  status              =   NOT_OK;
    PARAMBAG_API_STATUS     parambag_status     =   PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_UBYTE          num_of_params       =   0;
    PARAMBAG_UBYTE          max_num_of_params   =   10; /* number of parambag creation */
    PARAMBAG_UBYTE          count               =   0;
    PARAMBAG_BAG_PARAMETER  set_parameter;
    PARAMBAG_PARAMETER_BAG  param_bag;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PARAMBAG_TestCase_11",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_11",
                     "PARAMBAG_API_Create, parambag_status:[%u]", parambag_status));

    if(PARAMBAG_STATUS_OK == parambag_status)
    {

        for(count = 0; count < max_num_of_params; count++)
        {
            set_parameter.type              =   count + 1;
            set_parameter.data_type         =   PARAMBAG_PARAM_DATATYPE_INT;
            set_parameter.data.int_value    =   INTEGER_VALUE;

            /* API to set the parameter 10 times to the parambag */
            parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_parameter, NUM_OF_PARAMETER);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_11",
                             "PARAMBAG_API_SetParameter, count=[%u], parambag_status:[%u]", count, parambag_status));

            status = ((PARAMBAG_STATUS_OK == parambag_status) ? OK : NOT_OK);

            if(OK != status)
                break;
        }
        if(OK == status)
        {
            /* API to get the parameter count */
            parambag_status = PARAMBAG_API_GetParameterCount(param_bag, &num_of_params);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_11",
                             "PARAMBAG_API_GetParameterCount, num_of_params=[%u], parambag_status:[%u]", num_of_params, parambag_status));

            status = (((PARAMBAG_STATUS_OK == parambag_status) && (num_of_params == max_num_of_params)) ? OK : NOT_OK);
        }

        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_11",
                         "PARAMBAG_API_ParameterBagDestroy, parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK != parambag_status)
            status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PARAMBAG_TestCase_11",
                     "Returning the status:[%u]", status));
    return status;
}


/*******************************************************************************
*
*  Function Name   : PARAMBAG_TestCase_12
*
*  Description     : Test to check the NULL handle in parambag parameter count
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives PARAMBAG_TestCase_12 id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS PARAMBAG_TestCase_12(ULONG testcase_id)
{
    STATUS                  status              =   NOT_OK;
    PARAMBAG_API_STATUS     parambag_status     =   PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER  set_parameter;
    PARAMBAG_PARAMETER_BAG  param_bag;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PARAMBAG_TestCase_12",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_12",
                     "PARAMBAG_API_Create, parambag_status:[%u]", parambag_status));

    if(PARAMBAG_STATUS_OK == parambag_status)
    {
        set_parameter.type              =   INTEGER_TYPE;
        set_parameter.data_type         =   PARAMBAG_PARAM_DATATYPE_INT;
        set_parameter.data.int_value    =   INTEGER_VALUE;

        /* API to set the parameter */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_parameter, NUM_OF_PARAMETER);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_12",
                         "PARAMBAG_API_SetParameter, parambag_status:[%u]", parambag_status));


        if(PARAMBAG_STATUS_OK == parambag_status)
        {
            /* API to get the parameter count with passing NULL */
            parambag_status = PARAMBAG_API_GetParameterCount(param_bag, NULL);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_12",
                             "PARAMBAG_API_GetParameterCount, parambag_status:[%u]", parambag_status));

            status = ((PARAMBAG_STATUS_INVALID_PARAMS == parambag_status) ? OK : NOT_OK);
        }
        /* API to destroy the parambag */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_12",
                         "PARAMBAG_API_ParameterBagDestroy, parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK != parambag_status)
            status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PARAMBAG_TestCase_12",
                     "Returning the status:[%u]", status));
    return status;
}


/*******************************************************************************
*
*  Function Name   : PARAMBAG_TestCase_13
*
*  Description     : Test to check the invalid parameter for parambag count
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives PARAMBAG_TestCase_13 id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS PARAMBAG_TestCase_13(ULONG testcase_id)
{
    STATUS                  status              =   NOT_OK;
    PARAMBAG_API_STATUS     parambag_status     =   PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER  set_parameter;
    PARAMBAG_PARAMETER_BAG  param_bag;
    PARAMBAG_UBYTE          num_of_params       =   0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PARAMBAG_TestCase_13",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_13",
                     "PARAMBAG_API_Create, parambag_status:[%u]", parambag_status));

    if(PARAMBAG_STATUS_OK == parambag_status)
    {
        set_parameter.type              =   INTEGER_TYPE;
        set_parameter.data_type         =   PARAMBAG_PARAM_DATATYPE_INT;
        set_parameter.data.int_value    =   INTEGER_VALUE;

        /* API to set the parameter */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_parameter, NUM_OF_PARAMETER);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_13",
                         "PARAMBAG_API_SetParameter, parambag_status:[%u]", parambag_status));


        if(PARAMBAG_STATUS_OK == parambag_status)
        {
            /* API to destroy the created parambag */
            parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_13",
                             "PARAMBAG_API_ParameterBagDestroy, parambag_status:[%u]", parambag_status));

            if(PARAMBAG_STATUS_OK == parambag_status)
            {
                /* API to get the parameter count with invalid parambag */
                parambag_status = PARAMBAG_API_GetParameterCount(param_bag, &num_of_params);
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_13",
                                 "PARAMBAG_API_GetParameterCount, parambag_status:[%u]", parambag_status));

                status = ((PARAMBAG_STATUS_INVALID_PARAMS == parambag_status) ? OK : NOT_OK);
            }
        }
        else
        {
            parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_13",
                             "PARAMBAG_API_ParameterBagDestroy, parambag_status:[%u]", parambag_status));
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PARAMBAG_TestCase_13",
                     "Returning the status:[%u]", status));
    return status;
}


/*******************************************************************************
*
*  Function Name   : PARAMBAG_TestCase_14
*
*  Description     : Test to check the parambag copy with valid parameters.
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives PARAMBAG_TestCase_14 id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS PARAMBAG_TestCase_14(ULONG testcase_id)
{
    STATUS                  status              =   NOT_OK;
    PARAMBAG_API_STATUS     parambag_status     =   PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG  param_bag;
    PARAMBAG_PARAMETER_BAG  *dest_parambag;
    PARAMBAG_BAG_PARAMETER  set_parameter;
    PARAMBAG_BAG_PARAMETER  get_parameter;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PARAMBAG_TestCase_14",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_14",
                     "PARAMBAG_API_Create, parambag_status:[%u]", parambag_status));

    if(PARAMBAG_STATUS_OK == parambag_status)
    {
        set_parameter.type              =   INTEGER_TYPE;
        set_parameter.data_type         =   PARAMBAG_PARAM_DATATYPE_INT;
        set_parameter.data.int_value    =   INTEGER_VALUE;

        /* API to set the parameters in source parambag */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_parameter, NUM_OF_PARAMETER);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_14",
                         "PARAMBAG_API_SetParameter, parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK == parambag_status)
        {
            /* API to copy the parambag */
            parambag_status = PARAMBAG_API_CopyParamBag(&dest_parambag, param_bag);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_14",
                         "PARAMBAG_API_CopyParamBag, parambag_status:[%u]", parambag_status));

            if(PARAMBAG_STATUS_OK == parambag_status)
            {
                get_parameter.type              =   INTEGER_TYPE;
                get_parameter.data.int_value    =   0;

                /* API to get the paremeters from destination parambag */
                parambag_status = PARAMBAG_API_GetParameter(dest_parambag, &get_parameter, NUM_OF_PARAMETER);
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_14",
                                 "PARAMBAG_API_GetParameter, validity = %u, parambag_status:[%u]", get_parameter.validity, parambag_status));

                if((PARAMBAG_STATUS_OK == parambag_status) && (PARAMBAG_PARAMETER_VALID == get_parameter.validity))
                {
                    if((set_parameter.type == get_parameter.type)           &&
                       (set_parameter.data_type == get_parameter.data_type) &&
                       (set_parameter.data.int_value == get_parameter.data.int_value))
                    {
                        status = OK;
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_14",
                                         "!!!!! SetParameter & GetParameter matches successfully"));
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_14",
                                         "!!!!! SetParameter & GetParameter doesn't matches"));
                    }
                }
                /* API to destroy the destination parambag */
                parambag_status = PARAMBAG_API_ParameterBagDestroy(dest_parambag);
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_14",
                                 "PARAMBAG_API_ParameterBagDestroy[Destination Parambag], parambag_status:[%u]", parambag_status));

                if(PARAMBAG_STATUS_OK != parambag_status)
                    status = NOT_OK;
            }
        }
        /* API to destroy the source parambag */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_14",
                         "PARAMBAG_API_ParameterBagDestroy[Source Parambag], parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK != parambag_status)
            status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PARAMBAG_TestCase_14",
                     "Returning the status:[%u]", status));
    return status;
}


/*******************************************************************************
*
*  Function Name   : PARAMBAG_TestCase_15
*
*  Description     : Test to check the NULL handle in parambag copy.
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives PARAMBAG_TestCase_15 id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS PARAMBAG_TestCase_15(ULONG testcase_id)
{
    STATUS                  status              =   NOT_OK;
    PARAMBAG_API_STATUS     parambag_status     =   PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG  param_bag;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PARAMBAG_TestCase_15",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_15",
                     "PARAMBAG_API_Create, parambag_status:[%u]", parambag_status));

    if(PARAMBAG_STATUS_OK == parambag_status)
    {
        /* API to copy the parambag with NULL parameter */
        parambag_status = PARAMBAG_API_CopyParamBag(NULL, param_bag);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_15",
                     "PARAMBAG_API_CopyParamBag, parambag_status:[%u]", parambag_status));

        status = ((PARAMBAG_STATUS_INVALID_PARAMS == parambag_status) ? OK : NOT_OK);

        /* API to destroy the parambag */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_15",
                        "PARAMBAG_API_ParameterBagDestroy, parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK != parambag_status)
            status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PARAMBAG_TestCase_15",
                     "Returning the status:[%u]", status));
    return status;
}


/*******************************************************************************
*
*  Function Name   : PARAMBAG_TestCase_16
*
*  Description     : Test to check the parambag copy with invalid parameter
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives PARAMBAG_TestCase_16 id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS PARAMBAG_TestCase_16(ULONG testcase_id)
{
    STATUS                  status              =   NOT_OK;
    PARAMBAG_API_STATUS     parambag_status     =   PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG  param_bag;
    PARAMBAG_PARAMETER_BAG  *dest_parambag;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PARAMBAG_TestCase_16",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_16",
                     "PARAMBAG_API_Create, parambag_status:[%u]", parambag_status));

    if(PARAMBAG_STATUS_OK == parambag_status)
    {
        /* API to destroy the created parambag */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_16",
                        "PARAMBAG_API_ParameterBagDestroy, parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK == parambag_status)
        {
            /* copy the invalid parambag */
            parambag_status = PARAMBAG_API_CopyParamBag(&dest_parambag, param_bag);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_16",
                             "PARAMBAG_API_CopyParamBag, parambag_status:[%u]", parambag_status));

            status = ((PARAMBAG_STATUS_INVALID_PARAMS == parambag_status) ? OK : NOT_OK);

            if(PARAMBAG_STATUS_OK == parambag_status)
            {
                parambag_status = PARAMBAG_API_ParameterBagDestroy(dest_parambag);
            }
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PARAMBAG_TestCase_16",
                     "Returning the status:[%u]", status));
    return status;
}


/*******************************************************************************
*
*  Function Name   : PARAMBAG_TestCase_17
*
*  Description     : Test to check the parameters in destination parambag after
*                    destroy the source parambag
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives PARAMBAG_TestCase_17 id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS PARAMBAG_TestCase_17(ULONG testcase_id)
{
    STATUS                  status              =   NOT_OK;
    PARAMBAG_API_STATUS     parambag_status     =   PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG  param_bag;
    PARAMBAG_PARAMETER_BAG  *dest_parambag;
    PARAMBAG_BAG_PARAMETER  set_parameter;
    PARAMBAG_BAG_PARAMETER  get_parameter;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PARAMBAG_TestCase_17",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_17",
                     "PARAMBAG_API_Create, parambag_status:[%u]", parambag_status));

    if(PARAMBAG_STATUS_OK == parambag_status)
    {
        set_parameter.type              =   INTEGER_TYPE;
        set_parameter.data_type         =   PARAMBAG_PARAM_DATATYPE_INT;
        set_parameter.data.int_value    =   INTEGER_VALUE;

        parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_parameter, NUM_OF_PARAMETER);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_17",
                         "PARAMBAG_API_SetParameter, parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK == parambag_status)
        {
            /* API to copy the parambag with valid parameters */
            parambag_status = PARAMBAG_API_CopyParamBag(&dest_parambag, param_bag);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_17",
                         "PARAMBAG_API_CopyParamBag, parambag_status:[%u]", parambag_status));

            if(PARAMBAG_STATUS_OK == parambag_status)
            {
                /* API to destroy the source parambag */
                parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_17",
                                 "PARAMBAG_API_ParameterBagDestroy[Source Parambag], parambag_status:[%u]", parambag_status));

                if(PARAMBAG_STATUS_OK == parambag_status)
                {
                    get_parameter.type              =   INTEGER_TYPE;
                    get_parameter.data.int_value    =   0;

                    /* API to get the paremeters from destination parambag */
                    parambag_status = PARAMBAG_API_GetParameter(dest_parambag, &get_parameter, NUM_OF_PARAMETER);
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_17",
                                     "PARAMBAG_API_GetParameter, validity = %u, parambag_status:[%u]", get_parameter.validity, parambag_status));

                    if((PARAMBAG_STATUS_OK == parambag_status) && (PARAMBAG_PARAMETER_VALID == get_parameter.validity))
                    {
                        status = (((PARAMBAG_PARAM_DATATYPE_INT == get_parameter.data_type) && (INTEGER_VALUE == get_parameter.data.int_value)) ? OK : NOT_OK);
                    }
                }
                /* API to destroy the destination parambag */
                parambag_status = PARAMBAG_API_ParameterBagDestroy(dest_parambag);
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_17",
                                 "PARAMBAG_API_ParameterBagDestroy[Destination Parambag], parambag_status:[%u]", parambag_status));

                if(PARAMBAG_STATUS_OK != parambag_status)
                    status = NOT_OK;
            }
            else
            {
                parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_17",
                                 "PARAMBAG_API_ParameterBagDestroy[Source Parambag], parambag_status:[%u]", parambag_status));
            }
        }
        else
        {
            parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_17",
                             "PARAMBAG_API_ParameterBagDestroy[Source Parambag], parambag_status:[%u]", parambag_status));
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PARAMBAG_TestCase_17",
                     "Returning the status:[%u]", status));
    return status;
}


/*******************************************************************************
*
*  Function Name   : PARAMBAG_TestCase_18
*
*  Description     : Test to check the destination parambag with added parameter.
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives PARAMBAG_TestCase_18 id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS PARAMBAG_TestCase_18(ULONG testcase_id)
{
    STATUS                  status              =   NOT_OK;
    PARAMBAG_API_STATUS     parambag_status     =   PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER  set_parameter;
    PARAMBAG_BAG_PARAMETER  get_parameter;
    PARAMBAG_PARAMETER_BAG  param_bag;
    PARAMBAG_PARAMETER_BAG  *dest_parambag;
    PARAMBAG_UBYTE          string_data[]       =   "PARAMETER_BAG_TESTING";

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PARAMBAG_TestCase_18",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_18",
                     "PARAMBAG_API_Create, parambag_status:[%u]", parambag_status));

    if(PARAMBAG_STATUS_OK == parambag_status)
    {
        set_parameter.type                          =   STRING_TYPE;
        set_parameter.data_type                     =   PARAMBAG_PARAM_DATATYPE_STRING;
        set_parameter.data.string_data.string       =   string_data;
        set_parameter.data.string_data.string_len   =   sizeof(string_data);

        /* API to set the paremeters */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_parameter, NUM_OF_PARAMETER);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_18",
                         "PARAMBAG_API_SetParameter, parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK == parambag_status)
        {
            /* copy the parambag */
            parambag_status = PARAMBAG_API_CopyParamBag(&dest_parambag, param_bag);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_18",
                             "PARAMBAG_API_CopyParamBag, parambag_status:[%u]", parambag_status));

            if(PARAMBAG_STATUS_OK == parambag_status)
            {
                set_parameter.type              =   INTEGER_TYPE;
                set_parameter.data_type         =   PARAMBAG_PARAM_DATATYPE_INT;
                set_parameter.data.int_value    =   INTEGER_VALUE;

                /* Set the parameters in destination parambag */
                parambag_status = PARAMBAG_API_SetParameter(dest_parambag, &set_parameter, NUM_OF_PARAMETER);
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_18",
                                 "PARAMBAG_API_SetParameter, parambag_status:[%u]", parambag_status));

                if(PARAMBAG_STATUS_OK == parambag_status)
                {
                    get_parameter.type                      =   STRING_TYPE;
                    get_parameter.data_type                 =   PARAMBAG_PARAM_DATATYPE_STRING;
                    get_parameter.data.string_data.string = PARAMBAG_PORT_malloc(sizeof(string_data));

                    if(NULL != (get_parameter.data.string_data.string))
                    {
                        /* API to get the parameters */
                        parambag_status = PARAMBAG_API_GetParameter(dest_parambag, &get_parameter, NUM_OF_PARAMETER);
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_18",
                                         "PARAMBAG_API_GetParameter, validity = %u, parambag_status:[%u]", get_parameter.validity, parambag_status));

                        if((PARAMBAG_STATUS_OK == parambag_status) && (PARAMBAG_PARAMETER_VALID == get_parameter.validity))
                        {
                            if(!strcmp(string_data, get_parameter.data.string_data.string))
                            {
                                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_18",
                                                 "!!!!! [String data] %s ====== %s, SetParameter & GetParameter matches successfully",
                                                 string_data, get_parameter.data.string_data.string));

                                get_parameter.type          =   INTEGER_TYPE;
                                get_parameter.data_type     =   PARAMBAG_PARAM_DATATYPE_INT;
                                /* API to get the parameters */
                                parambag_status = PARAMBAG_API_GetParameter(dest_parambag, &get_parameter, NUM_OF_PARAMETER);
                                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_18",
                                                 "PARAMBAG_API_GetParameter, validity = %u, parambag_status:[%u]", get_parameter.validity, parambag_status));

                                if((PARAMBAG_STATUS_OK == parambag_status) && (PARAMBAG_PARAMETER_VALID == get_parameter.validity))
                                {
                                    if(set_parameter.data.int_value == get_parameter.data.int_value)
                                    {
                                        status = OK;
                                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_18",
                                                     "!!!!! [Integer data]SetParameter & GetParameter matches successfully"));
                                    }
                                    else
                                    {
                                        status = NOT_OK;
                                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_18",
                                                         "!!!!! SetParameter & GetParameter doesn't matches"));
                                    }
                                }
                            }
                            else
                            {
                                status = NOT_OK;
                                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_18",
                                                 "!!!!! SetParameter & GetParameter doesn't matches"));
                            }
                        }
                        //PARAMBAG_PORT_free(get_parameter.data.string_data.string);
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_18",
                                         "!!!!! Memory Allocation Failed"));
                    }
                }
                /* destroy the destination parambag */
                parambag_status = PARAMBAG_API_ParameterBagDestroy(dest_parambag);
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_18",
                                 "PARAMBAG_API_ParameterBagDestroy[Destination parambag], parambag_status:[%u]", parambag_status));
                if(PARAMBAG_STATUS_OK != parambag_status)
                    status = NOT_OK;
            }
        }
        /* destroy the source parambag */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_18",
                         "PARAMBAG_API_ParameterBagDestroy[Source parambag], parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK != parambag_status)
            status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PARAMBAG_TestCase_18",
                     "Returning the status:[%u]", status));
    return status;
}



/*******************************************************************************
*
*  Function Name   : PARAMBAG_TestCase_19
*
*  Description     : Test to check the NULL handle in parmbag destroy
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives PARAMBAG_TestCase_19 id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS PARAMBAG_TestCase_19(ULONG testcase_id)
{
    STATUS                  status              =   NOT_OK;
    PARAMBAG_API_STATUS     parambag_status     =   PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG  param_bag;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PARAMBAG_TestCase_19",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_19",
                     "PARAMBAG_API_Create, parambag_status:[%u]", parambag_status));

    if(PARAMBAG_STATUS_OK == parambag_status)
    {
        /* Destroy the parameter bag with parameter as NULL */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(NULL);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_19",
                         "PARAMBAG_API_ParameterBagDestroy[NULL], parambag_status:[%u]", parambag_status));

        status = ((PARAMBAG_STATUS_INVALID_PARAMS == parambag_status) ? OK : NOT_OK);

        /* Destroy the created parambag with valid parameter */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_19",
                         "PARAMBAG_API_ParameterBagDestroy, parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK != parambag_status)
            status = NOT_OK;
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PARAMBAG_TestCase_19",
                     "Returning the status:[%u]", status));
    return status;
}


/*******************************************************************************
*
*  Function Name   : PARAMBAG_TestCase_20
*
*  Description     : Test to check Destroy the non-existant ParameterBag
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives PARAMBAG_TestCase_20 id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS PARAMBAG_TestCase_20(ULONG testcase_id)
{
    STATUS                  status              =   NOT_OK;
    PARAMBAG_API_STATUS     parambag_status     =   PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG  param_bag;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PARAMBAG_TestCase_20",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_20",
                     "PARAMBAG_API_Create, parambag_status:[%u]", parambag_status));

    if(PARAMBAG_STATUS_OK == parambag_status)
    {
        /* Destroy the parameter bag */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_20",
                         "PARAMBAG_API_ParameterBagDestroy, parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK == parambag_status)
        {
            /* destroy the non-existant parambag */
            parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_20",
                             "PARAMBAG_API_ParameterBagDestroy, parambag_status:[%u]", parambag_status));

            status = ((PARAMBAG_STATUS_INVALID_PARAMS == parambag_status) ? OK : NOT_OK);
        }
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PARAMBAG_TestCase_20",
                     "Returning the status:[%u]", status));
    return status;
}


/*******************************************************************************
*
*  Function Name   : PARAMBAG_TestCase_21
*
*  Description     : Test to check the set parameter with invalid datatype
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives PARAMBAG_TestCase_21 id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS PARAMBAG_TestCase_21(ULONG testcase_id)
{
    STATUS                  status              =   NOT_OK;
    PARAMBAG_API_STATUS     parambag_status     =   PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_UBYTE          invalid_datatype    =   50; /* Some invalid data type */
    PARAMBAG_BAG_PARAMETER  set_parameter;
    PARAMBAG_PARAMETER_BAG  param_bag;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PARAMBAG_TestCase_21",
                     "Entry, testcase_id:[%u]", testcase_id));

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_21",
                     "PARAMBAG_API_Create, parambag_status:[%u]", parambag_status));

    if(PARAMBAG_STATUS_OK == parambag_status)
    {
        set_parameter.type              =   INTEGER_TYPE;
        set_parameter.data_type         =   invalid_datatype;
        set_parameter.data.int_value    =   INTEGER_VALUE;

        /* API to set the paremeters */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_parameter, NUM_OF_PARAMETER);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_21",
                         "PARAMBAG_API_SetParameter, parambag_status:[%u]", parambag_status));

        status = ((PARAMBAG_STATUS_INVALID_PARAMS == parambag_status) ? OK : NOT_OK);

        /* API to destroy the parambag */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_21",
                         "PARAMBAG_API_ParameterBagDestroy, parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK != parambag_status)
            status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PARAMBAG_TestCase_21",
                     "Returning the status:[%u]", status));
    return status;
}


/*******************************************************************************
*
*  Function Name   : PARAMBAG_TestCase_22
*
*  Description     : Test to create the parameter bag more than 32 times.
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives PARAMBAG_TestCase_22 id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS PARAMBAG_TestCase_22(ULONG testcase_id)
{
    STATUS                  status              =   NOT_OK;
    PARAMBAG_API_STATUS     parambag_status     =   PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG  param_bag[MAX_PARAMBAG_CREATE_COUNT];
    PARAMBAG_UBYTE          count, delete_count = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PARAMBAG_TestCase_22",
                     "Entry, testcase_id:[%u]", testcase_id));

    for (count = 0; count <= MAX_PARAMBAG_CREATE_COUNT;count++)
    {
        /* Create a parameter bag 33 times with valid parameter */
        parambag_status = PARAMBAG_API_Create(&param_bag[count]);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_22",
                         "PARAMBAG_API_Create, count=[%u], parambag_status:[%u]", count, parambag_status));

        if(PARAMBAG_STATUS_OK == parambag_status)
        delete_count = count;

        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            if(count >= PARAMBAG_MAX_PARAM_BAGS)
        {
            status = ((PARAMBAG_STATUS_OUT_OF_RESOURCE == parambag_status) ? OK : NOT_OK);
            }
            break;
        }
    }

    for (count = 0; count <= delete_count; count++)
    {
        /* Destroy the created parameter bag */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag[count]);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_22",
                         "PARAMBAG_API_ParameterBagDestroy, count=[%u], parambag_status:[%u]", count, parambag_status));

        if(PARAMBAG_STATUS_OK != parambag_status)
            status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PARAMBAG_TestCase_22",
                     "Returning the status:[%u]", status));
    return status;
}


/*******************************************************************************
*
*  Function Name   : PARAMBAG_TestCase_23
*
*  Description     : Test to check parameter bag with all datatypes.
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives PARAMBAG_TestCase_23 id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS PARAMBAG_TestCase_23(ULONG testcase_id)
{
    STATUS                  status              =   NOT_OK;
    PARAMBAG_API_STATUS     parambag_status     =   PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG  param_bag;
    PARAMBAG_BAG_PARAMETER  set_parameter;
    PARAMBAG_BAG_PARAMETER  get_parameter;
    PARAMBAG_UBYTE          array_data          =   5;
    PARAMBAG_UBYTE          count               =   0;
    PARAMBAG_UBYTE          data_count          =   0;
    PARAMBAG_UBYTE          *set_aggr_data      =   NULL;
    PARAMBAG_UBYTE          *get_aggr_data      =   NULL;
    PARAMBAG_UBYTE          strng_data[]        =   "PARAMBAG_DROID_TESTCASE";

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_23",
                     "PARAMBAG_API_Create, parambag_status:[%u]", parambag_status));

    if(PARAMBAG_STATUS_OK == parambag_status)
    {
        for(count = PARAMBAG_PARAM_DATATYPE_INT; count <= PARAMBAG_PARAM_DATATYPE_AGGREGATE; count++)
        {
            switch(count)
            {
                case PARAMBAG_PARAM_DATATYPE_INT: 
					set_parameter.type                        = INTEGER_TYPE;
					set_parameter.data_type                   = PARAMBAG_PARAM_DATATYPE_INT;
					set_parameter.data.int_value              = INTEGER_VALUE;
					break;

                case PARAMBAG_PARAM_DATATYPE_STRING:
					set_parameter.type                        = STRING_TYPE;
					set_parameter.data_type                   = PARAMBAG_PARAM_DATATYPE_STRING;
					set_parameter.data.string_data.string     = strng_data;
					set_parameter.data.string_data.string_len = strlen(strng_data);
					break;

                case PARAMBAG_PARAM_DATATYPE_AGGREGATE: 
					set_parameter.type                        = AGGREGATE_TYPE;
					set_parameter.data_type                   = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
					set_aggr_data                             = PARAMBAG_PORT_malloc(array_data);
					set_aggr_data[0]                          = 'M';
					set_aggr_data[1]                          = '5';
					set_aggr_data[2]                          = '$';
					set_aggr_data[3]                          = '%';
					set_aggr_data[4]                          = '/';
					set_parameter.data.aggr_data.data         = set_aggr_data;
					set_parameter.data.aggr_data.data_len     = array_data;
					break;
            }

            /* API to set the paremeters */
            parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_parameter, NUM_OF_PARAMETER);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_23",
                             "PARAMBAG_API_SetParameter, parambag_status:[%u]", parambag_status));
            if(PARAMBAG_STATUS_OK != parambag_status)
                break;
        }

        if(PARAMBAG_STATUS_OK == parambag_status)
        {
            for(count = PARAMBAG_PARAM_DATATYPE_INT; count <= PARAMBAG_PARAM_DATATYPE_AGGREGATE; count++)
            {
                switch(count)
                {
                    case PARAMBAG_PARAM_DATATYPE_INT:
                            get_parameter.type  =   INTEGER_TYPE;
                            parambag_status = PARAMBAG_API_GetParameter(param_bag, &get_parameter, NUM_OF_PARAMETER);
                            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_23",
                                             "Get parameter[integer_data] - validity=[%u], parambag_status=[%u]", get_parameter.validity, parambag_status));
                            if((PARAMBAG_STATUS_OK == parambag_status)              &&
                               (PARAMBAG_PARAMETER_VALID == get_parameter.validity) &&
                               (INTEGER_VALUE == get_parameter.data.int_value))
                            {
                                status = OK;
                                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_23",
                                                 "!!!!! [Integer data]SetParameter & GetParameter matches successfully"));
                            }
                            else
                            {
                                status = NOT_OK;
                                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_23",
                                                 "!!!!! [Integer data]SetParameter & GetParameter doesn't matches"));
                            }
                            break;

                    case PARAMBAG_PARAM_DATATYPE_STRING:
                            get_parameter.type  =   STRING_TYPE;
                            get_parameter.data.string_data.string = PARAMBAG_PORT_malloc(sizeof(strng_data));
                            parambag_status = PARAMBAG_API_GetParameter(param_bag, &get_parameter, NUM_OF_PARAMETER);
                            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_23",
                                             "Get parameter[string_data] - validity=[%u], parambag_status=[%u]", get_parameter.validity, parambag_status));

                            if((PARAMBAG_STATUS_OK == parambag_status)              &&
                               (PARAMBAG_PARAMETER_VALID == get_parameter.validity) &&
                               (!strcmp(strng_data, get_parameter.data.string_data.string)))
                            {
                                status = OK;
                                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_23",
                                                 "!!!!![String data]SetParameter & GetParameter matches successfully"));
                            }
                            else
                            {
                                status = NOT_OK;
                                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_23",
                                                 "!!!!![String data]SetParameter & GetParameter doesn't matches"));
                            }
                            PARAMBAG_PORT_free(get_parameter.data.string_data.string);
                            break;

                    case PARAMBAG_PARAM_DATATYPE_AGGREGATE:
                            get_parameter.type  =   AGGREGATE_TYPE;
							get_parameter.data.aggr_data.data = PARAMBAG_PORT_malloc(array_data);
							if(NULL != get_parameter.data.aggr_data.data)
							{
								parambag_status = PARAMBAG_API_GetParameter(param_bag, &get_parameter, NUM_OF_PARAMETER);
								DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_23",
								                 "Get parameter[aggr_data] - validity=[%u], parambag_status=[%u]", get_parameter.validity, parambag_status));
								if((PARAMBAG_STATUS_OK == parambag_status) && (PARAMBAG_PARAMETER_VALID == get_parameter.validity))
								{
							        get_aggr_data = get_parameter.data.aggr_data.data;
							        for(data_count = 0; data_count < array_data; data_count++)
							        {
							            if(set_aggr_data[data_count] == get_aggr_data[data_count])
										{
											DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_23",
							                     "<<<<< set_aggr_data[%u] : get_aggr_data[%u] ==> %c:%c >>>>>",
							                     data_count, data_count, 
							                     set_aggr_data[data_count],
							                     get_aggr_data[data_count]));
										    status = OK;
										}
										else
										{
										    status = NOT_OK;
										    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_23",
										                     "!!!!! [Aggr data]SetParameter & GetParameter doesn't matches"));
										    break;
							            }
							        }

								    if(OK == status)
								    {
								        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_23",
								                         "!!!!![Aggr data]SetParameter & GetParameter matches successfully"));
								    }
								}
								PARAMBAG_PORT_free(get_parameter.data.aggr_data.data);
							}
                            break;
				}
				if(OK != status)
				    break;
            }
        }

		if(NULL != set_aggr_data)
		{
        	PARAMBAG_PORT_free(set_aggr_data);
		}
		
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_23",
                         "PARAMBAG_API_ParameterBagDestroy, parambag_status:[%u]", parambag_status));

        if(PARAMBAG_STATUS_OK != parambag_status)
            status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PARAMBAG_TestCase_23",
                     "Returning the status:[%u]", status));
    return status;
}


/*******************************************************************************
*
*  Function Name   : PARAMBAG_TestCase_24
*
*  Description     : Test to create the destination parambag more than 32 times
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives PARAMBAG_TestCase_22 id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS PARAMBAG_TestCase_24(ULONG testcase_id)
{
    STATUS                  status                  =   NOT_OK;
    PARAMBAG_API_STATUS     parambag_status         =   PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_API_STATUS     parambag_destroy_status =   PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG  param_bag;
    PARAMBAG_PARAMETER_BAG  dest_parambag[MAX_PARAMBAG_CREATE_COUNT];
    PARAMBAG_UBYTE          count, delete_count     =   0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PARAMBAG_TestCase_24",
                     "Entry, testcase_id:[%u]", testcase_id));

    for (count = 0; count <= MAX_PARAMBAG_CREATE_COUNT;count++)
    {
        /* Create a parameter bag with valid parameter */
        parambag_status = PARAMBAG_API_Create(&param_bag);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_24",
                         "PARAMBAG_API_Create, count=[%u], parambag_status:[%u]", count, parambag_status));

        if(PARAMBAG_STATUS_OK == parambag_status)
        {
            parambag_status = PARAMBAG_API_CopyParamBag(&dest_parambag[count], param_bag);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_24",
                             "PARAMBAG_API_ParameterBagCopyParamBag, count=[%u], parambag_status:[%u]", count, parambag_status));

            if(PARAMBAG_STATUS_OK == parambag_status)
            {
                delete_count = count;
            }

            /* Destroy the created source parameter bag */
            parambag_destroy_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_24",
                             "PARAMBAG_API_ParameterBagDestroy, count=[%u], parambag_status:[%u] \n", count, parambag_destroy_status));

            status = ((((count + 1) >= PARAMBAG_MAX_PARAM_BAGS) && (PARAMBAG_STATUS_OUT_OF_RESOURCE == parambag_status)) ? OK : NOT_OK);

            if((PARAMBAG_STATUS_OK != parambag_destroy_status) || (PARAMBAG_STATUS_OK != parambag_status))
            {
                break;
            }
        }
    }

    for (count = 0; count <= delete_count; count++)
    {
        /* Destroy the copied destination parameter bag */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(dest_parambag[count]);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PARAMBAG_TestCase_24",
                         "PARAMBAG_API_ParameterBagDestroy, count=[%u], parambag_status:[%u]", count, parambag_status));

        if(PARAMBAG_STATUS_OK != parambag_status)
            status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PARAMBAG_TestCase_24",
                     "Returning the status:[%u]", status));
    return status;
}

