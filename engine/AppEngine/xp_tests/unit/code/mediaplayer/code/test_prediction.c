/************************************************************
*  Copyright (c) 1995  : 
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
******************************************************************************
*
*  Project Name          :  PIP & Future enhancement 
*  Task/Module Name      :  Prediction handling
*  File Name             :  Prediction.c
*  Author                :  Vinayaka D J, Tommy Joseph,Gaurav sharma
*  Originated            :  01/14/2016 
*
*  Description           :  File which have all the information related to Default Context
*
*****************************************************/
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

/* XTV includes */
#include "xtv1_037.h"

/* Core includes */
#include "type.h"
#include "apitype.h"
#include "apicontext.h"
#include "locator.h"
#include "device.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apicagen.h"
#include "apixdbg.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apierror.h"

/* Nvram */
#include "memcfg.h"

/* added for x86 */
#include "nvcfg_project.h"

#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

#include "lpsapi_common.h"
/* Engine Related includes */
#include "appevent.h"
#include "appbase.h"
#include "istorage.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "xtvcontrol.h"
#include "dvbsim.h"
#include "stream.h"
#include "streamstate.h"
#include "xtvreviewbuffer.h"
#include "parental.h"
#include "videoguard.h"
#include "prediction.h"
#include "context.h"
#include "applog.h"

/* Novaprova framework headers */
#include "np.h"
#include "np_mock_framework.h"

#include "../../../../mock/mediaplayer/code/test_prediction.h"

/*#define MAX_PREDICTION_CONTEXTS_ALLOWED 1*/
#define IN_PROGRESS 2


typedef struct
_PREDICTION_CONTEXT_INFO
{
    TRANSITION_STATE  state;
    LOCATOR srcLocator;
    CONTEXT_ID contextID;
    USHORT available ;
} PREDICTION_CONTEXT_INFO;

union
{
    SERVICE_REF     srv_ref;
    DVB_EVENT_REF   evt_ref;
    ULONG           xtv_prog_id;
    IP_EVENT_LOC    ip_evt_loc;
} loc;

extern XSTATUS ENGAPIPredictionShutdown();
extern XSTATUS setPredictionContext(USHORT index,USHORT,USHORT,USHORT);
extern XSTATUS getPredictionContext(USHORT index);
extern XSTATUS resetPredictionContext(USHORT index);

/* .... REMOVED REST OF THE CODE .... */
static int set_up(void)
{
   int status = -1;
    /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        /* Assiciate runtime mocks */
        status = 0;
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
        status = -2;
    }
    return (status);
}

static int tear_down(void)
{
    int status = -1;

    /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        /* Unmock the function runtime */
        status = 0;
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
        status = -2;
    }
    return (status);
}


/* Test Func - ENGAPIPredictionTune
   Test scenario - To check for Prediction Tune for Zero list size
*/
static void test_ENGAPIPredictionTuneforZeroListsize(void)
{
    unsigned short      result;
    LOCATOR             srcLocatorList; /* need to send valid */
    USHORT              listSize = 0;
 
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        /* Associate runtime mocks */
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }
    result = ENGAPIPredictionTune(&srcLocatorList,listSize);
    NP_ASSERT_EQUAL(result, XSTATUS_ERROR);
}

/* Test Func - ENGAPIPredictionTune
   Test scenario - To check for Prediction Tune for positive case
*/
static void test_ENGAPIPredictionTunePositive(void)
{
    XSTATUS             result;
    LOCATOR             srcLocatorList;
    USHORT              listSize = 1;
    UBYTE               initVariable = '0';
    USHORT              i;
    srcLocatorList.loc_type = 0;
    srcLocatorList.loc.xtv_prog_id = 1;
    srcLocatorList.extra_info.cache_info.cache_type = 1;
    srcLocatorList.extra_info.cache_info.cache_index = 1;
    srcLocatorList.origin_type = ORIGIN_TYPE_LOCAL ;
    for(i = 0; i < (EPGE_MAX_LOCATOR_URI_LENGTH +3) ; i++ )
    {
        srcLocatorList.content_identifier[i] = initVariable;
    }

    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        /* Associate runtime mocks */
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }
    result = ENGAPIPredictionTune(&srcLocatorList,listSize);

    NP_ASSERT_EQUAL(result, XSTATUS_OK);    
}

static void test_ENGAPIPredictionTuneHighListSizePositive(void)
{
    XSTATUS             result;
    LOCATOR             srcLocatorList[10];
    USHORT              listSize = 10 ;
    UBYTE               initVariable = '0';
    USHORT              j;
    USHORT              i;
        
    for(j = 0 ;j < 10; j ++)
    {
        srcLocatorList[j].loc_type = 0;
        srcLocatorList[j].loc.xtv_prog_id = 1;
        srcLocatorList[j].extra_info.cache_info.cache_type = 1;
        srcLocatorList[j].extra_info.cache_info.cache_index = 1;
        srcLocatorList[j].origin_type = ORIGIN_TYPE_LOCAL ;
        
        for(i = 0; i < (EPGE_MAX_LOCATOR_URI_LENGTH +3) ; i++ )
        {
            srcLocatorList[j].content_identifier[i] = initVariable;
        }   
    }  

    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        /* Associate runtime mocks */
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }

    result = ENGAPIPredictionTune(&srcLocatorList,listSize);
    
    NP_ASSERT_EQUAL(result, XSTATUS_OK);    
}

