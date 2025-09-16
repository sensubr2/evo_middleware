%module msl_services %include "typemaps.i" %include "stdint.i" %include "cstring.i" %include "helper.i"

%{
/* Includes the header in the wrapper code */
#include "system_common.h"
#include "system_job.h"
#include "systemobject.h"
#include "systemobject_drmi.h"
#include "systemobject_eoci.h"
#include "systemobject_scsi.h"
#include "systemobject_mssi.h"
#include "systemobject_esi.h"
#include "systemlocator.h"
#include "mcm_common.h"
#include "msm_types.h"
#include "msm_sp.h"
#include "msm_mfs.h"

#include "msl_srv_conn.h"
#include "msl_srv_conn_live.h"
#include "msl_srv_conn_record.h"
#include "msl_srv_conn_play.h"
#include "msl_srv_msm.h"

#include "msl_srv_bem.h"
#include "msl_srv_stream.h"
#include "msl_srv_mdm.h"
#include "sim_mock.h"
#include "msl_srv_rasp.h"
#include "msl_srv_util.h"
#include "msl_srv_sysinit.h"
#include "msl_srv_mfs.h"
#include "msl_srv_parse_pmt.h"
#include "sysinit_api.h"
#include "msl_srv_qos.h"
#include "dms_network.h"
#include "msl_srv_ci_heartbeat.h"
#include "msl_srv_vgdrm.h"
#include "vgc_common.h"
#include "msl_srv_sharedplanner.h"
#include "msl_srv_sfm.h"
#include "msl_srv_acq.h"
#include "msm_import.h"

#include "mscunit.h"
%}
// == Complex Redefines, always keep before other %include ===
// TODO: think how to automated this.
// Statuses 
REDEFINE(SYSTEMOBJECT_STATUS_OK)
REDEFINE(SYSTEMOBJECT_STATUS_NOT_OK)
REDEFINE(SYSTEMOBJECT_STATUS_PROPERTY_NOT_SET)

REDEFINE(SYSTEMLOCATOR_STATUS_OK)
REDEFINE(SIM_DEVICEMAN_STATUS_OK)
REDEFINE(SIM_DELIVERY_STATUS_OK)

REDEFINE(MSL_SRV_STATUS_OK)
REDEFINE(MSL_SRV_STATUS_NOT_OK)

REDEFINE(MSM_SP_STATUS_OK)
REDEFINE(MSM_NETWORK_STATUS_OK)
REDEFINE(MSM_IMPORT_STATUS_OK)
REDEFINE(MSM_MFS_STATUS_OK)

// system objects used
REDEFINE(SYSTEMOBJECT_TYPE_SCI)
REDEFINE(SYSTEMOBJECT_TYPE_MSCI)
REDEFINE(SYSTEMOBJECT_TYPE_SDSI)
REDEFINE(SYSTEMOBJECT_TYPE_CASI)
REDEFINE(SYSTEMOBJECT_TYPE_PSI)

REDEFINE(SYSTEMOBJECT_DRMI_USAGE_PLAYBACK)
REDEFINE(SYSTEMOBJECT_DRMI_USAGE_REVIEW_BUFFER_PLAYBACK)
REDEFINE(SYSTEMOBJECT_DRMI_USAGE_RECORDING)
REDEFINE(SYSTEMOBJECT_DRMI_USAGE_LIVE)
REDEFINE(SYSTEMOBJECT_DRMI_PROPID_BA_EVENT_ID)
REDEFINE(SYSTEMOBJECT_DRMI_PROPID_I_PROVIDER_ID)
REDEFINE(SYSTEMOBJECT_DRMI_PROPID_DRM_SOURCE_ENCRYPTION)
REDEFINE(SYSTEMOBJECT_DRMI_ENCRYPTION_CLEAR)


#ifndef NO_WP1720
REDEFINE(SYSTEMOBJECT_DRMI_PROPID_I_SECURE_SESSION_IDENTIFIER_SIZE)
REDEFINE(SYSTEMOBJECT_DRMI_PROPID_I_SECURE_SESSION_IDENTIFIER_TYPE)
REDEFINE(SYSTEMOBJECT_DRMI_SESSION_IDENTIFIER_TYPE_SESSION_TYPE)
REDEFINE(SYSTEMOBJECT_DRMI_PROPID_BLOB_SECURE_SESSION_IDENTIFIER)
REDEFINE(SYSTEMOBJECT_DRMI_SESSION_IDENTIFIER_ID_DEFAULT_TYPE)
#endif /* NO_WP1720 */

