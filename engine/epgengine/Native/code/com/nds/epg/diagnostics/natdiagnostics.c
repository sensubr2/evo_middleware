/******************************************************************************
*			Copyright (c) 2006		 : NDS - News Digital Systems			  *
*																			  *
*			 P R O P R I E T A R Y		 C O N F I D E N T I A L			  *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd. 	  *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*																			  *
*  Project Name 	   :  VMEngine											  *
*  Task/Module Name    :  Native part of XTV Diagnostics Module 			  *
*  File Name		   :  natDiagnostics.h									  *
*  Author			   :  Ramaraj Bijur 									  *
*  Originated		   :													  *
*																			  *
*  Description		   :  Interface to deal with EPG XTV Diagnostics		  *
*					   :													  *
*																			  *
*******************************************************************************
*																			  *
*  Last Modification  (Ref. PVCS for Modification History)					  *
*  -------------------------------------------------------					  *
*  $Revision:   1.6  $$Author:   surendras  $$Date:   Nov 08 2006 16:23:22  $ *
*																			  *
******************************************************************************/
/* System common headers */
#include "type.h"
#include "device.h"

/* XTV related Header files */
#include "xtv1_037.h"
#ifdef FEATURE_MR_DVR_SERVER
#include "ara_server.h"
#endif

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apidlddg.h"
#include "apigui.h"
#include "apisienq.h"
#include "apimodem.h"
#include "api_cmm.h"
#include "apicontext.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "appmgr.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"
#ifdef FEATURE_SWM_SUPPORT
#include "apiftm.h"
#endif /* FEATURE_SWM_SUPPORT */
#include "apidld.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "parental.h"
#include "videoguard.h"
#include "transportstream.h"
#include "storage.h"
#include "dvbsim.h"
#include "stream.h"
#include "favourites.h"
#include "onsim.h"
#include "eitschscanstore.h"
#include "diagnostics.h"
#ifdef FEATURE_REPORT_STB_PUBLIC_IP
#include "subscribermanagement.h"
#endif /* FEATURE_REPORT_STB_PUBLIC_IP */
#include "girgit.h"
#include "dcssprgm.h"
#ifdef FEATURE_GIRGIT_MANAGER
#include "gimtypes.h"
#include "gimapi.h"
#endif
/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "jni.h"
#include "natdiagnostics.h"
#include "natlocator.h"
#include "natutil.h"
#include "nathd.h"
#include "applog.h"
#include "nattransportstream.h"
#ifdef FEATURE_CHANNEL_SEGMENTATION
#include "channelsegmentation.h"
#endif /*FEATURE_CHANNEL_SEGMENTATION*/

#ifdef FEATURE_STANDARD_JNI
static NatEnv* gEnv_HardwareDiagnostics = NULL;
#endif

#ifdef FEATURE_PROXIMITY_SUPPORT
static PROXIMITY_DIAGNOSTICS_DATA f_prox_diagnostics_data = {0};
#endif

/* CMDC Server Status callback members */
static  jobject      f_cmdcDiagCallbackObj		= 0;
static  NAT_METHOD f_ptrCmdcDiagCallbackMeth	= NULLVAL;

/* Static functions */
#ifdef FEATURE_HDSUPPORT
static STATUS
    SerialiseEDIDDiagnostics(_in_ NatEnv* env, _in_ EEDID_DIAGS* eedid_diags, _in_ jobject jobjEDIDDiagnostics);
#endif

#ifdef FEATURE_GIRGIT_MANAGER
static STATUS
    SerialiseGirigtDiagnostics(_in_ NatEnv * env, _in_ GiM_DIAGNOSTICS* girigt_diags, _in_ jobject jobjGirgitDiagnostics);
#endif

static void
    SerialiseABRDiagnostics(_in_ NatEnv *env, _in_ jobject jABRDiagImplObj,
         _in_ CORE_ABR_DIAGNOSTIC_INFO *abr_diag_info, _in_ STATUS status);

#ifdef FEATURE_AMS
static STATUS SerialiseAMSDiagnosticsInfo(_in_ NatEnv *env, _in_ AMS_DIAGNOSTICS_INFO ams_info, _out_ jobject jAMSDiagObj);
#endif /* FEATURE_AMS */

static STATUS SerialiseNwDevInfo(_in_ NatEnv *env, _in_ NETWORK_DEVICE_INFO nw_dev_info, _out_ jobject jNwDevInfoObj);
static STATUS SerialiseModemConfigParams(_in_ NatEnv *env, _in_ NETWORK_DEVICE_INFO nw_dev_info,_out_ jobject jUsbModemCfgObj);

#ifdef FEATURE_DRM_SUPPORT
static STATUS
    SerialiseDRMDiagnostics(NatEnv *env, jobject jDRMDiagImplObj,
                                                                  CADRM_DIAGNOSTIC_PARAMETER *diag_info );
#endif

static STATUS SerialiseDeliveryDescType(_in_ NatEnv *env, _in_ jint jDelDescType, _out_ jobject jDeliveryDescType);

#ifdef FEATURE_PROXIMITY_SUPPORT
static void SerializeDomainDeviceProximityInfoArray(NatEnv *env, jobjectArray jDomainList, PROXIMITY_DIAGNOSTICS_DATA* proximity_info);
#endif

static STATUS MapDeliveryTagToJniDeliveryTag(UBYTE del_desc_tag, jint *jDelDescType);

#ifdef FEATURE_MEDIA_GATEWAY
static STATUS SerializeMediaGatewayDiagnostics(_in_ NatEnv *env,
    _in_ jobject jMediaGatewayDiagnostics, _in_ MEDIAGATEWAY_DIAG_INFO *mgw_diag_info);
#endif

#ifdef FEATURE_SWM_SUPPORT
static void SerialiseSwmdiagnostics(_in_ NatEnv *env,
    _in_ DIAGNOSTICS_SWM *swm_info, _out_ jobject jSwmObj);
static void SerialiseTunerStateInfo(_in_ NatEnv *env,
    _in_ SWM_TUNER_STATE_INFO *tuner_state_info, _out_ jobject jTunerStateObj);
#endif /* FEATURE_SWM_SUPPORT */

#ifdef FEATURE_IP_CMDC_CLIENT
static STATUS  NotifyJava_CMDCServerStatus(UBYTE serverStatus);
#endif /* FEATURE_IP_CMDC_CLIENT */


#ifdef FEATURE_NETFLIX_APP
static STATUS SerializeNetflixDiagnostics(_in_ NatEnv *env, jobject jNetflixDiagnostics,
                                                      _in_ DIAGNOSTICS_NETFLIX *netflix_diag_info);
#endif /* FEATURE_NETFLIX_APP */

#ifdef FEATURE_FP_MONITORING
static STATUS SerializeFPMonitorDiagnostics(_in_ NatEnv *env,
    _in_ jobject jFPMonitorDiagImplObj, _in_ const FP_MONITOR_DIAGNOSTICS_INFO *fp_diag_info);
#endif /* FEATURE_FP_MONITORING */

#ifdef FEATURE_CHANNEL_SEGMENTATION
static STATUS SerialiseChannelSegmentationDiagnosticsInfo(
                     _in_ NatEnv *env, _out_ jobject jChannelSegmentationDiagnostics,
                     _in_ CS_DIAGNOSTICS_INFO *cs_diagnostics);
#endif /*FEATURE_CHANNEL_SEGMENTATION*/

/*	  Converts a DOWNLOAD_ERROR structure to JNI_DOWNLOAD_ERROR type */

static STATUS
	SerialiseDownloadError(NatEnv *env, const DOWNLOAD_ERROR* error, JNI_DOWNLOAD_ERROR* jError)
	{
		STATUS status = ERROR;

		if (error != NULL)
		{
			jError->errorLevel 	=	(jint)error->errorLevel 	;
			jError->errorNumber	=	(jint)error->errorNumber	;
			jError->errorType		=	(jint)error->errorType		;
			jError->errorCount 	=	(jint)error->errorCount 	;
			jError->errorText		=	JavaByteArrayFromCByteArray(env, (UBYTE *)(error->errorText));

			status = OK;
		}
		return status;

	}

/*	Converts a DIAGNOSTICS_SOFTWARE_DOWNLOAD structure to JNI_SOFTWARE_DOWNLOAD_DIAGNOSTICS */

static STATUS
	SerialiseSoftwareDownloadDiagnostics(NatEnv *env, const DIAGNOSTICS_SOFTWARE_DOWNLOAD* diagnostics, jobject jobjDownloadDiagnostics)
{
	STATUS status = ERROR;
	JNI_SOFTWARE_DOWNLOAD_DIAGNOSTICS_REF jDownloadDiagnostics = NULLVAL;
	JNI_DOWNLOAD_ERROR_REF jni_download_error	= NULLVAL;
	JNI_DOWNLOAD_ERROR jni_temp_download_error = {0};
	jobject downloadErroObj = 0;

	jDownloadDiagnostics = (JNI_SOFTWARE_DOWNLOAD_DIAGNOSTICS_REF) NAT_GET_OBJREF(env, jobjDownloadDiagnostics);
	if ((diagnostics != NULL) && (jDownloadDiagnostics != NULLVAL))
	{
		NAT_SET_INT(env, jDownloadDiagnostics, downloadStatus, (jint)diagnostics->downloadStatus);
		NAT_SET_INT(env, jDownloadDiagnostics, percentageCompleted, (jint)diagnostics->percentageCompleted);
		NAT_SET_INT(env, jDownloadDiagnostics, newVersion, (jint)diagnostics->newVersion);

		NAT_SET_LONG_FROM_CINT(env, jDownloadDiagnostics, startTime, diagnostics->startTime);
		NAT_SET_LONG_FROM_CINT(env, jDownloadDiagnostics, endTime, diagnostics->endTime);

		downloadErroObj = (NAT_GET_OBJECT(env, jDownloadDiagnostics, Error, "Lcom/nds/epg/diagnostics/DownloadError;"));
		jni_download_error = (JNI_DOWNLOAD_ERROR_REF) NAT_GET_OBJREF(env, downloadErroObj);
		if (jni_download_error != NULLVAL)
		{
	        SerialiseDownloadError(env, (const DOWNLOAD_ERROR*)&(diagnostics->error), &jni_temp_download_error);
			jni_download_error = (JNI_DOWNLOAD_ERROR_REF) NAT_GET_OBJREF(env, downloadErroObj);
			NAT_SET_INT(env, jni_download_error, errorLevel, jni_temp_download_error.errorLevel);
			NAT_SET_INT(env, jni_download_error, errorNumber, jni_temp_download_error.errorNumber);
			NAT_SET_INT(env, jni_download_error, errorType, jni_temp_download_error.errorType);
			NAT_SET_INT(env, jni_download_error, errorCount, jni_temp_download_error.errorCount);
			NAT_SET_OBJECT(env, jni_download_error, errorText, "[B", jni_temp_download_error.errorText);
	    }
	status = OK;
	}
    return status;
}

/* Converts a DIAGNOSTICS_VERSION structure to JNI_VERSION_DIAGNOSTICS	*/

static STATUS
	SerialiseVersion(NatEnv *env, const DIAGNOSTICS_VERSION* version, JNI_VERSION_DIAGNOSTICS* jVersion)
	{
		STATUS status = ERROR;
		USHORT	len   = 0;

		/* Get the date(long) from the version data structure	*/
		if (jVersion != NULL)
		{

			NAT_SET_LONG_VAL(jVersion->date, 0, version->date);
			/* Get the version id(string) from the version data structure*/
			status = ENGAPIAppBaseStrLen((UBYTE *)version->id, &len);
			if(status == OK)
			{
				jVersion->id = JavaByteArrayFromCDataArray(env, (UBYTE *)(version->id),(ULONG)len);
			}
		}
		return status;
	}

/* Converts a DIAGNOSTICS_CA structure to JNI_CA_DIAGNOSTICS */