/* Test Func - ENGAPIPredictionTune
   Test scenario - To check with one context available
*/
static void test_ENGAPIPredictionTuneforNullCheck(void)
{             
    XSTATUS             result;
    LOCATOR             *srcLocatorList;
    USHORT              listSize;
    srcLocatorList = NULL;

    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        /* Associate runtime mocks */
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }
    
    result = ENGAPIPredictionTune(srcLocatorList,listSize);
    NP_ASSERT_NOT_EQUAL(result,XSTATUS_OK);        
}


/* Test Func - ENGAPIPredictionShutdown
   Test scenario - To check with contextinit
*/
static void test_ENGAPIPredictionGetMaxPredictions(void)
{
    NPF_STATUS      npf_status = NPF_STATUS_NOT_OK;
    UBYTE           type = 0;
    XSTATUS         result;
    
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        /* Assiciate runtime mocks */
        np_mock_by_name("ENGAPIStreamStateStopDecoderEx", &NPM_ENGAPIStreamStateStopDecoderEx);
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }
    result =  ENGAPIPredictionGetMaxPredictions(type);    
    NP_ASSERT_EQUAL(result, MAX_PREDICTION_CONTEXTS_ALLOWED);

    /* Unmock the function runtime */
    np_unmock_by_name("ENGAPIStreamStateStopDecoderEx");
}

/* Test Func - ENGAPIPredictionShutdown
   Test scenario - To check with contextinit
*/
static void test_ENGAPIPredictionShutdownWithContextInit(void)
{
    NPF_STATUS      npf_status = NPF_STATUS_NOT_OK;
    unsigned short  data = 0;
    unsigned short  result;
    CONTEXT_ID      context_id_list[1];
    int             number_of_contexts = 1;
    
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        /* Assiciate runtime mocks */
        np_mock_by_name("ENGAPIStreamStateStopDecoderEx", &NPM_ENGAPIStreamStateStopDecoderEx);
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }

    npf_status = NPF_API_returnAlways(
            "ENGAPIStreamStateStopDecoderEx",
            &data,
            sizeof(unsigned short));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    result =  PREDICTION_InitContexts(context_id_list, number_of_contexts);
    NP_ASSERT_EQUAL(result, XSTATUS_OK);
    result  =  ENGAPIPredictionShutdown();

    NP_ASSERT_EQUAL(result, XSTATUS_OK);

    /* Unmock the function runtime */
    np_unmock_by_name("ENGAPIStreamStateStopDecoderEx");
}

/* Test Func - ENGAPIPredictionShutdown
   Test scenario - To check with contextinit
*/
static void test_ENGAPIPredictionShutdownWithAllContextAvailable(void)
{
    NPF_STATUS      npf_status = NPF_STATUS_NOT_OK;
    unsigned short  data = 0;
    unsigned short  result;
    CONTEXT_ID      context_id_list[1];
    int             number_of_contexts = 1;
    int i = 0;
    
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        /* Assiciate runtime mocks */
        np_mock_by_name("ENGAPIStreamStateStopDecoderEx", &NPM_ENGAPIStreamStateStopDecoderEx);
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }

    npf_status = NPF_API_returnAlways(
            "ENGAPIStreamStateStopDecoderEx",
            &data,
            sizeof(unsigned short));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
    

    result =  PREDICTION_InitContexts(context_id_list, number_of_contexts);
    NP_ASSERT_EQUAL(result, XSTATUS_OK);   
    
    for(i = 0 ; i < MAX_PREDICTION_CONTEXTS_ALLOWED; i++)
    {
        SetPredictionContextAvailibity(i, TRUE);
    }    
    
    result  =  ENGAPIPredictionShutdown();
    NP_ASSERT_EQUAL(result, XSTATUS_OK);

    /* Unmock the function runtime */
    np_unmock_by_name("ENGAPIStreamStateStopDecoderEx");
}



/* Test Func - ENGAPIPredictionShutdown
   Test scenario - To check for shutdown without initializing the context
*/
static void test_ENGAPIPrediction_ShutdownWithOutContextInit(void)
{
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    unsigned short      data = 0;
    unsigned short      result;

    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        /* Assiciate runtime mocks */
        np_mock_by_name("ENGAPIStreamStateStopDecoderEx", &NPM_ENGAPIStreamStateStopDecoderEx);        
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }

    npf_status = NPF_API_returnAlways(
            "ENGAPIStreamStateStopDecoderEx",
            &data,
            sizeof(unsigned short));

    result  =  ENGAPIPredictionShutdown();
    NP_ASSERT_EQUAL(result, XSTATUS_OK);

    /* Unmock the function runtime */
    np_unmock_by_name("ENGAPIStreamStateStopDecoderEx");
}


