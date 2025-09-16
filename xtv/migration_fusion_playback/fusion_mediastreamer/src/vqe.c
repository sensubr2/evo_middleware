/*****************************************************************************\
  \includes
\*****************************************************************************/
#include <string.h>

#include "vqe.h"
#include "vqec_ifclient.h"
#include "vqec_ifclient_read.h"
#include "xdebug.h"
#include "systemutil_thread.h"
#include "memman_api.h"
#include "xi64_conversion.h"


/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_FUSION_API_FILE_ID, "MS_FUSION_API");

/*****************************************************************************\
  \Private functions
\*****************************************************************************/
PRVFUNC void *VQE_MODULE_StartFunc(void *arg);

PRVFUNC VQE_MODULE_STATUS VQE_MODULE_CreateVQECThread(void);


/*****************************************************************************\
  \Static Internal Variables
\*****************************************************************************/

/* connection specific info */
typedef struct _VQEC_TUNER_INFO
{
    vqec_tunerid_t                id;
    VQEC_FASTFILL_START_NFY_PAIR  ff_start_cb_pair;
} VQEC_TUNER_INFO;


/* the tuners id Array */
/* This array will hold all the tuners that will be created in VQEC_Init function */
static VQEC_TUNER_INFO s_tuners[MAX_VQE_TUNERS];

/* the requested tuners_amount, this value is set in VQEC_Init function */
static int s_tuners_amount = 0;

/* for memman                    
   static MEMMAN_API_MemoryPoolHandle *pVQECMemPoolHndl; */

/* system utils context
   static SYSTEMUTIL_CTX_Context  VQEC_CTX_Context; */

/* the thread handle */
static SYSTEMUTIL_THR_Thread_t    VQEC_sysutils_thread;

/*****************************************************************************\
  \Defines
\*****************************************************************************/

/* NOTE: pool name should be less then 64 characters */
#define BYTESKB                   (1024u)

#define VQEC_THREAD_PRIO 14

#define VQEC_THREAD_STACK_SIZE BYTESKB*32


#ifdef ENABLE_FASTFILL_VQE
/*****************************************************************************\
  \  When STB binds to a new channel with fastfill enabled, 
   \    it should pass these three function pointers to VQE-C 
   /    as call back functions.
\*****************************************************************************/
/* NOTE: this function is of general use, but meantime used in Fast Fill only.
    It is temporarily ifdefed to Fast Fill, to prevent "defined but not used" warning.
 */
PRVFUNC VQEC_TUNER_INFO *VQE_MODULE_FindTunerById(vqec_tunerid_t id);


/** 
 * @brief Handle the Fastfill start event
 * @param context_id - specific subscriber's tuner id
 * @param params - params of the started burst
 * 
 * @temporal synchronous, immediate
 */
static void fastFillStartHandler(int32_t context_id, vqec_ifclient_fastfill_params_t *params);

/* stub */
static void fastFillAbortHandler(int32_t context_id, vqec_ifclient_fastfill_status_t *status)
{};

/* stub */
static void fastFillDoneHandler(int32_t context_id, vqec_ifclient_fastfill_status_t *status)
{};

/* Fast-fill options structure */
static vqec_ifclient_fastfill_cb_ops_t fastFillOps =
{
    fastFillStartHandler,
    fastFillAbortHandler,
    fastFillDoneHandler
};

#endif /* ENABLE_FASTFILL_VQE */

/*****************************************************************************\
  \Function Implemantation
\*****************************************************************************/