static STATUS
	SerialiseCADiagnostics(NatEnv *env, const DIAGNOSTICS_CA* diagnostics, jobject jobjCADiagnostics)
{
    STATUS status = ERROR   ;
    JNI_VERSION_DIAGNOSTICS_REF jni_version = NULLVAL       ;
    jstring jtemp = 0;
    JNI_VERSION_DIAGNOSTICS jni_temp_version = {0};
    JNI_CA_DIAGNOSTICS_REF jCADiagnostics = (JNI_CA_DIAGNOSTICS_REF)NAT_GET_OBJREF(env, jobjCADiagnostics);
    jobject versionInfoObj = 0;

    if ((diagnostics != NULL) && (jCADiagnostics != NULLVAL))
    {

        NAT_SET_LONG_FROM_CINT(env, jCADiagnostics, cardID, diagnostics->cardID);
        NAT_SET_LONG_FROM_CINT(env, jCADiagnostics, masterCardID, diagnostics->masterCardID);
        NAT_SET_INT(env, jCADiagnostics, cardIDCheckDigit, (jint)diagnostics->cardIDCheckdigit);
        NAT_SET_INT(env, jCADiagnostics, masterCardIDCheckDigit, (jint)diagnostics->masterCardIDCheckdigit);
        NAT_SET_INT(env, jCADiagnostics, bouquetID, diagnostics->bouquetID);
           /* Get the Card Version */
        SerialiseVersion(env, (const DIAGNOSTICS_VERSION*)&(diagnostics->cardVersion), &jni_temp_version);
        jCADiagnostics = (JNI_CA_DIAGNOSTICS_REF)NAT_GET_OBJREF(env, jobjCADiagnostics);

        versionInfoObj = NAT_GET_OBJECT(env, jCADiagnostics, cardVersion, "Lcom/nds/epg/diagnostics/VersionInfo;");

        jni_version = (JNI_VERSION_DIAGNOSTICS_REF) NAT_GET_OBJREF(env, versionInfoObj);
        if (jni_version != NULLVAL)
        {
            NAT_SET_LONG(env, jni_version, date, jni_temp_version.date);
            NAT_SET_OBJECT(env, jni_version, id, "[B", jni_temp_version.id);
        }
        jtemp = JavaByteArrayFromCByteArray(env, (UBYTE*)(diagnostics->cardVersionString));

        jCADiagnostics = (JNI_CA_DIAGNOSTICS_REF)NAT_GET_OBJREF(env, jobjCADiagnostics);
        if (jCADiagnostics != NULLVAL)
        {
            NAT_SET_OBJECT(env, jCADiagnostics, cardVersionString, "[B", jtemp);
            /* Get the CA Version */
            SerialiseVersion(env, (const DIAGNOSTICS_VERSION*)&(diagnostics->CAVersion), &jni_temp_version);
            jCADiagnostics = (JNI_CA_DIAGNOSTICS_REF)NAT_GET_OBJREF(env, jobjCADiagnostics);

            versionInfoObj = NAT_GET_OBJECT(env, jCADiagnostics, VideoGuardVersion, "Lcom/nds/epg/diagnostics/VersionInfo;");

            jni_version = (JNI_VERSION_DIAGNOSTICS_REF) NAT_GET_OBJREF(env, versionInfoObj);
            if (jni_version != NULLVAL)
            {
                NAT_SET_LONG(env, jni_version, date, jni_temp_version.date);
                NAT_SET_OBJECT(env, jni_version, id, "[B", jni_temp_version.id);
            }
        }
        jtemp = JavaByteArrayFromCByteArray(env, (UBYTE*)(diagnostics->CAVersionString));
        jCADiagnostics = (JNI_CA_DIAGNOSTICS_REF)NAT_GET_OBJREF(env, jobjCADiagnostics);
        if (jCADiagnostics != NULLVAL)
        {
            NAT_SET_OBJECT(env, jCADiagnostics, VideoGuardVersionByteArray, "[B", jtemp);
        }
        jtemp = JavaByteArrayFromCByteArray(env, (UBYTE *)(diagnostics->CADiagnosticsData));
        jCADiagnostics = (JNI_CA_DIAGNOSTICS_REF)NAT_GET_OBJREF(env, jobjCADiagnostics);
        if (jCADiagnostics != NULLVAL)
        {
            NAT_SET_OBJECT(env, jCADiagnostics, VideoGuardDiagnosticsData, "[B", jtemp);
            NAT_SET_INT(env, jCADiagnostics, cardAuthorised, diagnostics->cardAuthorised);
        }
#ifdef ENABLE_VG_SESSION_SUPPORT
        jtemp = JavaByteArrayFromCByteArray(env, (UBYTE *)(diagnostics->vgvVersion));
        NAT_SET_OBJECT(env, jCADiagnostics, vgvVersionString, "[B", jtemp);
#endif

        status = OK;
    }
    return status;
}


/* Converts a DIAGNOSTICS_DRIVER structure to JNI_DRIVER_DIAGNOSTICS derived from jobjDriverDiagnostics*/

static STATUS
	SerialiseDriverDiagnostics(NatEnv *env, const DIAGNOSTICS_DRIVER* diagnostics, jobject jobjDriverDiagnostics)
{
    STATUS status = ERROR;
    USHORT len = 0;
	JNI_DRIVER_DIAGNOSTICS_REF jDriverDiagnostics = NULLVAL;
    JNI_VERSION_DIAGNOSTICS jni_temp_version = {0};
	JNI_VERSION_DIAGNOSTICS_REF jni_version = NULLVAL;
    jbyteArray jtemp = 0;

	jDriverDiagnostics = (JNI_DRIVER_DIAGNOSTICS_REF) NAT_GET_OBJREF(env, jobjDriverDiagnostics);
    if ((diagnostics != NULL) && (jDriverDiagnostics != NULLVAL))
    {
        SerialiseVersion(env, (const DIAGNOSTICS_VERSION*)&(diagnostics->driverVersion), &jni_temp_version);
		jni_version = (JNI_VERSION_DIAGNOSTICS_REF) NAT_GET_OBJREF(env, (jobject)(NAT_GET_OBJECT(env, jDriverDiagnostics, driverVersion, "Lcom/nds/epg/diagnostics/VersionInfo;")));
		if (jni_version != NULLVAL)
        {
			NAT_SET_LONG(env, jni_version, date, jni_temp_version.date);
			NAT_SET_OBJECT(env, jni_version, id, "[B", jni_temp_version.id);
        }
        status = ENGAPIAppBaseStrLen((UBYTE *)diagnostics->driverVersionString, &len);
        if(status == OK)
        {
            jtemp = JavaByteArrayFromCDataArray(env, (UBYTE *)diagnostics->driverVersionString,(ULONG)len);
			jDriverDiagnostics = (JNI_DRIVER_DIAGNOSTICS_REF) NAT_GET_OBJREF(env, jobjDriverDiagnostics);
			if (jDriverDiagnostics != NULLVAL)
            {
				NAT_SET_OBJECT(env, jDriverDiagnostics, driverVersionString, "[B", jtemp);
            }
        }
    }
    return status;
}


/* Converts a DIAGNOSTICS_HARDWARE structure to JNI_HARDWARE_DIAGNOSTICS	*/

static STATUS
      SerialiseHardwareDiagnostics(NatEnv *env,const DIAGNOSTICS_HARDWARE* diagnostics, jobject jHardwareDiagnostics)
{
     STATUS status	=	ERROR;
     jbyteArray jTempByteArray = 0;
     JNI_HARDWARE_DIAGNOSTICS_REF jniHardwareDiagnostics = NULL;
     if (diagnostics != NULL)
     {
         jniHardwareDiagnostics = (JNI_HARDWARE_DIAGNOSTICS_REF) NAT_GET_OBJREF(env, jHardwareDiagnostics);
#if defined(SERIAL_NUMBER_FROM_SERIAL_PARTITION)
         jTempByteArray = JavaByteArrayFromCDataArray (env, (UBYTE *)diagnostics->serialnumberarray,SERIAL_NUMBER_STRING_SIZE);
         jniHardwareDiagnostics = (JNI_HARDWARE_DIAGNOSTICS_REF) NAT_GET_OBJREF(env, jHardwareDiagnostics);
         NAT_SET_OBJECT(env, jniHardwareDiagnostics, serialNumberArray,  "[B", jTempByteArray);
#endif
         NAT_SET_INT(env, jniHardwareDiagnostics, manufacturerID, (jint)diagnostics->manufacturerID);
         NAT_SET_INT(env, jniHardwareDiagnostics, STBModel, (jint)diagnostics->STBModel);
         NAT_SET_INT(env, jniHardwareDiagnostics, hardwareID, (jint)diagnostics->hardwareID);
         NAT_SET_LONG_FROM_CINT(env, jniHardwareDiagnostics, serialNumber, diagnostics->serialNumber);

         status = OK;
     }

     return status;
 }


/*	Converts a DIAGNOSTICS_SOFTWARE structure to JNI_SOFTWARE_DIAGNOSTICS	*/

static STATUS
	SerialiseSoftwareDiagnostics(NatEnv *env, const DIAGNOSTICS_SOFTWARE* diagnostics, jobject jSoftwareDiagnostics)
	{
		STATUS						status		= ERROR;

		JNI_SOFTWARE_DIAGNOSTICS_REF jniSoftwareDiagnostics= NULLVAL;
		jstring 				   jTempStr = 0;
		jbyteArray				   jTempByteArray = 0;
		jlong date = {0};

		if (diagnostics != NULL)
		{
			jTempStr = JavaStringFromCByteArray (env, (UBYTE *)diagnostics->componentName);
			jniSoftwareDiagnostics = (JNI_SOFTWARE_DIAGNOSTICS_REF) NAT_GET_OBJREF(env, jSoftwareDiagnostics);
			NAT_SET_OBJECT(env, jniSoftwareDiagnostics, ComponentName, "Ljava/lang/String;", jTempStr);

			jTempStr = JavaStringFromCByteArray (env, (UBYTE *)diagnostics->componentVersionID);
			jniSoftwareDiagnostics = (JNI_SOFTWARE_DIAGNOSTICS_REF) NAT_GET_OBJREF(env, jSoftwareDiagnostics);
			NAT_SET_OBJECT(env, jniSoftwareDiagnostics, VersionID, "Ljava/lang/String;", jTempStr);

			jTempByteArray = JavaByteArrayFromCByteArray (env, (UBYTE *)diagnostics->componentVersionByteArray);
			jniSoftwareDiagnostics = (JNI_SOFTWARE_DIAGNOSTICS_REF) NAT_GET_OBJREF(env, jSoftwareDiagnostics);
			NAT_SET_OBJECT(env, jniSoftwareDiagnostics, VersionByteArray, "[B", jTempByteArray);

			jTempStr = JavaStringFromCByteArray (env, (UBYTE *)diagnostics->componentProcType);
			jniSoftwareDiagnostics = (JNI_SOFTWARE_DIAGNOSTICS_REF) NAT_GET_OBJREF(env, jSoftwareDiagnostics);
			NAT_SET_OBJECT(env, jniSoftwareDiagnostics, ProcType, "Ljava/lang/String;", jTempStr);

			jTempStr = JavaStringFromCByteArray (env, (UBYTE *)diagnostics->componentBuildType);
			jniSoftwareDiagnostics = (JNI_SOFTWARE_DIAGNOSTICS_REF) NAT_GET_OBJREF(env, jSoftwareDiagnostics);
			NAT_SET_OBJECT(env, jniSoftwareDiagnostics, BuildType, "Ljava/lang/String;", jTempStr);

			NAT_SET_LONG_VAL(date, 0, diagnostics->componentVersionDate);
			NAT_SET_LONG(env, jniSoftwareDiagnostics, VersionDate, date);

			status = OK;
		}
		return status;
	}


#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))
static STATUS
    SerialiseDuDiagnosticsFromEngineDuDiagnostics(NatEnv *env, jobject jDuDiagnostics,
         NVRAM_DU_DIAGNOSTICS *nv_du_diag)
    {
        STATUS                  status              = ERROR;
	 JNI_DU_DIAGNOSTICS_REF jni_du_diag        = NULLVAL;
        LOCATOR                 serv_loc            = {0};



	 jni_du_diag = (JNI_DU_DIAGNOSTICS_REF)NAT_GET_OBJREF(env, jDuDiagnostics);

        if((nv_du_diag != NULL) && (jni_du_diag != NULLVAL))
        {
		     NAT_SET_INT(env, jni_du_diag, cfgVer, nv_du_diag->curr_cfg_ver);
		     NAT_SET_INT(env, jni_du_diag, girgitAction, nv_du_diag->curr_girgit_action);
		     NAT_SET_INT(env, jni_du_diag, updateMode, nv_du_diag->curr_update_mode);
		     NAT_SET_INT(env, jni_du_diag, startDate, nv_du_diag->curr_start_date);
		     NAT_SET_INT(env, jni_du_diag, endDate, nv_du_diag->curr_end_date);
            switch(nv_du_diag->curr_tuning_mode)
            {
                case TUNING_MODE_BAT:
                case TUNING_MODE_NIT:
                    status = ENGAPIGirgitGetDUServiceLocator(nv_du_diag->curr_tuning_mode, nv_du_diag->curr_tuning_params.linkage_id, &serv_loc);
                    break;

                case TUNING_MODE_SERVICE_REF:
                    serv_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                    serv_loc.loc.srv_ref = nv_du_diag->curr_tuning_params.ser_ref;
                    status = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, NAT_GET_OBJECT(env, jni_du_diag, servLoc, "Lcom/nds/epg/si/service/ServiceLocator;"), &serv_loc);
                    break;

                default:
                    break;
            }
        }

        return status;
    }
#endif

