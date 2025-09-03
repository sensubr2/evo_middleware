#include <stdio.h>
#include "ndstypes.h"
#include "xporting.h"
#include "nsk2hdi.h"
#include "highhdi282.h"
#include "nskmapi.h"
#include "gskdata.h"
#include "harm_api.h"
#include "nsk2hdi_test.h"


#define TRUE 1
#define FALSE 0 


static NSK2HDI_HANDLE	CaSoCGroup_handle, Nsk_handle, CmChannelTable_handle, CmChannel_handle, CaPIDProxy_handle;

CONNECTION_INFO*        HARM_GetConnectionInfo(void);


static unsigned long	nsk_manager_version;
static XCON_SETTINGS    harm_xconn_settings;
static NSK2HDI_HANDLE   harm_nsk_handle;
static NSK2HDI_FTABLE   harm_vtable;

unsigned int            ecm_test_num = 0;
unsigned int            emm_test_num = 0;
unsigned int            des_test_num = 0;
unsigned int            num_of_emms = 0;

int                     RealVerifier = FALSE;
int                     ResetEcmCounter = FALSE;
/* test code added for PIP tests */
extern NSK2HDI_HANDLE          cmt_device_handle = 0;



extern int              ReleaseEMM, ReleaseECM, TwoDiffKeys;
extern unsigned char    reset_counter;
extern NDS_UBYTE	    *EmmBuf[2];
extern ECM_MESSAGE	    EcmMessage[2];
extern CONTROL_DATA     ControlData[8];
extern unsigned char    MboxFirstBytes[128];

CONNECTION_INFO         dummy_info[MAX_XCONNECTIONS];
CONNECTION_INFO         *connection_info = dummy_info;

NSK2HDI_GROUP_INFO      dummy_groups_info[NSK2HDI_MAX_GROUPS_NUM];
NSK2HDI_GROUP_INFO      *groups_info = dummy_groups_info;

SET_SCR_HW_INF_CB_FN * NSK2HARM_SetScreaderHwInfo = NULL;

SET_EMM_HW_INF_CB_FN * NSK2HARM_SetEmmHwInfo = NULL;

SET_ECM_HW_INF_CB_FN * NSK2HARM_SetEcmHwInfo = NULL;

CARD_INSERTED_CB_FN * NSK2HARM_CardInserted = NULL;

CARD_REMOVED_CB_FN * NSK2HARM_CardRemoved = NULL;

CARD_ERROR_CB_FN * NSK2HARM_CardError  = NULL;

EMM_ARRIVED_CB_FN * NSK2HARM_EmmArrived = NULL;

EMM_BUFF_OVERFLOW_CB_FN * NSK2HARM_EmmBufferOverflow = NULL;

ECM_ARRIVED_CB_FN * NSK2HARM_EcmArrived = NULL;

VER_MASSAGE_CB_FN * NSK2HARM_VerPrintMsg = NULL;

void RegisterSetSCReaderCB(SET_SCR_HW_INF_CB_FN * set_scr_hw_info_cb)
{
	if(!NSK2HARM_SetScreaderHwInfo)
		NSK2HARM_SetScreaderHwInfo = set_scr_hw_info_cb;
}

void RegisterSetEmmCB(SET_EMM_HW_INF_CB_FN * set_emm_hw_info_cb)
{
	if(!NSK2HARM_SetEmmHwInfo)
		NSK2HARM_SetEmmHwInfo = set_emm_hw_info_cb;
}

void RegisterSetEcmCB(SET_ECM_HW_INF_CB_FN * set_ecm_hw_info_cb)
{
	if(!NSK2HARM_SetEcmHwInfo)
		NSK2HARM_SetEcmHwInfo = set_ecm_hw_info_cb;
}

void RegisterCardInsertedCB(CARD_INSERTED_CB_FN * card_inserted_cb)
{
	if(!NSK2HARM_CardInserted)
		NSK2HARM_CardInserted = card_inserted_cb;
}

void RegisterCardRemovedCB(CARD_REMOVED_CB_FN * card_removed_cb)
{
	if(!NSK2HARM_CardRemoved)
		NSK2HARM_CardRemoved = card_removed_cb;
}

void RegisterCardErrorCB(CARD_ERROR_CB_FN * card_error_cb)
{
	if(!NSK2HARM_CardError)
		NSK2HARM_CardError = card_error_cb;
}

