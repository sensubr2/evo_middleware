#ifndef __NPM_DEPENDENCIE_H__
#define __NPM_DEPENDENCIE_H__


/* XTV includes */
#include "xtv1_037.h"

/* Core includes */
#include "type.h"
#include "apitype.h"
#include "apicontext.h"
#include "locator.h"

/* Girgit */
#include "gimtypes.h"

/* Engine Related includes */
#include "streamstate.h"

#include "prediction.h"



unsigned short NPM_ENGAPIStreamStateStopDecoderEx(CONTEXT_ID context_id)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    unsigned short return_value;
    
       /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "ENGAPIStreamStateStopDecoderEx",
                                                    &return_value,
                                                    sizeof(return_value))))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
                npf_status));
        }
        return return_value;
}
static void NPM_CloseContext(CONTEXT_ID context_id)
{
 NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;

       /* Get the return value of the function without any condition. */    
}




unsigned short NPM_TuneToPredictedService(CONTEXT_ID context_id)
{
 NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
 unsigned short return_value;   
       /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "TuneToPredictedService",
                                                    &return_value,
                                                    sizeof(return_value))))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
                npf_status));
        }        
}


                    

static uint32_t NPM_GetContextIndex(CONTEXT_ID context_id, USHORT *context_index)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    uint32_t    return_value = 0;

    /* Get the return value of the function based on the 'actual_value' */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValueOnCondition(
                                                "GetContextIndex",
                                                &return_value,
                                                sizeof(uint32_t),
                                                1,
                                                &context_id,
                                                sizeof(uint32_t))))
    {
        /* Get the return value of the function without any condition. */
        if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "GetContextIndex",
                                                    &return_value,
                                                    sizeof(return_value))))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
                npf_status));
        }
    }

    /*
    ** Get the value of 'rounded_value' if the value of 'actual_value' matches
    ** the condition value given in the test case.
    */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getParamValueOnCondition(
                                                "GetContextIndex",
                                                2,
                                                context_index,
                                                sizeof(uint32_t),
                                                1,
                                                &context_id,
                                                sizeof(uint32_t))))
    {
        /*
        ** Get the default value of 'rounded_value' given in the test case.
        ** This should be called only when previous condition call fails.
        */
        if (NPF_STATUS_OK != (npf_status = NPF_API_getParamValue(
                                                    "GetContextIndex",
                                                    2,
                                                    context_index,
                                                    sizeof(uint32_t))))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getParamValue() failed with npf_status: %d",
                npf_status));
        }
    }

    return return_value;
}

unsigned short NPM_ENGAPIStreamStateGetLastStreamStateStatus(_in_ CONTEXT_ID context_id, _out_ STREAM_EVENT *stream_event)
{
      NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    unsigned short return_value;
    
       /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "ENGAPIStreamStateGetLastStreamStateStatus",
                                                    &return_value,
                                                    sizeof(return_value))))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
                npf_status));
        }
        return return_value;
    
}

unsigned short NPM_HandleStreamEvent(_in_ CONTEXT_ID context_id, _out_ STREAM_EVENT stream_event)
{
      NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    unsigned short return_value;
    
       /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "HandleStreamEvent",
                                                    &return_value,
                                                    sizeof(return_value))))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
                npf_status));
        }
        return return_value;
    
}


unsigned short NPM_ENGAPIContextSwapContext(_in_ CONTEXT_ID context_id_1, _in_ CONTEXT_ID context_id_2)
{
    NPF_STATUS     npfstatus = NPF_STATUS_NOT_OK;
    STATUS         status =  OK;
    USHORT         actual_value = 0;
    

        /* Get the return value of the function without any condition. */
        if (NPF_STATUS_OK != (npfstatus = NPF_API_getReturnValue(
                                                    "ENGAPIContextSwapContext",
                                                    &status,
                                                    sizeof(STATUS))))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
                npfstatus));
        }

    return status;
}



unsigned short NPM_Handle_VGStatus(CONTEXT_ID context_id,ULONG event_type,VIDEOGUARD_CA_STATUS ca_status)
{
      NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
      unsigned short return_value;
    
       /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "Handle_VGStatus",
                                                    &return_value,
                                                    sizeof(return_value))))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
                npf_status));
        }
        return return_value;
    
}

unsigned short NPM_ENGAPITransportStreamGetContextTuningStatus(_in_ CONTEXT_ID context_id, _out_ TUNING_STATUS* status)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    unsigned short return_value;    
    
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "ENGAPITransportStreamGetContextTuningStatus",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
        npf_status));
    }
        return return_value;
        
}



unsigned short NPM_Handle_TuneStatus(CONTEXT_ID context_id,ULONG event_type,TUNING_STATUS tuning_status)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    unsigned short return_value;    
    
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "Handle_TuneStatus",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
        npf_status));
    }
    return return_value;
    
}

unsigned short NPM_ENGAPIStreamStateGetTuneStatus(_in_ CONTEXT_ID context_id, TUNE_STATE* tune_state)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    unsigned short return_value;    
    
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "ENGAPIStreamStateGetTuneStatus",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
        npf_status));
    }
    return return_value;
    
}

unsigned short  NPM_ENGAPIVideoguardGetCAStatus(_in_ CONTEXT_ID context_id,
                                   _in_ VIDEOGUARD_CA_STATUS* ca_status)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    unsigned short return_value;    
    
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "ENGAPIVideoguardGetCAStatus",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
        npf_status));
    }
    
    

     if (NPF_STATUS_OK != (npf_status = NPF_API_getParamValue(
                                                    "ENGAPIVideoguardGetCAStatus",
                                                    2,
                                                    ca_status,
                                                    sizeof(VIDEOGUARD_CA_STATUS))))
     {
            NPF_ERROR_PRINT(("ERROR NPF_API_getParamValue() failed with npf_status: %d",
                npf_status));
     }
     

    return return_value;                                                 
}

unsigned short NPM_ENGAPIStreamGetCurrentComponentStatus(_in_ CONTEXT_ID context_id, _in_ XULONG ct_mask, _out_ XULONG *cs)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    unsigned short return_value;    
    
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "ENGAPIStreamGetCurrentComponentStatus",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
        npf_status));
    }
    return return_value;                                                 
}

unsigned short GetContextIndex(_in_ CONTEXT_ID context_id, _out_ USHORT *context_index)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    unsigned short return_value;    
    
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "GetContextIndex",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
        npf_status));
    }
    return return_value;
}
#endif /* __NPM_DEPENDENCIE_H__ */