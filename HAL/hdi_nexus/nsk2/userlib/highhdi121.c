/* 
=  
                                        Highhdi121.c   
  Description			:	This is the C file for CA Hardware Driver High-Level Interface for NSK2 chips
=
====================================================================================================*/

#include <stdio.h>

#include "bstd.h"
#include "nexus_nsk2hdx.h"
#include "nsk2hdi_test_mw.h"
#include "nsk2hdi_test_liveplay.h"
#include "highhdi121.h"
#include "nsk2mw.h"

extern NEXUS_NSKHDX_SmartcardModuleHandle g_SCModule;

extern NEXUS_NSKHDX_EmmHandle g_NSKEmmHandle;
extern NEXUS_NSKHDX_EcmModuleHandle g_NSKEcmModuleHandle; 


BDBG_MODULE(nsk2hdx);

extern NDS_STATUS32 NSK2HDX_CardInserted(NDS_ULONG screader_id);

extern NDS_STATUS32 NSK2HDX_CardRemoved(NDS_ULONG  screader_id);

extern void ecmProc();
extern NDS_ULONG NSK2_GetXConnection (void);


const char NSK2_VERSION[] = "1.4.0";
NDS_STATUS32 NSK2HDX_GetCaDriverVersion (char    **version_string){
	*version_string = NSK2_VERSION;
	return BERR_SUCCESS;
}


/*
NDS_STATUS32 NSK2HDX_CardError(NDS_ULONG screader_id){
}

*/
NDS_STATUS32 NSK2HDX_CheckCardPresence (NDS_ULONG	screader_id, 
                                      NDS_ULONG *card_presence){
	 NEXUS_NSKHDX_SmartcardHandle hHandle=NEXUS_NSKHDX_Smartcard_GetChannelHandle(g_SCModule, screader_id); 
	 NEXUS_NSKHDX_Smartcard_CheckPresenceState cardPres;
	 if(NEXUS_NSKHDX_Smartcard_CheckPresence(hHandle, &cardPres)!=BERR_SUCCESS)
	 	{
		BDBG_ERR((" Fail to get card status!\n"));
		return NSK2HDX_FAIL;
	 }
	if(cardPres == NEXUS_NSKHDX_SMARTCARD_CARD_REMOVED) *card_presence = NSK2HDX_CARD_REMOVED;
	else *card_presence = NSK2HDX_CARD_INSERTED ;
	return NSK2HDX_OK; 
}



NDS_STATUS32 NSK2HDX_SetVccLevel(NDS_ULONG	screader_id, NDS_UBYTE vcc_level){
	 NEXUS_NSKHDX_SmartcardHandle hHandle=NEXUS_NSKHDX_Smartcard_GetChannelHandle(g_SCModule, screader_id); 
	 NEXUS_NSKHDX_Smartcard_VccLevel  level;

	 if(vcc_level == NSK2HDX_VCC_3V) level = NEXUS_NSKHDX_SMARTCARD_VCC_LEVEL_3V;
	 else if(vcc_level == NSK2HDX_VCC_5V) level = NEXUS_NSKHDX_SMARTCARD_VCC_LEVEL_5V;
	 else {
		BDBG_ERR((" Incorrect voltage level!\n"));
		return NSK2HDX_FAIL;
	 }
	 if(NEXUS_NSKHDX_Smartcard_SetVccLevel(hHandle, level) != BERR_SUCCESS) {
		BDBG_ERR(("Fail to set Vcc levle!\n"));
		return NSK2HDX_FAIL; 

	 }
	return NSK2HDX_OK; 
}


