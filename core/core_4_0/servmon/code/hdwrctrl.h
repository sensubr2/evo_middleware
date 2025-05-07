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
*  Project Name        :
*  Task/Module Name    :  HARDWARE CONTROL
*  File Name           :  hdrwctrl.h
*  Author              :  DMV
*  Originated          :  30/01/96 18:32:16
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.19  $$Author:   muralidharas  $$Date:   Mar 02 2005 21:22:40  $
*
******************************************************************************/

#ifndef HDWRCTRL_HEADER
#define HDWRCTRL_HEADER

#define SI_IP_ADDRESS_LIST_LENGTH               (16)
#define CA_IP_ADDRESS_LIST_LENGTH               (5)

/* IP front end device filtermask definitions. */
#define IP_ADDRESS_SRC              (0x01)
#define IP_ADDRESS_DST              (0x02)
#define IP_ADDRESS_SRC_DST          (IP_ADDRESS_SRC |IP_ADDRESS_DST)

#define DEFAULT_TS_ID               (0)
#define DEFAULT_NW_ID               (0)


/*Intializing Tag value within CORE_CONNECTION,currently for UpdateNwrkCtrlServiceStatus function */
#define SERVICE_UNAVAILABLE (0)
#define SERVICE_TUNE_FAILED (1)

#ifdef ACTUAL_CNR
#define CNR_SCALE_FACTOR_ZERO                   (256)
#define TEN_DB                                  (10)
#endif /* ACTUAL_CNR */

void MFN_DestroySlotOfXconnection(XCONNECTION xconnection);

HDI_STATUS InitialiseHardwareControl(DEVICE_NO indx);
HDI_STATUS DldRequestSatLock(DELIVERY_DESC *delivery);

BOOLEAN GetCurrentTransportRef(CORE_CONNECTION *pcc, TRANSPORT_REF *transport_ref);
void GetCurrentDelivery(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery);
STATUS NewTransportStream(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery, USHORT ts_id, USHORT on_id, BOOLEAN ts_ref_valid);
void TransportRef(CORE_CONNECTION *pcc, USHORT ts_id, USHORT on_id);

STATUS ActionNewLnbConfig(void *payload);
STATUS ActionDigitalTuneFrontEndLocked(void *payload);    /* RAYSAT_TUNING_SUPPORT */
STATUS ActionDigitalTuneFrontEndNotLocked(void *payload); /* RAYSAT_TUNING_SUPPORT */
STATUS ActionSatFrontEndLocked(void *payload);
STATUS ActionSatFrontEndNotLocked(void *payload);

#ifdef ENABLE_KAROKE_ZERO_TOLERANCE_FIX
STATUS ActionSatFrontEndNoSignal(void *payload);
#endif /* ENABLE_KAROKE_ZERO_TOLERANCE_FIX */
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
STATUS ActionCloseSNTPSockets(void *payload);

STATUS ActionSignalLevelRequest( void *payload );
/*For CoreDiag*/
STATUS ActionSignalQuality(void* payload);   /*  signal strength & BER */
STATUS ActionSignalLevelStatus( void *payload);
STATUS ActionXtSignalLevelRequest(void *payload);
STATUS ActionXtSignalLevelStatus( void *payload);

STATUS ActionDTTVFrontEndLocked(void *payload);
STATUS ActionDTTVFrontEndNotLocked(void *payload);

STATUS ActionCableFrontEndLocked(void *payload);
STATUS ActionCableFrontEndNotLocked(void *payload);

STATUS NwfPlbkFrontendLocked(XCONNECTION xconnection);
STATUS NwfPlbkFrontEndNotLocked(void *payload);
STATUS ActionAnalogueFrontEndLocked(void *payload);
STATUS ActionAnalogueFrontEndNotLocked(void *payload);

void  EnquireCurrentHardwareControlState(CORE_CONNECTION *pcc, HARDWARE_STATE *current_hardware_state);
BOOLEAN DeliveryEquivalent(DELIVERY_DESC *delivery_a, DELIVERY_DESC *delivery_b);

STATUS ActionNewLnbConfigEx(void *payload);
STATUS ActionSetLNBPower(void *payload);

STATUS SetLnb22KHzToneAppPreference(BOOLEAN lnb22khzflag);
BOOLEAN GetLnb22KHzToneAppPreference(void);
UBYTE CalculateSNRmargin(CORE_CONNECTION *pcc, uint32_t error_count, uint32_t error_window, FEC_RATES fec);

void MFN_ClearCurrentTSInfo(XCONNECTION xconn);
STATUS ActionSetDiSEqCSwitchMode(void *payload);
STATUS ActionRestoreLnbConfig(void *payload);
STATUS GetTunerFrequency(ULONG tuner_id, PRODUCER_DEV_TYPE  type, ULONG *frequency);
STATUS GetNumberOfTuners(LONG *tuner_number);
STATUS GetPolarisationAndLocalOscFrequency (ULONG tuner_id,PRODUCER_DEV_TYPE  type,
                    UBYTE *polarisation, ULONG* local_osc_frequency,LNB_PARAMS_EX* lnb_config );
void NotifyTunerStateChanged (PRODUCER_DEV_TYPE type,DEVICE_NO number,TUNER_STATUS status );
/* GET - IP  CQ1134276 */
STATUS NwPlbFrontEndUnderflow(void *payload);
void SignalLossNwfPlayback(void);
void StopNwfPlayback(void);
void StartNwfPlayback(void);

