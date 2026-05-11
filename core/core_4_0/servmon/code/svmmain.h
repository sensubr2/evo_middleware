/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE 1.5
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  svmmain.h
*  Author              :  John Wood
*  Originated          :  02/12/96 21:53:06
*
*  Description         :  Header file for svmmain.h
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.15  $$Author:   ramaraom  $$Date:   Nov 13 2006 17:13:10  $
*
******************************************************************************/

#ifndef SVMMAIN_HEADER
#define SVMMAIN_HEADER

#ifdef ACTUAL_CNR
#define CNR_SCALE_FACTOR_ZERO                   (256)
#define TEN_DB                                  (10)
#endif /* ACTUAL_CNR */

/* function prototypes */
void InitialiseServiceMain(CORE_CONNECTION *pcc);
STATUS ActionFavouriteService(void *payload);
STATUS ActionManualTune(void *payload);
STATUS ActionActualTransportRef(void *payload);
#ifdef ENABLE_ATSC_SUPPORT
STATUS ActionProcessTVCT(void *payload);
#endif
STATUS ActionSelectAVService (void *payload);
STATUS ActionObtainInitialXcon (void *payload);
BOOLEAN IsItinerantSelected(void);
STATUS EndItinerantSelection(void);
void EnquireRequestedService(CORE_CONNECTION *pcc, SERVICE_REF *service);
void UpdateServiceStatus(CORE_CONNECTION *pcc);
STATUS NewNitReceived(CORE_CONNECTION *pcc);
void GetCurrentDeliveryTag(UBYTE * delivery_tag);
STATUS TuneToTransportStream(DELIVERY_DESC *delivery, XCONNECTION xconnection, TRANSPORT_REF *ts_ref);
UBYTE ConvertCoreDelTagToApiDelTag(UBYTE core_tag);
UBYTE ConvertApiDelTagToCoreTag(UBYTE api_tag);
PRODUCER_DEV_TYPE ConvertApiDelTagToCoreProdDevType(UBYTE api_tag);
PRODUCER_DEV_TYPE ConvertAPIFETypeToCoreFEType (FRONTEND_TYPE fe_type);
FRONTEND_TYPE ConvertCoreDelTagToAPIFEType(UBYTE core_tag);

STATUS ActionNewSDT(void *payload);
STATUS LookupDeliveryDescriptor(SERVICE_REF* transport_ref, DELIVERY_DESC* delivery_desc );
STATUS SendAppNewDeliveryDescriptor(DELIVERY_DESC *delivery_desc, USHORT transport_stream_id, USHORT original_network_id);
STATUS SendAppTSInfo(DELIVERY_DESC *delivery_desc);
STATUS GetSignalStrengthAndQuality(CORE_CONNECTION *pcc, PL_SIGNAL_QUALITY_XT *signal_quality);
STATUS SendAppNewChannelDefinition(void *buffer, ULONG no_of_services);
STATUS ActionRegisterSIMonitoringTS(void *payload);
STATUS ActionCheckNullConsumer(void *payload);
#ifdef POWER_MGR_SUPPORT
STATUS ActionDestroyNullConsumer(void *payload);
#endif
STATUS ConvertApiFecOuterToHdiFecOuter(UBYTE fec_outer, FEC_OUTERS *fec_out);
STATUS ConvertHdiFecOuterToApiFecOuter(FEC_OUTERS fec_out, UBYTE *fec_outer);
STATUS ConvertApiPolarisationToHdiPolarisation(UBYTE polarisation, POLARISATION *polarise);
STATUS ConvertHdiQamTypeToApiQam(QAM_TYPE qam, UBYTE *modulation);
STATUS ConvertHdiFecRatesToApiFecInner(FEC_RATES fec_rate, UBYTE *fec_inner);
#ifdef HOME_TS_MON_ENHANCEMENT
STATUS SetHomeTSMonitoringStatus(BOOLEAN hts_status);
#endif
BOOLEAN GetHomeTSMonitoringStatus(void);
BOOLEAN SetDiSEqCSwitchMode(DISEQC_SWITCH_MODE diseqc_mode);
#ifdef HDTV
STATUS GetHDMIDiags(HDMI_DIAGS *diags);
#endif
#ifdef ENABLE_HDMI_CEC_SUPPORT
STATUS GetHDMICECDiags(HDMI_CEC_DIAGS *diags);
#endif
STATUS AddSICAStreamInfoToXconnection(XCONNECTION xconnection);