NDS_STATUS32 NSK2HDX_SetVcc(NDS_ULONG screader_id, NDS_UBYTE vcc_switch){
	 NEXUS_NSKHDX_SmartcardHandle hHandle=NEXUS_NSKHDX_Smartcard_GetChannelHandle(g_SCModule, screader_id); 
	 NEXUS_NSKHDX_Smartcard_VccPowerState power;
	 if(vcc_switch == NSK2HDX_VCC_ON) power = NEXUS_NSKHDX_SMARTCARD_VCC_ON;
	 else if(vcc_switch == NSK2HDX_VCC_OFF) power = NEXUS_NSKHDX_SMARTCARD_VCC_OFF;
	 else{
		BDBG_ERR(("Incorrect power switch!\n"));
		return NSK2HDX_FAIL; 
	 }

	if(NEXUS_NSKHDX_Smartcard_SetVccPower(hHandle, power) != BERR_SUCCESS) {
		BDBG_ERR(("Fail to set Vcc switch!\n"));
		return NSK2HDX_FAIL; 

	 }
	return NSK2HDX_OK; 
}

NDS_STATUS32 NSK2HDX_WarmResetCard (NDS_ULONG	screader_id, NDS_UBYTE *atr_data, NDS_UBYTE *atr_len, NDS_UBYTE *first_history_byte){
	 NEXUS_NSKHDX_SmartcardHandle hHandle=NEXUS_NSKHDX_Smartcard_GetChannelHandle(g_SCModule, screader_id); 
	 NEXUS_NSKHDX_Smartcard_ResetType resetType = NEXUS_NSKHDX_SMARTCARD_RESET_TYPE_WARM;
	 NEXUS_NSKHDX_Smartcard_AtrData AnswerToResetData;

	if(NEXUS_NSKHDX_Smartcard_Reset(hHandle, resetType, &AnswerToResetData)!=BERR_SUCCESS){
		BDBG_ERR(("Fail to reset smartcard!\n"));
		return NSK2HDX_FAIL; 
	}
	BKNI_Memcpy(atr_data, AnswerToResetData.atrBytes, AnswerToResetData.atrLen);
	*atr_len = AnswerToResetData.atrLen;
	*first_history_byte = AnswerToResetData.first_hist_byte;
	return NSK2HDX_OK; 
	
}


NDS_STATUS32 NSK2HDX_SetUartParams(NDS_ULONG screader_id, NSK2HDX_UARTCONFIGURATION *conf){
	NEXUS_NSKHDX_SmartcardHandle hHandle=NEXUS_NSKHDX_Smartcard_GetChannelHandle(g_SCModule, screader_id); 
	NEXUS_NSKHDX_Smartcard_UartParamsSettings uartParams;

	uartParams.cardBaudRate = conf->card_baud_rate;
	uartParams.cardClock    = conf->card_clock;
	uartParams.convention   = conf->convention;
	uartParams.guardTime    = conf->guard_time;
	uartParams.nakRetries   = conf->nak_retries;
	uartParams.parityRetries = conf->parity_retries;
	uartParams.protocol     = conf->protocol;
	uartParams.workWaitTime = conf->work_wait_time; 

	if(NEXUS_NSKHDX_Smartcard_SetUartParams(hHandle, &uartParams)!=BERR_SUCCESS){
		BDBG_ERR(("Fail to set smartcard parameters!\n"));
		return NSK2HDX_FAIL; 
	}
	return NSK2HDX_OK; 
}
NDS_STATUS32 NSK2HDX_GetUartParams(NDS_ULONG screader_id, NSK2HDX_UARTCONFIGURATION *conf){
	NEXUS_NSKHDX_SmartcardHandle hHandle=NEXUS_NSKHDX_Smartcard_GetChannelHandle(g_SCModule, screader_id); 
	NEXUS_NSKHDX_Smartcard_UartParamsSettings uartParams;
	
	if(NEXUS_NSKHDX_Smartcard_GetUartParams(hHandle, &uartParams)!=BERR_SUCCESS){
		BDBG_ERR(("Fail to get smartcard parameters!\n"));
		return NSK2HDX_FAIL; 
	}
	conf->card_baud_rate = uartParams.cardBaudRate ; 
	conf->card_clock     = uartParams.cardClock     ;
	conf->convention     = uartParams.convention    ;
	conf->guard_time     = uartParams.guardTime    ;
	conf->nak_retries    = uartParams.nakRetries   ;
	conf->parity_retries = uartParams.parityRetries  ;
	conf->protocol       = uartParams.protocol      ;
	conf->work_wait_time = uartParams.workWaitTime  ; 

	return NSK2HDX_OK; 
}