#ifdef FEATURE_HDSUPPORT
static STATUS
    SerialiseEDIDDiagnostics(_in_ NatEnv * env, _in_ EEDID_DIAGS* eedid_diags,
                          _in_ jobject jobjEDIDDiagnostics)
{
    STATUS status = OK;
    jobjectArray jSupportedRes  = 0;
    JNI_VIDEO_MODE_EXT_REF jniRes   = NULLVAL   ;
    USHORT  idx               = 0;
    JNI_EDID_DIAGNOSTICS_REF jni_edid_diags = NULLVAL;
    JNI_EDID_DIAGNOSTICS     jni_temp_edid_diags = {0};
    jintArray                jtempAudioFormats = 0;
    u32                     *pObjectSize = NULL;

    jni_edid_diags = (JNI_EDID_DIAGNOSTICS_REF)NAT_GET_OBJREF(env, jobjEDIDDiagnostics);

    if ((eedid_diags != NULL) && (jni_edid_diags != NULLVAL))
    {
        jni_temp_edid_diags.model = JavaStringFromCByteArray(env,(UBYTE*)eedid_diags->model);
        jni_edid_diags = (JNI_EDID_DIAGNOSTICS_REF)NAT_GET_OBJREF(env, jobjEDIDDiagnostics);
        if (jni_edid_diags != NULLVAL)
        {
            NAT_SET_OBJECT(env, jni_edid_diags, model, "Ljava/lang/String;", jni_temp_edid_diags.model);
        }
        jni_temp_edid_diags.name = JavaStringFromCByteArray(env,(UBYTE*)eedid_diags->name);
        jni_edid_diags = (JNI_EDID_DIAGNOSTICS_REF)NAT_GET_OBJREF(env, jobjEDIDDiagnostics);
        if (jni_edid_diags != NULLVAL)
        {
            NAT_SET_OBJECT(env, jni_edid_diags, name, "Ljava/lang/String;", jni_temp_edid_diags.name);
        }
        jni_temp_edid_diags.manufacturer = JavaStringFromCByteArray(env,(UBYTE*)eedid_diags->manufacturer);
        jni_edid_diags = (JNI_EDID_DIAGNOSTICS_REF)NAT_GET_OBJREF(env, jobjEDIDDiagnostics);
        if (jni_edid_diags != NULLVAL)
        {
            NAT_SET_OBJECT(env, jni_edid_diags, manufacturer, "Ljava/lang/String;", jni_temp_edid_diags.manufacturer);
            NAT_SET_INT(env, jni_edid_diags, HDCPStatus, (jint)eedid_diags->hdcp_status);
            NAT_SET_INT(env, jni_edid_diags, hdcpVersion, (jint)eedid_diags->hdcp_version);
            NAT_SET_INT(env, jni_edid_diags, appliedHdcpVersion, (jint)eedid_diags->curr_hdcp_protocol);
            NAT_SET_INT(env, jni_edid_diags, deviceConnectionStatus, (jint)eedid_diags->hdmi_coonection_status);
            NAT_SET_INT(env, jni_edid_diags, numberofSupportedVideoModes, (jint)eedid_diags->vid_modes_supported->num_of_vid_modes);
            NAT_SET_INT(env, jni_edid_diags, colorDepth, (jint)eedid_diags->color_depth);
            NAT_SET_INT(env, jni_edid_diags, pixelFormat, (jint)eedid_diags->pixel_format);
            jSupportedRes = NAT_GET_OBJECT(env, jni_edid_diags, videoMode, "[Lcom/nds/core/epg/system/hd/HDResInfoImpl;");

            if(jSupportedRes != 0 && (eedid_diags->vid_modes_supported !=NULL))
            {
                for(idx = 0; idx < NAT_GET_INT(env, jni_edid_diags, numberofSupportedVideoModes); idx++)
                {
                    jniRes = (JNI_VIDEO_MODE_EXT_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jSupportedRes, idx));
                    if(jniRes != NULLVAL)
                    {
                        NAT_SET_INT(env, jniRes, resolution, ((jint)(eedid_diags->vid_modes_supported->vid_mode[idx].resolution)));
                        NAT_SET_INT(env, jniRes, refreshRate, ((jint)(eedid_diags->vid_modes_supported->vid_mode[idx].refresh_rate)));
                    }
                    else
                    {
                        status = ERROR;
                        break;
                    }
                }
            }
            else
            {
                status = ERROR;
            }

            /* Audio format supported in connected HDTV */
            if (eedid_diags->audio_modes_supported.num_audio_modes > 0)
            {
                jtempAudioFormats = NAT_ALLOCATE_INTARRAY(env, (i32)eedid_diags->audio_modes_supported.num_audio_modes);

                if (jtempAudioFormats)
                {
                    pObjectSize = (u32 *)NAT_GET_INTARRAY_ELEMENTS(env, jtempAudioFormats);
                    if (pObjectSize != NULL)
                    {
                        for (idx = 0; idx < eedid_diags->audio_modes_supported.num_audio_modes; idx++)
                        {
                            pObjectSize[idx] = eedid_diags->audio_modes_supported.audio_mode[idx];
                        }
                    }
                    NAT_RELEASE_INTARRAY_ELEMENTS(env, jtempAudioFormats, pObjectSize);
                    NAT_SET_OBJECT(env, jni_edid_diags, audioFormats, "[I", jtempAudioFormats);
                }
            }
        }
    }
    return status;
}
#endif

#ifdef FEATURE_GIRGIT_MANAGER
static STATUS
    SerialiseGirigtDiagnostics(_in_ NatEnv * env, _in_ GiM_DIAGNOSTICS* girigt_diags, _in_ jobject jobjGirgitDiagnostics)
{
    STATUS status = ERROR;
    UBYTE  skin_index = 0;
    /*jobject *jGirgitSkinDiags = NULL;*/
    JNI_GIRGIT_DIAGNOSTICS_REF jni_girgit_diags = NULLVAL;
    JNI_GIRGIT_CONFIG_REF jni_girgit_cfg = NULLVAL;
    JNI_GIRGIT_SKIN_DIAGNOSTICS_REF jni_girgit_skin_diags = NULLVAL;
    jobject girgit_config = 0;
    jobjectArray girgit_skindiags_array = 0;
    jstring jTempAppLang = 0;

    jni_girgit_diags = (JNI_GIRGIT_DIAGNOSTICS_REF)NAT_GET_OBJREF(env, jobjGirgitDiagnostics);

    if ((girigt_diags != NULL) && (jni_girgit_diags != NULLVAL))
    {
        girgit_config = NAT_GET_OBJECT(env, jni_girgit_diags, girgitConfig, "Lcom/nds/epg/diagnostics/GirgitConfiguration;");
        jni_girgit_cfg = (JNI_GIRGIT_CONFIG_REF)NAT_GET_OBJREF(env, girgit_config);
        if(jni_girgit_cfg != NULLVAL)
        {
            NAT_SET_INT(env, jni_girgit_cfg, projectId, girigt_diags->gim_cfg_info.project_id);
            NAT_SET_INT(env, jni_girgit_cfg, projectVersion, girigt_diags->gim_cfg_info.project_version);
            NAT_SET_INT(env, jni_girgit_cfg, supportedResoluiotns, girigt_diags->gim_cfg_info.supported_resolutions);
            NAT_SET_INT(env, jni_girgit_cfg, appliedResolution, girigt_diags->gim_cfg_info.current_resolution);

            jTempAppLang = JavaStringFromCDataArray(env,girigt_diags->gim_cfg_info.current_language_info.language.lang,3);
            jni_girgit_cfg = (JNI_GIRGIT_CONFIG_REF)NAT_GET_OBJREF(env, girgit_config);
            if(jni_girgit_cfg != NULLVAL)
            {
                NAT_SET_OBJECT(env, jni_girgit_cfg, appliedLanguage, "Ljava/lang/String;", jTempAppLang);
            }

            /*jGirgitSkinDiags = JARRAY_OBJREF_DATA(env, jni_girgit_diags->jGirgitSkinDiags);*/
            girgit_skindiags_array = NAT_GET_OBJECT(env, jni_girgit_diags, girgitSkinDiag, "[Lcom/nds/epg/diagnostics/GirgitSkinDiagnostics;");

            if(girgit_skindiags_array != 0)
            {
                while(girigt_diags->skin_diags[skin_index].skin_status != SKIN_STATUS_INVALID)
                {
                    /*jni_girgit_skin_diags = (JNI_GIRGIT_SKIN_DIAGNOSTICS *)GET_OBJPTR(env, jGirgitSkinDiags[skin_index]);*/
                    jni_girgit_skin_diags = (JNI_GIRGIT_SKIN_DIAGNOSTICS_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, girgit_skindiags_array, skin_index));
                    if(jni_girgit_skin_diags != NULLVAL)
                    {
                        NAT_SET_INT(env, jni_girgit_skin_diags, skinStatus, girigt_diags->skin_diags[skin_index].skin_status);
                        NAT_SET_INT(env, jni_girgit_skin_diags, skinType, girigt_diags->skin_diags[skin_index].skin_type);
                        NAT_SET_INT(env, jni_girgit_skin_diags, cfgVersion, girigt_diags->skin_diags[skin_index].cfg_ver);
                        NAT_SET_INT(env, jni_girgit_skin_diags, girgitAction, girigt_diags->skin_diags[skin_index].girgit_action);
                        NAT_SET_INT(env, jni_girgit_skin_diags, updateMode, girigt_diags->skin_diags[skin_index].update_mode);
                        NAT_SET_INT(env, jni_girgit_skin_diags, startTime, girigt_diags->skin_diags[skin_index].start_time);
                        NAT_SET_INT(env, jni_girgit_skin_diags, endTime, girigt_diags->skin_diags[skin_index].end_time);
                        NAT_SET_INT(env, jni_girgit_skin_diags, appliedTime, girigt_diags->skin_diags[skin_index].applied_time);
                        NAT_SET_INT(env, jni_girgit_skin_diags, resolutionsModified, girigt_diags->skin_diags[skin_index].resolutions_modified);
                        NAT_SET_INT(env, jni_girgit_skin_diags, resolutionsAcquired, girigt_diags->skin_diags[skin_index].resolutions_acquired);
                        NAT_SET_INT(env, jni_girgit_skin_diags, resolutionsPersisted, girigt_diags->skin_diags[skin_index].resolutions_persisted);

                        skin_index++;
                    }
                    else
                    {
                        status = ERROR;
                        break;
                    }
                }

                if(girigt_diags->skin_diags[skin_index].skin_status == SKIN_STATUS_INVALID)
                {
                    status = OK;
                }
            }
        }
    }

    return status;
}
#endif

/* JNI functions */

#ifdef FEATURE_REPORT_STB_PUBLIC_IP
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetSubscriberMgmtNWStatus(
    NatEnv *env, jclass thisClass, jobject jNetworkStatus)
{
    REPORT_NETWORK_STATUS_RESULT network_status = {0};
    JNI_SUBSCRIBER_MGMT_NW_STATUS_REF target = NULLVAL;
    jstring error_code = 0;

    if ((env == NULL) || (jNetworkStatus == 0))
    {
        return JNI_ERROR;
    }
    ENGAPISubscrMgmtGetReportNetworkStatusResult(&network_status);
    error_code = JavaStringFromCDataArray(env, network_status.error_code,
            sizeof(network_status.error_code));
    NAT_SET_PERSIST_OBJECT(env, error_code);
    target = (JNI_SUBSCRIBER_MGMT_NW_STATUS_REF) NAT_GET_OBJREF(env, jNetworkStatus);
    if (target == NULLVAL)
    {
        NAT_CLEAR_PERSIST_OBJECT(env, error_code);
        return JNI_ERROR;
    }

    NAT_SET_LONG_FROM_CINT(env, target, timestamp, network_status.timestamp);
    NAT_SET_INT(env, target, status, (jint)network_status.status);
    NAT_SET_OBJECT(env, target, errorCode, "Ljava/lang/String;", error_code);
    NAT_CLEAR_PERSIST_OBJECT(env, error_code);
    return JNI_OK;
}
#endif /* FEATURE_REPORT_STB_PUBLIC_IP */

/* Get the CA Diagnostics Data */
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetCADiagnostics(NatEnv *env, jclass thisClass, jobject jCADiagnostics)
	{
		jint					returnValue 		= JNI_ERROR 	;
		DIAGNOSTICS_CA			diagnostics 		= {0}			;
		STATUS					status				= ERROR 		;

		if( (env != NULL) && (jCADiagnostics != 0) )
		{
			status = ENGAPIDiagnosticsGetCADiagnostics(&diagnostics);
			status |= SerialiseCADiagnostics(env, (const DIAGNOSTICS_CA*)&diagnostics, jCADiagnostics);

			if(status == OK)
			{
				returnValue = JNI_OK;
			}
		}

		return returnValue;
	}


/* Get the Driver Diagnostics Data */
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetDriverDiagnostics(NatEnv *env, jclass thisClass, jobject jDriverDiagnostics)
	{
		jint					returnValue 		= JNI_ERROR 	;
		DIAGNOSTICS_DRIVER		diagnostics 		= {{0}}			;
		STATUS					status				= ERROR 		;

		if( (env != NULL) && (jDriverDiagnostics != 0) )
		{
			status = ENGAPIDiagnosticsGetDriverDiagnostics(&diagnostics);
			status |= SerialiseDriverDiagnostics(env, (const DIAGNOSTICS_DRIVER*)&diagnostics, jDriverDiagnostics);

			if(status == OK)
			{
				returnValue = JNI_OK;
			}
		}

		return returnValue;
	}


/* Get the Hardware Diagnostics Data */
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetHardwareDiagnostics(NatEnv *env, jclass thisClass, jobject jHardwareDiagnostics)
{
    jint returnValue = JNI_ERROR;
    DIAGNOSTICS_HARDWARE diagnostics = {0};
    STATUS status = ERROR;

    if( (env != NULL) && (jHardwareDiagnostics != 0) )
    {
#ifdef FEATURE_STANDARD_JNI
		       gEnv_HardwareDiagnostics = env;
#endif
        status = ENGAPIDiagnosticsGetHardwareDiagnostics(&diagnostics);
        if (status == OK)
        {
            status = SerialiseHardwareDiagnostics(env,(const DIAGNOSTICS_HARDWARE*)&diagnostics, jHardwareDiagnostics);
        }

        if(status == OK)
        {
            returnValue = JNI_OK;
        }
    }
    return returnValue;
}

/* Get the Software Diagnostics Data */
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetSoftwareDiagnostics(
    NatEnv *env, jclass thisClass, jobject jSoftwareDiagnostics, jbyte jComponentID)
{
    DIAGNOSTICS_SOFTWARE diagnostics = {{0}};
    STATUS status = ERROR;

    if( (env != NULL) && (jSoftwareDiagnostics != 0) )
    {
        status =  ENGAPIDiagnosticsGetSoftwareDiagnostics(&diagnostics, (DIAGNOSTICS_COMPONENT_TYPE) jComponentID);
        if(status == OK)
        {
       		status = SerialiseSoftwareDiagnostics(env, (const DIAGNOSTICS_SOFTWARE*)&diagnostics, jSoftwareDiagnostics);
        }
    }
    return status;
}

/* Get the Software Download Diagnostics Data */
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetSoftwareDownloadDiagnostics(NatEnv *env, jclass thisClass,
    jobject jDownloadDiagnostics, jbyte downloadSoftwareID)
{
    jint                            returnValue         = JNI_ERROR     ;
    DIAGNOSTICS_SOFTWARE_DOWNLOAD   diagnostics         = {0}           ;
    STATUS                          status              = ERROR         ;

    if( (env != NULL) && (jDownloadDiagnostics != 0) )
    {
        status =  ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics(&diagnostics, (UBYTE)downloadSoftwareID);
        status |= SerialiseSoftwareDownloadDiagnostics(env, (const DIAGNOSTICS_SOFTWARE_DOWNLOAD*)&diagnostics, jDownloadDiagnostics);

        if(status == OK)
        {
            returnValue = JNI_OK;
        }
    }

    return returnValue;
}