HDI_STATUS ReAdjustLNB(XC_FRONTEND_PRODUCER *pprod, DELIVERY_DESC *delivery, XCONNECTION xconn);
UBYTE GetDeliveryDescTagFromProdType(ULONG prod_type);
/* ulive01465851, Hybrid TV support*/

void UpdateIPTVConfigTableArray(TABLE_PARAM *table_param);
void UpdateTSConfigTableArray(TABLE_PARAM *table_param);
void UpdateNewTs(DBM_PL_NEW_TRANSPORT_STREAM *new_ts,TABLE_PARAM *table_param);
STATUS ActionControlHardwareDevices(void *payload);
STATUS SwitchXSystemMode(void *payload);



#ifdef ENABLE_DISEQC_COMMANDS_ON_EVERY_CHANN_CHG
/*******************************************************************************
 *
 *  Function Name : ResendDiseqcCommand
 *  Description   : Is called to send diseqc commands on every channel change
 *                  CQ 772072 - Diseq command to be sent on every channel change
 *
 *  Parameters    : [IN] XC_FRONTEND_PRODUCER *pprod,
 *                  [IN] DELIVERY_DESC *delivery
 *  Changes       :
 *  Returns       : OK on success
 *                  NOT_OK on failure
 *
 ******************************************************************************/
HDI_STATUS ResendDiseqcCommand(XC_FRONTEND_PRODUCER *pprod, DELIVERY_DESC *delivery);
#endif /* ENABLE_DISEQC_COMMANDS_ON_EVERY_CHANN_CHG */


#ifdef CDI
void AddStreamToXconnection(XCONNECTION xconnection, IP_STREAM_INFORMATION *ip_stream_info,BOOLEAN join_to_multicast);
void RemoveSpecificIPStreamFromXconnection(XCONNECTION xconnection, UBYTE stream_type,BOOLEAN remove_from_multicast);
void NotifyXconnConnStatus(CORE_CONNECTION *pcc, XCONN_CONNECT_RESULT result_elem);
void NotifyXconnStopStatus(CORE_CONNECTION *pcc, XCONN_STOP_RESULT result_elem);


/* GET - IP  CQ1134276 */
STATUS RemoveAllStreamFromXconnection(CORE_CONNECTION *pcc);
STATUS NewTransportStream_TS(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery);
STATUS NewTransportStream_NonTS(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery);
STATUS NewTransportStream_Abr(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery);
STATUS NewTransportStream_Multicast(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery);
STATUS NewTransportStream_Unicast(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery);


STATUS ActionIPFrontEndLocked(void *payload);
STATUS ActionIPFrontEndNotLocked(void *payload);
STATUS IPFrontendRenewMulticastGroup(void);
STATUS IPFrontendRemoveMulticastGroup(void);
STATUS IPFrontendAddMulticastGroup(void);
typedef STATUS (*JoinMulticastAddress)(LONG socket_desc, BYTE* ip_address);
typedef STATUS (*DropMulticastAddress)(LONG socket_desc, BYTE *ip_address);

#endif

STATUS NewTransportStreamIPFrontend_Dummy (CORE_CONNECTION *pcc,DELIVERY_DESC *delivery);
STATUS NewTransportStreamIPFrontend_Multicast (CORE_CONNECTION *pcc,DELIVERY_DESC *delivery);
STATUS NewTransportStreamIPFrontend_UDP (CORE_CONNECTION *pcc,DELIVERY_DESC *delivery);

BOOLEAN IsTerrestrialService(XCONNECTION xconnection);
STATUS GetLNBNumber(USHORT orb_position, UBYTE we_flag, ULONG frequency, UBYTE *lnb_number);
UBYTE GetLnb22khzToneSelection(UBYTE lnb_number, ULONG frequency);
ULONG ConvertBCD(ULONG BCD_value);
UBYTE GetLNBNoByProd(DEVICE_NO prod_dev_no);
XCONNECTION GetXconnByLnbNo(UBYTE lnb_no);

#ifdef ENABLE_SATCR_SUPPORT
extern STATUS SetSatCRUserBandInfo(SATCR_USERBAND_INFO *satcr_ub_info, USHORT network_id);
extern STATUS SetSatCRUserBandConfigType(ULONG ub_set_used);
#endif /* ENABLE_SATCR_SUPPORT */

STATUS NewTransportStreamLevel1(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery, USHORT ts_id, USHORT on_id, BOOLEAN ts_ref_valid);
BOOLEAN IsTuneRequestDvbT2Level1(const DELIVERY_DESC *delivery);
DIGITAL_TUNE_TYPE GetDigitalTuneType(CORE_CONNECTION *pcc);
void SetDigitalTuneType(CORE_CONNECTION *pcc, DIGITAL_TUNE_TYPE tune_type);
#ifdef CORE_DVBT2_SUPPORT
STATUS GetDigitalTuneTps(CORE_CONNECTION *pcc, DIGITAL_TUNE_TPS *tps_info);
STATUS GetDigitalTunePlpList(CORE_CONNECTION *pcc, PLP_INFO *plp_info);
#endif /*CORE_DVBT2_SUPPORT*/

STATUS GetLNBParams(DEVICE_NO tuner_device_id, LNB_PARAMS_EX *lnb_param, DELIVERY_DESC *delivery);
ULONG CalculateSwitchPoint(ULONG min_tuner_frequency, ULONG signal_frequency, LNB_PARAMS_EX *lnb_config);

BOOLEAN IsAllMediaDevicesClosed(void);

#endif