NDS_STATUS32 NSK2HDX_CardIoCommand(NDS_ULONG screader_id, NDS_UBYTE *to_card, NDS_ULONG to_card_len, NDS_UBYTE *from_card, NDS_ULONG *from_card_len, NDS_UBYTE direction, NDS_USHORT timeout){
	NEXUS_NSKHDX_SmartcardHandle hHandle=NEXUS_NSKHDX_Smartcard_GetChannelHandle(g_SCModule, screader_id); 
	NEXUS_NSKHDX_Smartcard_OperationType operationType;
	size_t maxLen = to_card[4]+2;
	
	if(direction == NSK2HDX_DIRECTION_FROM_CARD) {
		operationType= NEXUS_NSKHDX_SMARTCARD_OP_READ ;
	}else if(direction == NSK2HDX_DIRECTION_TO_CARD){
		operationType= NEXUS_NSKHDX_SMARTCARD_OP_WRITE; 
	}else{
		BDBG_ERR(("Unkonwn direction!\n")); 
		return NSK2HDX_FAIL; 
	}

	if(NEXUS_NSKHDX_Smartcard_Transfer(hHandle, NEXUS_NSKHDX_SMARTCARD_TRANSFER_APDU,operationType,
		to_card,to_card_len, timeout*10, from_card,maxLen, from_card_len )!=BERR_SUCCESS){
		BDBG_ERR(("Fail to trasfer command.!\n"));
		return NSK2HDX_FAIL; 
	}

	return NSK2HDX_OK; 
}


NDS_STATUS32 NSK2HDX_SetUartCommand(NDS_ULONG screader_id, NDS_UBYTE pin_mask){
	NEXUS_NSKHDX_SmartcardHandle hHandle=NEXUS_NSKHDX_Smartcard_GetChannelHandle(g_SCModule, screader_id); 
	if(NEXUS_NSKHDX_Smartcard_SetUartCommand(hHandle, pin_mask)!=BERR_SUCCESS){
	      BDBG_ERR(("@@@ Fail to set smartcard  uart command!\n"));
		return NSK2HDX_INVALID_REQUEST; 
	}
	return NSK2HDX_OK; 
}
NDS_STATUS32 NSK2HDX_GetUartCommand(NDS_ULONG screader_id, NDS_UBYTE *pin_mask){
	NEXUS_NSKHDX_SmartcardHandle hHandle=NEXUS_NSKHDX_Smartcard_GetChannelHandle(g_SCModule, screader_id); 

	if(NEXUS_NSKHDX_Smartcard_GetUartCommand(hHandle, pin_mask)!=BERR_SUCCESS){
		BDBG_ERR(("Fail to get smartcard uart command parameters!\n"));
		return NSK2HDX_FAIL; 
	}
	
	return NSK2HDX_OK; 
}