void RegisterEmmArrivedCB(EMM_ARRIVED_CB_FN * emm_arrived_cb)
{
	if(!NSK2HARM_EmmArrived)
		NSK2HARM_EmmArrived = emm_arrived_cb;
}

void RegisterEmmBuffOverflowCB(EMM_BUFF_OVERFLOW_CB_FN * emm_buf_overflow_cb)
{
	if(!NSK2HARM_EmmBufferOverflow)
		NSK2HARM_EmmBufferOverflow = emm_buf_overflow_cb;
}

void RegisterEcmArrivedCB(ECM_ARRIVED_CB_FN * ecm_arrived_cb)
{
	if(!NSK2HARM_EcmArrived)
		NSK2HARM_EcmArrived = ecm_arrived_cb;
}

unsigned int NskmNotifyEvenFunc(int nsk_handle, unsigned int event_id, unsigned long event_param)
{
	return FALSE;
}

unsigned int NskmStartTimerFunc(unsigned long timeout_period, NSKM_TIMER_CALLBACK_FN timer_callback, unsigned long *timer_handle)
{
	return FALSE;
}

unsigned int NskmStopTimerFunc(unsigned long timer_handle)
{
	return FALSE;
}

unsigned int NSK2HARM_HwTestEnvInit(unsigned char *pub_otp, unsigned char *otp_key, unsigned char *otp_key_valid, unsigned char * otp_key_mode, int otp_tab_enrties)
{
}

unsigned int NSK2HARM_NskmInit(unsigned long nsk_id)
{
	NSKM_InitNskManager(NskmNotifyEvenFunc, NskmStartTimerFunc, NskmStopTimerFunc, &nsk_manager_version);
	NSKM_InitNskHardware(nsk_id);
}

unsigned int NSK2HARM_ReadNSKData(unsigned char *data, unsigned int register_offset, unsigned int length)
{
	return NSKMLDI_ReadData(harm_nsk_handle, register_offset, length, data);
}

unsigned int NSK2HARM_WriteNSKData(const unsigned char *data, unsigned int register_offset, unsigned int length)
{
	return NSKMLDI_WriteData(harm_nsk_handle, register_offset, length, data);
}

unsigned int NSK2HARM_ReadNSKReg(unsigned long *data, unsigned int register_offset,	unsigned int length)
{
	return NSKMLDI_ReadRegister(harm_nsk_handle, register_offset, length, data);
}

unsigned int NSK2HARM_WriteNSKReg(const unsigned long *data, unsigned int register_offset, unsigned int length)
{
	return NSKMLDI_WriteRegister(harm_nsk_handle, register_offset, length, data);
}

void NSK2HARM_UpdateGSKData_1(unsigned long BuildTime, unsigned short Otp_PubVID, unsigned char Otp_PubRsaIndex)
{
/*
	GSKDATA_BuildTime = BuildTime; 
	GSKDATA_Otp_PubVID = Otp_PubVID;
	GSKDATA_Otp_PubRsaIndex = Otp_PubRsaIndex;
*/
}

void NSK2HARM_UpdateGSKData_2(unsigned long VenVersion, unsigned short PackVersion, unsigned char  const VenMemorySize)
{
/*
	GSKDATA_VenVersion = VenVersion;
	GSKDATA_PackVersion = PackVersion;
	GSKDATA_VenMemorySize = VenMemorySize;
*/
}

void NSK2HARM_UpdateGSKData_3(unsigned long conf_except_mask, unsigned long conf_bound)
{
/*
	GSKDATA_conf_except_mask = conf_except_mask;
	GSKDATA_conf_bound = conf_bound;
*/
}

void NSK2HARM_UpdateGSKData_4(unsigned long conf_param1, unsigned long conf_param2, int default_overlay)
{
/*
	GSKDATA_conf_param1 = conf_param1;
	GSKDATA_conf_param2 = conf_param2;
	GSKDATA_default_overlay = default_overlay;
*/
}

void NSK2HARM_UpdateGSKData_RSASignature(unsigned char * RSA_signatures, int sig_num)
{
/*
	int i;

	for(i=0; i<GSKDATA_RSA_SIGNATURE_SIZE; i++)
		GSKDATA_RSA_signatures[sig_num][i] = RSA_signatures[i];
*/
}