REDEFINE(SYSTEMOBJECT_CDSI_PROPID_I_FREQUENCY)
REDEFINE(SYSTEMOBJECT_CDSI_PROPID_I_MODULATION)
REDEFINE(SYSTEMOBJECT_CDSI_PROPID_I_SYMBOL_RATE)
REDEFINE(SYSTEMOBJECT_CDSI_PROPID_I_INVERSION)
REDEFINE(SYSTEMOBJECT_TYPE_CDSI)

REDEFINE(SYSTEMOBJECT_EOCI_PROPID_I_TYPE)
REDEFINE(SYSTEMOBJECT_TYPE_EOCI)
REDEFINE(SYSTEMOBJECT_EOCI_BEGINNING_OF_CONTENT)
REDEFINE(SYSTEMOBJECT_EOCI_NOT_EDGE_OF_CONTENT)
REDEFINE(SYSTEMOBJECT_EOCI_END_OF_CONTENT)

REDEFINE(SYSTEMOBJECT_TYPE_SCSI)
REDEFINE(SYSTEMOBJECT_SCSI_PROPID_I_AUDIO_STREAM_CHANGE_REASON)
REDEFINE(SYSTEMOBJECT_SCSI_STREAM_REASON_TYPE_USER_CHANGE)
REDEFINE(SYSTEMOBJECT_SCSI_STREAM_REASON_TYPE_EVENT_CHANGE)
REDEFINE(SYSTEMOBJECT_SCSI_STREAM_REASON_TYPE_PMT_CHANGE)
REDEFINE(SYSTEMOBJECT_SCSI_IA_COMPONENT_IDS_MAX)
REDEFINE(SYSTEMOBJECT_SCSI_PROPID_IA_COMPONENT_IDS)
REDEFINE(SYSTEMOBJECT_ESI_PROPID_I_COMPONENT_ID)
REDEFINE(SYSTEMOBJECT_ESI_PROPID_I_ESTPID)

REDEFINE(SYSTEMOBJECT_PSI_BA_MAX_BYTES)

REDEFINE(SYSTEMOBJECT_TYPE_MSSI)
REDEFINE(SYSTEMOBJECT_MSSI_PROPID_I_TYPE)
REDEFINE(SYSTEMOBJECT_MSSI_PROPID_I_REASON)
REDEFINE(SYSTEMOBJECT_MSSI_TYPE_STREAMING_FREEZED)
REDEFINE(SYSTEMOBJECT_MSSI_TYPE_STREAMING_RESUMED)
REDEFINE(SYSTEMOBJECT_MSSI_TYPE_STREAMING_STOPPED)

REDEFINE(SYSTEMOBJECT_TYPE_ESI)
REDEFINE(SYSTEMOBJECT_ESI_PROPID_I_TYPE)
REDEFINE(SYSTEMOBJECT_ESI_STREAM_TYPE_AC3_AUDIO)
REDEFINE(SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_4_AUDIO)
REDEFINE(SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_AAC)
REDEFINE(SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_1_AUDIO)
REDEFINE(SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_AUDIO)
                              
REDEFINE(SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_1_VIDEO)
REDEFINE(SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_VIDEO)
REDEFINE(SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_4_VIDEO)

REDEFINE(SYSTEMLOCATOR_PROPID_S_URI)
REDEFINE(SYSTEMLOCATOR_PROTOCOL_LOCAL)
REDEFINE(SYSTEMLOCATOR_TYPE_NETWORK_SOURCE)
REDEFINE(SYSTEMLOCATOR_PROPID_S_DESTINATION_IP_ADDRESS)
REDEFINE(SYSTEMLOCATOR_PROPID_S_CONTENT_URI)
REDEFINE(SYSTEMLOCATOR_NULL_HANDLE)

#ifndef NO_WP2267
REDEFINE(MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP)
REDEFINE(SYSTEMOBJECT_TYPE_TXI)
REDEFINE(SYSTEMOBJECT_TXI_PROPID_I_TRANSCODING_PROFILE_ID)
#endif

#ifndef NO_WP1720
REDEFINE(SYSTEMOBJECT_TYPE_EABR)
REDEFINE(SYSTEMOBJECT_EABR_PROPID_BA_ASSET_ID)
REDEFINE(SYSTEMOBJECT_EABR_NUM_BYTE_ARRAYS)
REDEFINE(SYSTEMOBJECT_EABR_BA_MAX_BYTES)