NDS_STATUS32 NSK2HDX_RequestEmm(NDS_ULONG x_connection, NSK2HDX_EMM_FILTER *emmfl){
	NEXUS_NSKHDX_Emm_FilterParameters EmmSettings;
	unsigned int i;
#if 0	
	XConnection_t *hXConn = (XConnection_t *)x_connection;
    NSK2HDI_TEST_LivePlay_t *inHandle = hXConn->ioChHandle;
#else
	XConnection_t *hXConn;
	NSK2HDI_TEST_LivePlay_t *inHandle;
	NDS_ULONG nsk2x_connection;
#endif
	unsigned int pidChannel; 

	/* Store the original x_connection. Need to return it while EMM found */
	EmmSettings.x_connection_verifier = x_connection;

	nsk2x_connection = NSK2_GetXConnection ();
	hXConn = (XConnection_t *)nsk2x_connection;
	inHandle =  hXConn->ioChHandle;
	x_connection = nsk2x_connection;

	Nsk2mw_AddPid(x_connection, emmfl->emm_pid,NSK2MW_PidType_eEmm,&pidChannel);	

	EmmSettings.pid = emmfl->emm_pid;
	EmmSettings.parserBand  = inHandle->settings.parserBand;
	EmmSettings.pidChannelNum= pidChannel;
	EmmSettings.x_connection = x_connection;
	BKNI_Memcpy(EmmSettings.tableIds, emmfl->table_id, sizeof(emmfl->table_id));
	
	BKNI_Memcpy(EmmSettings.tableIdFlags, emmfl->table_id_flag, sizeof(emmfl->table_id_flag));
	for(i=0; i<8; i++){
		EmmSettings.addrRegisters[i].registerLabel = emmfl->filter_def[i].filter_type;
		BKNI_Memcpy(EmmSettings.addrRegisters[i].address, 
			emmfl->filter_def[i].filter_address, sizeof(emmfl->filter_def[i].filter_address));
		BKNI_Memcpy(EmmSettings.addrRegisters[i].addressMask, 
			emmfl->filter_def[i].filter_address_mask, sizeof(emmfl->filter_def[i].filter_address_mask));

		}

	NEXUS_NSKHDX_Emm_SetFilterParameters(g_NSKEmmHandle, 
		EmmSettings);
	
	NEXUS_NSKHDX_Emm_SetBufferSize(g_NSKEmmHandle,  16*1024);


	if(NEXUS_NSKHDX_Emm_Start(g_NSKEmmHandle)!=BERR_SUCCESS)
	{
		BDBG_ERR(("Failed to start emm filter.\n"));
		return NSK2HDX_FAIL;
	}
	return NSK2HDX_OK; 
}

NDS_STATUS32 NSK2HDX_EmmProcessingFinished(NDS_UBYTE *emm_buf){

	if(NEXUS_NSKHDX_Emm_EmmProcessingFinished(g_NSKEmmHandle,(unsigned long) emm_buf)!=BERR_SUCCESS)
	{
		BDBG_ERR(("Failed to finish emm filter.\n"));
		return NSK2HDX_FAIL;
	}

	return NSK2HDX_OK; 
}

NDS_STATUS32 NSK2HDX_StopEmm(NDS_ULONG x_connection){


	NEXUS_NSKHDX_Emm_FilterParameters emmSettings;
	NDS_ULONG nsk2x_connection;

	nsk2x_connection = NSK2_GetXConnection ();
	x_connection = nsk2x_connection;

	NEXUS_NSKHDX_Emm_GetFilterParameters(g_NSKEmmHandle, &emmSettings);


	Nsk2mw_RemovePid(x_connection, emmSettings.pid , NSK2MW_PidType_eEmm);


	if(NEXUS_NSKHDX_Emm_Stop(g_NSKEmmHandle)!=BERR_SUCCESS)
	{
		BDBG_ERR(("Failed to stop emm filter.\n"));
		return NSK2HDX_FAIL;
	}
	

	return NSK2HDX_OK; 
}