void NSK2HARM_UpdateGSKData_ConfGenPurp(unsigned char * conf_gen_purp)
{
/*
	int i;

	for(i=0; i<GSKDATA_CONF_GEN_PURP_BYTES; i++)
		GSKDATA_conf_gen_purp[i] = conf_gen_purp[i];
*/
}

void NSK2HARM_UpdateGSKData_ConfAuthParams(unsigned long askm_ctrl, unsigned long auth_ctrl, unsigned int sig_index)
{
/*
	GSKDATA_conf_auth.askm_ctrl = askm_ctrl;
	GSKDATA_conf_auth.auth_ctrl = auth_ctrl;
	GSKDATA_conf_auth.sig_index = sig_index;
*/
}

void NSK2HARM_UpdateGSKData_resident(unsigned char * resident)
{
/*
	int i;

	for(i=0; i<GSKDATA_TOTAL_RESIDENT_SIZE; i++)
		GSKDATA_resident[i] = resident[i];
*/
}
	
void NSK2HARM_UpdateGSKData_ResAuthParams(unsigned long askm_ctrl, unsigned long auth_ctrl, unsigned int sig_index)
{
/*
	GSKDATA_res_auth.askm_ctrl = askm_ctrl;
	GSKDATA_res_auth.auth_ctrl = auth_ctrl;
	GSKDATA_res_auth.sig_index = sig_index;
*/
}

void NSK2HARM_UpdateGSKData_overlay(unsigned char * overlay)
{
/*
	int i;

	for(i=0; i<GSKDATA_TOTAL_OVERLAY_SIZE; i++)
		GSKDATA_overlay[i] = overlay[i];
*/
}

void NSK2HARM_UpdateGSKData_Ovl_Params1(unsigned long askm_ctrl, unsigned long auth_ctrl, unsigned int sig_index)
{
/*
	GSKDATA_ovl_tbl->ovl_auth.askm_ctrl = askm_ctrl;
	GSKDATA_ovl_tbl->ovl_auth.auth_ctrl = auth_ctrl;
	GSKDATA_ovl_tbl->ovl_auth.sig_index = sig_index;
*/
}

void NSK2HARM_UpdateGSKData_Ovl_Params2(unsigned int ovl_offset, unsigned int ovl_len)
{
/*
	GSKDATA_ovl_tbl->ovl_offset = ovl_offset;
	GSKDATA_ovl_tbl->ovl_len = ovl_len;
*/
}

void NSK2HARM_UpdateGSKData_cmds(int *cmds)
{
/*
	int i;

	for(i=0; i<GSKDATA_CMDS_MAX; i++)
		GSKDATA_cmds[i] = cmds[i];
*/
}

void NSK2HARM_UShortToTwoBytes(unsigned char *bytes, unsigned short *ushort) 
{
	bytes[0] = (unsigned char) ((*ushort & 0xFF00) >> 8);
	bytes[1] = (unsigned char)  (*ushort & 0x00FF);
}

void NSK2HARM_TwoBytesToUshort(unsigned short *val, unsigned char *bts) 
{
    *val = (unsigned short)((bts[0]<<8) + bts[1]);
}

void NSK2HARM_UlongToFourBytes(unsigned char *bytes, unsigned long *ulong) 
{
	bytes[0] = (unsigned char) ((*ulong & 0xFF000000) >> 24);
	bytes[1] = (unsigned char) ((*ulong & 0x00FF0000) >> 16);
	bytes[2] = (unsigned char) ((*ulong & 0x0000FF00) >> 8);
	bytes[3] = (unsigned char)  (*ulong & 0x000000FF);
}

void NSK2HARM_FourBytesToUlong(unsigned long *val, unsigned char *bts) 
{
    *val = (unsigned long)(((unsigned long)bts[0]<<24) + ((unsigned long)bts[1]<<16) + ((unsigned long)bts[2]<<8) + (unsigned long)bts[3]);	
}

unsigned long NSK2HARM_SystemInit(unsigned long xconn)
{
	unsigned long status = NSK2HDI_STATUS_OK;

    NSK2HDI_GetVtable(&harm_vtable);

    harm_nsk_handle = NSKM_GetNskInstance();

    groups_info = HARM_GetGroupsInfo();   

    connection_info = HARM_GetConnectionInfo();  

	return status;
}