REDEFINE(VGC_DEFAULT_AUTHENTICATION_URL_TYPE)
#endif /* NO_WP1720 */
REDEFINE(SYSTEMOBJECT_TYPE_ABRDSI)
#ifndef NO_WP1337
REDEFINE(SYSTEMOBJECT_TYPE_DTI)
REDEFINE(SYSTEMOBJECT_DTI_PROPID_I_MC_DISPLAY_TARGET)
#endif /* NO_WP1337 */

REDEFINE(SYSTEMOBJECT_TYPE_IPTVDSI)

#ifndef NO_WP1725
REDEFINE(SYSTEMOBJECT_EABR_PROPID_BA_HFECM)
REDEFINE(SYSTEMOBJECT_EABR_BA_HFECM_MAX_BYTES)

REDEFINE(SYSTEMOBJECT_DRMI_PROPID_BA_HFECM)
#endif /* NO_WP1725 */

// MCM States
REDEFINE(MCM_MEDIACONN_STATE_MASK)
REDEFINE(MCM_MEDIACONN_STATE_SUBSTATE_MASK)
REDEFINE(MCM_MEDIACONN_STATE_IS_ACTIVE)
REDEFINE(MCM_MEDIACONN_STATE_BASE)
REDEFINE(MCM_MEDIACONN_STATE_PREPARE)
REDEFINE(MCM_MEDIACONN_STATE_RUN)
REDEFINE(MCM_MEDIACONN_STATE_STOP)
REDEFINE(MCM_MEDIACONN_STATE_FREE)
REDEFINE(MCM_MEDIACONN_STATE_INITIAL)
REDEFINE(MCM_MEDIACONN_STATE_OPENED)
REDEFINE(MCM_MEDIACONN_STATE_CLOSED)
REDEFINE(MCM_MEDIACONN_STATE_PENDING)
REDEFINE(MCM_MEDIACONN_STATE_FAILED)
REDEFINE(MCM_MEDIACONN_STATE_PREPARING)
REDEFINE(MCM_MEDIACONN_STATE_PREPARING_PEND)
REDEFINE(MCM_MEDIACONN_STATE_PREPARING_AUTORESTART)
REDEFINE(MCM_MEDIACONN_STATE_PREPARING_AUTORESTART_STOPPED)
REDEFINE(MCM_MEDIACONN_STATE_PREPARED)
REDEFINE(MCM_MEDIACONN_STATE_STARTING)
REDEFINE(MCM_MEDIACONN_STATE_RUNNING)
REDEFINE(MCM_MEDIACONN_STATE_STOPPING)
REDEFINE(MCM_MEDIACONN_STATE_SUSPENDING)
REDEFINE(MCM_MEDIACONN_STATE_SUSPENDING_AUTORESTART)
REDEFINE(MCM_MEDIACONN_STATE_STOPPED)
REDEFINE(MCM_MEDIACONN_STATE_SUSPENDED)
REDEFINE(MCM_MEDIACONN_STATE_SUSPENDED_AUTORESTART)
REDEFINE(MCM_MEDIACONN_STATE_FREEING)
REDEFINE(MCM_MEDIACONN_STATE_FREEING_TO_PENDING)
REDEFINE(MCM_MEDIACONN_STATE_FREEING_AUTORESTART)
REDEFINE(MCM_MEDIACONN_STATE_FREEING_AUTORESTART_STOPPED)
REDEFINE(MCM_MEDIACONN_STATE_FREED)

REDEFINE(MCM_MEDIACONN_TYPE_PLAY_FROM_HORIZONTAL_FILE)
REDEFINE(MCM_MEDIACONN_TYPE_LIVEVIEWING)
REDEFINE(MCM_MEDIACONN_TYPE_RECORDING)
REDEFINE(MCM_MEDIACONN_TYPE_PLAYBACK)
REDEFINE(MCM_MEDIACONN_TYPE_LIVE_TO_HTTP)
REDEFINE(MCM_MEDIACONN_TYPE_STREAM_FROM_HTTP)
REDEFINE(MCM_MEDIACONN_TYPE_PLAY_TO_HTTP)
REDEFINE(MCM_MEDIACONN_TYPE_OTT_ABR_LIVE)
REDEFINE(MCM_MEDIACONN_TYPE_OTT_ABR_VOD)
REDEFINE(MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP)
REDEFINE(MCM_MEDIACONN_TYPE_PLAY_NFF_TO_HTTP)
REDEFINE(MCM_MEDIACONN_TYPE_BDL_RECORDING)
#ifndef NO_WP2224
REDEFINE(MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAMING_VOD)
#endif
#ifndef NO_WP2225
REDEFINE(MCM_MEDIACONN_TYPE_SEGMENTED_DOWNLOAD)
#endif