/* Test Func - ENGAPIPredictionShutdown
   Test scenario - To check for shutdown with multiple times
*/
static void test_ENGAPIPrediction_ShutdownWithMultipleShutdown(void)
{
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    unsigned short      data = 0;
    unsigned short      result;
    int                 i = 0;
    CONTEXT_ID          context_id_list[1];
    int                 number_of_contexts = 1;
    int                 context_index = 0;

    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        /* Assiciate runtime mocks */
        np_mock_by_name("ENGAPIStreamStateStopDecoderEx", &NPM_ENGAPIStreamStateStopDecoderEx);        
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }
    npf_status = NPF_API_returnAlways(
            "ENGAPIStreamStateStopDecoderEx",
            &data,
            sizeof(unsigned short));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
    
    result =  PREDICTION_InitContexts(context_id_list, number_of_contexts);
    NP_ASSERT_EQUAL(result,XSTATUS_OK);                
    SetPredictionContextAvailibity(context_index,TRUE);

    for( i = 0; i < 5; i++ )
    {       
        result  =  ENGAPIPredictionShutdown();
        NP_ASSERT_EQUAL(result, XSTATUS_OK);
    }

    /* Unmock the function runtime */
    np_unmock_by_name("ENGAPIStreamStateStopDecoderEx");
}


/* Test Func - ENGAPIPredictionShutdown
   Test scenario -  To check with Stop Decoder Failure Negative test cases
*/
static void test_ENGAPIPrediction_ShutdownWithStopDecodeFailure(void)
{
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    unsigned short      data = XSTATUS_ERROR; /*Failure condition*/
    unsigned short      result;
    CONTEXT_ID          context_id_list[1];
    int                 number_of_contexts = 1;
    int                 context_index=0;
        
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
       /* Assiciate runtime mocks */
        np_mock_by_name("ENGAPIStreamStateStopDecoderEx", &NPM_ENGAPIStreamStateStopDecoderEx);                
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }
  
        
        result =  PREDICTION_InitContexts(context_id_list, number_of_contexts);
        NP_ASSERT_EQUAL(result, XSTATUS_OK);
        SetPredictionContextAvailibity(context_index,FALSE);
    
    npf_status = NPF_API_returnAlways(
            "ENGAPIStreamStateStopDecoderEx",
            &data,
            sizeof(unsigned short));            
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    result  =  ENGAPIPredictionShutdown();
    NP_ASSERT_EQUAL(result,XSTATUS_OK);
    
    /* Unmock the function runtime */
    np_unmock_by_name("ENGAPIStreamStateStopDecoderEx");    
}


/* Test Func - PREDICTION_InitContexts
   Test scenario -  To check init context
*/
static void test_ENGAPIPrediction_PREDICTION_InitContexts(void)
{
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    unsigned short      result;
    CONTEXT_ID          context_id_list[1];
    int                 number_of_contexts = 1;
    int                 context_index;
    
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
       /* Assiciate runtime mocks */       
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }

    result =  PREDICTION_InitContexts(context_id_list, number_of_contexts);
    NP_ASSERT_EQUAL(result, XSTATUS_OK);

    /* Unmock the function runtime */
    np_unmock_by_name("ENGAPIStreamStateStopDecoderEx");    
}

/* Test Func - PREDICTION_InitContexts
   Test scenario -  To check context with multiple init call
*/
static void test_ENGAPIPrediction_PREDICTION_InitContextsMultipleInit(void)
{   
    unsigned short      result;
    CONTEXT_ID          context_id_list[1];
    int                 number_of_contexts = 1;
    int i;
    
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
       /* Assiciate runtime mocks */       
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }
    result =  PREDICTION_InitContexts(context_id_list, number_of_contexts);
    NP_ASSERT_EQUAL(result, OK);    
    for( i = 1; i < 5; i++ )
    {               
        result =  PREDICTION_InitContexts(context_id_list, number_of_contexts);
        NP_ASSERT_EQUAL(result, ERROR);
    }
    /* Unmock the function runtime */
    np_unmock_by_name("ENGAPIStreamStateStopDecoderEx");    
}


/* Test Func - PREDICTION_InitContexts
   Test scenario - To check with  context equal NULL
*/
static void test_PREDICTION_InitContextsWithNULLContext(void)
{
    STATUS status;
    CONTEXT_ID *context_id_list = NULL;
    USHORT number_of_contexts = 10;
    
    if(NPF_STATUS_OK == NPF_API_cleanUp())
    {
        /* Assiciate runtime mocks */
        np_mock_by_name("ENGAPIStreamStateStopDecoderEx", &NPM_ENGAPIStreamStateStopDecoderEx);        
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }        
    status = PREDICTION_InitContexts(context_id_list,number_of_contexts);    
    NP_ASSERT_EQUAL(status, ERROR); 

    np_unmock_by_name("ENGAPIStreamStateStopDecoderEx");    
}