unsigned long NSK2HARM_SystemShut(void)
{
	NSK2HDI_STATUS	status = NSK2HDI_STATUS_OK;

	return status;
}

void NSK2HARM_StopReleaseEMM(void)
{
	ReleaseEMM = FALSE;
}

void NSK2HARM_ResumeReleaseEMM(void)
{
	ReleaseEMM = TRUE;
}

void NSK2HARM_StopReleaseECM(void)
{
	ReleaseECM = FALSE;
}

void NSK2HARM_ResumeReleaseECM(void)
{
	ReleaseECM = TRUE;
}

void NSK2HARM_SetCATestNumber(unsigned int _ecm_test_num, unsigned int _emm_test_num, unsigned int _des_test_num)
{
    printf("NSK2HARM_SetCATestNumber _ecm_test_num %d _emm_test_num %d _des_test_num %d\n",
        _ecm_test_num, _emm_test_num, _des_test_num);

	ecm_test_num = _ecm_test_num;
	emm_test_num = _emm_test_num;
	des_test_num = _des_test_num;
}

void NSK2HARM_EmmProcessingFinished(unsigned char index)
{
	NSK2HDX_EmmProcessingFinished(EmmBuf[index]);
}

void NSK2HARM_EcmProcessingFinished(unsigned char index)
{
	NSK2HDX_EcmProcessingFinished(EcmMessage[index].ecm_pid, EcmMessage[index].ecm_buf, EcmMessage[index].polarity);
}

/*************************************************************************
* Function name	: NSK2HARM_UpdateDescramblerTestData
* Description	    : 
* Return type		: void 
* Argument         : int cw1_length
* Argument         : int cw2_length
* Argument         : int cw3_length
* Argument         : int cw4_length
* Argument         : unsigned char *CW1
* Argument         : unsigned char *CW2
* Argument         : unsigned char *CW3
* Argument         : unsigned char *CW4
***************************************************************************/
void NSK2HARM_UpdateDescramblerTestData(int cw1_length, int cw2_length, int cw3_length, int cw4_length, unsigned char *CW1/*RPC SIZECONST(128)*/, unsigned char *CW2/*RPC SIZECONST(128)*/, unsigned char *CW3/*RPC SIZECONST(128)*/, unsigned char *CW4/*RPC SIZECONST(128)*/)
{

	ControlData[0].Length = cw1_length;
	ControlData[1].Length = cw2_length;
	ControlData[2].Length = cw3_length;
	ControlData[3].Length = cw4_length;
	memcpy(ControlData[0].Buffer, CW1, ControlData[0].Length); 
	memcpy(ControlData[1].Buffer, CW2, ControlData[1].Length); 
	memcpy(ControlData[2].Buffer, CW3, ControlData[2].Length); 
	memcpy(ControlData[3].Buffer, CW4, ControlData[3].Length); 

	ControlData[4].Length = cw1_length;
	ControlData[5].Length = cw2_length;
	ControlData[6].Length = cw3_length;
	ControlData[7].Length = cw4_length;
	memcpy(ControlData[4].Buffer, CW1, ControlData[0].Length); 
	memcpy(ControlData[5].Buffer, CW2, ControlData[1].Length); 
	memcpy(ControlData[6].Buffer, CW3, ControlData[2].Length); 
	memcpy(ControlData[7].Buffer, CW4, ControlData[3].Length); 

	TwoDiffKeys = FALSE;
    ResetEcmCounter = TRUE;
}

/*************************************************************************
* Function name	: NSK2HARM_UpdateDescramblerTestData2
* Description	    : 
* Return type		: void 
* Argument         : int cw5_length
* Argument         : int cw6_length
* Argument         : int cw7_length
* Argument         : int cw8_length
* Argument         : unsigned char *CW5
* Argument         : unsigned char *CW6
* Argument         : unsigned char *CW7
* Argument         : unsigned char *CW8
***************************************************************************/
void NSK2HARM_UpdateDescramblerTestData2(int cw5_length, int cw6_length, int cw7_length, int cw8_length, unsigned char *CW5/*RPC SIZECONST(128)*/, unsigned char *CW6/*RPC SIZECONST(128)*/, unsigned char *CW7/*RPC SIZECONST(128)*/, unsigned char *CW8/*RPC SIZECONST(128)*/)
{

	ControlData[4].Length = cw5_length;
	ControlData[5].Length = cw6_length;
	ControlData[6].Length = cw7_length;
	ControlData[7].Length = cw8_length;
	memcpy(ControlData[4].Buffer, CW5, ControlData[4].Length); 
	memcpy(ControlData[5].Buffer, CW6, ControlData[5].Length); 
	memcpy(ControlData[6].Buffer, CW7, ControlData[6].Length); 
	memcpy(ControlData[7].Buffer, CW8, ControlData[7].Length); 

	TwoDiffKeys = TRUE;
}