REDEFINE(MCM_MEDIACONN_TYPE_IPTV_LIVE)

//MSL Redfines
REDEFINE(SPLICING_EVENT_MASK)
REDEFINE(NON_PID_EVENT_MASK)
REDEFINE(EVENT_SCRAMBLING_MASK)
// MSL_QOS
REDEFINE_STRING(MSL_SRV_QOS_ANY_IP)
REDEFINE_STRING(MSL_SRV_QOS_ANY_PORT)
// ===========================================================

%rename("%(strip:[MSL_SRV_])s", %$isfunction) ""; // Strip API headers from functions

%include "system_common.h"
%include "system_job.h"
%include "system_exception.h"
%include "mcm_common.h"
%include "msl_srv_msm.h"

%apply unsigned int *OUTPUT { uint32_t * };
%apply unsigned int *OUTPUT { uint16_t * };
%apply unsigned int *OUTPUT { SYSTEMOBJECT_HANDLE * };
%apply unsigned int *OUTPUT { SYSTEMLOCATOR_Handle * };
%apply char * {uint8_t *}

%include "sysinit_api.h"
/* output_pointer_arg( uint32_t *int_array , SWIGTYPE_p_unsigned_int); */
%apply SWIGTYPE * { uint32_t *int_array };
output_withsize( uint8_t *byte_array, uint32_t *array_size );
%include "systemobject.h"
%include "systemobject_common.h"
%include "systemobject_sdsi.h"

%include "systemlocator.h"
%include "msl_srv_stream.h"
%include "systemtime.h"

%apply unsigned int *OUTPUT { MCM_MEDIACONN_SESSION * };
%apply unsigned int *OUTPUT { MSM_INDEXER_HANDLE  * };
%apply long long { xint64_t };
%apply unsigned int { MSM_INDEXER_HANDLE };
%include "msl_srv_conn.h"

%apply unsigned int *OUTPUT { SYSTEM_EXCEPTION_Type * };
%apply unsigned int *OUTPUT { MCM_MEDIACONN_HANDLE * };
%apply unsigned int *OUTPUT { SYSTEMOBJECT_HANDLE * };
%include "msl_srv_conn_live.h"

%apply unsigned int *OUTPUT { MSL_SRV_STREAM_SVL * };
%include "msl_srv_conn_record.h"

%import "bem_oc.h"
%apply unsigned int *OUTPUT { BEM_OC_OUTPUT_CONNECTION_Handle * };
%apply unsigned int *OUTPUT { SYSTEMLOCATOR_Handle * };
%apply unsigned int *OUTPUT { BEM_OC_AUDIO_TRACK_Handle * };
%apply unsigned int *OUTPUT { BEM_OC_OUTPUT_PLANE_Handle * };
%include "msl_srv_bem.h"



//for JOB_CONCURRENT_INFO
%include "mdm_common.h"
%include "mdm_resource.h"

%include "msl_srv_mdm.h"


output_withsize_reverse(uint32_t*  patLength, uint8_t*  patPayload);
output_withsize_reverse(uint32_t*  pmtLength, uint8_t*  pmtPayload);
%include "sim_mock.h"

%import "msm_rasp.h"
%include "msl_srv_rasp.h"
%apply bool *OUTPUT { bool * }; 
%cstring_bounded_output( char * ip_address, 46);
%include "msl_srv_util.h"

%apply int *OUTPUT { SYSINIT_API_ActivityState * };
%include "msl_srv_sysinit.h"

%apply long long { xint64_t };

%include "msm_mfs.h"
%apply unsigned int *OUTPUT { MSM_MFS_SHREC_STATE * };

%apply unsigned int *OUTPUT { MSM_MFS_SHREC_HANDLE * };
%apply unsigned int *OUTPUT { MSM_MFS_VFILE_HANDLE * };
%apply long long *OUTPUT { xint64_t  * };
%include "msl_srv_mfs.h"
%include "msm_sp.h"
%include "msm_types.h"