VQE_MODULE_STATUS VQEC_Init( uint32_t tuners_amount)
{
    XDEBUG_DEFINE_FUNC_INFO(__FUNCTION__);
    int              i = 0;
    char             tuner_name[10]; /* "tuner%d" */
    vqec_error_t err = VQEC_OK;
    XDEBUG_TRACE1_3("-VQE_MODULE- tuners_amount=%d MAX_VQE_TUNERS=%d VQE_CONF_FILE=%s", tuners_amount, MAX_VQE_TUNERS, VQE_CONF_FILE);

    memset(s_tuners, 0, sizeof(s_tuners));

    /* sanity check */
    if (tuners_amount > MAX_VQE_TUNERS)
    {
        XDEBUG_ERR1_2("-VQE_MODULE- tuners_amount > MAX_VQE_TUNERS tuners_amount=%d MAX_VQE_TUNERS=%d",tuners_amount, MAX_VQE_TUNERS);
        return VQE_MODULE_STATUS_ERROR;
    }

    /* store the tuners_amount */
    s_tuners_amount = tuners_amount;

    /* call vqec_ifclient_init with the VQE_CONF_FILE */
    err = vqec_ifclient_init(VQE_CONF_FILE);
    if(err != VQEC_OK)
    {
        XDEBUG_ERR1_1("-VQE_MODULE- vqec_ifclient_init failed err=%s",vqec_err2str(err));
        return VQE_MODULE_STATUS_ERROR;
    }
    XDEBUG_TRACE1_0("-VQE_MODULE- vqe client init successfully");

    /* create all the tuners */
    for(i=0; i<tuners_amount; i++)
    {
        sprintf(tuner_name,"tuner%d",i);
        err = vqec_ifclient_tuner_create(&(s_tuners[i].id), tuner_name);
        if(err != VQEC_OK)
        {
            XDEBUG_ERR1_2("-VQE_MODULE- failed to create tuner %d err=%s", i, vqec_err2str(err));
            return VQE_MODULE_STATUS_ERROR;
        }
        XDEBUG_TRACE1_1("-VQE_MODULE- created tuner %d successfully",i);
    }



    if (VQE_MODULE_CreateVQECThread() != VQE_MODULE_STATUS_OK)
    {
	XDEBUG_ERR1_0("-VQE_MODULE- failed to  create VQEC thread");
        return VQE_MODULE_STATUS_ERROR;
    }

    XDEBUG_TRACE1_0("-VQE_MODULE- vqe client thread created successfully");

    return VQE_MODULE_STATUS_OK;
}


void *VQE_MODULE_StartFunc(void *arg)
{
    XDEBUG_DEFINE_FUNC_INFO(__FUNCTION__);
    vqec_error_t err = VQEC_OK;
    XDEBUG_TRACE1_0("-VQE_MODULE- In");

/*  calling vqec_ifclient_start */
/*  a call vqec_ifclient_init() must have been invoked prior to this call. This */
/*  function will *not* return, until vqec_ifclient_stop() is executed asynchronously from another thread. */
    err = vqec_ifclient_start();
    if(err != VQEC_OK)
    {
        XDEBUG_ERR1_1("-VQE_MODULE- faild on call vqec_ifclient_start err=%s",vqec_err2str(err));
        return NULL;
    }
    return NULL;
}


VQE_MODULE_STATUS VQEC_RegisterFastFillHandler(uint32_t tuner_id, VQEC_FASTFILL_START_NFY_PAIR *p_ff_start_cb_pair)
{
    XDEBUG_DEFINE_FUNC_INFO(__FUNCTION__);
    VQE_MODULE_STATUS vqe_status = VQE_MODULE_STATUS_ERROR;

    /* check the validity of parameters */
    XERR_GO(tuner_id < s_tuners_amount);
    XERR_GO(NULL != p_ff_start_cb_pair);

    /* save the info of the subscriber */
    s_tuners[tuner_id].ff_start_cb_pair = *p_ff_start_cb_pair;

    XDEBUG_TRACE1_1("-VQE_MODULE- registered for fast fill notification for tuner_id=%d", tuner_id);

    vqe_status = VQE_MODULE_STATUS_OK;
XDEBUG_EXIT_POINT:
    XDEBUG_ASSERT(VQE_MODULE_STATUS_OK == vqe_status);
    return vqe_status;
}