extern unsigned int sc_id ;	/*Define in nsk2_cli_main.c */

unsigned long NSK2HARM_InitVerifier(void)
{
#ifdef REAL_VERIFIER
    unsigned long int Vversion;

    printf("NSK2HARM_InitVerifier sc_id = %d \n",sc_id);

	num_of_emms = 0;
	RealVerifier = TRUE;
	
	/* put here verifier initialization....*/
    NSK2HDX_SetScreaderHwInfo(&sc_id, 1);	
	NSK2HDX_SetEmmHwInfo(10);
	NSK2HDX_SetEcmHwInfo(10);

	return InitVerifier(3, 4, &Vversion); 
#else
    return 0L;
#endif
}

unsigned long NSK2HARM_GetResetCounter(void)
{
#ifdef REAL_VERIFIER
	return reset_counter;
#else
    return 0L;
#endif
}

void HarmDebugPrint(char* msg)
{
	printf(msg);
}

void CBRcvVerMsgFunc(VER_MASSAGE_CB_FN * pFunc)
{
	if(!NSK2HARM_VerPrintMsg)
		NSK2HARM_VerPrintMsg = pFunc;
}


unsigned long NSK2HARM_InitVerifierX(int verifier)
{
#ifdef REAL_VERIFIER
    unsigned long int Vversion;

	RealVerifier = TRUE;
    printf("NSK2HARM_InitVerifierX\n");
	
	/* put here verifier initialization....*/
	NSK2HDX_SetScreaderHwInfo(&sc_id, 1);	
	NSK2HDX_SetEmmHwInfo(10);
	NSK2HDX_SetEcmHwInfo(10);

	printf("NSK2HARM_InitVerifierX verifier = %d sc_id =%d \n", verifier, sc_id);

	switch(verifier) {
		
		case 2:
			return InitVerifier2(3, 4, &Vversion); 
		case 3:
			return InitVerifier3(3, 4, &Vversion); 
		case 4:
			return InitVerifier4(3, 4, &Vversion); 
		case 5:
			return InitVerifier5(3, 4, &Vversion); 
		case 6:
			return InitVerifier6(3, 4, &Vversion); 
	}
#else
    return 0L;
#endif
}

void NSK2HARM_GetAllGroupInfo(unsigned long *group_num, unsigned char *desc_group, unsigned long *desc_size, unsigned long *device_id, unsigned long *device_type)
{
    if(*group_num < NSK2HDI_MAX_GROUPS_NUM) {
        
        *desc_size = groups_info[*group_num].desc_size;
        *device_id = groups_info[*group_num].group.device_id;
        *device_type = groups_info[*group_num].group.device_type;
       
        memcpy(desc_group, groups_info[*group_num].desc_group, groups_info[*group_num].desc_size);
       
    }

}

void NSK2HARM_OtpDevice_GetProperties(NDS_ULONG *desc_size, NDS_UBYTE *desc)
{

	NSK2HDI_HANDLE Otp_handle = 0;

	harm_vtable.Otp_Open(0, &Otp_handle);

    harm_vtable.Otp_GetProperties(Otp_handle, 0x00U, desc_size, NULL);

	harm_vtable.Otp_GetProperties(Otp_handle, 0x00U, desc_size, desc);

	harm_vtable.Otp_Close(Otp_handle);

}

void NSK2HARM_ReadMailbox(NDS_UBYTE *buf)
{
    memcpy(buf, MboxFirstBytes, 128);
}