%apply int *OUTPUT { int32_t  *pSpeed};
%include "msl_srv_conn_play.h"
%include "msl_srv_msm.h"

%include "msl_srv_parse_pmt.h"

%include "msl_srv_qos.h"

%include "dms_network.h"

%include "msl_srv_ci_heartbeat.h"

%import "vgc_in.h"
%import "vgc_cfg.h"
%import "vgc_drm.h"
%import "vgc_drm_status.h" 
output_withsize_reverse(uint32_t*  license_blob_size, uint8_t*  license_blob);
output_withsize_reverse(uint32_t*  license_id_size, uint8_t*  license_id);
%apply unsigned int *OUTPUT { VGC_DRM_HANDLE * };
%apply unsigned int *INOUT { SYSTEMOBJECT_HANDLE *drmi_in_out };
%include "msl_srv_vgdrm.h"

/* MSL_SRV_SP_WaitForNetwork */ 
%typemap(arginit) HTTPSERVER_API_Connection_t {
   $1 = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
}
%typemap (in,numinputs=0) HTTPSERVER_API_Connection_t * (void *temp)
{
    $1 = &temp;
}

%typemap (argout, noblock=1) HTTPSERVER_API_Connection_t *
{
    %append_output(PyCObject_FromVoidPtr((void*)*$1, NULL));
}

%typemap (in) HTTPSERVER_API_Connection_t
{
    if (PyCObject_Check($input))
    {
        $1 = PyCObject_AsVoidPtr($input);
    }
}


%cstring_bounded_output( char *pIp, 30);
%cstring_bounded_output(  char *pUri,  64);

/*  MSL_SRV_SP_GetSharedPlannerServerPort */
%cstring_bounded_output( char * port, 46);

%include "msl_srv_sharedplanner.h"

%include "msl_srv_sfm.h"

%include "msm_acq.h"
uint8_bounded_output( uint8_t * indexPath, MSM_IMPORT_MAX_PATH_BUFFER_SIZE);
%include "msm_import.h"
%include "msl_srv_acq.h"
%include "mscunit.h"

%{
#define PY_CHECK_ERROR(x) \
       if (x==NULL && PyErr_Occurred()) { \
            PyErr_Print(); \
            goto error; \
       }

extern DIAG_LOG_uiSegmentId_t MslSrvDiagSegmentId;
/* This function matches the prototype of a normal C callback
   function for our widget. However, the clientdata pointer
   actually refers to a Python callable object. */

static void PY_MSM_IMPORT_STATUS_CALLBACK(MSM_IMPORT_SESSION_HANDLE sessionHandle, 
    MSM_IMPORT_SESSION_STATUS status, 
    const void * privateData)
{
    
    PyObject *func = NULL;
    PyObject *result = NULL;

    DIAG_DECLARE_FUNCTION ("PY_MSM_IMPORT_STATUS_CALLBACK");

    func = (PyObject *) privateData;
    PyGILState_STATE gil = PyGILState_Ensure();
    
    DIAG_LOG_INFO (MslSrvDiagSegmentId, ("func=0x%08X", func));
    result = PyObject_CallFunction(func, "(ii)", sessionHandle, status);
    DIAG_LOG_INFO (MslSrvDiagSegmentId, ("result=0x%08X", result));
    
    PY_CHECK_ERROR(result);

error:
    Py_XDECREF(result);

    PyGILState_Release(gil);
}

/* This function adds a new Python function object as a callback object */
static SYSTEM_STATUS pyMSM_IMPORT_StartProcessIndex(MSM_IMPORT_SESSION_HANDLE sessionHandle, PyObject *PyFunc) {
    SYSTEM_STATUS status = MSL_SRV_STATUS_OK;

    PyObject *mod = NULL, *modname = NULL, *func = NULL, *mdict = NULL,  *result=NULL;

    DIAG_DECLARE_FUNCTION ("pyMSM_IMPORT_StartProcessIndex");

    PyGILState_STATE gil = PyGILState_Ensure();

    modname = PyString_FromString("rpyc");
    mod = PyImport_Import(modname);
    PY_CHECK_ERROR(mod);
        
    mdict = PyModule_GetDict(mod);
    PY_CHECK_ERROR(mdict);

    func = PyDict_GetItemString(mdict, "async");
    PY_CHECK_ERROR(func);

    result = PyObject_CallFunction(func, "(O)", PyFunc);
    PY_CHECK_ERROR(result);

    Py_INCREF(result);
    PyGILState_Release(gil);

    status = MSM_IMPORT_StartProcessIndex( sessionHandle, PY_MSM_IMPORT_STATUS_CALLBACK, (void *) result);
    return status;

error:
    PyGILState_Release(gil);

    return MSL_SRV_STATUS_NOT_OK;
}

%}

