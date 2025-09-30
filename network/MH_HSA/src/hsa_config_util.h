/*****************************************************************************
*  Copyright (c) 2015  : Cisco
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems Inc. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*
******************************************************************************/


#ifndef _INCLUDE_HSA_CONFIG_UTIL_DEFINED_
#define _INCLUDE_HSA_CONFIG_UTIL_DEFINED_

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

#define HSA_MAX_FILE_PATH_SEPARATOR_LEN                                    (2)
#define HSA_MAX_HTTP_STREAMING_REG_URI_LEN                                 (64)

typedef enum _HSA_CONFIG_PARAM_
{
    HSA_CONFIG_PARAM_UNDEF,

    /* Integer Params */
    HSA_CONFIG_PARAM_INT_MAX_STREAMINGS,
    HSA_CONFIG_PARAM_INT_MEMORY_PARTITION_SIZE_IN_KB,
    HSA_CONFIG_PARAM_INT_THREAD_PRIORITY,
    HSA_CONFIG_PARAM_INT_THREAD_STACK_SIZE,

    /* String params */
    HSA_CONFIG_PARAM_STR_STREAMING_FOLDER_PATH,
    HSA_CONFIG_PARAM_STR_MEMORY_PARTITION_NAME,
    HSA_CONFIG_PARAM_STR_STREAMING_HTTP_REG_URI,
    
    HSA_CONFIG_PARAM_LASTVAL
}HSA_CONFIG_PARAM;


/*******************************************************************************
*
*  Function Name : HSA_CONFIG_UTIL_Init
*  Description   : 
*  Parameters    : 
*  Changes       : None
*  Returns       : HSA_INT_STATUS
*
******************************************************************************/
HSA_INT_STATUS HSA_CONFIG_UTIL_Init(void);


/*******************************************************************************
*
*  Function Name : HSA_CONFIG_UTIL_Term
*  Description   : 
*  Parameters    : 
*  Changes       : None
*  Returns       : HSA_INT_STATUS
*
******************************************************************************/
HSA_INT_STATUS HSA_CONFIG_UTIL_Term(void);


/*******************************************************************************
 *
 *  Function Name : HSA_CONFIG_UTIL_GetIntParam
 *  Description   : Gets the requested interger parameter 
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_CONFIG_UTIL_GetIntParam (_in_ HSA_CONFIG_PARAM param, 
                                              _in_ uint32_t *p_val);


/*******************************************************************************
 *
 *  Function Name : HSA_CONFIG_UTIL_GetStrParam
 *  Description   : Gets the requested string parameter 
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_CONFIG_UTIL_GetStrParam (_in_ HSA_CONFIG_PARAM param, 
                                              _in_out_ HSA_STRING_PARAM *p_string_param);


#ifdef __cplusplus
}
#endif

#endif /* _INCLUDE_HSA_CONFIG_UTIL_DEFINED_ */