#if 1 /* need to remove the original call */
NSK2HDI_STATUS NSK2HARM_OpenXConnection(unsigned long *x_connection, XCON_SETTINGS settings)
{

    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;
    NDS_UBYTE       desc[] = {NSK2HDI_TEST_SOURCE_DESC_TAG, 1, NSK2HDI_TEST_DEFAULT_SOURCE};

    status = NSK2HDI_Test_AllocateXConnection(cmt_device_handle, sizeof(desc), desc, x_connection);
    status = NSK2HDI_Test_AddStreamToXConnection(*x_connection, settings.pcr_pid, NSK2HDI_TEST_PCR_STREAM_TYPE );
    status = NSK2HDI_Test_AddStreamToXConnection(*x_connection, settings.vidoe_pid, NSK2HDI_TEST_VIDEO_STREAM_TYPE );
    status = NSK2HDI_Test_AddStreamToXConnection(*x_connection,  settings.audio_pid, NSK2HDI_TEST_AUDIO_STREAM_TYPE);

    harm_xconn_settings = settings;

    return status;
}

NSK2HDI_STATUS NSK2HARM_CloseXConnection(unsigned long x_connection)
{



    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;
printf("xconnection %x VIdeo = %x\n",x_connection, harm_xconn_settings.vidoe_pid); 
if(harm_xconn_settings.vidoe_pid )
    status = NSK2HDI_Test_RemoveStreamFromXConnection(x_connection, harm_xconn_settings.vidoe_pid);
if(harm_xconn_settings.audio_pid )
    status = NSK2HDI_Test_RemoveStreamFromXConnection(x_connection, harm_xconn_settings.audio_pid);
if(harm_xconn_settings.pcr_pid )	
    status = NSK2HDI_Test_RemoveStreamFromXConnection(x_connection, harm_xconn_settings.pcr_pid);

    status = NSK2HDI_Test_DeallocateXConnection(x_connection);


    return status;   
}
#endif
unsigned long HARM2HDI_CmChannelDevice_Open(unsigned long CmChannelGroup_ID, int *CmChannel_handle)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = harm_vtable.CmC_Open(CmChannelGroup_ID, CmChannel_handle);

    return status;  
}

unsigned long HARM2HDI_CmChannelDevice_Close(int CmChannel_handle)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = harm_vtable.CmC_Close(CmChannel_handle);

    return status;  
}

unsigned long HARM2HDI_CmChannelDevice_Configure(int CmChannel_handle, unsigned long lda_desc_size, const unsigned char *lda_desc, unsigned long esa_desc_size, const unsigned char *esa_desc, unsigned long lsa_desc_size, const unsigned char *lsa_desc)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = harm_vtable.CmC_Configure(CmChannel_handle, lda_desc_size, lda_desc, esa_desc_size, esa_desc, lsa_desc_size, lsa_desc);

    return status;  
}

unsigned long HARM2HDI_CmChannelDevice_WriteTransportKey(int CmChannel_handle, unsigned long scb_in_out_size, unsigned char *scb_in, unsigned char *scb_out, unsigned long lda_desc_size, const unsigned char *lda_desc, unsigned long  esa_desc_size, const unsigned char *esa_desc, unsigned long lsa_desc_size, const unsigned char *lsa_desc)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = harm_vtable.CmC_WriteTransportKey(CmChannel_handle, scb_in_out_size, scb_in, scb_out, lda_desc_size, lda_desc, esa_desc_size, esa_desc, lsa_desc_size, lsa_desc);

    return status;  
}

unsigned long HARM2HDI_CmChannelDevice_InvalidateKeys(int CmChannel_handle)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = harm_vtable.CmC_InvalidateKeys(CmChannel_handle);

    return status;  
}

unsigned long HARM2HDI_CmChannelDevice_GetCookie(int CmChannel_handle, int *cookie)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = harm_vtable.CmC_GetCookie(CmChannel_handle, cookie);

    return status;  
}

unsigned long HARM2HDI_CaPIDProxy_Open(unsigned long xconn, int *CaPIDProxy_handle)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = harm_vtable.CaPP_Open(xconn, CaPIDProxy_handle);

    return status;  
}

unsigned long HARM2HDI_CaPIDProxy_Close(int CaPIDProxy_handle)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = harm_vtable.CaPP_Close(CaPIDProxy_handle);
    return status;  
}

unsigned long HARM2HDI_CaPIDProxy_SetPrimaryStreamPID(int CaPIDProxy_handle, unsigned short es_pid)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = harm_vtable.CaPP_SetPrimaryStreamPID(CaPIDProxy_handle, es_pid);

    return status;  
}