/* Test Func - PREDICTION_InitContexts
   Test scenario - To check with number_of_contexts equal MAX_PREDICTION_CONTEXTS_ALLOWED
*/
static void test_PREDICTION_InitContextsWithHighNumberofContext(void)
{
    STATUS status;
    CONTEXT_ID          context_id_list[1] = {12};
    USHORT number_of_contexts = MAX_PREDICTION_CONTEXTS_ALLOWED + 10;
    
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        /* Assiciate runtime mocks */
        np_mock_by_name("ENGAPIStreamStateStopDecoderEx", &NPM_ENGAPIStreamStateStopDecoderEx);  
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }        
    status = PREDICTION_InitContexts(context_id_list,number_of_contexts);    
    NP_ASSERT_EQUAL(status, ERROR);        
}



/* Test Func - PREDICTION_HandleLiveTune
   Test scenario - Positive senerio
*/
static void test_PREDICTION_HandleLiveTune_Validating_Valid_Condition()
{
    STATUS status = OK;
    NPF_STATUS npfstatus = NPF_STATUS_NOT_OK;
    XSTATUS result = XSTATUS_ERROR;
    EPGE_TUNE_PARAM tune_param;
    
    tune_param.locator.loc.srv_ref.service_id = 1;
    tune_param.locator.loc.srv_ref.transport_stream_id = 1;
    tune_param.locator.loc.srv_ref.original_network_id = 1;
    
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        /* Assiciate runtime mocks */
        np_mock_by_name("ENGAPIContextSwapContext",&NPM_ENGAPIContextSwapContext);
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }
        
    result = setPredictionContext(0,1,1,1);
    if(result == XSTATUS_ERROR)
        {
            NPF_ERROR_PRINT(("test_PREDICTION_HandleLiveTune_Validating_Valid_Condition() failed ...Unable to set Prediction Contex value"));
            NP_FAIL;
        }
    npfstatus = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npfstatus,NPF_STATUS_OK);
        
    npfstatus = NPF_API_returnAlways("ENGAPIContextSwapContext",&status,sizeof(STATUS));
    NP_ASSERT_EQUAL(npfstatus , NPF_STATUS_OK);
   
    status = ERROR;
    status = PREDICTION_HandleLiveTune(&tune_param);   
    NP_ASSERT_EQUAL(status,OK); 
       
    result = getPredictionContext(0);
    NP_ASSERT_EQUAL(result,IN_PROGRESS);
         
    npfstatus = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npfstatus, NPF_STATUS_OK);
    
    np_unmock_by_name("ENGAPIContextSwapContext");
}



/* Test Func - PREDICTION_HandleLiveTune
   Test scenario - Null condition
*/
static void test_PREDICTION_HandleLiveTune_Validating_nullParam_Condition()
{
    STATUS status = OK;    
    EPGE_TUNE_PARAM *tune_param = NULL;
    
    status = PREDICTION_HandleLiveTune(tune_param);
    
    NP_ASSERT_EQUAL(status,ERROR); 
}

/* Test Func - PREDICTION_HandleLiveTune
   Test scenario - Positive
*/
static void test_PREDICTION_HandleLiveTune_Validating_invalid_Condition()
{
    NPF_STATUS npfstatus = NPF_STATUS_NOT_OK;
    STATUS status = OK;
    XSTATUS result = XSTATUS_ERROR;       
    EPGE_TUNE_PARAM tune_param;
    
    tune_param.locator.loc.srv_ref.service_id=1;
    tune_param.locator.loc.srv_ref.transport_stream_id=1;
    tune_param.locator.loc.srv_ref.original_network_id=1;
    
    result = setPredictionContext(0,0,0,0);
    if(result == XSTATUS_ERROR)
        {
            NPF_ERROR_PRINT(("test_PREDICTION_HandleLiveTune_Validating_Valid_Condition() failed ...Unable to set Prediction Contex value"));
            NP_FAIL;
        }
    npfstatus = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npfstatus,NPF_STATUS_OK);
    
    np_mock_by_name("ENGAPIContextSwapContext",&NPM_ENGAPIContextSwapContext);
    
    npfstatus=NPF_API_returnAlways("ENGAPIContextSwapContext",&status,sizeof(USHORT));
    NP_ASSERT_EQUAL(npfstatus , NPF_STATUS_OK);
    
    status = OK;
    status = PREDICTION_HandleLiveTune(&tune_param);
    NP_ASSERT_EQUAL(status,ERROR); 
    
    npfstatus = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npfstatus, NPF_STATUS_OK);
    np_unmock_by_name("ENGAPIContextSwapContext");
    
}