NDS_STATUS32 NSK2HDX_RequestEcm(NDS_ULONG x_connection, NDS_USHORT ecm_pid){
	NEXUS_NSKHDX_EcmHandle ecmHandle;
	NEXUS_NSKHDX_EcmSettings ecmSettings;
#if 0	
	XConnection_t *hXConn = (XConnection_t *)x_connection;

	NSK2HDI_TEST_LivePlay_t *inHandle = hXConn->ioChHandle;
#else
	XConnection_t *hXConn;
	NSK2HDI_TEST_LivePlay_t *inHandle;
	NDS_ULONG nsk2x_connection;
#endif	
	unsigned int pidChannel; 
					
	BDBG_ASSERT(x_connection);

	BDBG_MSG(("[ECM_DEBUG] NSK2HDX_RequestEcm for PID = 0x%x\n", ecm_pid));

	/* Store the original x_connection. Need to return it while ECM found */
	ecmSettings.x_connection_verifier = x_connection;
	
	nsk2x_connection = NSK2_GetXConnection ();
	hXConn = (XConnection_t *)nsk2x_connection;
	inHandle =  hXConn->ioChHandle;
	x_connection = nsk2x_connection;

	Nsk2mw_AddPid(x_connection, ecm_pid,NSK2MW_PidType_eEcm,&pidChannel);				
	
	ecmSettings.pidChannelNum= pidChannel;
	ecmSettings.ecmCbDesc.callback = (NEXUS_Callback *)ecmProc;
		ecmSettings.ecmCbDesc.context = NULL; 
		ecmSettings.ecmCbDesc.param   = NULL; 
	
	
		ecmSettings.x_connection = x_connection;
	ecmSettings.pid = ecm_pid;

	ecmSettings.parserBand = inHandle->settings.parserBand;
		ecmSettings.inputBand = inHandle->inputBand;
	ecmHandle = NEXUS_NSKHDX_Ecm_Open(g_NSKEcmModuleHandle, &ecmSettings);
	if(ecmHandle == NULL){
			BDBG_ERR(("Fail to open ECM handle!\n"));
			return BERR_UNKNOWN;
		}


	if(NEXUS_NSKHDX_Ecm_Start(ecmHandle,ecm_pid)!=BERR_SUCCESS){
		BDBG_ERR(("Ecm start fail!\n"));
		return NSK2HDX_FAIL;
	}

	return NSK2HDX_OK; 
}

NDS_STATUS32 NSK2HDX_GetPacketCounter(NDS_ULONG x_connection,NDS_ULONG packet_counter_length,NDS_UBYTE *packet_counter){
	BSTD_UNUSED(x_connection);
	BSTD_UNUSED(packet_counter_length);
	BSTD_UNUSED(packet_counter);
	
	return NSK2HDX_OK; 
}

NDS_STATUS32 NSK2HDX_EcmProcessingFinished(NDS_USHORT ecm_pid, NDS_UBYTE *ecm_buf, NDS_UBYTE polarity){

	if(NEXUS_NSKHDX_Ecm_Finished(g_NSKEcmModuleHandle, ecm_pid, ecm_buf, polarity)!=BERR_SUCCESS){
		BDBG_ERR(("Fail to release ECM packet\n"));
		return NSK2HDX_FAIL;
	}

	
	BDBG_MSG(("[ECM_DEBUG] NSK2HDX_EcmProcessingFinished SUCCESS for PID = 0x%x\n", ecm_pid));

	return NSK2HDX_OK; 
}

NDS_STATUS32 NSK2HDX_StopEcm(NDS_ULONG x_connection, NDS_USHORT ecm_pid){
	NEXUS_NSKHDX_EcmHandle ecmHandle;
	NDS_ULONG nsk2x_connection;
	
	nsk2x_connection = NSK2_GetXConnection ();
	x_connection = nsk2x_connection;

	BDBG_MSG(("[ECM_DEBUG] NSK2HDX_StopEcm for PID = 0x%x\n", ecm_pid));

	NEXUS_NSKHDX_Ecm_GetEcmHandle(g_NSKEcmModuleHandle, x_connection, &ecmHandle);
	
	if(ecmHandle == NULL){
		BDBG_WRN(("Invalid x_connection number or it has been stopped already !\n")); 

		return NSK2HDX_OK;
	}


	Nsk2mw_RemovePid(x_connection, ecm_pid, NSK2MW_PidType_eEcm);
	
	if(NEXUS_NSKHDX_Ecm_Stop(ecmHandle, ecm_pid)!=BERR_SUCCESS){
		BDBG_ERR(("Fail to stop ECM filtering\n"));
		return NSK2HDX_FAIL;
	}
	return NSK2HDX_OK;

}