/* Get the Tuning status of the givent tuner */
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetTuningStatus(NatEnv *env, jclass thisClass,jbyte jFrontEndType, jbyte jTunerID)
    {
        jint                    returnValue         = JNI_ERROR;
        STATUS                  status              = ERROR;
        TUNING_STATUS           tuning_status       = TUNING_STATUS_NOT_AVAILABLE;

        if (env != NULL)
        {
            status =  ENGAPIDiagnosticsGetTuningStatus((FRONTEND_TYPE)jFrontEndType,(DEVICE_NO) jTunerID, &tuning_status);

            if(status == OK)
            {
                returnValue = tuning_status;
            }
        }
        return returnValue;
    }

/* Get the Tuner diagnostics of the given tuner */
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetTunerDiagnostics(NatEnv *env, jclass thisClass, jobject jObjThis)
    {
        UBYTE front_end_type = 0;
        UBYTE tuner_id = 0;
        RF_STRENGTH_CAPABILITY rf_strength_capability = {-1, -1};
        JNI_TUNER_DIAGNOSTICS_REF jni_tuner_diag = NULLVAL;

        jni_tuner_diag = (JNI_TUNER_DIAGNOSTICS_REF)NAT_GET_OBJREF(env, jObjThis);

        if (jni_tuner_diag != NULLVAL)
        {
            front_end_type = NAT_GET_INT(env, jni_tuner_diag, frontEndType);
            tuner_id = NAT_GET_INT(env, jni_tuner_diag, tunerID);

            if (OK == ENGAPIDiagnosticsGetTunerSignalStrengthCapability((FRONTEND_TYPE)front_end_type,
                             (DEVICE_NO) tuner_id, &rf_strength_capability))
            {
                NAT_SET_INT(env, jni_tuner_diag, maxSignalStrengthCapability, rf_strength_capability.signal_strength_max);
                NAT_SET_INT(env, jni_tuner_diag, minSignalStrengthCapability, rf_strength_capability.signal_strength_min);
            }
        }

        return JNI_OK;
    }

/* Get the original release number */
NATEXPORT jlong NATCALL NATDIAGNOSTICS_natGetOriginalReleaseNumber (NatEnv *env, jclass thisClass)
	{
		jlong			returnValue 	= {0};
		ULONG			releaseNum		= 0;
		STATUS			status			= ERROR;
		if ( env != NULL)
		{
			status =  ENGAPIDiagnosticsGetOriginalReleaseNumber (&releaseNum);
			NAT_SET_LONG_VAL(returnValue, 0, releaseNum);
		}
		return returnValue;
	}

#ifdef FEATURE_AMS
NATEXPORT jstring NATCALL NATDIAGNOSTICS_natGetAMSVersion(NatEnv *env, jclass thisClass)
{
    UBYTE amsVersion[VERSION_ID_STRING_LENGTH] = {0};
    jstring jamsVersion = 0;

    if(env != NULL)
    {
        if (ENGAPIDiagnosticsGetAMSVersion(amsVersion) == JNI_OK)
        {
            jamsVersion = JavaStringFromCByteArray(env, amsVersion);
        }
    }

    return jamsVersion;
}


#ifdef FEATURE_PERSIST_CRITICAL_ERROR

NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetNumCriticalErrors(NatEnv *env, jclass thisClass)
{
	jint jNum = JNI_ERROR;
	USHORT num = 0;

	if(env != NULL)
    {
        if (ENGAPIDiagnosticsGetNumCriticalErrors(&num) == JNI_OK)
        {
            jNum = num;
        }
    }

    return jNum;

}

NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetCriticalErrors(NatEnv *env, jclass thisClass, jobjectArray jObjArray)
{
    UBYTE critical_error[MAX_CRITICAL_ERRORS][CRITICAL_ERROR_MSG_SIZE] = {{0}};
	UBYTE *ptr = &critical_error;
    USHORT list_cnt = 0;
	jstring jTempString = 0;
	jint jRet = JNI_ERROR;
	USHORT num = 0;
	USHORT count = 0;

    if(env != NULL)
    {
        count = NAT_GET_ARRAY_LEN(env, jObjArray);
        if (ENGAPIDiagnosticsGetCriticalError(&ptr, &num) == JNI_OK)
        {
            for(list_cnt = 0; (list_cnt < count && list_cnt < num); list_cnt++)
	        {
	            jTempString = JavaStringFromCByteArray(env, critical_error[list_cnt]);
	            NAT_SET_OBJECTARRAY_ELEMENT(env, jObjArray, list_cnt, jTempString);
	        }
           	jRet = JNI_OK;
        }
    }

    return jRet;
}
#endif /* FEATURE_PERSIST_CRITICAL_ERROR */


static STATUS SerialiseAMSDiagnosticsInfo(_in_ NatEnv *env, _in_ AMS_DIAGNOSTICS_INFO ams_info, _out_ jobject jAMSDiagObj)
{
    STATUS ret_status = ERROR;
    JNI_AMS_DIAG_INFO_REF jni_ams_diag_ref = NULLVAL;
    jni_ams_diag_ref = (JNI_AMS_DIAG_INFO_REF) NAT_GET_OBJREF(env, jAMSDiagObj);

    if (jni_ams_diag_ref != NULLVAL)
    {
        NAT_SET_LONG_FROM_CINT(env, jni_ams_diag_ref, lastForwardedTime, ams_info.last_forwarded_time);
        NAT_SET_INT(env, jni_ams_diag_ref, enableStatus, ams_info.enable_status);
        NAT_SET_INT(env, jni_ams_diag_ref, lastForwardedStatus, ams_info.last_forwarded_status);
        ret_status = OK;
    }

    return ret_status;
}

/* Get AMS related diagnostics info */
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetAMSDiagnosticsInfo(NatEnv *env, jobject jAMSDiagObj)
{
    STATUS return_value = ERROR;
    AMS_DIAGNOSTICS_INFO ams_info = {0, FALSE, FALSE};

    if((NULL != env) && (NULLVAL != jAMSDiagObj))
    {
        if(OK == ENGAPIDiagnosticsGetAMSInfo(&ams_info))
        {
            return_value = SerialiseAMSDiagnosticsInfo(env, ams_info, jAMSDiagObj);
        }
    }
    return (jint)(return_value == OK ? JNI_OK: JNI_ERROR);
}

#endif /* FEATURE_AMS */

static STATUS SerialiseNwDevInfo(_in_ NatEnv *env, _in_ NETWORK_DEVICE_INFO nw_dev_info, _out_ jobject jNwDevInfoObj)
{
    STATUS ret_status = ERROR;
    JNI_NW_DEV_INFO_REF jni_nw_dev_info_ref = NULLVAL;

    jni_nw_dev_info_ref = (JNI_NW_DEV_INFO_REF) NAT_GET_OBJREF(env, jNwDevInfoObj);
    if(NULLVAL != jni_nw_dev_info_ref)
    {
        NAT_SET_INT(env, jni_nw_dev_info_ref, NwDeviceType, nw_dev_info.device_type);
        NAT_SET_INT(env, jni_nw_dev_info_ref, usbSubDevType, nw_dev_info.dongle_sub_type);
        NAT_SET_INT(env, jni_nw_dev_info_ref, deviceActiveStatus, nw_dev_info.is_active);

        ret_status = OK;
        /* serialise config info only if network device type is NETWORK_DEVICE_TYPE_DONGLE */
        if(NETWORK_DEVICE_TYPE_DONGLE == nw_dev_info.device_type)
        {
            ret_status = SerialiseModemConfigParams(env, nw_dev_info, NAT_GET_OBJECT(env, jni_nw_dev_info_ref, modemConfigParams, "Lcom/nds/core/epg/diagnostics/UsbModemConfigParamsImpl"));
        }
    }

    return ret_status;
}

static STATUS SerialiseModemConfigParams(_in_ NatEnv *env, _in_ NETWORK_DEVICE_INFO nw_dev_info,_out_ jobject jUsbModemCfgObj)
{
    STATUS ret_status = ERROR;
    JNI_USB_MODEM_CONFIG_REF jni_modem_cfg_ref = NULLVAL;
    jstring jAPN = 0;
    jstring jPassword = 0;
    jstring jUsername = 0;
    jstring jDialString = 0;

    if(0 != jUsbModemCfgObj)
    {
        jAPN = JavaStringFromCByteArray(env, nw_dev_info.device_info.usb_modem_info.config.config_array[USB_MODEM_CFG_APN].config_string);
        NAT_SET_PERSIST_OBJECT(env, jAPN);

        jPassword = JavaStringFromCByteArray(env, nw_dev_info.device_info.usb_modem_info.config.config_array[USB_MODEM_CFG_PASSWORD].config_string);
        NAT_SET_PERSIST_OBJECT(env, jPassword);

        jUsername = JavaStringFromCByteArray(env, nw_dev_info.device_info.usb_modem_info.config.config_array[USB_MODEM_CFG_USERNAME].config_string);
        NAT_SET_PERSIST_OBJECT(env, jUsername);

        jDialString = JavaStringFromCByteArray(env, nw_dev_info.device_info.usb_modem_info.config.config_array[USB_MODEM_CFG_DIAL_STRING].config_string);
        NAT_SET_PERSIST_OBJECT(env, jDialString);

        jni_modem_cfg_ref = (JNI_USB_MODEM_CONFIG_REF) NAT_GET_OBJREF(env, jUsbModemCfgObj);

        if(NULLVAL != jni_modem_cfg_ref)
        {
            NAT_SET_OBJECT(env, jni_modem_cfg_ref, accessPointName, "Ljava/lang/String;", jAPN);
            NAT_SET_OBJECT(env, jni_modem_cfg_ref, password, "Ljava/lang/String;", jPassword);
            NAT_SET_OBJECT(env, jni_modem_cfg_ref, userName, "Ljava/lang/String;", jUsername);
            NAT_SET_OBJECT(env, jni_modem_cfg_ref, dialString, "Ljava/lang/String;", jDialString);
            NAT_SET_INT(env, jni_modem_cfg_ref, vendorId, nw_dev_info.device_info.usb_modem_info.vendor_id);
            NAT_SET_INT(env, jni_modem_cfg_ref, productId, nw_dev_info.device_info.usb_modem_info.product_id);
            ret_status = OK;
        }

        NAT_CLEAR_PERSIST_OBJECT(env, jAPN);
        NAT_CLEAR_PERSIST_OBJECT(env, jPassword);
        NAT_CLEAR_PERSIST_OBJECT(env, jUsername);
        NAT_CLEAR_PERSIST_OBJECT(env, jDialString);
    }
    return ret_status;
}

/* Get network device information */
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetNetworkDeviceInfo(NatEnv *env, jobject jNwDevInfoObj)
{
    STATUS return_value = ERROR;
    NETWORK_DEVICE_INFO nw_dev_info = {0};

    if((NULL != env) && (0 != jNwDevInfoObj))
    {
        if(OK == ENGAPIDiagnosticsGetNwDevInfo(&nw_dev_info))
        {
            return_value = SerialiseNwDevInfo(env, nw_dev_info, jNwDevInfoObj);
        }
    }

    return (jint)(return_value == OK ? JNI_OK: JNI_ERROR);
}

/* Get the Secondary Boot Loader Version */
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetBootLoaderVersion (NatEnv *env, jclass thisClass)
{
    jint    returnValue         = JNI_ERROR;
    DIAGNOSTICS_HARDWARE diagnostics = {0};

    if ((env != NULL) && (OK == ENGAPIDiagnosticsGetHardwareDiagnostics(&diagnostics)) && (diagnostics.is_valid_bl2))
    {
        returnValue = (jint)(diagnostics.software_version_id_bl2);
    }

    return returnValue;
}

/* Get the Secondary Boot Loader model ID */
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetModelID(NatEnv *env, jclass thisClass)
{
    jint returnValue = JNI_ERROR;
    DIAGNOSTICS_HARDWARE diagnostics = {0};

    if ((env != NULL) && (OK == ENGAPIDiagnosticsGetHardwareDiagnostics(&diagnostics)))
    {
        returnValue = (jint)(diagnostics.model_id_bl2);
    }

    return returnValue;
}

static STATUS SerialiseDeliveryDescType(_in_ NatEnv *env, _in_ jint jDelDescType, _out_ jobject jDeliveryDescType)
{
    STATUS ret_status = ERROR;
    NAT_INT_OBJREF     jni_deliveryDescType     = NULLVAL;

    jni_deliveryDescType = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jDeliveryDescType);

    if(NULLVAL != jni_deliveryDescType)
    {
        NAT_SET_INT(env, jni_deliveryDescType, value, jDelDescType);
        ret_status = OK;
    }
    return ret_status;
}

static STATUS MapDeliveryTagToJniDeliveryTag(UBYTE del_desc_tag, jint *jDelDescType)
{
    STATUS status = OK;

    switch (del_desc_tag)
    {
        case SATELLITE_DELIVERY_TAG:
            *jDelDescType = JNI_SATELLITE_TRANSPONDER;
            break;

        case CABLE_DELIVERY_TAG:
            *jDelDescType = JNI_CABLE_TRANSPONDER;
            break;

        case IP_DELIVERY_TAG:
            *jDelDescType = JNI_IP_TRANSPONDER;
            break;

        case TERRESTRIAL_DELIVERY_TAG:
            *jDelDescType = JNI_TERRESTRIAL_TRANSPONDER;
            break;

        case T2_TERRESTRIAL_DELIVERY_TAG:
            *jDelDescType = JNI_TERRESTRIAL2_TRANSPONDER;
            break;

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
        case ATSC_TERRESTRIAL_DELIVERY_TAG:
            *jDelDescType = JNI_ATSC_TERRESTRIAL_TRANSPONDER;
            break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

        default:
            status = ERROR;
            break;
    }
    return status;
}