/* Test Func - PREDICTION_HandleLiveTune
   Test scenario - Match condition
*/
static void test_PREDICTION_HandleLiveTune_Validating_multiple_context_match_Condition()
{
    EPGE_TUNE_PARAM tune_param;
    PREDICTION_CONTEXT_INFO prediction_contexts;
    NPF_STATUS npfstatus = NPF_STATUS_NOT_OK;
    STATUS status = OK;
    USHORT isavailable;
    if(MAX_PREDICTION_CONTEXTS_ALLOWED >1)
    {
        
        XSTATUS result = XSTATUS_ERROR;
        
        tune_param.locator.loc.srv_ref.service_id=1;
        tune_param.locator.loc.srv_ref.transport_stream_id=1;
        tune_param.locator.loc.srv_ref.original_network_id=1;
    
        result = setPredictionContext(0,1,1,1);
        if(result == XSTATUS_ERROR)
            {
                NPF_ERROR_PRINT(("test_PREDICTION_HandleLiveTune_Validating_Valid_Condition() failed ...Unable to set Prediction Contex value"));
                NP_FAIL;
            }
    
        result = setPredictionContext(1,1,1,1);
        if(result == XSTATUS_ERROR)
            {
                NPF_ERROR_PRINT(("test_PREDICTION_HandleLiveTune_Validating_Valid_Condition() failed ...Unable to set Prediction Contex value"));
                NP_FAIL;
            }
        npfstatus = NPF_API_cleanUp();
        NP_ASSERT_EQUAL(npfstatus,NPF_STATUS_OK);
    
        np_mock_by_name("ENGAPIContextSwapContext",&NPM_ENGAPIContextSwapContext);
    
        npfstatus=NPF_API_returnAlways("ENGAPIContextSwapContext",&status,sizeof(USHORT));
        NP_ASSERT_EQUAL(npfstatus , NPF_STATUS_OK);
        
        status = ERROR;
        status = PREDICTION_HandleLiveTune(&tune_param);
        NP_ASSERT_EQUAL(status,OK); 
        
        result = getPredictionContext(1);
       
        NP_ASSERT_NOT_EQUAL(result,IN_PROGRESS);
        
        npfstatus = NPF_API_cleanUp();
        NP_ASSERT_EQUAL(npfstatus, NPF_STATUS_OK);
        
        np_unmock_by_name("ENGAPIContextSwapContext");
    }
    else
        NP_PASS;
}



/* Test Func - PREDICTION_HandleContextNotifications
   Test scenario -  Invalid Argument: context_id == CONTEXT_ID_INVALID
*/
static void test_PREDICTION_HandleContextNotifications_InvalidContentId(void)
{
    STATUS status = OK;

    status = PREDICTION_HandleContextNotifications(CONTEXT_ID_INVALID, EVENT_TYPE_SIGNAL_STATUS);
    NP_ASSERT_EQUAL(status, ERROR);
}

/* Test Func - PREDICTION_HandleContextNotifications
   Test scenario -  Invalid Argument:  event_type == 0x0999
*/
static void test_PREDICTION_HandleContextNotifications_InvalidEventType(void)
{
    STATUS status = OK;
    CONTEXT_ID context_id_list[1] = {1}; /* changed to 1 */

    PREDICTION_InitContexts (context_id_list, MAX_PREDICTION_CONTEXTS_ALLOWED);

    status = PREDICTION_HandleContextNotifications(context_id_list[0], 0x0999);
    NP_ASSERT_EQUAL(status, ERROR);
}