DIAG_HANDLER_STATUS SVM_DiagnosticsHandler(DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER* diagnostic_parameter);
/*added for network playback diagnostics*/
DIAG_HANDLER_STATUS NWF_DiagnosticHandler(DIAGNOSTIC_TYPE diagnostic_type,
                                          DIAGNOSTIC_PARAMETER* diagnostic_parameter);
STATUS XCGetCoreConnectionList(CORE_CONNECTION **pccon,USHORT *core_conn_list_size);
BOOLEAN XCCheckAnyXconnectionActive(void);
STATUS ActionUpdateCommonTableXconnection(void *payload);
STATUS ActionRemoteActionError(void *payload);

#ifdef ENABLE_DATA_SERVICE
STATUS ActionDataServicePmt(void *payload);
#endif /* ENABLE_DATA_SERVICE */

#ifdef CDI
STATUS IPManualTune(void);
#endif
/* globally referenced data */
extern OS_EVENT *svm_semaphore;
/*Removing the volume compensation switch from here. The handling is done inside the
  function ActionNewSDTA*/
STATUS ActionNewSdta(void *payload);
STATUS ActionTuneToService(void *payload);

#ifdef CORE_DVBT2_SUPPORT
STATUS TuneToTransportStreamLevel1(DELIVERY_DESC *delivery, XCONNECTION xconnection);
#endif /*CORE_DVBT2_SUPPORT*/
UBYTE DTTVConvertHDIToApiIOMode(DTTV_IN_OUT_MODE in_out_mode);
UBYTE DTTVConvertHDIToApiGuardInterval(DTTV_GUARD_INTERVAL guard);
UBYTE DTTVConvertHDIToApiCarrierMode(DTTV_CARRIER_MODE carrier_mode);

#if defined (ENABLE_CONTENT_STREAMING) || defined (ENABLE_SYNC_AND_GO)
STATUS ActionNWIPStatusUpdateHdlr(void *payload);/*ULive01926749*/
#endif

STATUS PingRemoteHost(const BYTE* remote_address,
                         USHORT  timeout,
                         USHORT max_retries,
                         PINGFNCLBK ping_callback_fn,
                         PING_HANDLE *ping_handle,
                         ULONG network_device_type);

#ifdef ENABLE_IP_HEARTBEAT_SUPPORT
STATUS EnableHeartbeatOperation(BOOLEAN enabled);
#endif

BOOLEAN IsMultiFrontEndEnabled(void);

STATUS ActionRegisterFrontEndTypes(void *payload);

STATUS ActionSVMSetPlayPosition(void *payload);

STATUS ActionSVMSetPlaySpeed(void *payload);

STATUS SvmStoreIPManualTuneDeliveryDesc(DELIVERY_DESC *delivery_desc);

STATUS InvokeIPHandlersOnManualTune(DELIVERY_DESC * delivery_data);

void ResetIpNullXconnCreateFlag(void);
void SetIpNullXconnCreateFlag(void);
BOOLEAN GetIpNullXconnCreateFlag(void);

STATUS GetFrontendTypes(FRONTEND_TYPE *frontend_type, UBYTE *num_of_frontend_types);

STATUS ConvertApiFrontEndTypeToCoreType(PRODUCER_DEV_TYPE* prod_type, FRONTEND_TYPE frontend_type);

UBYTE GetCurrentDelTagFromat(UBYTE del_tag);

#ifdef ENABLE_LP64_SUPPORT
USHORT GetInstallationMode(void);
BOOLEAN CORE_IsBoxInIPMultiCastOTTMode( void);

#endif /* ENABLE_LP64_SUPPORT */

#endif