/* Get the Boot loader delivery descriptor information  */
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetLoaderDeliveryDescriptorType(
                NatEnv *env,
                jclass thisClass,
                jobject jDeliveryDescType,
                jint jSrcType)
{
    jint        jDelDescType    = JNI_SATELLITE_TRANSPONDER;
    STATUS      status          = ERROR;
    DLD_FDCA_INFO fdca_info     = {{{0}}};

    if ((NULL != env) && (0 != jDeliveryDescType))
    {
        status = ENGAPIDiagnosticsGetLoaderDeliveryDescriptor((SRC_TYPE_FOR_FDCA_INFO)jSrcType, &fdca_info);
        if (status == OK)
        {
            status = MapDeliveryTagToJniDeliveryTag(fdca_info.fdca.delivery_desc.tag,&jDelDescType);
            if (OK == status)
            {
                status = SerialiseDeliveryDescType(env, jDelDescType, jDeliveryDescType);
            }
        }
    }
    return (jint)((status == OK) ? JNI_OK: JNI_ERROR);
}

/* Get the Boot loader delivery descriptor  */
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetLoaderDeliveryDescriptor(
                NatEnv *env,
                jclass thisClass,
                jint jTsType,
                jobject jObjDeliveryDescriptor,
                jint jSrcType)
{
    STATUS          status          = ERROR;
    jint            jDelDescType    = JNI_SATELLITE_TRANSPONDER;
    DLD_FDCA_INFO fdca_info         = {{{0}}};

    status = ENGAPIDiagnosticsGetLoaderDeliveryDescriptor((SRC_TYPE_FOR_FDCA_INFO)jSrcType, &fdca_info);
    if (status == OK)
    {
        status = MapDeliveryTagToJniDeliveryTag(fdca_info.fdca.delivery_desc.tag,&jDelDescType);
        if ((OK == status) && (jTsType == jDelDescType)) /* Given delivery tag is checked with bool loader delivery tag */
        {
            switch (fdca_info.fdca.delivery_desc.tag)
            {
                case SATELLITE_DELIVERY_TAG:
                    status = SerialiseSatelliteDelivery(env,jObjDeliveryDescriptor, &fdca_info.fdca.delivery_desc.network.satellite);
                    break;

                case CABLE_DELIVERY_TAG:
                    status = SerialiseCableDelivery(env,jObjDeliveryDescriptor, &fdca_info.fdca.delivery_desc.network.cable);
                    break;

                case IP_DELIVERY_TAG:
                    status = SerialiseIPDeliveryFromIPDelObj(env, jObjDeliveryDescriptor, &fdca_info.fdca.delivery_desc.network.ip);
                    break;

                case TERRESTRIAL_DELIVERY_TAG:
                    status = SerialiseTerrestrialDelivery(env, jObjDeliveryDescriptor, &fdca_info.fdca.delivery_desc.network.terrestrial);
                    break;

                case T2_TERRESTRIAL_DELIVERY_TAG:
                    status = SerialiseTerrestrial2Delivery(env, jObjDeliveryDescriptor, &fdca_info.fdca.delivery_desc.network.t2_terrestrial);
                    break;

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
                case ATSC_TERRESTRIAL_DELIVERY_TAG:
                    status = SerialiseATSCTerrestrialDelivery(env, jObjDeliveryDescriptor, &fdca_info.fdca.delivery_desc.network.atsc_terrestrial_delivery);
                    break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

                default:
                    status = ERROR;
                    break;
            }
        }
    }
    else if (jTsType != jDelDescType)
    {
        /* Requested delivery tag is not matching with loader delivery tag */
        status = ERROR;
    }
    return (jint)((status == OK) ? JNI_OK: JNI_ERROR);
}

/* Gets the boot loader IP delivery descriptor info (descriptor type and address protocol)*/
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetLoaderIPDescriptorInfo(
                NatEnv *env,
                jclass thisClass,
                jobject jAddProtocol,
                jobject jDescType,
                jint jSrcType)
{
    STATUS status = ERROR;
    NAT_INT_OBJREF jni_addProtocol = NULLVAL;
    NAT_INT_OBJREF jni_descType = NULLVAL;
    DLD_FDCA_INFO  fdca_info     = {{{0}}};

    status = ENGAPIDiagnosticsGetLoaderDeliveryDescriptor((SRC_TYPE_FOR_FDCA_INFO)jSrcType, &fdca_info);
    if ((status == OK) && (fdca_info.fdca.delivery_desc.tag == IP_DELIVERY_TAG))
    {
        jni_addProtocol = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jAddProtocol);
        jni_descType = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jDescType);

        if ((jni_addProtocol != NULLVAL) && (jni_descType != NULLVAL))
        {
            NAT_SET_INT(env, jni_addProtocol, value, fdca_info.fdca.delivery_desc.network.ip.address.ip_address.type);
            NAT_SET_INT(env, jni_descType, value, fdca_info.fdca.delivery_desc.network.ip.address_type);
        }
    }
    else if (fdca_info.fdca.delivery_desc.tag == IP_DELIVERY_TAG)
    {
        /* loader delivery tag is not IP */
        status = ERROR;
    }
    return (jint)((status == OK) ? JNI_OK: JNI_ERROR);
}

#ifdef FEATURE_HDMI_ENABLER
/* Get the Get the status of the HDMI service is authorized or not */
NATEXPORT jboolean NATCALL NATDIAGNOSTICS_natIsHDMIServiceAuthorised (NatEnv *env, jclass thisClass)
	{
		BOOLEAN is_hdmi_service_authorised = TRUE;

		if ( env != NULL)
		{
			is_hdmi_service_authorised = ENGAPIVideoguardIsHDMIServiceAuthorized();
		}

		return (jboolean)is_hdmi_service_authorised;
	}
#endif /* FEATURE_HDMI_ENABLER */

/* Get the Bouquet Name  */
NATEXPORT jstring NATCALL NATDIAGNOSTICS_natGetBouquetName(NatEnv *env, jclass thisClass, jint jBouquetID)
	{
		jstring jBouquetName									= 0;
		STATUS	status											= ERROR;
		UBYTE	Bouquet_Name[BOUQUET_NAME_MAX_SIZE+1]			= {0} ;

		if (env != NULL)
		{
			status =  ENGAPIDiagnosticsGetBouquetName((USHORT)jBouquetID,
													  Bouquet_Name,BOUQUET_NAME_MAX_SIZE);
			if(status == OK)
			{
				jBouquetName = JavaStringFromCByteArray(env, (UBYTE *) Bouquet_Name);
			}
		}

		return jBouquetName;

	}

/* Get the Callback Info Data */
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetCallbackInfo(NatEnv *env, jclass thisClass, jbyte jCallbackInfo)
    {
        jint                    returnValue         = JNI_ERROR;
        STATUS                  status              = ERROR;
        ULONG                   callback_info       = 0;

        if (env != NULL)
        {
            status = ENGAPIDiagnosticsGetCallbackInfo((CALLBACK_INFO)jCallbackInfo, &callback_info);

            if (status == OK)
            {
                returnValue = callback_info;
            }
        }

        return returnValue;
    }

/* Get CA STB identity from CASM, through AppEngine. */
NATEXPORT jbyteArray NATCALL NATDIAGNOSTICS_natGetCaStbId(NatEnv *env, jclass thisClass)
	{
		STATUS	status 				= ERROR;
        UBYTE           ca_stb_id[EPGE_STB_MAX_DATA_LENGTH]     = {0};
		ULONG 	num_of_bytes		= 0;
		jbyteArray	jCaStbId  		= (jbyteArray)NULL;

		if (env != NULL)
		{
			/* Get CA STB identity. */
            status   = ENGAPIDiagnosticsGetCaStbId(ca_stb_id, &num_of_bytes);

			if(status == OK)
			{
				/* Create Java Byte Array for holding CA_STB_ID */
                jCaStbId = JavaByteArrayFromCDataArray (env, (UBYTE *)ca_stb_id, num_of_bytes);
			}
		}

		return jCaStbId;
	}

#ifdef FEATURE_PROXIMITY_SUPPORT
/* Get Proximity diagnostic data from CASM, through AppEngine. */
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetDomainDeviceListSize(NatEnv *env, jclass thisClass)
{
    jint jSize = JNI_ERROR;

    if (env != NULL)
    {
        /* Get Proximity diagnostic data */
        if (OK == ENGAPIDiagnosticsGetProximityData(&f_prox_diagnostics_data))
        {
            jSize = f_prox_diagnostics_data.num_of_devices;
        }
    }

    return jSize;
}

NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetProximityInfo(NatEnv *env, jclass thisClass,
    jobject jProxDiagnostics)
{
    JNI_PROXIMITY_DIAGNOSTICS_REF jni_proximity_diag_ref = NULLVAL;
    jint jRet = JNI_ERROR;

    if (env != NULL)
    {
        /* Serialize the proximity diag data. */
        jni_proximity_diag_ref = (JNI_PROXIMITY_DIAGNOSTICS_REF)NAT_GET_OBJREF(env, jProxDiagnostics);
        if (jni_proximity_diag_ref != NULLVAL)
        {
            NAT_SET_INT(env, jni_proximity_diag_ref, proximityState, f_prox_diagnostics_data.proximity_state);

            /* Serialize the domain device proximity info list. */
            SerializeDomainDeviceProximityInfoArray(env,
                NAT_GET_OBJECT(env, jni_proximity_diag_ref, domainDeviceProximityInfoList, "[Lcom/nds/epg/diagnostics/DomainDeviceProximityInfo"),
                    &f_prox_diagnostics_data);
            jRet = JNI_OK;
        }
    }

    memset(&f_prox_diagnostics_data, 0x00, sizeof(PROXIMITY_DIAGNOSTICS_DATA));

    return jRet;
}

#endif /* FEATURE_PROXIMITY_SUPPORT */

/* Gets the CAChipID from CASM */
NATEXPORT jbyteArray NATCALL NATDIAGNOSTICS_natGetCaChipId(NatEnv* env, jclass thisClass)
    {
        STATUS      status                                  = ERROR;
        UBYTE       ca_chip_id[EPGE_STB_MAX_DATA_LENGTH]    = {0};
        ULONG       num_of_bytes                            = 0;
        jbyteArray  jCaChipId                               = (jbyteArray)NULL;

        if(env != NULL )
        {
            /* Get CA CHIP identity. */
            status   = ENGAPIDiagnosticsGetCaChipId(ca_chip_id,&num_of_bytes);
            if(status == OK)
            {
                /* Create Java Byte Array for CA_CHIP_ID */
                jCaChipId = JavaByteArrayFromCDataArray (env, (UBYTE *)ca_chip_id, num_of_bytes);
            }
        }
        return jCaChipId;
    }

/* Get the CA System ID  */
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetCASystemId(NatEnv *env, jclass thisClass)
    {
        jint jCASystemId                                        = 0;
        STATUS  status                                          = ERROR;
        USHORT ca_systemId                                      = 0;

        if (env != NULL)
        {
            status =  ENGAPIVideoguardGetCASystemId(&ca_systemId);
            jCASystemId = (jint) ca_systemId;
        }

        return jCASystemId;
    }

/* Get the Number of TS in passed sub table [NIT/BAT]*/
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetNumberOfTSinTable(NatEnv *env, jclass thisClass, jbyte jTableType)
{

	jint 			returnValue		= JNI_ERROR;
	STATUS		status			= ERROR;
	USHORT         number_of_ts	= 0;

	if (env != NULL)
	{
		status = ENGAPIDiagnosticsGetNumberOfTSinTable((SUB_TABLE_TYPE)jTableType, &number_of_ts);

		if (status == OK)
		{
		    returnValue = number_of_ts;
		}
	}

	return returnValue;
}

/*Gets the version number for the given table type[NIT/BAT].*/
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetTableVersion(NatEnv *env, jclass thisClass, jbyte jTableType, jobject jObjEventLocator )
{
   	jint		returnValue			= JNI_ERROR;
	STATUS	status 				= ERROR;
	LOCATOR evt_loc				= {0};
	UBYTE   version_number 		= 0;

	if (env != NULL)
	{
		/* In case of NIT, BAT - jObjEventLocator will be null and
		* hence status will not be checked here. This function call will be
		* needed in case of PAT or PMT versions.
		*/
		NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjEventLocator, &evt_loc);
		status =  ENGAPIDiagnosticsGetTableVersion((SUB_TABLE_TYPE)jTableType,
												  &evt_loc, &version_number);
        if (status == OK)
        {
            returnValue = version_number;
        }
    }
        return returnValue;
}

/*Below method is added to support all the return type long parameters for DOCSIS/CM diagnostics information*/

NATEXPORT jlong NATCALL NATDIAGNOSTICS_natGetModemDiagnosticsLong(NatEnv *env, jclass thisClass, jint jDiagType)
{
#ifndef FEATURE_STANDARD_JNI
	jlong	returnValue					= {-1,-1};
#else
        jlong	returnValue = -1;
#endif
	STATUS	status 						= ERROR;
	MODEM_DIAGNOSTICS_INFO diag_info 	={0};

	if (env != NULL)
	{
		status = ENGAPIDiagnosticsGetModemDiagnosticsInfo((USHORT)jDiagType, &diag_info);
		if (status == OK)
		{
			NAT_SET_LONG_LO(returnValue, diag_info.diag_info_long);
			NAT_SET_LONG_HI(returnValue, 0);
		}
	}
	return returnValue;
}

/*Below method is added to support all the return type integer parameters for DOCSIS/CM diagnostics information*/

NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetModemDiagnosticsInteger(NatEnv *env, jclass thisClass, jint jDiagType)
{
	jint		returnValue					= JNI_ERROR;
	STATUS	status 						= ERROR;
	MODEM_DIAGNOSTICS_INFO diag_info 	= {0};

	if (env != NULL)
	{
		status = ENGAPIDiagnosticsGetModemDiagnosticsInfo((USHORT)jDiagType, &diag_info);

		if (status == OK)
		{
			returnValue = diag_info.diag_info_int;
		}
	}
	return returnValue;
}
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetNvramDisasterRecoveryItemList(NatEnv *env, jclass thisClass, jintArray jRecoveryItem, jint jLength)
	{
		jint			jRet					= JNI_ERROR;
		STATUS          status      			= ERROR;
    LONG*			recovery_item           = (LONG*)NAT_GET_INTARRAY_ELEMENTS(env, jRecoveryItem);

		if (recovery_item != NULL)
        {
            status = ENGAPIStorageGetDisasterRecoveryItemList(recovery_item ,(USHORT)jLength);
			if(status == OK)
			{
                   jRet = JNI_OK;
			}
        NAT_RELEASE_INTARRAY_ELEMENTS(env, jRecoveryItem, recovery_item);
		}
		return jRet;
	}

/*Method to get STB property data associated with a given STB property*/
NATEXPORT jstring NATCALL NATDIAGNOSTICS_natGetSTBProperty(NatEnv *env, jclass thisClass,jint jProperty)
	{
		ULONG length = 0;
		UBYTE data[MAX_STB_PROP_DATA_LENGTH]={0};
		STATUS status= ERROR;
		jstring jRet = 0;

		if(env!= NULL)
		{
			status = ENGAPIDiagnosticsGetSTBProperty((int)jProperty,data,&length);
			if(status == OK)
			{
				jRet = JavaStringFromCDataArray(env,data, length);
			}
		}
		return jRet;
	}


#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetDUDiagnostics(NatEnv *env, jclass thisClass, jobject jDuDiagnostics)
	{
		NVRAM_DU_DIAGNOSTICS    nvram_du_diag       = {0};
		STATUS					status			= ERROR;
        jint                    jRet			= JNI_ERROR;

		if((env != NULL) && (jDuDiagnostics != 0))
		{
			status =  ENGAPIDiagnosticsGetDUDiagnostics(&nvram_du_diag);
			if(status == OK)
			{
				if(SerialiseDuDiagnosticsFromEngineDuDiagnostics(env, jDuDiagnostics, &nvram_du_diag) == OK)
				{
                    jRet = JNI_OK;
				}
			}
		}
		return jRet;
	}
#endif

#ifdef FEATURE_HDSUPPORT
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetEDIDDiagnostics(NatEnv *env, jclass thisClass,jobject jEDIDDiagnostics)
	{
		 jint         	  jRet  		 = JNI_ERROR;
		 STATUS		  status 		 = ERROR;
		 DIAGNOSTIC_PARAMETER    diagnostic_parameter = {{0}};

		 if((env != NULL) && (jEDIDDiagnostics != 0))
         {
			diagnostic_parameter.eedid_diags.model = (BYTE*)APIMalloc(EEDID_SERIAL_NUMBER_SIZE);
			diagnostic_parameter.eedid_diags.name = (BYTE*)APIMalloc(EEDID_NAME_SIZE);
			diagnostic_parameter.eedid_diags.manufacturer = (BYTE*)APIMalloc(EEDID_MANUFACTURER_SIZE);
			diagnostic_parameter.eedid_diags.vid_modes_supported = (VIDEO_MODES_SUPPORTED*)APIMalloc(sizeof(VIDEO_MODES_SUPPORTED));

			if((diagnostic_parameter.eedid_diags.model != NULL)
				&&(diagnostic_parameter.eedid_diags.name != NULL)
				&&(diagnostic_parameter.eedid_diags.manufacturer != NULL)
				&&(diagnostic_parameter.eedid_diags.vid_modes_supported != NULL))
			{
				status =  ENGAPIDiagnosticsGetEDIDDiagnostics(&diagnostic_parameter);
				if(status == OK)
				{
					if(SerialiseEDIDDiagnostics(env, &(diagnostic_parameter.eedid_diags),  jEDIDDiagnostics) == OK)
					{
	                    			jRet = JNI_OK;
					}
				}
				APIFree(diagnostic_parameter.eedid_diags.model);
				APIFree(diagnostic_parameter.eedid_diags.name);
				APIFree(diagnostic_parameter.eedid_diags.manufacturer);
				APIFree(diagnostic_parameter.eedid_diags.vid_modes_supported);
			}
		}

		return jRet;
	}
#endif

#ifdef FEATURE_HDMI_CEC_SUPPORT
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetHDMICECDiagInfo(
    NatEnv *env, jclass thisClass, jobject jHDMICecDiagImplObj)
{
    STATUS status = ERROR;
    jint jret = JNI_ERROR;
    HDMI_CEC_DIAGS hdmi_cec_diag_info = {0};
    JNI_HDMI_CEC_DIAGS_REF jni_hdmi_cec_diags = NULLVAL;

    if ((env != NULL) && (jHDMICecDiagImplObj != 0))
    {
        status = ENGAPIGetHDMICECDiagInfo(&hdmi_cec_diag_info);
        if (status == OK)
        {
            jni_hdmi_cec_diags = (JNI_HDMI_CEC_DIAGS_REF)
                NAT_GET_OBJREF(env, jHDMICecDiagImplObj);
            if (jni_hdmi_cec_diags != NULLVAL)
            {
                NAT_SET_LONG_FROM_CINT(env, jni_hdmi_cec_diags,
                    hdmiCecOpcode, hdmi_cec_diag_info.cec_opcode);
                NAT_SET_LONG_FROM_CINT(env, jni_hdmi_cec_diags,
                    hdmiCecWriteErrorStatus,
                    hdmi_cec_diag_info.cec_write_error_status);
                jret = JNI_OK;
            }
        }
    }

    return jret;
}
#endif /* FEATURE_HDMI_CEC_SUPPORT */

#ifdef FEATURE_FP_MONITORING
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetFPMonitorDiagInfo(
    NatEnv *env, jclass thisClass, jobject jFPMonitorDiagImplObj)
{
    STATUS status = ERROR;
    jint jret = JNI_ERROR;
    FP_MONITOR_DIAGNOSTICS_INFO fp_monitor_diag_info = {0};

    if ((env != NULL) && (jFPMonitorDiagImplObj != 0))
    {
        status = ENGAPIDiagnosticsGetFPMonitorDiagInfo(&fp_monitor_diag_info);
        if (status == OK)
        {
            status = SerializeFPMonitorDiagnostics(env, jFPMonitorDiagImplObj,
                &fp_monitor_diag_info);
            if (status == OK)
            {
                jret = JNI_OK;
            }
        }
    }

    return jret;
}

static STATUS SerializeFPMonitorDiagnostics(_in_ NatEnv *env,
    _in_ jobject jFPMonitorDiagImplObj, _in_ const FP_MONITOR_DIAGNOSTICS_INFO *fp_diag_info)
{
    STATUS status = ERROR;
    JNI_FP_MONITOR_DIAGS_REF jni_fp_monitor_diags = NULLVAL;

    jni_fp_monitor_diags = (JNI_FP_MONITOR_DIAGS_REF)
        NAT_GET_OBJREF(env, jFPMonitorDiagImplObj);
    if (jni_fp_monitor_diags != NULLVAL)
    {
        NAT_SET_BOOLEAN(env, jni_fp_monitor_diags, fpMonitorControl,
            (jboolean)fp_diag_info->fp_monitor_control);
        NAT_SET_INT(env, jni_fp_monitor_diags, minOvertFPReceptionTime,
            (jint)fp_diag_info->min_overt_fp_reception_time);
        NAT_SET_INT(env, jni_fp_monitor_diags, thresholdTime,
            (jint)fp_diag_info->threshold_time);
        NAT_SET_INT(env, jni_fp_monitor_diags, autoTuneTime,
            (jint)fp_diag_info->auto_tune_time);
        NAT_SET_INT(env, jni_fp_monitor_diags, lastSanctionAnsiTime,
            (jint)fp_diag_info->last_sanction_ansi_time);
        status = OK;
    }

    return status;
}
#endif /* FEATURE_FP_MONITORING */

NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetLastScanTime(NatEnv *env, jclass thisClass, jint jScanType)
{
    STATUS status = ERROR;
    jint jScanTime = JNI_ERROR;
    ULONG scan_time = 0;

    switch (jScanType)
    {
    case SCAN_TYPE_SERVICE:
        status = ENGAPIOnSimGetLastServiceScanTime(&scan_time);
        break;

    case SCAN_TYPE_EIT:
        status = ENGAPIEITSchScanStoreGetLastStorageTime(&scan_time);
        break;

    default:
        break;
    }

    if (status == OK)
        jScanTime = scan_time;

    return jScanTime;
}

NATEXPORT void NATCALL NATDIAGNOSTICS_natGetABRStreamingDiagnostics(NatEnv *env, jobject jABRDiagImplObj)
{
    STATUS status = ERROR;
    CORE_ABR_DIAGNOSTIC_INFO abr_diag_info = {0};

    if(jABRDiagImplObj != 0)
    {
        status = ENGAPIDiagnosticsGetABRStreamingDiagnostics(&abr_diag_info);
        SerialiseABRDiagnostics(env, jABRDiagImplObj,&abr_diag_info,status);
    }
}

#ifdef FEATURE_DRM_SUPPORT
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetDRMDiagnostics( NatEnv *env,  jclass thisClass, jobject jDRMDiagImplObj )
{
    STATUS status = ERROR;
    VGDRM_SAC_STATUS_INFO sgw_sac_info = {0};
    CADRM_DIAGNOSTIC_PARAMETER diagnostic = {0};

    if (( env != 0 ) && ( jDRMDiagImplObj != 0 ))
    {
        diagnostic.sgw_sac_info = &sgw_sac_info ;
        if ( OK == ENGAPIDiagnosticsGetDRMDiagnostics( &diagnostic))
        {
            status = SerialiseDRMDiagnostics( env, jDRMDiagImplObj, &diagnostic );
        }
    }
    return ( OK == status ) ? JNI_OK : JNI_ERROR ;
}

NATEXPORT jstring NATCALL NATDIAGNOSTICS_natGetDRMDeviceID(NatEnv *env, jclass thisClass)
{
    jstring jDeviceID                                    = 0;
    UBYTE device_id[VGDRM_DEVICE_ID_LENGTH]             = {0};
    STATUS  status                                          = ERROR;

    if (env != NULL)
    {
        status =  ENGAPIDiagnosticsGetDRMDeviceID(device_id);
        if(OK == status)
        {
            jDeviceID = JavaStringFromCByteArray(env, (UBYTE *) device_id);
        }
    }

    return jDeviceID;
}
#endif

#ifdef FEATURE_GIRGIT_MANAGER
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetNumofGirgitSkins(NatEnv *env, jclass thisClass)
{
    GiM_STATUS status = GiM_ERROR;
    jint num_of_skins = 0;
    GiM_DIAGNOSTICS gim_diags = {{0}};
    UBYTE skin_index = 0;

    status =  GiMAPIGirgitManagerGetDiagnostics(&gim_diags);

    if (status == GiM_OK)
    {
        while (gim_diags.skin_diags[skin_index++].skin_status != SKIN_STATUS_INVALID)
        {
           num_of_skins++;
        }
    }
    return num_of_skins;
}

NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetGirgitDiagnostics(NatEnv *env, jclass thisClass,jobject jObjGirgitDiagnostics)
{
    GiM_STATUS status = GiM_ERROR;
    jint jRet = JNI_ERROR;
    GiM_DIAGNOSTICS gim_diags = {{0}};

    if(jObjGirgitDiagnostics != 0)
    {
        status =  GiMAPIGirgitManagerGetDiagnostics(&gim_diags);
        if (status == GiM_OK)
        {
            if (SerialiseGirigtDiagnostics(env,&gim_diags,jObjGirgitDiagnostics) == OK)
            {
                jRet = JNI_OK;
            }
        }
    }

    return jRet;
}
#endif

NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetNvramCorruptionInfo(NatEnv *env,
    jclass thisClass, jobject jDate, jobject jCount)
{
	STATUS status = ERROR;
	NAT_INT_OBJREF jni_date = NULL;
	NAT_INT_OBJREF jni_count = NULL;
	NVRAM_CORRUPTION_INFO corruption_info = {0};
	jint jRet = JNI_ERROR;

	jni_date = (NAT_INT_OBJREF )NAT_GET_OBJREF(env, jDate);
	jni_count = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jCount);
	if (jni_date != NULLVAL && jni_count != NULLVAL)
	{
        status = ENGAPIStorageGetNvramCorruptionInfo(&corruption_info);
        if (status == OK)
        {
            jRet = JNI_OK;
            NAT_SET_INT(env, jni_date, value, (jint)corruption_info.date);
            NAT_SET_INT(env, jni_count, value, (jint)corruption_info.counter);
        }
	}
	return jRet;
}

#if ((defined FEATURE_EPGE_UPNP_DEVICE_SETTINGS) || (defined FEATURE_MR_DVR_SERVER))
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetNumberOfStreamingClients(
                              NatEnv * env, jclass thisClass)
{
    ULONG sessions_count = 0;
    /* FEATURE_UPNP_MEDIASERVER is not currently support as lower
       layer implementation is not yet available */
#ifdef FEATURE_MR_DVR_SERVER
    STATUS status = ERROR;
    UBYTE client_ip_list[MAX_CLIENTS_SUPPORTED][IPV6_ADDRESS_LENGTH] = {{0}};

    sessions_count = MAX_CLIENTS_SUPPORTED;
    status = ENGAPIStreamGetStreamingClientList(client_ip_list,
                                               &sessions_count);
    if (status != OK)
    {
        sessions_count = 0;
    }
#endif /* #if FEATURE_MR_DVR_SERVER */

    return sessions_count;
}

NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetStreamingClientList(
                          NatEnv *env, jclass thisClass,jobjectArray jObjArray)
{
    jint jRet = JNI_ERROR;
    /* FEATURE_UPNP_MEDIASERVER is not currently support as lower
       layer implementation is not yet available */
#ifdef FEATURE_MR_DVR_SERVER
    STATUS status = ERROR;
    USHORT list_cnt = 0;
    ULONG sessions_count = 0;
    jstring jTempString = 0;
    UBYTE client_ip_list[MAX_CLIENTS_SUPPORTED][IPV6_ADDRESS_LENGTH] = {{0}};

    sessions_count = NAT_GET_ARRAY_LEN(env, jObjArray);

    status = ENGAPIStreamGetStreamingClientList(client_ip_list,
                                               &sessions_count);
    if (status == OK)
    {
        for(list_cnt = 0; list_cnt < sessions_count; list_cnt++)
        {
            jTempString = JavaStringFromCByteArray(env, client_ip_list[list_cnt]);
            NAT_SET_OBJECTARRAY_ELEMENT(env, jObjArray, list_cnt, jTempString);
        }

        jRet = JNI_OK;
    }
#endif /* #if FEATURE_MR_DVR_SERVER */

    return jRet;
}
#endif /* #if ((defined FEATURE_EPGE_UPNP_DEVICE_SETTINGS) || (defined FEATURE_MR_DVR_SERVER)) */

#ifdef FEATURE_MEDIA_GATEWAY
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetMediaGatewayDiagnosticsImpl(_in_ NatEnv *env,
    _in_ jobject jMediaGatewayDiagnostics)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    MEDIAGATEWAY_DIAG_INFO mgw_diag_info = {0};

    if ((env != NULL) && (jMediaGatewayDiagnostics != NULLVAL))
    {
        status = ENGAPIDiagnosticsGetMediaGatewayDiagnostics(&mgw_diag_info);
        if (status == OK)
        {
            status = SerializeMediaGatewayDiagnostics(env,
                jMediaGatewayDiagnostics, &mgw_diag_info);
            if (status == OK)
            {
                jRet = JNI_OK;
            }
        }
    }
    return jRet;
}

static STATUS SerializeMediaGatewayDiagnostics(_in_ NatEnv *env,
    _in_ jobject jMediaGatewayDiagnostics, _in_ MEDIAGATEWAY_DIAG_INFO *mgw_diag_info)
{
    STATUS status = ERROR;
    JNI_MEDIAGATEWAY_DIAG_INFO_REF jni_mw_diags = NULLVAL;

    jni_mw_diags = (JNI_MEDIAGATEWAY_DIAG_INFO_REF)NAT_GET_OBJREF(env, jMediaGatewayDiagnostics);

    if (jni_mw_diags != NULLVAL)
    {
        NAT_SET_INT(env, jni_mw_diags, hostingStatus, mgw_diag_info->hosting_status);
        status = OK;
    }

    return status;
}
/* Returns number of remote client connected to MediaGateway */
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetNumberOfRemoteClients(
                              NatEnv * env, jclass thisClass,jint jType)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    USHORT remote_client = 0;

    status = ENGAPIDiagnosticsGetNumConnectedClient((USHORT)jType,&remote_client);
    if (status != OK)
    {
         remote_client = 0;
    }
    jRet = remote_client;

    return jRet;
}
/* Return list of information about connected client to MediaGateway */
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetRemoteClientList(
                          NatEnv *env, jclass thisClass,jint jType,jobjectArray jRemoteClientList)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    jobject jClientInfo = 0;
    REMOTE_CLIENT_INFO mgw_remote_client_info[MAX_REMOTE_DEVICE] = {0};
    ULONG list_size = 0;
    ULONG num_client = 0;
    ULONG list_cnt =0;
    jstring jTempidString = 0;
    jstring jTempipString = 0;
    JNI_MEDIAGATEWAY_CLIENT_INFO_REF jni_mw_client = NULLVAL;

    list_size = NAT_GET_ARRAY_LEN(env, jRemoteClientList);
    num_client = list_size;
/* remote_client field is modified based on currently connected client */
    status = ENGAPIDiagnosticsGetConnectedClientList((USHORT)jType,&num_client,mgw_remote_client_info);

    if (status == OK)
    {
     /* To avoid array overflow Java object have memory allcoated only for list_size objects*/
        for(list_cnt = 0; ((list_cnt < list_size) && (list_cnt < num_client)); list_cnt++)
        {
            jClientInfo = NAT_GET_OBJECTARRAY_ELEMENT(env, jRemoteClientList, list_cnt);
            if(jClientInfo != 0 )
            {
                jTempidString = JavaStringFromCByteArray(env, mgw_remote_client_info[list_cnt].dev_name);
                jTempipString = JavaStringFromCByteArray(env, mgw_remote_client_info[list_cnt].dev_ip);

                jni_mw_client = (JNI_MEDIAGATEWAY_CLIENT_INFO_REF)NAT_GET_OBJREF(env,jClientInfo);

                NAT_SET_OBJECT(env, jni_mw_client, id, NAT_SIG_JSTRING, jTempidString);
                NAT_SET_OBJECT(env, jni_mw_client, ip, NAT_SIG_JSTRING, jTempipString);
            }
        }
        jRet = JNI_OK;
    }
    return jRet;
}

NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetLocatorType(
                          NatEnv *env, jclass thisClass,jstring jClientId)
{
    jint jLocType = 0;
    STATUS status = ERROR;
    UBYTE   client_dev_name[REMOTE_DEVICE_NAME_MAX_LENGTH] =   {0};
    LOCATOR locator = {0};

    JavaStringToCUBYTEArray(env,jClientId, client_dev_name, REMOTE_DEVICE_NAME_MAX_LENGTH);

    status  = ENGAPIDiagnosticsGetMGWClientLocator(client_dev_name,&locator);

    if (status == OK)
    {
         jLocType = (jint) locator.loc_type;
    }
    return jLocType;
}

/* Return Locator information about connected client to MediaGateway */
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetLocator(
                          NatEnv *env, jclass thisClass,jstring jClientId,jobject jLocator)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    UBYTE   client_dev_name[REMOTE_DEVICE_NAME_MAX_LENGTH] =   {0};
    JNI_LOCATOR jni_loc = {0};
    LOCATOR locator = {0};
    JavaStringToCUBYTEArray(env,jClientId, client_dev_name, REMOTE_DEVICE_NAME_MAX_LENGTH);
    status = NATLOCATOR_DeSerialiseLocatorToEngineLocator (env,
				jLocator, &locator);

    if(status == OK)
    {
        status = ENGAPIDiagnosticsGetMGWClientLocator(client_dev_name,&locator);

    	if(status == OK)
    	{
   		status =NATLOCATOR_SerialiseLocatorFromEngineLocator (env,
						jLocator, &locator);
    		if(status == OK)
    		{
    			jRet = JNI_OK;
    		}
    	}
    }
    return jRet;
}
#endif
static void
    SerialiseABRDiagnostics(_in_ NatEnv *env, _in_ jobject jABRDiagImplObj,
         _in_ CORE_ABR_DIAGNOSTIC_INFO *abr_diag_info, _in_ STATUS status)
{
    jlong data = {0};
    JNI_ABR_DIAGNOSTICS_REF jni_abr_diags = NULLVAL;

    jni_abr_diags = (JNI_ABR_DIAGNOSTICS_REF)NAT_GET_OBJREF(env, jABRDiagImplObj);

    if(jni_abr_diags != NULLVAL)
    {
        NAT_SET_INT(env, jni_abr_diags, status, status);
        if(status == OK)
        {
            NAT_SET_LONG_VAL(data, 0, abr_diag_info->observed_bitrate);
            NAT_SET_LONG(env, jni_abr_diags, currentStreamingRate, data);

            NAT_SET_LONG_VAL(data, 0, abr_diag_info->decoded_chunk_bitrate);
            NAT_SET_LONG(env, jni_abr_diags, currentDecodedChunkBitRate, data);

            NAT_SET_LONG_VAL(data, 0, abr_diag_info->decoded_chunk_no);
            NAT_SET_LONG(env, jni_abr_diags, currentDecodedChunkNumber, data);

            NAT_SET_LONG_VAL(data, 0, abr_diag_info->downloaded_chunk_bitrate);
            NAT_SET_LONG(env, jni_abr_diags, currentDownloadingChunkBitRate, data);

            NAT_SET_LONG_VAL(data, 0, abr_diag_info->actual_sub_channels_num);
            NAT_SET_LONG(env, jni_abr_diags, numberOfAvailableBitRate, data);

            NAT_SET_LONG_VAL(data, 0, abr_diag_info->downloaded_chunk_no);
            NAT_SET_LONG(env, jni_abr_diags, lastDownloadedChunkNumber, data);

            NAT_SET_LONG_VAL(data, 0, abr_diag_info->downloaded_chunk_size);
            NAT_SET_LONG(env, jni_abr_diags, lastDownloadedChunkSize, data);

            NAT_SET_LONG_VAL(data, 0, abr_diag_info->decoded_chunk_size);
            NAT_SET_LONG(env, jni_abr_diags, currentDecodedChunkSize, data);
            }
    }
}

#ifdef FEATURE_DRM_SUPPORT
static STATUS
    SerialiseDRMDiagnostics( NatEnv *env, jobject jDRMDiagImplObj,
                                                                 CADRM_DIAGNOSTIC_PARAMETER  *diagnostic )
{
    STATUS status = ERROR ;
    jobject sacStatusObj = 0 ;
    JNI_SAC_STATUS_REF jSacStatus = NULLVAL ;
    JNI_DRM_DIAGNOSTICS_REF jDRMDiagnostics = NULLVAL;

    jDRMDiagnostics = ( JNI_DRM_DIAGNOSTICS_REF ) NAT_GET_OBJREF( env, jDRMDiagImplObj );

    if ( jDRMDiagnostics != NULLVAL )
    {
        sacStatusObj = (NAT_GET_OBJECT(env, jDRMDiagnostics, sacStatus, "Lcom/nds/epg/diagnostics/SACStatus;"));
        jSacStatus = ( JNI_SAC_STATUS_REF ) NAT_GET_OBJREF(env, sacStatusObj);
        if ( jSacStatus != NULLVAL )
        {
            jSacStatus->sacStatus = diagnostic->sgw_sac_info->sac_error_type ;
            NAT_SET_INT(env, jSacStatus, sacStatus, jSacStatus->sacStatus );
            status = OK ;
        }
    }
    return status ;
}
#endif

#ifdef FEATURE_PROXIMITY_SUPPORT
static void SerializeDomainDeviceProximityInfoArray(NatEnv *env, jobjectArray jDomainList, PROXIMITY_DIAGNOSTICS_DATA* proximity_info)
{
    JNI_DOMAIN_DEVICE_PROXIMITY_INFO_REF jni_domain_device_info = NULLVAL;
    UBYTE count = 0;
    jstring jDeviceId = 0;
    jstring jExtraInfo = 0;

    if (jDomainList != 0)
    {
        //Should we check for NAT_GET_ARRAY_LEN(env, array) or num_of_devices
        for (count = 0; count < proximity_info->num_of_devices; count++)
        {
            jDeviceId = JavaStringFromCByteArray(env, proximity_info->device_info[count].device_id);

            jni_domain_device_info = (JNI_DOMAIN_DEVICE_PROXIMITY_INFO_REF)NAT_GET_OBJREF(env,
                NAT_GET_OBJECTARRAY_ELEMENT(env, jDomainList, count));
            if (NULLVAL != jni_domain_device_info)
            {
                NAT_SET_OBJECT(env, jni_domain_device_info, deviceID, NAT_SIG_JSTRING, jDeviceId);
                NAT_SET_INT(env, jni_domain_device_info, lastTestTime, proximity_info->device_info[count].last_test_time);
                NAT_SET_INT(env, jni_domain_device_info, lastSuccessfulTestTime, proximity_info->device_info[count].last_successful_test_time);
                NAT_SET_INT(env, jni_domain_device_info, lastRTT, proximity_info->device_info[count].last_rtt);
                NAT_SET_INT(env, jni_domain_device_info, lastTestStatus, proximity_info->device_info[count].last_reported_proximity_status);
            }

            jExtraInfo = JavaStringFromCByteArray(env, proximity_info->device_info[count].extra_info);

            jni_domain_device_info = (JNI_DOMAIN_DEVICE_PROXIMITY_INFO_REF)NAT_GET_OBJREF(env,
                NAT_GET_OBJECTARRAY_ELEMENT(env, jDomainList, count));
            if (NULLVAL != jni_domain_device_info)
            {
                NAT_SET_OBJECT(env, jni_domain_device_info, extraInfo, NAT_SIG_JSTRING, jExtraInfo);
            }
        }
    }
}

#endif

#ifdef FEATURE_DEBUG_DIAGNOSTICS
NATEXPORT jstring NATCALL NATDIAGNOSTICS_natGetFeatureDiagnosticInfo(_in_ NatEnv *env, _in_ jclass thisClass, _in_ jint jFeatureId)
    {
        STATUS              status = ERROR;
        UBYTE               *diaginfo_buffer = NULL;
        USHORT              buffer_size = EPGE_DEBUG_DIAGNOSTICS_BUFFER_SIZE;
        jstring             jDiagString = 0;

        if (( env != NULL) && (EPGE_DEBUG_DIAGNOSTICS_BUFFER_SIZE > 0))
        {
            diaginfo_buffer = APIMalloc(EPGE_DEBUG_DIAGNOSTICS_BUFFER_SIZE);
            if (diaginfo_buffer != NULL)
            {
                memset(diaginfo_buffer, 0x00, EPGE_DEBUG_DIAGNOSTICS_BUFFER_SIZE);
                status = ENGAPIDiagnosticsGetFeatureDiagnosticInfo((int)jFeatureId, diaginfo_buffer, buffer_size);
                if (status == OK)
                {
                    jDiagString = JavaStringFromCByteArray(env, diaginfo_buffer);
                }
                APIFree(diaginfo_buffer);
            }
        }
        return jDiagString;
    }