unsigned long HARM2HDI_CaPIDProxy_SetPrimaryStreamCmChannel(int CaPIDProxy_handle, int CmChannel_cookie)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = harm_vtable.CaPP_SetPrimaryStreamCmChannel(CaPIDProxy_handle, CmChannel_cookie);

    return status;  
}

unsigned long HARM2HDI_CaPIDProxy_RemovePrimaryStreamCmChannel(int CaPIDProxy_handle)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = harm_vtable.CaPP_RemovePrimaryStreamCmChannel(CaPIDProxy_handle);

    return status;  
}

unsigned long HARM2HDI_CaPIDProxy_SetSecondaryStream(int CaPIDProxy_handle, int CmChannel_cookie, unsigned short es_pid, unsigned long merge_mode)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = harm_vtable.CaPP_SetSecondaryStream(CaPIDProxy_handle, CmChannel_cookie, es_pid, merge_mode);

    return status;  
}

unsigned long HARM2HDI_CaPIDProxy_RemoveSecondaryStream(int CaPIDProxy_handle)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = harm_vtable.CaPP_RemoveSecondaryStream(CaPIDProxy_handle);

    return status;  
}

unsigned long HARM2HDI_NskDevice_AcknowledgeKte(int Nsk_handle)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = harm_vtable.Nsk_AcknowledgeKte(Nsk_handle);

    return status;  
}

unsigned long HARM2HDI_OtpDevice_Open(unsigned long Otp_ID, int *Otp_handle)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = harm_vtable.Otp_Open(Otp_ID, Otp_handle);

    return status;  
}

unsigned long HARM2HDI_OtpDevice_Close(int Otp_handle)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = harm_vtable.Otp_Close(Otp_handle);

    return status;  
}

unsigned long HARM2HDI_OtpDevice_GetProperties(unsigned long Otp_handle, unsigned long request_id, unsigned long *desc_size, unsigned char *desc)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = harm_vtable.Otp_GetProperties(Otp_handle, request_id, desc_size, desc);

    return status;  
}

unsigned long HARM2HDI_AllocateXConnection(int CmChannelTable_handle, unsigned long desc_size, unsigned char *desc, unsigned long *xconn)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = NSK2HDI_Test_AllocateXConnection(CmChannelTable_handle, desc_size, desc, xconn);

    return status;  
}

unsigned long HARM2HDI_DeallocateXConnection(unsigned long xconn)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = NSK2HDI_Test_DeallocateXConnection(xconn);

    return status;  
}

unsigned long HARM2HDI_AddStreamToXConnection(unsigned long xconn, unsigned short es_pid, unsigned char es_type)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = NSK2HDI_Test_AddStreamToXConnection(xconn, es_pid, es_type);

    return status;  
}

unsigned long HARM2HDI_RemoveStreamFromXConnection(unsigned long xconn, unsigned short es_pid)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = NSK2HDI_Test_RemoveStreamFromXConnection(xconn, es_pid);

    return status;  
}

unsigned long HARM2HDI_ProcessSinglePacket(unsigned long xconn, const unsigned char *input_paket, unsigned char *output_lower_packet, unsigned char *output_upper_packet, unsigned long *output_packets_validity)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = NSK2HDI_Test_ProcessSinglePacket(xconn, input_paket, output_lower_packet, output_upper_packet, output_packets_validity);

    return status;  
}

unsigned long HARM2HDI_CmChannelTable_SetProfile(int CmChannelTable_handle, unsigned long group_num, unsigned char *group)
{
    NSK2HDI_STATUS  status = NSK2HDI_STATUS_FAILED;

    status = NSK2HDI_Test_CmChannelTable_SetProfile(CmChannelTable_handle, group_num, group);

    return status;  
}

void Dummy_1(void)
{

}

void Dummy_2(void)
{

}

void Dummy_3(void)
{

}

void Dummy_4(void)
{

}

void Dummy_5(void)
{

}

void Dummy_6(void)
{

}

void Dummy_7(void)
{

    int i;

    memset(connection_info, 0, MAX_XCONNECTIONS*sizeof(CONNECTION_INFO));

    for(i = 0; i < MAX_XCONNECTIONS; i++)
    {
        connection_info[i].x_connection = HD_INVALID_CONNECTION;
        connection_info[i].ca_value = 1;

    }

}

void Dummy_8(void)
{

}