/* Test Func - PREDICTION_HandleContextNotifications
   Test scenario -  Context Id not in Prediction DB & event_type = EVENT_TYPE_PURCHASE_STATUS
*/
static void test_PREDICTION_HandleContextNotifications_ContextIdNotInPrediction(void)
{
    STATUS              status = OK;
    CONTEXT_ID          context_id_list[MAX_PREDICTION_CONTEXTS_ALLOWED] = {1};
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    USHORT            data = 0;
    VIDEOGUARD_CA_STATUS ca_status;
    ca_status.msg_number = 2;
    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* Pre condition setup */
    PREDICTION_InitContexts (context_id_list, MAX_PREDICTION_CONTEXTS_ALLOWED);

    /* Assiciate runtime mocks */
                     
    np_mock_by_name("ENGAPIVideoguardGetCAStatus", &NPM_ENGAPIVideoguardGetCAStatus);
    np_mock_by_name("Handle_VGStatus", &NPM_Handle_VGStatus);

    /* Setup mock behaviour */
    data = OK;
    npf_status = NPF_API_returnAlways(
                        "ENGAPIVideoguardGetCAStatus",
                        &data,
                        sizeof(USHORT));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
    
    data = OK;
    npf_status = NPF_API_returnAlways(
                        "Handle_VGStatus",
                        &data,
                        sizeof(USHORT));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
    
    npf_status = NPF_API_setParamAlways(
                        "ENGAPIVideoguardGetCAStatus",
                        2,
                        &ca_status,
                        sizeof(VIDEOGUARD_CA_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = PREDICTION_HandleContextNotifications(10, EVENT_TYPE_PURCHASE_STATUS);
    NP_ASSERT_EQUAL(status,OK);

    /* Call Prediction Shutdown */
}

/* Test Func - PREDICTION_HandleContextNotifications
   Test scenario -   Valid Context Id & event_type == EVENT_TYPE_STREAM_STATE 
*/
static void test_PREDICTION_HandleContextNotifications_EventType(void)
{
    STATUS status = OK;
    CONTEXT_ID context_id_list[MAX_PREDICTION_CONTEXTS_ALLOWED] = {1};
    STATUS data = OK;    
    NPF_STATUS  npf_status;
    
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {        
        np_mock_by_name("ENGAPIStreamStateGetLastStreamStateStatus", &NPM_ENGAPIStreamStateGetLastStreamStateStatus);
        np_mock_by_name("HandleStreamEvent", &NPM_HandleStreamEvent);
      
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }  
    

    PREDICTION_InitContexts (context_id_list, MAX_PREDICTION_CONTEXTS_ALLOWED);
    
    npf_status = NPF_API_returnAlways(
                        "ENGAPIStreamStateGetLastStreamStateStatus",
                        &data,
                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
    
    npf_status = NPF_API_returnAlways(
                        "HandleStreamEvent",
                        &data,
                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
   

    status = PREDICTION_HandleContextNotifications(context_id_list[0], EVENT_TYPE_STREAM_STATE);
    NP_ASSERT_EQUAL(status, OK);
    
    np_unmock_by_name("ENGAPIStreamStateGetLastStreamStateStatus");
    np_unmock_by_name("HandleStreamEvent");

    /* Call Prediction Shutdown */
}


/* Test Func - PREDICTION_HandleContextNotifications
   Test scenario -    Valid Context Ids: Call CloseContext multiple times 
*/
static void test_PREDICTION_HandleContextNotifications_ContextIdCallMultiple(void)
{
    STATUS status = OK;
    USHORT context_index = 0;
    CONTEXT_ID context_id_list[MAX_PREDICTION_CONTEXTS_ALLOWED] = {1};
    STATUS data = OK;
    NPF_STATUS  npf_status;
    
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {        
        np_mock_by_name("ENGAPIStreamStateGetLastStreamStateStatus", &NPM_ENGAPIStreamStateGetLastStreamStateStatus);
        np_mock_by_name("HandleStreamEvent", &NPM_HandleStreamEvent);
      
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }  
    

    PREDICTION_InitContexts (context_id_list, MAX_PREDICTION_CONTEXTS_ALLOWED);
    
    npf_status = NPF_API_returnAlways(
                        "ENGAPIStreamStateGetLastStreamStateStatus",
                        &data,
                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
    
    npf_status = NPF_API_returnAlways(
                        "HandleStreamEvent",
                        &data,
                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
    
    
    for (context_index = 0; (context_index < MAX_PREDICTION_CONTEXTS_ALLOWED); context_index++)
    {
        status = PREDICTION_HandleContextNotifications(context_id_list[context_index], EVENT_TYPE_STREAM_STATE);
        NP_ASSERT_EQUAL(status, OK);
    }
    
    np_unmock_by_name("ENGAPIStreamStateGetLastStreamStateStatus");
    np_unmock_by_name("HandleStreamEvent");    
}


/* Test Func - PREDICTION_HandleContextNotifications
   Test scenario -   Valid Context Id & event_type == EVENT_TYPE_CA_UNKNOWN_CAS_STATUS 
*/
static void test_PREDICTION_HandleContextNotifications_EventType_CA_UNKNOWN(void)
{
    STATUS status = OK;
    CONTEXT_ID context_id_list[MAX_PREDICTION_CONTEXTS_ALLOWED] = {1};
    STATUS data = OK;    
    NPF_STATUS  npf_status;
    VIDEOGUARD_CA_STATUS ca_status;
    ca_status.msg_number = 2;
    
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {        
      np_mock_by_name("ENGAPIVideoguardGetCAStatus", &NPM_ENGAPIVideoguardGetCAStatus);
      np_mock_by_name("Handle_VGStatus", &NPM_Handle_VGStatus);
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }  
    
    PREDICTION_InitContexts (context_id_list, MAX_PREDICTION_CONTEXTS_ALLOWED);
        
    npf_status = NPF_API_returnAlways(
                        "ENGAPIVideoguardGetCAStatus",
                        &data,
                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
    
    npf_status = NPF_API_returnAlways(
                        "Handle_VGStatus",
                        &data,
                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
    
    npf_status = NPF_API_setParamAlways(
                        "ENGAPIVideoguardGetCAStatus",
                        2,
                        &ca_status,
                        sizeof(VIDEOGUARD_CA_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = PREDICTION_HandleContextNotifications(context_id_list[0], EVENT_TYPE_CA_UNKNOWN_CAS_STATUS);
    NP_ASSERT_EQUAL(status, OK);
    
    np_unmock_by_name("ENGAPIVideoguardGetCAStatus");
    np_unmock_by_name("Handle_VGStatus");

    /* Call Prediction Shutdown */
}


/* Test Func - PREDICTION_HandleContextNotifications
   Test scenario -   Valid Context Id & event_type == EVENT_TYPE_SIGNAL_STATUS 
*/
static void test_PREDICTION_HandleContextNotifications_EventType_SIGNAL_STATUS(void)
{
    STATUS status = OK;
    CONTEXT_ID context_id_list[MAX_PREDICTION_CONTEXTS_ALLOWED] = {1};
    STATUS data = OK;    
    NPF_STATUS  npf_status;
    
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {        
        np_mock_by_name("ENGAPITransportStreamGetContextTuningStatus", &NPM_ENGAPITransportStreamGetContextTuningStatus);      
        np_mock_by_name("Handle_TuneStatus", &NPM_Handle_TuneStatus);
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }  
    
    PREDICTION_InitContexts (context_id_list, MAX_PREDICTION_CONTEXTS_ALLOWED);
        
    npf_status = NPF_API_returnAlways(
                        "ENGAPITransportStreamGetContextTuningStatus",
                        &data,
                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
    

     npf_status = NPF_API_returnAlways(
                        "Handle_TuneStatus",
                        &data,
                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = PREDICTION_HandleContextNotifications(context_id_list[0], EVENT_TYPE_SIGNAL_STATUS);
    NP_ASSERT_EQUAL(status, OK);
    
    np_unmock_by_name("ENGAPITransportStreamGetContextTuningStatus");
    np_unmock_by_name("Handle_TuneStatus");

    /* Call Prediction Shutdown */
}

/* Test Func - PREDICTION_HandleContextNotifications
   Test scenario -   Valid Context Id & event_type == EVENT_TYPE_TUNE_STATUS 
*/
static void test_PREDICTION_HandleContextNotifications_EventType_TUNE_STATUS(void)
{
    STATUS status = OK;
    CONTEXT_ID context_id_list[MAX_PREDICTION_CONTEXTS_ALLOWED] = {1};
    STATUS data = OK;    
    NPF_STATUS  npf_status;
    
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {        
        np_mock_by_name("ENGAPIStreamStateGetTuneStatus", &NPM_ENGAPIStreamStateGetTuneStatus);              
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }  
    
    PREDICTION_InitContexts (context_id_list, MAX_PREDICTION_CONTEXTS_ALLOWED);
        
    npf_status = NPF_API_returnAlways(
                        "ENGAPIStreamStateGetTuneStatus",
                        &data,
                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
    

    status = PREDICTION_HandleContextNotifications(context_id_list[0], EVENT_TYPE_TUNE_STATUS);
    NP_ASSERT_EQUAL(status, OK);
    
    np_unmock_by_name("ENGAPIStreamStateGetTuneStatus");

    /* Call Prediction Shutdown */
}

/* Test Func - PREDICTION_HandleContextNotifications
   Test scenario -   Valid Context Id & event_type == EVENT_TYPE_STREAM_STATE 
*/
static void test_PREDICTION_HandleContextNotifications_EventType_STREAM_STATE(void)
{
    STATUS status = OK;
    CONTEXT_ID context_id_list[MAX_PREDICTION_CONTEXTS_ALLOWED] = {1};
    STATUS data = OK;    
    NPF_STATUS  npf_status;
    
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {                   
        np_mock_by_name("ENGAPIStreamStateGetLastStreamStateStatus", &NPM_ENGAPIStreamStateGetLastStreamStateStatus);      
        np_mock_by_name("HandleStreamEvent", &NPM_HandleStreamEvent);
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }  
  
    npf_status = NPF_API_returnAlways(
                        "ENGAPIStreamStateGetLastStreamStateStatus",
                        &data,
                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
    

     npf_status = NPF_API_returnAlways(
                        "HandleStreamEvent",
                        &data,
                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

       PREDICTION_InitContexts (context_id_list, MAX_PREDICTION_CONTEXTS_ALLOWED);

    status = PREDICTION_HandleContextNotifications(context_id_list[0], EVENT_TYPE_STREAM_STATE);
    NP_ASSERT_EQUAL(status, OK);
    
    np_unmock_by_name("ENGAPIStreamStateGetLastStreamStateStatus");
    np_unmock_by_name("HandleStreamEvent");

    /* Call Prediction Shutdown */
}




/* Test Func - PREDICTION_HandleContextNotifications
   Test scenario -   Valid Context Id & event_type == EVENT_TYPE_REVIEW_BUFFER_STATE 
*/
static void test_PREDICTION_HandleContextNotifications_EventType_BUFFER_STATE(void)
{
    STATUS status = OK;
    CONTEXT_ID context_id_list[MAX_PREDICTION_CONTEXTS_ALLOWED] = {1};
    STATUS data = OK;    
    NPF_STATUS  npf_status;
    
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {        
       
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }  
    
    PREDICTION_InitContexts (context_id_list, MAX_PREDICTION_CONTEXTS_ALLOWED);
    
    status = PREDICTION_HandleContextNotifications(context_id_list[0], EVENT_TYPE_REVIEW_BUFFER_STATE);
    NP_ASSERT_EQUAL(status, OK);
    /* Call Prediction Shutdown */
}

/* Test Func - PREDICTION_HandleContextNotifications
   Test scenario -   Valid Context Id & event_type == EVENT_TYPE_BLOCKED_CHANNEL_STATUS 
*/
static void test_PREDICTION_HandleContextNotifications_EventType_BLOCKED_CHANNEL_STATUS(void)
{
    STATUS status = OK;
    CONTEXT_ID context_id_list[MAX_PREDICTION_CONTEXTS_ALLOWED] = {1};
    STATUS data = OK;    
    NPF_STATUS  npf_status;
    VIDEOGUARD_CA_STATUS ca_status;
    ca_status.msg_number = 2;
    
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {        
        np_mock_by_name("ENGAPIVideoguardGetCAStatus", &NPM_ENGAPIVideoguardGetCAStatus); 
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    } 
    
    npf_status = NPF_API_returnAlways(
                        "ENGAPIVideoguardGetCAStatus",
                        &data,
                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
    
     npf_status = NPF_API_returnAlways(
                        "GetContextIndex",
                        &data,
                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
    
    npf_status = NPF_API_setParamAlways(
                        "ENGAPIVideoguardGetCAStatus",
                        2,
                        &ca_status,
                        sizeof(VIDEOGUARD_CA_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    
    PREDICTION_InitContexts (context_id_list, MAX_PREDICTION_CONTEXTS_ALLOWED);
    
    
    SetPredictionContextAvailibity(0, FALSE);
    status = PREDICTION_HandleContextNotifications(context_id_list[0], EVENT_TYPE_BLOCKED_CHANNEL_STATUS);
    NP_ASSERT_EQUAL(status, OK);
    
    np_unmock_by_name("ENGAPIVideoguardGetCAStatus");
    /* Call Prediction Shutdown */
}

/* Test Func - PREDICTION_HandleContextNotifications
   Test scenario -   Valid Context Id & event_type == EVENT_TYPE_CA_OSD_STATUS 
*/
static void test_PREDICTION_HandleContextNotifications_EventType_CA_OSD_STATUS(void)
{
    STATUS status = OK;
    CONTEXT_ID context_id_list[MAX_PREDICTION_CONTEXTS_ALLOWED] = {1};   
    
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {        
       
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }  
    
    PREDICTION_InitContexts (context_id_list, MAX_PREDICTION_CONTEXTS_ALLOWED);
    
    status = PREDICTION_HandleContextNotifications(context_id_list[0], EVENT_TYPE_CA_OSD_STATUS);
    NP_ASSERT_EQUAL(status, OK);
    
    
    /* Call Prediction Shutdown */
}



/* Test Func - PREDICTION_HandleContextNotifications
   Test scenario -   Valid Context Id & event_type == EVENT_TYPE_COMPONENT_STATUS 
*/
static void test_PREDICTION_HandleContextNotifications_EventType_COMPONENT_STATUS(void)
{
    STATUS status = OK;
    CONTEXT_ID context_id_list[MAX_PREDICTION_CONTEXTS_ALLOWED] = {1};
    STATUS data = OK;    
    NPF_STATUS  npf_status;
    
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {        
        np_mock_by_name("ENGAPIStreamGetCurrentComponentStatus", &NPM_ENGAPIStreamGetCurrentComponentStatus); 
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }

    npf_status = NPF_API_returnAlways(
                        "ENGAPIStreamGetCurrentComponentStatus",
                        &data,
                        sizeof(STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
    
    
    PREDICTION_InitContexts (context_id_list, MAX_PREDICTION_CONTEXTS_ALLOWED);
    
    status = PREDICTION_HandleContextNotifications(context_id_list[0], EVENT_TYPE_COMPONENT_STATUS);
    NP_ASSERT_EQUAL(status, OK);
    
     np_unmock_by_name("ENGAPIStreamGetCurrentComponentStatus");
    /* Call Prediction Shutdown */
}

/* Test Func - PREDICTION_HandleContextNotifications
   Test scenario -   Valid Context Id & event_type == EVENT_TYPE_SWITCH_BACK 
*/
static void test_PREDICTION_HandleContextNotifications_EventType_SWITCH_BACK(void)
{
    STATUS status = OK;
    CONTEXT_ID context_id_list[MAX_PREDICTION_CONTEXTS_ALLOWED] = {1};  
    
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {        
       
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
    }  
    
    PREDICTION_InitContexts (context_id_list, MAX_PREDICTION_CONTEXTS_ALLOWED);
    
    status = PREDICTION_HandleContextNotifications(context_id_list[0], EVENT_TYPE_SWITCH_BACK);
    NP_ASSERT_EQUAL(status, OK);
    
     np_unmock_by_name("ENGAPIStreamGetCurrentComponentStatus");
    /* Call Prediction Shutdown */
}