VQE_MODULE_STATUS VQEC_Bind( uint32_t tuner_id,  const char *address)
{
    XDEBUG_DEFINE_FUNC_INFO(__FUNCTION__);
    vqec_sdp_handle_t sdp_handle;
    vqec_bind_params_t *bp = NULL;
    vqec_error_t err = VQEC_OK;

    XDEBUG_TRACE1_2("-VQE_MODULE- tuner_id=%d, address=%s", tuner_id, address);

    /* sanity check */
    if (tuner_id >= s_tuners_amount)
    {
        XDEBUG_ERR1_2("-VQE_MODULE- the given tuner_id=%d is >= from the s_tuners_amount=%d",tuner_id, s_tuners_amount);
        return VQE_MODULE_STATUS_ERROR;
    }


    /* create the sdp handle from the given address */
    sdp_handle = vqec_ifclient_alloc_sdp_handle_from_url((char*)address);
    if (sdp_handle == NULL)
    {
        XDEBUG_ERR1_1("-VQE_MODULE- failed to create sdp handle from the given address=%s",address);
        return VQE_MODULE_STATUS_ERROR;
    }

    /* bind the tuner using the sdp_handle */
    bp = vqec_ifclient_bind_params_create();
    vqec_ifclient_bind_params_enable_rcc(bp);

#ifdef ENABLE_FASTFILL_VQE
    vqec_ifclient_bind_params_enable_fastfill(bp);
    (void)vqec_ifclient_bind_params_set_fastfill_ops(bp, &fastFillOps);
#endif /* ENABLE_FASTFILL_VQE */

    err = vqec_ifclient_tuner_bind_chan(s_tuners[tuner_id].id, sdp_handle, bp);

    /* free the bind params and sdp handle */
    vqec_ifclient_bind_params_destroy(bp);
    vqec_ifclient_free_sdp_handle(sdp_handle);

    /* check status */
    if(err != VQEC_OK)
    {
        XDEBUG_ERR1_2("-VQE_MODULE- failed to bind chan. tuner_id=%d err=%s",tuner_id,vqec_err2str(err));
        return VQE_MODULE_STATUS_ERROR;
    }

    return VQE_MODULE_STATUS_OK;
}


VQE_MODULE_STATUS VQEC_Recv( uint32_t tuner_id, _out_ char *p_buffer,  uint32_t buf_size, uint32_t read_time, _out_ uint32_t *actual_read)
{
    XDEBUG_DEFINE_FUNC_INFO(__FUNCTION__);
    vqec_iobuf_t iobuf_array[1]; /* we use only one buffer */
    vqec_error_t err = VQEC_OK;
    XDEBUG_TRACE1_4("-VQE_MODULE- tuner_id=%d, p_buffer=0x%x, buf_size=%d, read_time=%d", tuner_id, p_buffer, buf_size, read_time);

    /* sanity check */
    if (tuner_id >= s_tuners_amount)
    {
        XDEBUG_ERR1_2("-VQE_MODULE- the given tuner_id=%d is >= from the s_tuners_amount=%d",tuner_id, s_tuners_amount);
        return VQE_MODULE_STATUS_ERROR;
    }

    /* zero the return value */
    *actual_read = 0;
    /* init the read buffer */
    iobuf_array[0].buf_ptr = p_buffer;
    iobuf_array[0].buf_len = buf_size;
    /* read from vqe client */
    err = vqec_ifclient_tuner_recvmsg(s_tuners[tuner_id].id,
                                      iobuf_array,
                                      1,
                                      (int32_t*)actual_read,
                                      read_time);
    if(err != VQEC_OK)
    {
        XDEBUG_ERR1_2("-VQE_MODULE- failed to recvmsg on tuner=%d. err=%s",tuner_id, vqec_err2str(err));
        return VQE_MODULE_STATUS_ERROR;
    }

    XDEBUG_TRACE1_2("-VQE_MODULE- After vqec_ifclient_tuner_recvmsg tuner=%d actual_read=%d",tuner_id,*actual_read);
    return VQE_MODULE_STATUS_OK;
}