#endif

#ifdef FEATURE_SWM_SUPPORT
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetSwmDiagnostics(_in_ NatEnv *env, _in_ jclass thisClass, jobject jSwmObj)
{
    jint returnValue = JNI_ERROR;
    DIAGNOSTICS_SWM swm_info = {0};

    if (( env != NULL) && (jSwmObj != 0))
    {
        if (OK == ENGAPIDiagnosticsGetSwmDiagnostics(&swm_info))
        {
            returnValue = JNI_OK;
            SerialiseSwmdiagnostics(env, &swm_info, jSwmObj);
        }
    }

    return returnValue;
}

NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetTunerStateInfo(_in_ NatEnv *env,
    _in_ jclass thisClass, jint jTunerId, jobject jTunerStateObj)
{
    jint returnValue = JNI_ERROR;
    SWM_TUNER_STATE_INFO tuner_state_info = {0};

    if (( env != NULL) && (jTunerStateObj != 0))
    {
        if (OK == ENGAPIDiagnosticsGetSWMTunerInfo((DEVICE_NO)jTunerId, &tuner_state_info))
        {
            SerialiseTunerStateInfo(env, &tuner_state_info, jTunerStateObj);
            returnValue = JNI_OK;
        }
    }

    return returnValue;
}

static void SerialiseSwmdiagnostics(_in_ NatEnv *env,
    _in_ DIAGNOSTICS_SWM *swm_info, _out_ jobject jSwmObj)
{
    JNI_SWM_DIAGNOSTICS_REF jni_swm_diags = NULLVAL;

    jni_swm_diags = (JNI_SWM_DIAGNOSTICS_REF)NAT_GET_OBJREF(env, jSwmObj);

    if (NULLVAL != jni_swm_diags)
    {
        NAT_SET_INT(env, jni_swm_diags, detectionStatus, swm_info->detected);
        NAT_SET_INT(env, jni_swm_diags, firmwareVersion, swm_info->firmware_version);
    }
}

static void SerialiseTunerStateInfo(_in_ NatEnv *env,
    _in_ SWM_TUNER_STATE_INFO *tuner_state_info, _out_ jobject jTunerStateObj)
{
    JNI_TUNER_STATE_INFO_REF jni_tuner_state = NULLVAL;

    jni_tuner_state = (JNI_TUNER_STATE_INFO_REF)NAT_GET_OBJREF(env, jTunerStateObj);

    if (NULLVAL != jni_tuner_state)
    {
        NAT_SET_INT(env, jni_tuner_state, registrationState, tuner_state_info->tuner_state);
        NAT_SET_INT(env, jni_tuner_state, channelFrequency, tuner_state_info->channel_frequency);
    }
}
#endif /* FEATURE_SWM_SUPPORT */

/* Get the Tuner Front End Diagnostics Data */
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetFrontEndSourceType(NatEnv *env, jclass thisClass, jint jSourceConnectionType)
{
    jint   frontEndSource  = JNI_ERROR  ;
    jint   type = jSourceConnectionType; /* To Remove warning */

#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
    if(JNI_OK != ENGAPIDiagnosticsGetFrontEndSourceType(type , &frontEndSource))
    {
        frontEndSource = JNI_ERROR ;
    }
#endif /* FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST */

    return frontEndSource;
}

#ifdef FEATURE_IP_CMDC_CLIENT

NATEXPORT jint NATCALL NATDIAGNOSTICS_natRequestCMDCServerStatus(_in_ NatEnv *env, _in_ jobject jCmdcDiagObj)
{
    STATUS status = ERROR;
    JNI_CMDC_SERVER_DIAGNOSTICS_REF jni_cmdc_diag = NULLVAL;
    NAT_CLASSREF clsp = NULL;
    ULONG req_handle = 0;

    if ((env != NULL) && (jCmdcDiagObj != 0))
    {
        jni_cmdc_diag = (JNI_CMDC_SERVER_DIAGNOSTICS_REF)NAT_GET_OBJREF(env, jCmdcDiagObj);
        if(jni_cmdc_diag != NULLVAL)
        {
            f_cmdcDiagCallbackObj = NAT_GET_OBJECT(env, jni_cmdc_diag,
                handler, "Lcom/nds/core/epg/diagnostics/CMDCServerDiagnosticsImpl$CMDCServerStatusHandler;");
            clsp = NAT_GET_OBJCLASSREF(env, f_cmdcDiagCallbackObj);
        }

        if(clsp != NULL)
        {
            f_ptrCmdcDiagCallbackMeth = NAT_GET_METHOD(env,
                clsp, clsp->first_method_index, "handleStatus", "(I)V");
            NAT_SET_PERSIST_OBJECT((Globals *)env, f_cmdcDiagCallbackObj);
            status = ENGAPIDiagnosticsRequestCMDCServerStatus(NotifyJava_CMDCServerStatus, &req_handle);

            if (OK == status)
            {
                NAT_SET_INT(env, jni_cmdc_diag, activeReqHandle, req_handle);
            }
        }
    }
    return  (status == OK) ? JNI_OK : JNI_ERROR;
}

NATEXPORT jint NATCALL NATDIAGNOSTICS_natCancelCMDCServerStatusRequest(_in_ NatEnv *env, _in_ jobject jCmdcDiagObj)
{
    STATUS status = ERROR;
    JNI_CMDC_SERVER_DIAGNOSTICS_REF jni_cmdc_diag = NULLVAL;
    ULONG req_handle = 0;

    if ((env != NULL) && (jCmdcDiagObj != 0))
    {
        jni_cmdc_diag = (JNI_CMDC_SERVER_DIAGNOSTICS_REF)NAT_GET_OBJREF(env, jCmdcDiagObj);
        if(jni_cmdc_diag != NULLVAL)
        {
            req_handle = NAT_GET_INT(env, jni_cmdc_diag, activeReqHandle);
            ENGAPIDiagnosticsCancelCMDCServerStatusRequest(req_handle);
            status = OK;
        }
    }
    return  (status == OK) ? JNI_OK : JNI_ERROR;
}

static STATUS  NotifyJava_CMDCServerStatus(_in_ UBYTE serverStatus)
{
    /* make sure there is a listener */
    if (f_ptrCmdcDiagCallbackMeth != NULLVAL)
    {
        /* Call the callback method of the object registered earlier */
        CALL_VOID_METHOD_NPARAMS(gEnv,
                                 f_ptrCmdcDiagCallbackMeth,
                                 f_cmdcDiagCallbackObj,
                                 0,    /* refs mask */
                                 1,
                                 serverStatus);
    }

    return OK;
}


void com_nds_core_epg_diagnostics_shutdown(void)
{
    f_ptrCmdcDiagCallbackMeth = NULL;
    f_cmdcDiagCallbackObj = 0;
}

#endif /* FEATURE_IP_CMDC_CLIENT */



#ifdef FEATURE_NETFLIX_APP
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetNetflixDiagnostics(_in_ NatEnv *env,
                                                                                jobject jNetflixDiagnostics)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    DIAGNOSTICS_NETFLIX netflix_diag_info;

    if ((NULL != env) && (NULLVAL != jNetflixDiagnostics))
    {
        memset(&netflix_diag_info, 0, sizeof(netflix_diag_info));

        status = ENGAPIDiagnosticsGetNetflixDiagnostics(&netflix_diag_info);
        if (OK == status)
        {
            status = SerializeNetflixDiagnostics(env, jNetflixDiagnostics, &netflix_diag_info);
            if (OK == status)
            {
                jRet = JNI_OK;
            }
        }
    }
    return jRet;
}

static STATUS SerializeNetflixDiagnostics(_in_ NatEnv *env, jobject jNetflixDiagnostics,
                                                      _in_ DIAGNOSTICS_NETFLIX *netflix_diag_info)
{
    STATUS status = ERROR;
    jstring jEsnNumber = 0;
    jstring jNetflixSwVersion = 0;
    JNI_NETFLIX_DIAGNOSTICS_INFO_REF jni_netflix_diag_info = NULLVAL;

    if ((NULL != env) && (NULLVAL != jNetflixDiagnostics) && (NULL != netflix_diag_info))
    {
        jEsnNumber = JavaStringFromCByteArray (env, (UBYTE *)netflix_diag_info->esn_number);
        jNetflixSwVersion = JavaStringFromCByteArray (env, (UBYTE *)netflix_diag_info->netflix_version);

        jni_netflix_diag_info = (JNI_NETFLIX_DIAGNOSTICS_INFO_REF)NAT_GET_OBJREF(env, jNetflixDiagnostics);

        if (NULLVAL != jni_netflix_diag_info)
        {
            NAT_SET_OBJECT(env, jni_netflix_diag_info, esnNumber, NAT_SIG_JSTRING, jEsnNumber);
            NAT_SET_OBJECT(env, jni_netflix_diag_info, netflixSwVersion, NAT_SIG_JSTRING, jNetflixSwVersion);
            status = OK;
        }
    }

    return status;
}

#endif
#ifdef FEATURE_DCSS_REPROGRAMMING
/* Get the last successufull reprogramming stage version from the nvram */
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetLastSuccessfullStageVersion(NatEnv *env, jclass thisClass)
    {
        jint                    last_succefull_stage_version         = INVALID_APP_ID;
        STATUS                  status              = ERROR;
        STORAGE_ODU_REPROGRAM_INFO storage_reprogram_stage_info = {0};

        if (env != NULL)
        {
            status = ENGAPIStorageGetODUReprogramInfo(&storage_reprogram_stage_info);

            if(status == OK)
            {
                last_succefull_stage_version  = storage_reprogram_stage_info.dcss_last_successful_stage_version;
            }
        }
        return last_succefull_stage_version;
    }

#endif

#ifdef FEATURE_CHANNEL_SEGMENTATION
/* Converts a CS_DIAGNOSTICS_INFO structure to JNI_CS_DIAGNOSTICS_INFO_REF derived from jChannelSegmentationDiagnostics*/
static STATUS SerialiseChannelSegmentationDiagnosticsInfo(
                     _in_ NatEnv *env, _out_ jobject jChannelSegmentationDiagnostics,
                     _in_ CS_DIAGNOSTICS_INFO *cs_diagnostics)
{
    STATUS status = ERROR;
    JNI_CS_DIAGNOSTICS_INFO_REF jni_channel_seg_diag_info = NULLVAL;
    jshortArray jTempShortArray = (jshortArray)NULL;
    jstring jprofileFileName = 0;
    jstring jcampaignFileName = 0;

    if ((NULL != env) && (0 != jChannelSegmentationDiagnostics)
         && (NULL != cs_diagnostics))
    {
        jni_channel_seg_diag_info = (JNI_CS_DIAGNOSTICS_INFO_REF) NAT_GET_OBJREF(
                                     env, jChannelSegmentationDiagnostics);
        if (jni_channel_seg_diag_info != NULLVAL)
        {
            NAT_SET_INT(env, jni_channel_seg_diag_info, profile_version, cs_diagnostics->profile_version);
            NAT_SET_INT(env, jni_channel_seg_diag_info, campaign_version, cs_diagnostics->campaign_version);
            NAT_SET_INT(env, jni_channel_seg_diag_info, schema_version, cs_diagnostics->schema_version);

            jprofileFileName = JavaStringFromCByteArray (env, (UBYTE *)cs_diagnostics->profile_file_name);
            jcampaignFileName = JavaStringFromCByteArray (env, (UBYTE *)cs_diagnostics->campaign_file_name);
            jTempShortArray = JavaShortArrayFromCUByteArray (env, (UBYTE *)cs_diagnostics->applicable_profiles,
                                                            cs_diagnostics->num_profile);

            /* Create string needs 'allocate_object()'. if there is any Garbage collection in the above functions, 
            then 'jni_channel_seg_diag_info' reference can change.
            so it needs to fetch Object reference again. */
            jni_channel_seg_diag_info = (JNI_CS_DIAGNOSTICS_INFO_REF) NAT_GET_OBJREF(env, jChannelSegmentationDiagnostics);
            NAT_SET_OBJECT(env, jni_channel_seg_diag_info, profile_file_name, NAT_SIG_JSTRING, jprofileFileName);
            NAT_SET_OBJECT(env, jni_channel_seg_diag_info, campaign_file_name, NAT_SIG_JSTRING, jcampaignFileName);
            NAT_SET_OBJECT(env, jni_channel_seg_diag_info, applicable_profiles, "[S", jTempShortArray);

            status = OK;
        }
    }

    return status;
}

/* Get the switched service Diagnostics Data */
NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo(
                                   _in_ NatEnv *env, _in_ jclass thisClass,
                                   _in_ jobject jChannelSegmentationDiagnostics)
{
    jint returnValue = JNI_ERROR;
    CS_DIAGNOSTICS_INFO cs_diagnostics = {0};
    STATUS status = ERROR;

    if ((env != NULL) && (0 != jChannelSegmentationDiagnostics))
    {
        status = ENGAPICSGetDiagnosticsInfo(&cs_diagnostics);
        if (OK == status)
        {
            status = SerialiseChannelSegmentationDiagnosticsInfo(env, jChannelSegmentationDiagnostics,
                                                             &cs_diagnostics);
        }
        if (status == OK)
        {
            returnValue = JNI_OK;
        }
    }
    return returnValue;
}
#endif /*FEATURE_CHANNEL_SEGMENTATION*/