%{
static void PY_MSM_IMPORT_SCI_CALLBACK (MSM_IMPORT_SESSION_HANDLE sessionHandle,
                                          SYSTEMOBJECT_HANDLE sci_object_handle,
                                          const void * privateData,
                                          SYSTEMOBJECT_HANDLE *p_prmt_object_handle,
                                          bool *bSciCorrectable)
{
  
    PyObject *func = NULL;
    PyObject *result = NULL;
    PyObject *result2 = NULL;

    DIAG_DECLARE_FUNCTION ("PY_MSM_IMPORT_SCI_CALLBACK");

    func = (PyObject *) privateData;
    PyGILState_STATE gil = PyGILState_Ensure();

    DIAG_LOG_INFO (MslSrvDiagSegmentId, ("func=0x%08X", func));
    result = PyObject_CallFunction(func, "(ii)", sessionHandle, sci_object_handle);
    PY_CHECK_ERROR(result);
    DIAG_LOG_INFO (MslSrvDiagSegmentId, ("result=0x%08X", result));

    result2 = PyObject_GetAttrString(result, "value");

    PY_CHECK_ERROR(result2);

    if(!PyArg_ParseTuple(result2, "ii", p_prmt_object_handle, bSciCorrectable))
    {
        DIAG_LOG_ERROR (MslSrvDiagSegmentId, ("failed to call func.value"));
    }
    DIAG_LOG_INFO (MslSrvDiagSegmentId, ("result2=0x%08X", result2));

error:
    Py_XDECREF(result);
    Py_XDECREF(result2);
    PyGILState_Release(gil);

    return;
}

static SYSTEM_STATUS pyMSM_IMPORT_SetSciCallback(MSM_IMPORT_SESSION_HANDLE sessionHandle, PyObject *PyFunc) {
    SYSTEM_STATUS status;

    PyObject *mod=NULL, *modname=NULL, *func=NULL, *mdict=NULL, *result=NULL;

    DIAG_DECLARE_FUNCTION ("pyMSM_IMPORT_SetSciCallback");

    PyGILState_STATE gil = PyGILState_Ensure();

    modname = PyString_FromString("rpyc");
    mod = PyImport_Import(modname);
    PY_CHECK_ERROR(mod);

    mdict = PyModule_GetDict(mod);
    PY_CHECK_ERROR(mdict);

    func = PyDict_GetItemString(mdict, "timed");
    PY_CHECK_ERROR(func);
    /* warp it with 2sec async timeout*/
    result = PyObject_CallFunction(func, "(Oi)", PyFunc, 2);
    PY_CHECK_ERROR(result);
    DIAG_LOG_INFO (MslSrvDiagSegmentId, ("result=0x%08X", result));

    Py_INCREF(result);
    PyGILState_Release(gil);

    status = MSM_IMPORT_SetSciCallback( sessionHandle, PY_MSM_IMPORT_SCI_CALLBACK, (void *) result);
    return status;

error:
    PyGILState_Release(gil);

    return MSL_SRV_STATUS_NOT_OK;

}

%}

%typemap(in) PyObject *PyFunc {
  if (!PyCallable_Check($source)) {
      PyErr_SetString(PyExc_TypeError, "Need a callable object!");
      return NULL;
  }
  $target = $source;
}

// Our new python callback registration function.  Note the use of 
// a typemap to grab a PyObject.
SYSTEM_STATUS pyMSM_IMPORT_SetSciCallback(MSM_IMPORT_SESSION_HANDLE sessionHandle, PyObject *PyFunc);
SYSTEM_STATUS pyMSM_IMPORT_StartProcessIndex(MSM_IMPORT_SESSION_HANDLE sessionHandle, PyObject *PyFunc);

STRINGIFY(SYSTEMJOB_TYPE_)
STRINGIFY(SYSTEM_EXCEPTION_TYPE_)
STRINGIFY(MSL_SRV_STATUS_)
STRINGIFY(MSM_SP_STATUS_)
STRINGIFY(MSM_IMPORT_SESSION_STATUS_)

/* CALL_LOGGER(self) */