VQE_MODULE_STATUS VQEC_Unbind( uint32_t tuner_id)
{
    XDEBUG_DEFINE_FUNC_INFO(__FUNCTION__);
    vqec_error_t err = VQEC_OK;
    XDEBUG_TRACE1_1("-VQE_MODULE- tuner_id=%d", tuner_id);

    /* sanity check */
    if (tuner_id >= s_tuners_amount)
    {
        XDEBUG_ERR1_2("-VQE_MODULE- the given tuner_id=%d is >= from the s_tuners_amount=%d",tuner_id, s_tuners_amount);
        return VQE_MODULE_STATUS_ERROR;
    }

    /* bind the tuner using the sdp_handle */
    err = vqec_ifclient_tuner_unbind_chan(s_tuners[tuner_id].id);
    if(err != VQEC_OK)
    {
        XDEBUG_ERR1_2("-VQE_MODULE- failed to Unbind chan. tuner_id=%d err=%s",tuner_id,vqec_err2str(err));
        return VQE_MODULE_STATUS_ERROR;
    }

    return VQE_MODULE_STATUS_OK;
}

VQE_MODULE_STATUS VQEC_GetInfo( uint32_t tuner_id,  VQEC_INFO_TYPE type,  VQEC_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO(__FUNCTION__);
    vqec_error_t err = VQEC_OK;
    XDEBUG_TRACE1_1("-VQE_MODULE- tuner_id=%d", tuner_id);

    /* sanity check */
    if (tuner_id >= s_tuners_amount)
    {
        XDEBUG_ERR1_2("-VQE_MODULE- the given tuner_id=%d is >= from the s_tuners_amount=%d",tuner_id, s_tuners_amount);
        return VQE_MODULE_STATUS_ERROR;
    }

    p_info->type = type;
    switch(type)
    {
	case VQEC_INFO_TYPE_IS_RCC_ENABLED:
	    p_info->u.is_rcc_enabled = vqec_ifclient_tuner_is_rcc_enabled(s_tuners[tuner_id].id);
	    XDEBUG_TRACE1_2("-VQE_MODULE- tuner_id=%d p_info->is_rcc_enabled=%d", tuner_id, p_info->u.is_rcc_enabled);
	    break;
	case VQEC_INFO_TYPE_IS_FASTFILL_ENABLED:
	    p_info->u.is_fastfill_enabled = vqec_ifclient_tuner_is_fastfill_enabled(s_tuners[tuner_id].id);
	    XDEBUG_TRACE1_2("-VQE_MODULE- tuner_id=%d p_info->is_fastfill_enabled=%d", tuner_id, p_info->u.is_fastfill_enabled);
	    break;
	case VQEC_INFO_TYPE_INVALID:
	case VQEC_INFO_TYPE_LAST:
	    err = VQE_MODULE_STATUS_ERROR;
	    XDEBUG_ERR1_1("-VQE_MODULE- invalid VQEC_INFO_TYPE tuner_id=%d",tuner_id);
	    break;
    }
    return err;
}

void VQEC_Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO(__FUNCTION__);
    XDEBUG_TRACE1_0("-VQE_MODULE- In");

    /* stop the vqe client thread */
    vqec_ifclient_stop();
    /* deinit vqe client */
    vqec_ifclient_deinit();
}


/*****************************************************************************\
  \VQEC thread creation functions
\*****************************************************************************/

VQE_MODULE_STATUS VQE_MODULE_CreateVQECThread(void)
{
    XDEBUG_DEFINE_FUNC_INFO(__FUNCTION__);
    /*
      Initialize thread params (sets all kinds of flags), 
      and set the stack size and priority of the thread.
     */
    if (SYSTEMUTIL_THR_InitThreadParam(&VQEC_sysutils_thread)
	!= SYSTEMUTIL_STATUS_OK) 
    {
	XDEBUG_ERR1_0("-VQE_MODULE- Failed to Init Thread Param for VQEC thread");
        return VQE_MODULE_STATUS_ERROR;
    }    
    VQEC_sysutils_thread.prio = VQEC_THREAD_PRIO;
    VQEC_sysutils_thread.stacksize = VQEC_THREAD_STACK_SIZE;

    /* create the VQEC thread */
    if (SYSTEMUTIL_THR_Create(&VQEC_sysutils_thread,
                              "VQE_CLIENT",
                              VQE_MODULE_StartFunc,
                              0,
                              NULL/* CTX_Context */)
        != SYSTEMUTIL_STATUS_OK)
    {
        XDEBUG_ERR1_0("-VQE_MODULE- failed to VQEC create thread");
        return VQE_MODULE_STATUS_ERROR;
    }

    XDEBUG_TRACE1_0("-VQE_MODULE- SYSTEMUTIL_THR_Create, for VQE_CLIENT thread succeeded");
    return VQE_MODULE_STATUS_OK;
}

/*****************************************************************************\
  \  Fastfill stuff
\*****************************************************************************/
#ifdef ENABLE_FASTFILL_VQE

/* NOTE: this function is of general use, but meantime used in Fast Fill only.
    It is temporarily ifdefed to Fast Fill, to prevent "defined but not used" warning.
 */
PRVFUNC VQEC_TUNER_INFO *VQE_MODULE_FindTunerById(vqec_tunerid_t id)
{
    VQEC_TUNER_INFO *p_entry;
    int i;

    for (i = 0; i < s_tuners_amount; ++i)
    {
	if (id == s_tuners[i].id)
	{
	    p_entry = &s_tuners[i];
	}
    }
    return p_entry;
}



static void fastFillStartHandler(int32_t context_id, vqec_ifclient_fastfill_params_t *params)
{
    XDEBUG_DEFINE_FUNC_INFO(__FUNCTION__);
    XI64 first_pcr64;
    XLONG first_pcr_hi = 0;
    XULONG first_pcr_lo = 0;
    XULONG first_pcr32 = 0;

    /* validate params */
    XERR_GO(NULL != params);

    /* save first original PCR in different forms */
    xint64_t_to_XI64((xint64_t *)&params->first_pcr, &first_pcr64);
    XI64GetLong(&first_pcr64, &first_pcr_hi, &first_pcr_lo);
    first_pcr32 = (first_pcr_lo >> 1) | ((first_pcr_hi & 1) << 31);

    XDEBUG_TRACE1_6("-VQE_MODULE- fast fill started for tuner id=%d,"
		    " fill_total_time=%d, excess_bandwidth_factor=%d,"
		    " first PCR=(%d, %u) pcr32=%u",
		    context_id, params->fill_total_time, params->excess_bandwidth_factor,
		    first_pcr_hi, first_pcr_lo, first_pcr32);

    /* find the specific subscriber */
    VQEC_TUNER_INFO *p_tuner_info = VQE_MODULE_FindTunerById(context_id);
    XERR_GO(NULL != p_tuner_info);

    /* subscriber found, check if there's a callback to call */
    if (NULL != p_tuner_info->ff_start_cb_pair.cb)
    {
	VQEC_FASTFILL_START_NFY_DATA data;
	data.p_user_data = p_tuner_info->ff_start_cb_pair.p_user_data; /* subscriber's data */

	/* fill the params from VQEC: */
	data.first_pcr64 = first_pcr64;
	data.fill_total_time = params->fill_total_time;
	data.excess_bandwidth_factor = params->excess_bandwidth_factor;

	/* notify the subscriber */
	(p_tuner_info->ff_start_cb_pair.cb)(&data);
    }

XDEBUG_EXIT_POINT:
    return;
}

#endif /* ENABLE_FASTFILL_VQE */
