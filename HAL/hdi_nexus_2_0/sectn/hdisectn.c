/*******************************************************************************
*
* Copyright (c) Cisco Systems Inc. 2016
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this material.
*
********************************************************************************
*
* Project Name     : Android
* Task/Module Name :
* File Name        : hdisectn.c
* Author           : ayappanc (aychella@cisco.com)
* Description      :
*
********************************************************************************/

#include "ucos.h"

/* NDS include files */
#include "hditype.h"
#include "xtvtypes.h"
#include "hdisectn.h"
#include "hdievent.h"

#include "type.h"
#include "nexus_message.h"
#include "nexus_parser_band.h"
#include "hdidemux_impl.h"
#include "hdisectn_impl.h"

BDBG_MODULE(hdisectn);

/****************************************************************************
    Variable declarations
****************************************************************************/
FILTER_CONTEXT                   stfilter_context;
HDI_PL_PES_PACKET_COMPLETE_XT    pes_payload;
uint8_t                          PesBuffer[PES_SECTION_MAXSIZE];
unsigned int                     hdisec_test_1;

/****************************************************************************
    Function declarations
****************************************************************************/
static void PsiMsgErrorCallback(void *context, int param);
static void SendSectionBuffer(psi_filter_info *pst_psi_filter, int iSecLen, UBYTE *pucSecBuf);
static void ProcessPsiSectionBuffer(UBYTE *buf, int bufLen, psi_filter_info *pst_psi_filter);
psi_filter_info* get_matching_psi_filter(DEVICE_NO device_no, TAG acq_tag);
static void PsiMsgReadyCallback(void *context, int param);
static void ProcessPesBuffer(UBYTE *buf, int bufLen, pes_filter_info *pst_dat_filter);
static void PesMsgReadyCallback(void *context, int param);
static int  GetPsiFilterBank(uint32_t ParserBand);
static void FillPsiFilter(NEXUS_MessageFilter *pFilter, SUB_TABLE_PARAMS *sub_table_filter_params_p);
static void Section_Filter_Task(void *param);

#define PES_CALLBACK_ARRIVED_EVENT        1
#define PSI_CALLBACK_ARRIVED_EVENT        2

/* Byte#1 is Setion SYNTAX which was NOT mapped in CDI, leaving a VOID here */
#define NEXUS_MSGFLTR_IDXOFF(loopIdx)  (((loopIdx > 0) && (loopIdx < NEXUS_MESSAGE_FILTER_SIZE)) ? (loopIdx + 1) : loopIdx)

#include "diagout.h"
#ifdef _DEBUG
#define DBG_MSG_SECTION(X)          //NEXUS_SHIM_MSG(X)
#define DBG_WRN_SECTION(X)          //NEXUS_SHIM_WRN(X)
#define DBG_ERR_SECTION(X)          NEXUS_SHIM_ERR(X)
#define DBG_TMP_SECTION(X)          //NEXUS_SHIM_ERR(X)
#else
#define DBG_MSG_SECTION(X)          //NEXUS_SHIM_MSG(X)
#define DBG_WRN_SECTION(X)          //NEXUS_SHIM_WRN(X)
#define DBG_ERR_SECTION(X)          //NEXUS_SHIM_ERR(X)
#define DBG_TMP_SECTION(X)          //NEXUS_SHIM_ERR(X)
#endif //_DEBUG

#define SECTN_FILTER_TASK_STACK_SIZE  (32 * 1024)

#define     section_filtr_q_size        255
OS_EVENT    *section_fltrq_ev_queue;
void        *section_fltr_queue[section_filtr_q_size];

#define READ_16(BUF)                 (uint32_t)(((BUF)[0] << 8) | (BUF)[1])
#define PES_CHECK_START_CODE(BUF)    (((BUF)[0] == 0x00) && ((BUF)[1] == 0x00) && ((BUF)[2] == 0x01) && ((BUF)[3] == 0xBD))
#define PES_GET_SECTION_LENGTH(BUF)    (uint32_t)((READ_16( &(BUF)[4] )) & 0xFFFF)
#define MESSAGE_PAD(msg_len)         (((msg_len) % 4) ? ((msg_len) + 4 - ((msg_len) % 4)) : (msg_len))

psi_filter_info* psi_filter_get_slot_by_index(int psi_filtr_index)
{
    psi_filter_info *pst_psi_info = NULL;

    Mutex_Lock(stfilter_context.filter_mutex);

    if(psi_filtr_index < stfilter_context.tot_sec_filtrs)
    {
        pst_psi_info = &stfilter_context.pst_section_fltr[psi_filtr_index];
    }
    Mutex_Unlock(stfilter_context.filter_mutex);

    return pst_psi_info;
}

psi_filter_info* psi_filter_allocate_slot(void)
{
    unsigned int    loop            = 0;
    psi_filter_info *pst_psi_info   = NULL;

    Mutex_Lock(stfilter_context.filter_mutex);

    for(loop = 0; loop < stfilter_context.tot_sec_filtrs; ++loop)
    {
        if(!stfilter_context.pst_section_fltr[loop].in_use)
        {
            pst_psi_info = &stfilter_context.pst_section_fltr[loop];

            memset(&(pst_psi_info->SecFiltrParams), 0, sizeof(SECTION_FILTER_PARAMS));
            memset(&(pst_psi_info->AcqParams), 0, sizeof(ACQUISITION_PARAMS));
            memset(&(pst_psi_info->SubTableParams), 0, sizeof(SUB_TABLE_PARAMS));

            pst_psi_info->in_use    = TRUE;
            pst_psi_info->index     = loop;
            break;
        }
    }
    Mutex_Unlock(stfilter_context.filter_mutex);

    return pst_psi_info;
}

unsigned int psi_filter_deallocate_slot(psi_filter_info *pst_psi_info)
{
    Mutex_Lock(stfilter_context.filter_mutex);

    pst_psi_info->in_use = FALSE;

    memset(&(pst_psi_info->SecFiltrParams), 0, sizeof(SECTION_FILTER_PARAMS));
    memset(&(pst_psi_info->AcqParams), 0, sizeof(ACQUISITION_PARAMS));
    memset(&(pst_psi_info->SubTableParams), 0, sizeof(SUB_TABLE_PARAMS));

    Mutex_Unlock(stfilter_context.filter_mutex);

    return OK;
}

psi_filter_info* open_and_configure_psi_filter(psi_filter_info *pst_psi_filter, USHORT event_qualifier)
{
    static int              param_cnt       = 0;
    unsigned int            status          = OK;
    NEXUS_MessageSettings   MessageSettings = {0};

    do
    {
        NEXUS_Message_GetDefaultSettings(&MessageSettings);

        MessageSettings.dataReady.callback          = PsiMsgReadyCallback;
        MessageSettings.dataReady.context           = pst_psi_filter;
        MessageSettings.dataReady.param             = event_qualifier;

        MessageSettings.overflow.callback           = PsiMsgErrorCallback;
        MessageSettings.overflow.context            = pst_psi_filter;
        MessageSettings.overflow.param              = eMsgErrorType_Overflow;

        MessageSettings.psiLengthError.callback     = PsiMsgErrorCallback;
        MessageSettings.psiLengthError.context      = pst_psi_filter;
        MessageSettings.psiLengthError.param        = eMsgErrorType_PsiLength;

        MessageSettings.crcError.callback           = PsiMsgErrorCallback;
        MessageSettings.crcError.context            = pst_psi_filter;
        MessageSettings.crcError.param              = eMsgErrorType_Crc;

        MessageSettings.bufferSize                  = cPsiBufferSize;
        MessageSettings.maxContiguousMessageSize    = cMaxMsgSize;

        if(NULL == (pst_psi_filter->hMessage = NEXUS_Message_Open(&MessageSettings)))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unable to create section filter handle"));
            status = NO_SPACE;
            break;
        }

    }while(0);

    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "status %d, hMessage 0x%X", status, pst_psi_filter->hMessage));
    return status;
}

unsigned int open_and_configure_pes_filter(pes_filter_info *pst_pes_filter, int param)
{
    unsigned int            status = OK;
    NEXUS_MessageSettings   MessageSettings;

    NEXUS_Message_GetDefaultSettings(&MessageSettings);

    MessageSettings.dataReady.callback  = PesMsgReadyCallback;
    MessageSettings.dataReady.context   = pst_pes_filter;
    MessageSettings.dataReady.param     = param;

    MessageSettings.bufferSize               = cPesBufferSize;
    MessageSettings.maxContiguousMessageSize = cMaxMsgSize;

    if(NULL == (pst_pes_filter->hMessage = NEXUS_Message_Open(&MessageSettings)))
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unable to create section filter handle"));
        status = NOT_OK;
    }
    return status;
}

#ifndef ENABLE_BUILD_MW_AS_SO
#define PRINTF_ERR(X)   printf("%d %s>>%s() ", __LINE__, __FILE__, __FUNCTION__); printf X; printf("\n");
#else
#include <android/log.h>
#include <android/log.h>
#define ANDROID_LOG_PRINT(...)		__android_log_print(3, "CAN", __VA_ARGS__)
#define PRINTF_ERR(params)	        ANDROID_LOG_PRINT params
#endif //!ENABLE_BUILD_MW_AS_SO

void print_hdi_section(void)
{
    hdisec_test_1 = 0xDEADBEAF;

    PRINTF_ERR(("0x%X 0x%X 0x%X 0x%X",
                            &stfilter_context,
                            &pes_payload,
                            PesBuffer,
                            &hdisec_test_1));
}

HDI_STATUS SECTN_Init(void)
{
    unsigned int    tot_sec_filtrs  = 0,
                    tot_dat_filtrs  = 0,
                    msgTaskPriority = 0;
    HDI_STATUS      status          = OK;
    psi_filter_info *pst_sec_fltr   = NULL;
    pes_filter_info *pst_dat_fltr   = NULL;

    do
    {
        print_hdi_section();

        tot_sec_filtrs = Demux_Get_No_Of_SectionFilters();
        tot_dat_filtrs = Demux_Get_No_Of_DataFilters();

        if(NULL == (stfilter_context.pst_section_fltr = shim_memory_alloc(tot_sec_filtrs * sizeof(psi_filter_info))))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "memory allocation failed"));
            status = NO_SPACE;
            break;
        }

        if(NULL == (stfilter_context.pst_data_fltr = shim_memory_alloc(tot_dat_filtrs * sizeof(pes_filter_info))))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "memory allocation failed"));
            status = NO_SPACE;
            break;
        }
        stfilter_context.tot_sec_filtrs = tot_sec_filtrs;
        stfilter_context.tot_dat_filtrs = tot_dat_filtrs;

        memset(stfilter_context.pst_section_fltr, 0, (tot_sec_filtrs * sizeof(psi_filter_info)));
        memset(stfilter_context.pst_data_fltr, 0, (tot_dat_filtrs * sizeof(pes_filter_info)));

        if(BERR_SUCCESS != (status = Mutex_Init(&stfilter_context.filter_mutex, NULL)))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unable to create filter_mutex, status %d", status));
            status = NO_SPACE;
            break;
        }

        if(NULL == (section_fltrq_ev_queue = OSQCreate(section_fltr_queue, section_filtr_q_size)))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "section_fltrq_ev_queue is NULL"));
            status = NO_SPACE;
            break;
        }

        msgTaskPriority = 140;
        //msgTaskPriority = 160;
        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "msgTaskPriority %d", msgTaskPriority));
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "msgTaskPriority %d", msgTaskPriority));

        if(OK != OSAddTask(Section_Filter_Task, msgTaskPriority, NULL, SECTN_FILTER_TASK_STACK_SIZE))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "error in creating Section_Filter_Task"));
            status = NO_SPACE;
            break;
        }

        stfilter_context.acq_tag = 0;

        print_hdi_section();

    }while(0);

    if(OK != status)
    {
        if(stfilter_context.pst_section_fltr)
        {
            shim_memory_free(stfilter_context.pst_section_fltr);
            stfilter_context.pst_section_fltr = NULL;
        }

        if(stfilter_context.pst_data_fltr)
        {
            shim_memory_free(stfilter_context.pst_data_fltr);
            stfilter_context.pst_data_fltr = NULL;
        }
    }
    return status;
}

static void Section_Filter_Task(void *param)
{
    uint8_t                     *pBuffer            = NULL;
    size_t                      MsgSize             = 0;
    UBYTE                       err                 = 0;
    OSMsg                       *msg                = NULL;
    void                        *payload            = NULL;
    ULONG                       msg_event           = 0;
    NEXUS_Error                 ErrorCode;
    psi_filter_info             *pst_psi_filter     = NULL;
    psi_filter_data_ready_pl    *pst_psi_filtr_pl   = NULL;
    pes_filter_info             *pst_pes_filter     = NULL;
    pes_filter_data_ready_pl    *pst_pes_filtr_pl   = NULL;
	
    while(1)
    {
        if(NULL == (msg = OSQPend(section_fltrq_ev_queue, 0, &err)))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Q empty"));
            continue;
        }
        msg_event   = msg->msg_ev;
        payload     = msg->msg_pl;

        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "PSI_CALLBACK_ARRIVED_EVENT 0x%X Event:%d", payload, msg_event));
	
        /* don't allow filter changes on processing the message */
        Mutex_Lock(stfilter_context.filter_mutex);

		if(msg_event == PSI_CALLBACK_ARRIVED_EVENT)
		{
			pst_psi_filtr_pl	= (psi_filter_data_ready_pl *)payload;
			pst_psi_filter		= pst_psi_filtr_pl->pst_psi_filter;

			if(pst_psi_filtr_pl->pst_psi_filter->event_qualifier != pst_psi_filtr_pl->event_qualifier)
			{
				DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "event_qualifier not matched, pid 0x%X, table_id 0x%X, acq_tag 0x%X, RequestTag 0x%X, event_qualifier %d %d",
								pst_psi_filter->AcqParams.pid,
								pst_psi_filter->SubTableParams.table_id,
								pst_psi_filter->acq_tag,
								pst_psi_filter->RequestTag,
								pst_psi_filter->event_qualifier,
								pst_psi_filtr_pl->event_qualifier));
				goto errPesComplete;
			}

			DBG_TMP_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pid 0x%X, table_id 0x%X, acq_tag 0x%X, RequestTag 0x%X, event_qualifier %d %d",
							pst_psi_filter->AcqParams.pid,
							pst_psi_filter->SubTableParams.table_id,
							pst_psi_filter->acq_tag,
							pst_psi_filter->RequestTag,
							pst_psi_filter->event_qualifier,
							pst_psi_filtr_pl->event_qualifier));
			
			if(pst_psi_filter->in_use == false)
			{
				DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "PSI Filter already closed."));
				goto errPesComplete;
			}
			
			if(NEXUS_SUCCESS != (ErrorCode = NEXUS_Message_GetBuffer(pst_psi_filter->hMessage, (const void **)&pBuffer, &MsgSize)))
			{
				DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unable to get msg buffer : hMessage 0x%X, pid 0x%X, table_id 0x%X, acq_tag 0x%X, RequestTag 0x%X, event_qualifier %d %d",
								pst_psi_filter->hMessage,
								pst_psi_filter->AcqParams.pid,
								pst_psi_filter->SubTableParams.table_id,
								pst_psi_filter->acq_tag,
								pst_psi_filter->RequestTag,
								pst_psi_filter->event_qualifier,
								pst_psi_filtr_pl->event_qualifier));
				goto errPesComplete;
			}
			
			if(MsgSize == 0)
			{
				DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unable to get msg buffer : hMessage 0x%X, pid 0x%X, table_id 0x%X, acq_tag 0x%X, RequestTag 0x%X, event_qualifier %d %d",
								pst_psi_filter->hMessage,
								pst_psi_filter->AcqParams.pid,
								pst_psi_filter->SubTableParams.table_id,
								pst_psi_filter->acq_tag,
								pst_psi_filter->RequestTag,
								pst_psi_filter->event_qualifier,
								pst_psi_filtr_pl->event_qualifier));
				goto errPesComplete;
			}
			DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "acq_tag 0x%X, Pid 0x%X, MsgSize %d", pst_psi_filter->acq_tag, pst_psi_filter->AcqParams.pid, MsgSize));
			
			ProcessPsiSectionBuffer((UBYTE *)pBuffer, MsgSize, pst_psi_filter);
			
			if(ErrorCode = NEXUS_Message_ReadComplete(pst_psi_filter->hMessage, MsgSize))
			{
				DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_Message_ReadComplete error %d", ErrorCode));
			}
		}
		else if (msg_event == PES_CALLBACK_ARRIVED_EVENT)
		{
		    uint8_t     retry              = 0,
		                moreAvailableRetry = 0;
		    uint16_t    PesLength          = 0,
		                PesCopiedSize      = 0;

			pst_pes_filtr_pl	= (pes_filter_data_ready_pl *)payload;
			pst_pes_filter		= pst_pes_filtr_pl->pst_pes_filter; 	

		    if((pst_pes_filter->in_use == false) || (pst_pes_filter->pes_req_cnt != pst_pes_filtr_pl->pes_req_cnt))
		    {
		        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PES Filter already closed. in_use %d, pes_req_cnt %d %d",
		                                        pst_pes_filter->in_use,
		                                        pst_pes_filter->pes_req_cnt,
		                                        pst_pes_filtr_pl->pes_req_cnt));
		        goto errPesComplete;
		    }

		    while((retry < PES_SECTION_RETRY) && (moreAvailableRetry < PES_SECTION_MORE_AVAILABLE_RETRY))
		    {
		        if(pst_pes_filter->in_use == false)
		        {
		            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PES Filter already closed."));
		            goto errPesComplete;
		        }
		        retry++;

		        if(NEXUS_SUCCESS != (ErrorCode = NEXUS_Message_GetBuffer(pst_pes_filter->hMessage,
		                                                                (const void **) &pBuffer,
		                                                                &MsgSize)))
		        {
		            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unable to get pes message buffer"));
		            goto errPesComplete;
		        }

		        if(MsgSize == 0)
		        {
		            continue;
		        }

		        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "MsgSize %d, retry %d, moreAvailableRetry %d\n", MsgSize, retry, moreAvailableRetry));

		        /*Check if PesBuffer has Length*/
		        if((MsgSize + PesCopiedSize) < PES_PCKT_HDR_LENGTH)
		        {
		            memcpy(PesBuffer + PesCopiedSize, pBuffer, MsgSize);

		            if(ErrorCode = NEXUS_Message_ReadComplete(pst_pes_filter->hMessage, MsgSize))
		            {
		                DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_Message_ReadComplete error %d", ErrorCode));
		            }
		            PesCopiedSize += MsgSize;
		            continue;
		        }

		        if(PesCopiedSize < PES_PCKT_HDR_LENGTH)
		        {
		            /*Copy 6 bytes to check Start code and to extract PES length*/
		            memcpy(PesBuffer + PesCopiedSize, pBuffer, PES_PCKT_HDR_LENGTH - PesCopiedSize);
		        }

		        if(!PES_CHECK_START_CODE(PesBuffer))
		        {
		            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Cannot Find a Start Code."));
		            if(ErrorCode = NEXUS_Message_ReadComplete(pst_pes_filter->hMessage, MsgSize))
		            {
		                DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_Message_ReadComplete error %d", ErrorCode));
		            }
		            goto errPesComplete;
		        }

		        PesLength = PES_GET_SECTION_LENGTH(PesBuffer) + PES_PCKT_HDR_LENGTH;

		        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "MsgSize %d, PesLength %d", MsgSize, PesLength));

		        if(MsgSize >= (PesLength - PesCopiedSize))
		        {
		            /* Pes is completed*/
		            memcpy(PesBuffer + PesCopiedSize, pBuffer, (PesLength - PesCopiedSize));

		            if(ErrorCode = NEXUS_Message_ReadComplete(pst_pes_filter->hMessage, MESSAGE_PAD(PesLength - PesCopiedSize)))
		            {
		                DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_Message_ReadComplete error %d", ErrorCode));
		            }

		            DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "PesLength %d, PesCopiedSize %d, MsgSize %d", PesLength, PesCopiedSize, MsgSize));

		            /*Do Process Pes Sending to NDS core*/
		             ProcessPesBuffer((UBYTE *)PesBuffer, PesLength, pst_pes_filter);

		            /*More Available*/
		            if(PES_CHECK_START_CODE(pBuffer + MESSAGE_PAD(PesLength - PesCopiedSize)))
		            {
		                PesCopiedSize    = 0;
		                retry            = 0;
		                moreAvailableRetry++;
		                continue;
		            }
		            break;
		        }
		        else
		        {
		            /*PES is unbounded*/
		            memcpy(PesBuffer + PesCopiedSize, pBuffer, MsgSize);

		            if(ErrorCode = NEXUS_Message_ReadComplete(pst_pes_filter->hMessage, MsgSize))
		            {
		                DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_Message_ReadComplete error %d", ErrorCode));
		            }
		            DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Unbounded::PesLength = %d, PesCopiedSize = %d, MsgSize = %d",    PesLength, PesCopiedSize,MsgSize));

		            PesCopiedSize += MsgSize;
		            continue;
		        }
		    }
		}

		errPesComplete:
        Mutex_Unlock(stfilter_context.filter_mutex);

        OSFreeMsgBuffer(msg);
    }
}

extern unsigned int ser_chge_time_ticks, ser_chge_time_milli_secs;

static void SendSectionBuffer(psi_filter_info *pst_psi_filter, int iSecLen, UBYTE *pucSecBuf)
{
    HDI_PL_SECTION_ACQUIRED_XT  PlSecAcq;
    HDI_PL_NO_SECTION_BUFFER_XT PlSecNoBuffer;
    OS_STATUS                   status;
    HDI_STATUS                  rc;
    UBYTE                       *pBuffer    = NULL;
    TAG                         BufferId;
	
    if(OK == (rc = COREGetSectionBuffer(iSecLen, &pBuffer, &BufferId)))
    {
        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pid 0x%X, table_id 0x%X, acq_tag 0x%X, RequestTag 0x%X, event_qualifier %d, section_buffer_id 0x%X",
                        pst_psi_filter->AcqParams.pid,
                        pst_psi_filter->SubTableParams.table_id,
                        pst_psi_filter->acq_tag,
                        pst_psi_filter->RequestTag,
                        pst_psi_filter->event_qualifier,
                        BufferId));

        memcpy(pBuffer, pucSecBuf, iSecLen);
        PlSecAcq.section_buffer_id  = BufferId;
        PlSecAcq.xconnection        = pst_psi_filter->Xconn;
        PlSecAcq.request_tag        = pst_psi_filter->RequestTag;
        PlSecAcq.event_qualifier    = pst_psi_filter->event_qualifier;

        if(OK != (status = OSQPostToCore(HDI_EV_SECTION_ACQUIRED_XT,
                                                (void*)&PlSecAcq,
                                                sizeof(HDI_PL_SECTION_ACQUIRED_XT))))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "error in posting OSQPostToCore, status %d", status));
            COREFreeSectionBuffer(BufferId);
        }
        else
        {
            DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "posted, status %d", status));
        }
    }
    else
    {
        if((pst_psi_filter->RequestTag != NULL) && pst_psi_filter->event_qualifier)
        {
            PlSecNoBuffer.xconnection       = pst_psi_filter->Xconn;
            PlSecNoBuffer.request_tag       = pst_psi_filter->RequestTag;
            PlSecNoBuffer.event_qualifier   = pst_psi_filter->event_qualifier;

            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Posting HDI_EV_NO_SECTION_BUFFER_XT, status = %d", rc));

            OSQPostToCore(HDI_EV_NO_SECTION_BUFFER_XT, (void*)&PlSecNoBuffer, sizeof (HDI_PL_NO_SECTION_BUFFER_XT));
        }
        else
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "tried to report a closed channel"));
        }
    }
}

static void ProcessPsiSectionBuffer(UBYTE *buf, int bufLen, psi_filter_info *pst_psi_filter)
{
    int                                 i                   = 0;
    int                                 buffSize            = bufLen;
    UBYTE                               *sectBuff           = buf,
                                        section_number      = 0,
                                        version             = 0,
                                        current_next_ind    = 0,
                                        section_syntax_ind  = 0,
                                        carousel_bitmap     = 0,
                                        table_id            = 0;
    USHORT                              sectLength          = 0,
                                        pad                 = 0;
    ACQUISITION_PARAMS                  *pAcqParams         = NULL;
    HDI_PL_SECTION_VERSION_UNCHANGED_XT PlSecVerUnchanged   = {0};

    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "bufLen %d, pid=%d", bufLen, pst_psi_filter->AcqParams.pid));

    /* MPEG section must be at least 7 bytes for us to parse various header fields */
    if(buffSize < 7)
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "section data is too short"));
        return;
    }

    while(buffSize >= 7)
    {
        i++;
        table_id            = *(sectBuff+0);
        section_syntax_ind  = (*(sectBuff+1)) & 0x80;
        sectLength          = ((*(sectBuff+1) & 0x0F)<<8) | *(sectBuff+2);
        sectLength          += 3;
        version             = (*(sectBuff+5) & 0x3e) >> 1;
        current_next_ind    = (*(sectBuff+5)) & 0x1;
        section_number      = *(sectBuff+6);
        carousel_bitmap     = *(sectBuff+5);

        /* Hardware should only give us complete sections, discard partials */
        if(sectLength > buffSize)
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "this should not happen, incomplete sec_len %d, buf_size %d", sectLength, buffSize));
            break;
        }

        /* Hardware pads each section to a dword (4-byte) boundary. Need to
            account for this padding when skipping to the next section in
            the buffer, if multiple are preset.
        */
        pad = ((sectLength % 4) == 0) ? 0 : (4 - (sectLength % 4));

        /* skip all curent_next_indicator = 0 section, if section_syntax_indicator is 1;
            skip all sections for just disabled channel, there is case core called cancel
            channel, flag is set but interrupt comes at this point but request_tag, event_qualifier
            have been reset. There also is chance that channel has been enabled but record has
            not finished, so the enable is set the last to make sure the return data is valid.
            Therefor there is chance we will skip a useful section when we enable a channel but
            have not finished the recording.
        */
        if(!pst_psi_filter->in_use)
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Filter disabled, skipped Pid=%d", pst_psi_filter->AcqParams.pid));
            break;
        }

        /* If section_syntax_indicator is set, then we have a current_next_indicator.
            We are to ignore all packets with current_next_indicator == 0.
        */
        if(section_syntax_ind && (!current_next_ind))
        {
            sectBuff += (sectLength + pad);
            buffSize -= (sectLength + pad);
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "MPEG section current next indicator is 0, skipped"));
            continue;
        }

        pAcqParams = &(pst_psi_filter->AcqParams);

        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "MPEG section: table_id 0x%X 0x%X, len=%d, len=%d, ver=%d, sectn=%d, lastsec=%d bufsize=%d",
                            table_id, *sectBuff, sectLength, sectLength, version, section_number, *(sectBuff+7), buffSize));

        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "req: mask=%d, 1stsec=%d, lastsec=%d, ver=%d", pAcqParams->acquisition_mask,
                            pAcqParams->first_section_number,
                            pAcqParams->last_section_number,
                            pAcqParams->version_number));

        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pad = %d, acquisition_mask = %d", pad, pAcqParams->acquisition_mask));
        DBG_TMP_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pad = %d, acquisition_mask = %d", pad, pAcqParams->acquisition_mask));

        switch (pAcqParams->acquisition_mask)
        {
            /* SUB_TABLE and RAW_FILTER modes require no additional filtering */
            case ACQUIRE_SUB_TABLE:
                break;

            case ACQUIRE_SUB_TABLE_VERSION:
            {
                /* Ignore those sections with matching version number */
                if(version == pAcqParams->version_number)
                {
                    PlSecVerUnchanged.xconnection       = pst_psi_filter->Xconn;
                    PlSecVerUnchanged.request_tag       = pst_psi_filter->RequestTag;
                    PlSecVerUnchanged.event_qualifier   = pst_psi_filter->event_qualifier;

                    if((PlSecVerUnchanged.request_tag != NULL) && PlSecVerUnchanged.event_qualifier)
                    {
                        DBG_TMP_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "HDI_EV_SECTION_VERSION_UNCHANGED_XT"));
                        DBG_TMP_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pid 0x%X, table_id 0x%X, acq_tag 0x%X, RequestTag 0x%X, event_qualifier %d, version %d %d",
                                        pst_psi_filter->AcqParams.pid,
                                        pst_psi_filter->SubTableParams.table_id,
                                        pst_psi_filter->acq_tag,
                                        pst_psi_filter->RequestTag,
                                        pst_psi_filter->event_qualifier,
                                        version,
                                        pAcqParams->version_number));

                        OSQPostToCore(HDI_EV_SECTION_VERSION_UNCHANGED_XT,
                                          (void*)&PlSecVerUnchanged,
                                          sizeof (HDI_PL_SECTION_VERSION_UNCHANGED_XT));
                    }
                    else
                    {
                        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "tried to report a closed channel 1"));
                    }
                    sectBuff += (sectLength + pad);
                    buffSize -= (sectLength + pad);
                    continue;
                }
            }
            break;

            case ACQUIRE_SECTIONS:
            {
                if((section_number < pAcqParams->first_section_number) || (section_number > pAcqParams->last_section_number))
                {
                    sectBuff += (sectLength + pad);
                    buffSize -= (sectLength + pad);
                    DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid Section"));
                    continue;
                }
            }
            break;

            case ACQUIRE_SECTIONS_VERSION:
            {
                if (version == pAcqParams->version_number)
                {
                    PlSecVerUnchanged.xconnection       = pst_psi_filter->Xconn;
                    PlSecVerUnchanged.request_tag       = pst_psi_filter->RequestTag;
                    PlSecVerUnchanged.event_qualifier   = pst_psi_filter->event_qualifier;

                    if((PlSecVerUnchanged.request_tag != NULL) && PlSecVerUnchanged.event_qualifier) //TBD
                    {
                        DBG_TMP_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "HDI_EV_SECTION_VERSION_UNCHANGED_XT"));
                        DBG_TMP_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pid 0x%X, table_id 0x%X, acq_tag 0x%X, RequestTag 0x%X, event_qualifier %d, version %d %d",
                                        pst_psi_filter->AcqParams.pid,
                                        pst_psi_filter->SubTableParams.table_id,
                                        pst_psi_filter->acq_tag,
                                        pst_psi_filter->RequestTag,
                                        pst_psi_filter->event_qualifier,
                                        version,
                                        pAcqParams->version_number));

                        OSQPostToCore(HDI_EV_SECTION_VERSION_UNCHANGED_XT,
                                        (void*)&PlSecVerUnchanged,
                                         sizeof (HDI_PL_SECTION_VERSION_UNCHANGED_XT));
                    }
                    else
                    {
                        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "tried to report a closed channel"));
                    }
                    sectBuff += (sectLength + pad);
                    buffSize -= (sectLength + pad);
                    continue;
                }

                if((section_number < pAcqParams->first_section_number) || (section_number > pAcqParams->last_section_number))
                {
                    sectBuff += (sectLength + pad);
                    buffSize -= (sectLength + pad);
                    DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid Version"));
                    continue;
                }
            }
            break;

            case ACQUIRE_SUB_TABLE_VERSION_NEGATIVE:
            {
                if(version == pAcqParams->version_number)
                {
                    DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "H/W never allow this version section to pass through the filter"));
                    sectBuff += (sectLength + pad);
                    buffSize -= (sectLength + pad);
                    continue;
                }
                DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Version is changed"));
            }
            break;

            default:
                DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unsupported Mask"));
        }

        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "MPEG section: id=0x%X, len=%d, ver=%d, sectn=%d, lastsec=%d bufsize=%d",
                                *sectBuff, sectLength, version, section_number, *(sectBuff+7), buffSize));

        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "req: mask=%d, 1stsec=%d, lastsec=%d, ver=%d",
                                 pAcqParams->acquisition_mask,
                                 pAcqParams->first_section_number,
                                 pAcqParams->last_section_number,
                                 pAcqParams->version_number));

        SendSectionBuffer(pst_psi_filter, sectLength, sectBuff);

        sectBuff += (sectLength + pad);
        buffSize -= (sectLength + pad);
    } /* end of while */
}

psi_filter_info* get_matching_psi_filter(DEVICE_NO device_no, TAG acq_tag)
{
    int    loop = 0;

    for(loop = 0; loop < stfilter_context.tot_sec_filtrs; ++loop)
    {
        if(stfilter_context.pst_section_fltr[loop].in_use && \
            (stfilter_context.pst_section_fltr[loop].acq_tag == acq_tag))
        {
            return &stfilter_context.pst_section_fltr[loop];
        }
    }
    return NULL;
}

static void PsiMsgReadyCallback(void *context, int param)
{
    HDI_STATUS                  status          = NOT_OK;
    psi_filter_info             *pst_psi_filter = (psi_filter_info *)context;
    psi_filter_data_ready_pl    st_psi_filtr_pl;

    if(context == NULL)
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "context is NULL, param %d", param));
        return;
    }

    if(pst_psi_filter->event_qualifier != param)
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "event_qualifier %d %d", pst_psi_filter->event_qualifier, param));
    }

    DBG_TMP_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pid 0x%X, table_id 0x%X, acq_tag 0x%X, RequestTag 0x%X, event_qualifier %d %d",
                    pst_psi_filter->AcqParams.pid,
                    pst_psi_filter->SubTableParams.table_id,
                    pst_psi_filter->acq_tag,
                    pst_psi_filter->RequestTag,
                    pst_psi_filter->event_qualifier,
                    param));

    st_psi_filtr_pl.event_qualifier = param;
    st_psi_filtr_pl.pst_psi_filter  = context;

    if(OK != (status = OSQPostPayload(section_fltrq_ev_queue, PSI_CALLBACK_ARRIVED_EVENT, &st_psi_filtr_pl, sizeof(psi_filter_data_ready_pl))))
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "context 0x%X, param %d status %d", context, param, status));
    }
}

static void ProcessPesBuffer(UBYTE *buf, int bufLen, pes_filter_info *pst_pes_filter)
{
    USHORT                  pes_fid;
    DEVICE_NO               device_no;
    USHORT                  filter_qualifier;
    PACKET_TRANSFER_PARAMS  buffer_p;
    HDI_STATUS              status;

    if(!pst_pes_filter->in_use)
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "ProcessPesBuffer : Filter already closed."));
        return;
    }

    if(bufLen == 0)
    {
        return;
    }

    pes_fid             = pst_pes_filter->pes_data_filter_id;
    device_no           = pst_pes_filter->pst_pid_channel->dmx_no;
    filter_qualifier    = pst_pes_filter->filter_qualifier;
    memset((void *) &buffer_p, 0, sizeof(buffer_p));

    if(OK != (status = CORERequestPesTransferXt(device_no, pes_fid, filter_qualifier, bufLen, &buffer_p)))
    {
        /*NO_SPACE cause a Testtool failure but it should NDS minicore issue. Does it happen at Bob?*/
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "CORERequestPesTransferXt = %d", status));
        return;
    }

    memcpy(buffer_p.write_p, buf, buffer_p.main_transfer_size);
    if(buffer_p.additional_transfer_size)
    {
        memcpy(buffer_p.buffer_start_p, &buf[buffer_p.main_transfer_size],
        buffer_p.additional_transfer_size);
    }

    if(OK != (status = COREPesTransferredXt(device_no, pes_fid, filter_qualifier)))
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "COREPesTransferredXt = %d", status));
        return;
    }

    pes_payload.number_bytes_transferred    = bufLen;
    pes_payload.transfer_start_p            = buffer_p.write_p;
    pes_payload.device_no                   = device_no;
    pes_payload.pes_data_filter_id          = pes_fid;
    pes_payload.filter_qualifier            = filter_qualifier;
    OSQPostToCore(HDI_EV_PES_PACKET_COMPLETE_XT, (void*)&pes_payload, sizeof (HDI_PL_PES_PACKET_COMPLETE_XT));

    return;
}

static void PesMsgReadyCallback(void *context, int param)
{
    HDI_STATUS                  status          = NOT_OK;
    pes_filter_info             *pst_pes_filter = (pes_filter_info *)context;
    pes_filter_data_ready_pl    st_pes_filtr_pl;

    if(context == NULL)
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "context is NULL, param %d", param));
        return;
    }

    if(pst_pes_filter->pes_req_cnt != param)
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pes_req_cnt %d %d", pst_pes_filter->pes_req_cnt, param));
        return;
    }

    st_pes_filtr_pl.pes_req_cnt     = param;
    st_pes_filtr_pl.pst_pes_filter  = context;

    if(OK != (status = OSQPostPayload(section_fltrq_ev_queue, PES_CALLBACK_ARRIVED_EVENT, &st_pes_filtr_pl, sizeof(pes_filter_data_ready_pl))))
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "context 0x%X, param %d status %d", context, param, status));
    }
}

static int GetPsiFilterBank(uint32_t ParserBand)
{
    int Bank = 0;

    switch(ParserBand)
    {
        default:
            Bank = 0;
    }
    return(Bank);
}

static int GetPesFilterBank(uint32_t ParserBand)
{
    int Bank = 0;

    switch(ParserBand)
    {
        default:
            Bank = 1;
    }
    return(Bank);
}

static void FillPsiOpenSctnFilter(NEXUS_MessageFilter *pFilter, SECTION_FILTER_PARAMS *filter_params_p)
{
    int loopIdx = 0;

    for(loopIdx = 0; loopIdx < DEMUX_SECT_FILTER_CONFIG_LENGTH; loopIdx++)
    {
        pFilter->coefficient[NEXUS_MSGFLTR_IDXOFF(loopIdx)] = filter_params_p->value[loopIdx];
        pFilter->mask[NEXUS_MSGFLTR_IDXOFF(loopIdx)]        = ~( filter_params_p->mask[loopIdx] & (~filter_params_p->mode[loopIdx]) );
        pFilter->exclusion[NEXUS_MSGFLTR_IDXOFF(loopIdx)]   = ~( filter_params_p->mask[loopIdx] & filter_params_p->mode[loopIdx] );

        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Index:%d,\tValue=0x%X,\tMask/Inclusion:0x%X/0x%X,\tMode/Exclusion=0x%X/0x%X",
                        loopIdx,
                      filter_params_p->value[loopIdx],
                      filter_params_p->mask[loopIdx],
                      pFilter->mask[NEXUS_MSGFLTR_IDXOFF(loopIdx)],
                      filter_params_p->mode[loopIdx],
                      pFilter->exclusion[NEXUS_MSGFLTR_IDXOFF(loopIdx)]));

/* aychella/18Dec2018 - For testing */
#if 0
        printf("Index:%d,\tValue=0x%X,\tMask/Inclusion:0x%X/0x%X,\tMode/Exclusion=0x%X/0x%X\n",
                        loopIdx,
                        filter_params_p->value[loopIdx],
                        filter_params_p->mask[loopIdx],
                        pFilter->mask[NEXUS_MSGFLTR_IDXOFF(loopIdx)],
                        filter_params_p->mode[loopIdx],
                        pFilter->exclusion[NEXUS_MSGFLTR_IDXOFF(loopIdx)]);
#endif /* #if 0 */
    }

}

static void FillPsiFilter(NEXUS_MessageFilter *pFilter, SUB_TABLE_PARAMS *sub_table_filter_params_p)
{
    UBYTE       *mask_addr,
                *coef_addr;
    USHORT      ext1,
                ext2,
                ext3;

    /* Initial filter to all pass */
    mask_addr = (UBYTE*)(pFilter->mask);
    coef_addr = (UBYTE*)(pFilter->coefficient);

    ext1 = sub_table_filter_params_p->table_id_extension_1;
    ext2 = sub_table_filter_params_p->table_id_extension_2;
    ext3 = sub_table_filter_params_p->table_id_extension_3;

    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "FillPsiFilter: subtable: id=0x%X, e1=%x, e2=%x, e3=%x, mask=%x",
                  sub_table_filter_params_p->table_id,
                  sub_table_filter_params_p->table_id_extension_1,
                  sub_table_filter_params_p->table_id_extension_2,
                  sub_table_filter_params_p->table_id_extension_3,
                  sub_table_filter_params_p->sub_table_id_mask));

    switch(sub_table_filter_params_p->sub_table_id_mask)
    {
        case EXTENSIONS_123:
        {
            *(UBYTE*)(coef_addr+9)  = (ext3 >> 8) & 0xff;
            *(UBYTE*)(coef_addr+10) = ext3 & 0xff;
            *(UBYTE*)(mask_addr+9)  = 0;
            *(UBYTE*)(mask_addr+10) = 0;
        }
        case EXTENSIONS_12:
        {
            *(UBYTE*)(coef_addr+7) = (ext2 >> 8) & 0xff;
            *(UBYTE*)(coef_addr+8) = ext2 & 0xff;
            *(UBYTE*)(mask_addr+7) = 0;
            *(UBYTE*)(mask_addr+8) = 0;
        }
        case EXTENSIONS_1:
        {
            *(UBYTE*)(coef_addr+2) = (ext1 >> 8) & 0xff;
            *(UBYTE*)(coef_addr+3) = ext1 & 0xff;
            *(UBYTE*)(mask_addr+2) = 0;
            *(UBYTE*)(mask_addr+3) = 0;
        }
        case EXTENSIONS_NONE:   /* table id only */
        {
            *(UBYTE*)coef_addr = sub_table_filter_params_p->table_id;
            *(UBYTE*)mask_addr = 0;
        }
        break;
        default:
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "FillPsiFilter : Unkown sub table type %d found",
                      sub_table_filter_params_p->sub_table_id_mask));
    }
}

static void PsiMsgErrorCallback(void *context, int param)
{
    HDI_STATUS                  status              = OK;
    HDI_PL_SECTION_CORRUPTED_XT sSectionCorrupted   = {0};
    psi_filter_info             *pst_psi_filter     = (psi_filter_info *)context;

    if(NULL == context)
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "received context is NULL"));
        status = NOT_OK;
    }

    do
    {
        if(!pst_psi_filter->in_use)
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pid %d Filter already closed.", pst_psi_filter->AcqParams.pid));
            status = NOT_OK;
        }

        if(param == eMsgErrorType_Crc)
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "CRC Error pid 0x%X, param %d", pst_psi_filter->AcqParams.pid, param));

            sSectionCorrupted.xconnection       = pst_psi_filter->Xconn;
            sSectionCorrupted.request_tag       = pst_psi_filter->RequestTag;
            sSectionCorrupted.event_qualifier   = pst_psi_filter->event_qualifier;

            OSQPostToCore(HDI_EV_SECTION_CORRUPTED_XT, (void*)&sSectionCorrupted, sizeof(HDI_PL_SECTION_CORRUPTED_XT));
        }
        else
        {
            DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "error - param %d", param));
        }

    }while(0);
}

pes_filter_info* pes_filter_get_slot_by_filterId(unsigned int dmx_device_no, UBYTE pes_data_filter_id)
{
    unsigned int    loop        = 0;
    pes_filter_info *pst_pes    = NULL;

    Mutex_Lock(stfilter_context.filter_mutex);

    for(loop = 0; loop < stfilter_context.tot_dat_filtrs; ++loop)
    {
        if(stfilter_context.pst_data_fltr[loop].in_use &&
            (stfilter_context.pst_data_fltr[loop].dmx_device_no == dmx_device_no) &&
            (stfilter_context.pst_data_fltr[loop].pes_data_filter_id == pes_data_filter_id))
        {
            pst_pes = &stfilter_context.pst_data_fltr[loop];
            break;
        }
    }
    Mutex_Unlock(stfilter_context.filter_mutex);

    return pst_pes;
}

pes_filter_info* pes_filter_allocate_slot(void)
{
    unsigned int    loop        = 0;
    pes_filter_info *pst_pes    = NULL;

    Mutex_Lock(stfilter_context.filter_mutex);

    for(loop = 0; loop < stfilter_context.tot_dat_filtrs; ++loop)
    {
        if(!stfilter_context.pst_data_fltr[loop].in_use)
        {
            pst_pes         = &stfilter_context.pst_data_fltr[loop];
            pst_pes->in_use = TRUE;
            break;
        }
    }
    Mutex_Unlock(stfilter_context.filter_mutex);

    return pst_pes;
}

unsigned int pes_filter_deallocate_slot(pes_filter_info *pst_pes)
{
    Mutex_Lock(stfilter_context.filter_mutex);

    pst_pes->in_use             = FALSE;
    pst_pes->pes_req_cnt        = 0;
    pst_pes->hMessage           = NULL;
    pst_pes->pes_data_filter_id = 0;

    Mutex_Unlock(stfilter_context.filter_mutex);

    return OK;
}

HDI_STATUS HDIRequestSectionAcquisitionXt (DEVICE_NO device_no,
                                            SUB_TABLE_PARAMS   *sub_table_filter_params_p,
                                            ACQUISITION_PARAMS *acquisition_filter_params_p,
                                            USHORT             event_qualifier,
                                            TAG                request_tag,
                                            TAG                *acquisition_tag_p)
{
    return 1;
}

HDI_STATUS open_and_configure_pid_channel(media_pipe *pst_demux, USHORT pid, pidchannel_info *pst_pid_channel)
{
    HDI_STATUS                  status              = OK;
    NEXUS_PidChannelSettings    PidChannelSettings;
    do
    {
        {
            DBG_WRN_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pidchannel for the pid 0x%X not matched", pid));

            NEXUS_PidChannel_GetDefaultSettings(&PidChannelSettings);
            PidChannelSettings.pidChannelIndex = NEXUS_PID_CHANNEL_OPEN_MESSAGE_CAPABLE;

            if(NULL == (pst_pid_channel->pidchannel_h = NEXUS_PidChannel_Open((NEXUS_ParserBand)pst_demux->h_parserband,
                                                                                pid,
                                                                                &PidChannelSettings)))
            {
                DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "No free PID channels"));
                status = NO_SPACE;
                break;
            }
            DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pidchannel_h 0x%X", pst_pid_channel->pidchannel_h));
        }

    }while(0);

    return status;
}

HDI_STATUS start_section_filter(media_pipe      *pst_demux,
                                xconn_info      *pst_xconn,
                                pidchannel_info *pst_pid_channel,
                                psi_filter_info *pst_psi_filter,
                                int             filter_flag)
{
    NEXUS_MessageStartSettings  MsgStartSettings;
    NEXUS_Error                 ErrorCode           = NEXUS_SUCCESS;
    HDI_STATUS                  status              = OK;

    NEXUS_Message_GetDefaultStartSettings(pst_psi_filter->hMessage, &MsgStartSettings);
    MsgStartSettings.pidChannel = pst_pid_channel->pidchannel_h;
    MsgStartSettings.format     = NEXUS_MessageFormat_ePsi;
    MsgStartSettings.bufferMode = NEXUS_MessageBufferMode_eContinuous;
    MsgStartSettings.bank       = -1; //GetPsiFilterBank(pst_demux->h_parserband); will do it later TODO
    MsgStartSettings.bank       = GetPsiFilterBank(pst_demux->h_parserband);

    if(!filter_flag)
    {
        /* Set filter */
        memset(&(MsgStartSettings.filter.mask), 0xff, NEXUS_MESSAGE_FILTER_SIZE);
        memset(&(MsgStartSettings.filter.coefficient), 0x00, NEXUS_MESSAGE_FILTER_SIZE);
        memset(&(MsgStartSettings.filter.exclusion), 0xff, NEXUS_MESSAGE_FILTER_SIZE);

        FillPsiFilter(&MsgStartSettings.filter, &pst_psi_filter->SubTableParams);

        //If acquisition_mask == ACQUIRE_SUB_TABLE_VERSION_NEGATIVE, only different version number have to pass through the filter
        if(pst_psi_filter->AcqParams.acquisition_mask == ACQUIRE_SUB_TABLE_VERSION_NEGATIVE)
        {
            MsgStartSettings.filter.coefficient[4]  = ((pst_psi_filter->AcqParams.version_number << 1) & 0x3E);
            MsgStartSettings.filter.exclusion[4]    = 0xC1;
        }
    }
    else
    {
        FillPsiOpenSctnFilter(&MsgStartSettings.filter, &pst_psi_filter->SecFiltrParams);

        if(pst_psi_filter->SecFiltrParams.control_word & DEMUX_SECT_FILTER_CW_ONE_SHOT)
        {
            MsgStartSettings.bufferMode = NEXUS_MessageBufferMode_eOneMessage;
        }
        else
        {
            MsgStartSettings.bufferMode = NEXUS_MessageBufferMode_eContinuous;
        }
        MsgStartSettings.filterGroup = false;
    }
    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "section req: acq_mask=%d, 1stsec=%d, lastsec=%d, version=%d", pst_psi_filter->AcqParams.acquisition_mask, pst_psi_filter->AcqParams.first_section_number, pst_psi_filter->AcqParams.last_section_number, pst_psi_filter->AcqParams.version_number));

    MsgStartSettings.filterGroup    = false;
    MsgStartSettings.psiCrcDisabled = false;
    MsgStartSettings.psfCrcDisabled = true;
    MsgStartSettings.buffer         = NULL;
    MsgStartSettings.bufferSize     = cPsiBufferSize;

    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Starting Nexus message colletion"));

    if(NEXUS_SUCCESS != (ErrorCode = NEXUS_Message_Start(pst_psi_filter->hMessage, &MsgStartSettings)))
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error starting message filter.ErrorCode %d", ErrorCode));
        status = HARDWARE_RESTRICTION;
    }
    return status;
}

HDI_STATUS HDISHIM_RequestSectionAcquisitionXtEx(DEVICE_NO              device_no,
                                                    XCONNECTION        xconnection,
                                                    SUB_TABLE_PARAMS   *sub_table_filter_params_p,
                                                    ACQUISITION_PARAMS *acquisition_filter_params_p,
                                                    USHORT             event_qualifier,
                                                    TAG                request_tag,
                                                    TAG                *acquisition_tag_p)
{
    NEXUS_MessageStartSettings  MsgStartSettings;
    NEXUS_Error                 ErrorCode            = NEXUS_SUCCESS;
    HDI_STATUS                  status              = OK;
    psi_filter_info             *pst_psi_filter     = NULL;
    pidchannel_info             *pst_pidchannel     = NULL;
    media_pipe                  *pst_demux          = NULL;
    xconn_info                  *pst_xconn          = NULL;

    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "device_no %d", device_no));

    Mutex_Lock(stfilter_context.filter_mutex);
    ++stfilter_context.acq_call_count;

    do
    {
        if((request_tag == NULL) ||
            (sub_table_filter_params_p == NULL) ||
            (acquisition_filter_params_p == NULL) ||
            (acquisition_tag_p == NULL) ||
            (acquisition_filter_params_p->acquisition_mask > ACQUIRE_SUB_TABLE_VERSION_NEGATIVE))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
            status = PARAMETER_ERROR;
            break;
        }

        if(0 && ((sub_table_filter_params_p->table_id == 0x0) || (sub_table_filter_params_p->table_id == 0x2)))
        {
            printf("req_filtr() - In - tid 0x%02X, time %u %u, diff %d %d\n",
                            sub_table_filter_params_p->table_id,
                            OSTimeGet(), OSTimeGetInMilliSecs(),
                            (OSTimeGet() - ser_chge_time_ticks), (OSTimeGetInMilliSecs() - ser_chge_time_milli_secs));
        }

        switch(sub_table_filter_params_p->sub_table_id_mask)
        {
            case EXTENSIONS_123:
            case EXTENSIONS_12:
            case EXTENSIONS_1:
            case EXTENSIONS_NONE:   /* table id only */
            {
                DBG_WRN_SECTION((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "table_id 0x%X, sub_table_id_mask %d, 0x%X 0x%X 0x%X",
                                sub_table_filter_params_p->table_id,
                                sub_table_filter_params_p->sub_table_id_mask,
                                sub_table_filter_params_p->table_id_extension_1,
                                sub_table_filter_params_p->table_id_extension_2,
                                sub_table_filter_params_p->table_id_extension_3));
            }
            break;

            default:
            {
                DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR : Invalid table id %d", sub_table_filter_params_p->sub_table_id_mask));
                status = PARAMETER_ERROR;
                break;
            }
        }

        if(OK != status)
        {
            break;
        }

        if((NULL == (pst_demux = media_pipe_get_info(device_no))) || (!pst_demux->is_configured))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux %d device not available", device_no));
            status = NO_SPACE;
            break;
        }
        else if(NULL == (pst_xconn = xconn_find_slot_info(xconnection)))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested xcon not available dmx %d, xcon %d", device_no, xconnection));
            status = PARAMETER_ERROR;
            break;
        }
        else if(NULL == (pst_psi_filter = psi_filter_allocate_slot()))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "unable to allocate filter"));
            status = NO_SPACE;
            break;
        }
        else if(OK != (status = open_and_configure_psi_filter(pst_psi_filter, event_qualifier)))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "open filter failed"));
            status = HARDWARE_RESTRICTION;
            break;
        }
#ifdef ENABLE_PID_CHANNEL_SHARING
        else if(NULL == (pst_pidchannel = pidchannel_get_pid_match_slot(pst_demux->demux_dev,
                                                                    pst_xconn->xconn_no,
                                                                    acquisition_filter_params_p->pid)))
        {
            DBG_WRN_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pidchannel for the pid 0x%X not matched", acquisition_filter_params_p->pid));
        }
#endif //ENABLE_PID_CHANNEL_SHARING

        if(NULL == pst_pidchannel)
        {
            if(NULL == (pst_pidchannel = pidchannel_allocate_slot()))
            {
                DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "no free pidchannel available"));
                status = NO_SPACE;
                break;
            }
            else if(OK != (status = open_and_configure_pid_channel(pst_demux, acquisition_filter_params_p->pid, pst_pidchannel)))
            {
                DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "open filter failed"));
                status = PARAMETER_ERROR;
                break;
            }
        }
        memcpy((void *) &pst_psi_filter->AcqParams, acquisition_filter_params_p, sizeof(ACQUISITION_PARAMS));
        memcpy((void *) &pst_psi_filter->SubTableParams, sub_table_filter_params_p, sizeof(SUB_TABLE_PARAMS));

        pst_psi_filter->RequestTag      = request_tag;
        pst_psi_filter->Xconn           = xconnection;
        pst_psi_filter->event_qualifier = event_qualifier;
        pst_psi_filter->pst_pid_channel = pst_pidchannel;

        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "pidchan_h 0x%X, msg_h 0x%X",
                                                pst_pidchannel->pidchannel_h,
                                                pst_psi_filter->hMessage));

        if(OK != (status = start_section_filter(pst_demux, pst_xconn, pst_pidchannel, pst_psi_filter, 0)))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "open filter failed"));
            status = HARDWARE_RESTRICTION;
            break;
        }
        ++stfilter_context.acq_tag;
        ++stfilter_context.acq_success_count;

        *acquisition_tag_p      = (TAG) ((stfilter_context.acq_tag << 16) | (pst_pidchannel->index << 8) | (pst_psi_filter->index & 0xFF));
        pst_psi_filter->acq_tag = *acquisition_tag_p;

        pst_pidchannel->xconn               = xconnection;
        pst_pidchannel->dmx_no              = device_no;
        pst_pidchannel->pid                 = pst_psi_filter->AcqParams.pid;
        pst_pidchannel->type                = pid_type_psi_data;
#ifdef ENABLE_PID_CHANNEL_SHARING
        pst_pidchannel->filtr_share_count   = pst_pidchannel->filtr_share_count + 1;
#endif //ENABLE_PID_CHANNEL_SHARING

        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pst_pidchannel 0x%X, in_use %d, pst_psi_filter 0x%X, pid 0x%X, table_id 0x%X, RequestTag 0x%X, event_qualifier %d, acq_tag 0x%X, psi_filtr_count %d",
                        pst_pidchannel,
                        pst_pidchannel->in_use,
                        pst_psi_filter,
                        pst_psi_filter->AcqParams.pid,
                        pst_psi_filter->SubTableParams.table_id,
                        pst_psi_filter->RequestTag,
                        pst_psi_filter->event_qualifier,
                        pst_psi_filter->acq_tag,
                        pst_pidchannel->filtr_share_count));
    }while(0);

    if(OK != status)
    {
        if(pst_psi_filter)
        {
            psi_filter_release_resource(pst_psi_filter);
            psi_filter_deallocate_slot(pst_psi_filter);
        }

        if(pst_pidchannel
#ifdef ENABLE_PID_CHANNEL_SHARING
            && !pst_pidchannel->filtr_share_count
#endif //ENABLE_PID_CHANNEL_SHARING
            )    //release pid channel if not shared with other filters
        {
            pidchannel_release_resource(pst_pidchannel, pst_xconn->xconn_type, NULL);
            pidchannel_deallocate_slot(pst_pidchannel);
        }
    }
    else
    {
        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pst_pidchannel 0x%X, in_use %d, pst_psi_filter 0x%X, pid 0x%X, table_id 0x%X, RequestTag 0x%X, event_qualifier %d, acq_tag 0x%X, psi_filtr_count %d",
                        pst_pidchannel,
                        pst_pidchannel->in_use,
                        pst_psi_filter,
                        pst_psi_filter->AcqParams.pid,
                        pst_psi_filter->SubTableParams.table_id,
                        pst_psi_filter->RequestTag,
                        pst_psi_filter->event_qualifier,
                        pst_psi_filter->acq_tag,
                        pst_pidchannel->filtr_share_count));
    }
    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "status %d, device_no %d, xconn %d, tag 0x%X, acq_call_cnt %d, acq_succ_cnt %d\n",
                                                        status,
                                                        device_no,
                                                        xconnection,
                                                        *acquisition_tag_p,
                                                        stfilter_context.acq_call_count,
                                                        stfilter_context.acq_success_count));
    Mutex_Unlock(stfilter_context.filter_mutex);

    return status;
}

HDI_STATUS HDISHIM_RequestSectionAcquisitionXt (
                                            DEVICE_NO               device_no,
                                            XCONNECTION             xconnection,
                                            SECTION_FILTER_PARAMS   *filter_params_p,
                                            USHORT                  event_qualifier,
                                            TAG                     request_tag,
                                            TAG                     *acquisition_tag_p)
{
    NEXUS_MessageStartSettings  MsgStartSettings;
    NEXUS_Error                 ErrorCode            = NEXUS_SUCCESS;
    HDI_STATUS                  status              = OK;
    psi_filter_info             *pst_psi_filter     = NULL;
    pidchannel_info             *pst_pidchannel     = NULL;
    media_pipe                  *pst_demux          = NULL;
    xconn_info                  *pst_xconn          = NULL;

    Mutex_Lock(stfilter_context.filter_mutex);

    ++stfilter_context.acq_call_count;
    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "device_no %d", device_no));

    do
    {
        if((request_tag == NULL) ||
            (filter_params_p == NULL) ||
            (acquisition_tag_p == NULL))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
            status = PARAMETER_ERROR;
            break;
        }

        if((NULL == (pst_demux = media_pipe_get_info(device_no))) || (!pst_demux->is_configured))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux %d device not available", device_no));
            status = NO_SPACE;
            break;
        }
        else if(NULL == (pst_xconn = xconn_find_slot_info(xconnection)))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested xcon not available dmx %d, xcon %d", device_no, xconnection));
            status = PARAMETER_ERROR;
            break;
        }
        else if(NULL == (pst_psi_filter = psi_filter_allocate_slot()))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "unable to allocate filter"));
            status = NO_SPACE;
            break;
        }
        else if(OK != (status = open_and_configure_psi_filter(pst_psi_filter, event_qualifier)))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "open filter failed"));
            status = HARDWARE_RESTRICTION;
            break;
        }
#ifdef ENABLE_PID_CHANNEL_SHARING
        else if(NULL == (pst_pidchannel = pidchannel_get_pid_match_slot(pst_demux->demux_dev,
                                                                    pst_xconn->xconn_no,
                                                                    filter_params_p->pid)))
        {
            DBG_WRN_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pidchannel for the pid 0x%X not matched", filter_params_p->pid));
        }
#endif //ENABLE_PID_CHANNEL_SHARING

        if(NULL == pst_pidchannel)
        {
            if(NULL == (pst_pidchannel = pidchannel_allocate_slot()))
            {
                DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "no free pidchannel available"));
                status = NO_SPACE;
                break;
            }
            else if(OK != (status = open_and_configure_pid_channel(pst_demux, filter_params_p->pid, pst_pidchannel)))
            {
                DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "open filter failed"));
                status = PARAMETER_ERROR;
                break;
            }
        }
        memcpy((void *) &pst_psi_filter->SecFiltrParams, filter_params_p, sizeof(SECTION_FILTER_PARAMS));

        pst_psi_filter->RequestTag      = request_tag;
        pst_psi_filter->Xconn           = xconnection;
        pst_psi_filter->event_qualifier = event_qualifier;
        pst_psi_filter->pst_pid_channel = pst_pidchannel;

        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "pidchan_h 0x%X, msg_h 0x%X",
                                                pst_pidchannel->pidchannel_h,
                                                pst_psi_filter->hMessage));

        if(OK != (status = start_section_filter(pst_demux, pst_xconn, pst_pidchannel, pst_psi_filter, 1)))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "open filter failed"));
            status = HARDWARE_RESTRICTION;
            break;
        }
        ++stfilter_context.acq_tag;
        ++stfilter_context.acq_success_count;

        *acquisition_tag_p      = (TAG) ((stfilter_context.acq_tag << 16) | (pst_pidchannel->index << 8) | (pst_psi_filter->index & 0xFF));
        pst_psi_filter->acq_tag = *acquisition_tag_p;

        pst_pidchannel->xconn               = xconnection;
        pst_pidchannel->dmx_no              = device_no;
        pst_pidchannel->pid                 = pst_psi_filter->SecFiltrParams.pid;
        pst_pidchannel->type                = pid_type_psi_data;
#ifdef ENABLE_PID_CHANNEL_SHARING
        pst_pidchannel->filtr_share_count   = pst_pidchannel->filtr_share_count + 1;
#endif //ENABLE_PID_CHANNEL_SHARING

        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pst_pidchannel 0x%X, in_use %d, pst_psi_filter 0x%X, pid 0x%X, table_id 0x%X, RequestTag 0x%X, event_qualifier %d, acq_tag 0x%X, psi_filtr_count %d",
                        pst_pidchannel,
                        pst_pidchannel->in_use,
                        pst_psi_filter,
                        pst_psi_filter->SecFiltrParams.pid,
                        filter_params_p->value[0],
                        pst_psi_filter->RequestTag,
                        pst_psi_filter->event_qualifier,
                        pst_psi_filter->acq_tag,
                        pst_pidchannel->filtr_share_count));
    }while(0);

    if(OK != status)
    {
        if(pst_psi_filter)
        {
            psi_filter_release_resource(pst_psi_filter);
            psi_filter_deallocate_slot(pst_psi_filter);
        }

        if(pst_pidchannel
#ifdef ENABLE_PID_CHANNEL_SHARING
            && !pst_pidchannel->filtr_share_count
#endif //ENABLE_PID_CHANNEL_SHARING
            )    //release pid channel if not shared with other filters
        {
            pidchannel_release_resource(pst_pidchannel, pst_xconn->xconn_type, NULL);
            pidchannel_deallocate_slot(pst_pidchannel);
        }
    }
    else
    {
        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pst_pidchannel 0x%X, in_use %d, pst_psi_filter 0x%X, pid 0x%X, table_id 0x%X, RequestTag 0x%X, event_qualifier %d, acq_tag 0x%X, psi_filtr_count %d",
                        pst_pidchannel,
                        pst_pidchannel->in_use,
                        pst_psi_filter,
                        pst_psi_filter->SecFiltrParams.pid,
                        filter_params_p->value[0],
                        pst_psi_filter->RequestTag,
                        pst_psi_filter->event_qualifier,
                        pst_psi_filter->acq_tag,
                        pst_pidchannel->filtr_share_count));
    }

    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "status %d, device_no %d, xconn %d, tag 0x%X, acq_call_cnt %d, acq_succ_cnt %d\n",
                                                        status,
                                                        device_no,
                                                        xconnection,
                                                        *acquisition_tag_p,
                                                        stfilter_context.acq_call_count,
                                                        stfilter_context.acq_success_count));
    Mutex_Unlock(stfilter_context.filter_mutex);

    return status;
}

HDI_STATUS HDICancelSectionAcquisitionXt(DEVICE_NO device_no, TAG acquisition_tag)
{
    psi_filter_info *pst_psi_filter     = NULL;
    pidchannel_info *pst_pid_channel    = NULL;
    media_pipe      *pst_demux          = NULL;
    HDI_STATUS      status              = OK;
    int             pidchannel_index    = -1,
                    psi_filtr_index     = -1;

    Mutex_Lock(stfilter_context.filter_mutex);

    ++stfilter_context.rel_call_count;
    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "device_no %d, acq_tag 0x%X", device_no, acquisition_tag));

    do
    {
        if(acquisition_tag == NULL)
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "acquisition tag is NULL"));
            status = PARAMETER_ERROR;
            break;
        }
        psi_filtr_index     = ((unsigned int)acquisition_tag) & 0xFF;
        pidchannel_index    = (((unsigned int)acquisition_tag) >> 8) & 0xFF;

        if((NULL == (pst_demux = media_pipe_get_info(device_no))) || (!pst_demux->is_configured))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux %d device not available", device_no));
        }

        if(NULL == (pst_psi_filter = psi_filter_get_slot_by_index(psi_filtr_index)))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested psi_filtr_index %d not available", psi_filtr_index));
            status = NO_SPACE;
            break;
        }
        else if(pst_psi_filter->acq_tag != acquisition_tag)
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "acquisition_tag is not matching, 0x%X 0x%X", pst_psi_filter->acq_tag, acquisition_tag));
            status = NO_SPACE;
            break;
        }
        else if(NULL == (pst_pid_channel = pidchannel_get_slot_by_index(pidchannel_index)))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested psi_filtr_index %d not available", psi_filtr_index));
            status = NO_SPACE;
            break;
        }
        psi_filter_release_resource(pst_psi_filter);
        psi_filter_deallocate_slot(pst_psi_filter);

#ifdef ENABLE_PID_CHANNEL_SHARING
        --pst_pid_channel->filtr_share_count;
#endif //ENABLE_PID_CHANNEL_SHARING

        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pst_pid_channel 0x%X, pst_psi_filter 0x%X, pid 0x%X, table_id 0x%X, RequestTag 0x%X, event_qualifier %d, acq_tag 0x%X, psi_filtr_count %d",
                            pst_pid_channel,
                            pst_psi_filter,
                            pst_pid_channel->pid,
                            pst_psi_filter->SubTableParams.table_id,
                            pst_psi_filter->RequestTag,
                            pst_psi_filter->event_qualifier,
                            pst_psi_filter->acq_tag,
                            pst_pid_channel->filtr_share_count));

#ifdef ENABLE_PID_CHANNEL_SHARING
        if(!pst_pid_channel->filtr_share_count) //clear if not associated with other filtr
#endif //ENABLE_PID_CHANNEL_SHARING
        {
            pidchannel_release_resource(pst_pid_channel, XCONN_TYPE_LIVE, NULL);
            pidchannel_deallocate_slot(pst_pid_channel);
        }
        ++stfilter_context.rel_success_count;

    }while(0);

    Mutex_Unlock(stfilter_context.filter_mutex);

    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "status %d, device_no %d, tag 0x%X, rel_call_cnt %d, rel_succ_cnt %d\n",
                                                        status,
                                                        device_no,
                                                        acquisition_tag,
                                                        stfilter_context.rel_call_count,
                                                        stfilter_context.rel_success_count));
    return status;
}

HDI_STATUS AllocatePesFilterXt(DEVICE_NO device_no, UBYTE pes_data_filter_id, BOOLEAN IsTeletextFilter)
{
    HDI_STATUS      status          = OK;
    pes_filter_info *pst_pes_filtr  = NULL;
    media_pipe      *pst_demux      = NULL;
    static int      pes_req_cnt     = 0;

    //return FEATURE_NOT_SUPPORTED;

    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "demux %ld, pes_fid %d", device_no, pes_data_filter_id));

    DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "subt_pes_alloc, device_no %d, pes_data_filter_id %d", device_no, pes_data_filter_id));

    Mutex_Lock(stfilter_context.filter_mutex);

    do
    {
        if((NULL == (pst_demux = media_pipe_get_info(device_no))) || (!pst_demux->is_configured))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux %d device not available", device_no));
            status = NO_SPACE;
            break;
        }
        else if(NULL == (pst_pes_filtr = pes_filter_allocate_slot()))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "unable to allocate filter"));
            status = NO_SPACE;
            break;
        }
        else if(OK != (status = open_and_configure_pes_filter(pst_pes_filtr, ++pes_req_cnt)))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unable to allocat a PID channel for filter"));
            status = NOT_OK;
            break;
        }
        pst_pes_filtr->pes_data_filter_id   = pes_data_filter_id;
        pst_pes_filtr->dmx_device_no        = device_no;
        pst_pes_filtr->FilterAllocated      = TRUE;
        pst_pes_filtr->pes_req_cnt          = pes_req_cnt;

    }while(0);

    Mutex_Unlock(stfilter_context.filter_mutex);

    return status;
}

HDI_STATUS ConfigurePesFilterXt(DEVICE_NO       device_no,
                                    UBYTE       pes_data_filter_id,
                                    USHORT      filter_qualifier,
                                    USHORT      pid,
                                    void        *callback,
                                    void        *context,
                                    int         param,
                                    BOOLEAN     IsTeletextFilter)
{
    NEXUS_PidChannelSettings    PidChannelSettings;
    NEXUS_MessageStartSettings  MsgStartSettings;
    NEXUS_Error                 ErrorCode;
    HDI_STATUS                  status              = OK;
    pes_filter_info             *pst_pes_filter     = NULL;
    pidchannel_info             *pst_pid_channel    = NULL;
    media_pipe                  *pst_demux          = NULL;
    xconn_info                  *pst_xconn          = NULL;

    //return FEATURE_NOT_SUPPORTED;

    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "fid=%d, pid=%d", pes_data_filter_id, pid));

    DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "subt_pes_configure, device_no %d, pes_data_filter_id %d", device_no, pes_data_filter_id));

    Mutex_Lock(stfilter_context.filter_mutex);

    do
    {
        if((pid < 0x20) || (pid > 0x1FFE))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "invalid PID"));
            status = PARAMETER_ERROR;
            break;
        }
        else if((NULL == (pst_demux = media_pipe_get_info(device_no))) || (!pst_demux->is_configured))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux %d device not available", device_no));
            status = NO_SPACE;
            break;
        }
        else if(NULL == (pst_pes_filter = pes_filter_get_slot_by_filterId(device_no, pes_data_filter_id)))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux %d device not available", device_no));
            status = NO_SPACE;
            break;
        }
        else if(pst_pes_filter->FilterAllocated == FALSE)
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "filter not allocated for the pes_data_filter_id %d", pes_data_filter_id));
            status = FILTER_NOT_ALLOCATED;
            break;
        }
        else if(NULL == (pst_xconn = xconn_find_slot_by_demux_and_cons_type(device_no, CDT_DECODER)))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested xcon not available dmx %d, xcon %d", device_no, pst_pes_filter->Xconn));
            status = PARAMETER_ERROR;
            break;
        }
        else if(pst_pes_filter->FilterUsed) //if the filter has been allocated and configured but the PID changed, free the existing filter and re-allocate.
        {
            pes_filter_release_resource(pst_pes_filter);

            pidchannel_release_resource(pst_pes_filter->pst_pid_channel, pst_xconn->xconn_type, NULL); // TBD - require changes for playback
            pidchannel_deallocate_slot(pst_pes_filter->pst_pid_channel);
            pst_pes_filter->pst_pid_channel = NULL;

            pst_pes_filter->FilterUsed = FALSE;
            pes_filter_deallocate_slot(pst_pes_filter);

            if(OK != (status = AllocatePesFilterXt(device_no, pes_data_filter_id, IsTeletextFilter)))
            {
                DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "unable to allocate filter dmx %d, pes_data_filter_id %d", device_no, pes_data_filter_id));
                status = PARAMETER_ERROR;
            }
            else if(NULL == (pst_pes_filter = pes_filter_get_slot_by_filterId(device_no, pes_data_filter_id)))
            {
                DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux %d device not available", device_no));
                status = NO_SPACE;
                break;
            }
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "this was not handled earlier - dmx %d, xcon %d", device_no, pst_pes_filter->Xconn));
        }

        if(NULL == (pst_pid_channel = pidchannel_allocate_slot()))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "unable to allocate pid channel slot"));
            status = FILTER_NOT_ALLOCATED;
            break;
        }

        NEXUS_PidChannel_GetDefaultSettings(&PidChannelSettings);
        PidChannelSettings.requireMessageBuffer = true;
        //PidChannelSettings.pidChannelIndex      = NEXUS_PID_CHANNEL_OPEN_MESSAGE_CAPABLE;
        if(NULL == (pst_pid_channel->pidchannel_h = NEXUS_PidChannel_Open((NEXUS_ParserBand)pst_demux->h_parserband, pid, &PidChannelSettings)))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "unable to allocate pid channel"));
            status = FILTER_NOT_ALLOCATED;
            break;
        }
        pst_pid_channel->dmx_no = device_no;
        pst_pid_channel->xconn  = pst_xconn->xconn_no;
        pst_pid_channel->pid    = pid;
        pst_pid_channel->type   = pid_type_pes_data;

        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "hMessage 0x%X, hPidChannel 0x%X, pid 0x%X",
                                                    pst_pes_filter->hMessage, pst_pid_channel->pidchannel_h, pid));

        NEXUS_Message_GetDefaultStartSettings(pst_pes_filter->hMessage, &MsgStartSettings);
        MsgStartSettings.pidChannel = pst_pid_channel->pidchannel_h;
        MsgStartSettings.format     = NEXUS_MessageFormat_ePes;
        MsgStartSettings.bufferMode = NEXUS_MessageBufferMode_eContinuous;
        MsgStartSettings.bank       = GetPesFilterBank(pst_demux->h_parserband);

        /* Set filter so get everything */
        memset(&(MsgStartSettings.filter.mask), 0xff, NEXUS_MESSAGE_FILTER_SIZE);
        memset(&(MsgStartSettings.filter.coefficient), 0x00, NEXUS_MESSAGE_FILTER_SIZE);
        memset(&(MsgStartSettings.filter.exclusion), 0xff, NEXUS_MESSAGE_FILTER_SIZE);

        MsgStartSettings.filterGroup    = false;
        MsgStartSettings.psiCrcDisabled = false;
        MsgStartSettings.psfCrcDisabled = true;
        MsgStartSettings.buffer         = NULL;
        MsgStartSettings.bufferSize     = cPesBufferSize;

        if( NEXUS_SUCCESS != (ErrorCode = NEXUS_Message_Start(pst_pes_filter->hMessage, &MsgStartSettings)))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error starting message filter, ErrorCode %d", ErrorCode));
            status = NOT_OK;
            break;
        }
        pst_pes_filter->FilterUsed          = TRUE;
        pst_pes_filter->filter_qualifier    = filter_qualifier;
        pst_pes_filter->pst_pid_channel     = pst_pid_channel;

    }while(0);

    if(OK != status)
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "status %d", status));

        if(pst_pes_filter)
        {
            if(pst_pes_filter->hMessage)
            {
                NEXUS_Message_Stop(pst_pes_filter->hMessage);
                NEXUS_Message_Close(pst_pes_filter->hMessage);
                pst_pes_filter->hMessage = NULL;
            }
            pst_pes_filter->FilterUsed      = FALSE;
            pst_pes_filter->FilterAllocated = FALSE;

            pes_filter_deallocate_slot(pst_pes_filter);
        }

        if(pst_pid_channel)
        {
            if(pst_pid_channel->pidchannel_h)
            {
                NEXUS_PidChannel_Close(pst_pid_channel->pidchannel_h);
                pst_pid_channel->pidchannel_h = NULL;
            }
            pidchannel_deallocate_slot(pst_pid_channel);
        }
    }
    Mutex_Unlock(stfilter_context.filter_mutex);

    return status;
}

void  psi_filter_release_resource(psi_filter_info *pst_psi_filter)
{
    Mutex_Lock(stfilter_context.filter_mutex);

    if(pst_psi_filter->hMessage)
    {
        NEXUS_Message_Stop(pst_psi_filter->hMessage);
        NEXUS_Message_Close(pst_psi_filter->hMessage);
        pst_psi_filter->hMessage = NULL;
    }
    Mutex_Unlock(stfilter_context.filter_mutex);
}

void pes_filter_release_resource(pes_filter_info *pst_pes_filter)
{
    Mutex_Lock(stfilter_context.filter_mutex);

    if(pst_pes_filter->hMessage)
    {
        NEXUS_Message_Stop(pst_pes_filter->hMessage);
        NEXUS_Message_Close(pst_pes_filter->hMessage);
        pst_pes_filter->hMessage = NULL;
    }
    Mutex_Unlock(stfilter_context.filter_mutex);
}

HDI_STATUS DeallocatePesFilterXt(DEVICE_NO device_no, UBYTE pes_data_filter_id, BOOLEAN IsTeletextFilter)
{
    HDI_STATUS      status              = OK;
    pes_filter_info *pst_pes_filter    = NULL;
    media_pipe      *pst_demux          = NULL;

    //return FEATURE_NOT_SUPPORTED;

    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Entry"));

    DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "subt_pes_dealloc, device_no %d, pes_data_filter_id %d", device_no, pes_data_filter_id));

    Mutex_Lock(stfilter_context.filter_mutex);

    do
    {
        if((NULL == (pst_demux = media_pipe_get_info(device_no))) || (!pst_demux->is_configured))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux %d device not available", device_no));
        }

        if(NULL == (pst_pes_filter = pes_filter_get_slot_by_filterId(device_no, pes_data_filter_id)))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux %d device not available", device_no));
            status = NO_SPACE;
            break;
        }
        else if(pst_pes_filter->FilterAllocated == FALSE)
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "filter not allocated for the pes_data_filter_id %d", pes_data_filter_id));
            status = FILTER_NOT_ALLOCATED;
            break;
        }
        pst_pes_filter->FilterAllocated = FALSE;

        if(pst_pes_filter->FilterUsed) //filter used in config
        {
            pst_pes_filter->FilterUsed = FALSE;

            pes_filter_release_resource(pst_pes_filter);

            if(pst_pes_filter->pst_pid_channel)
            {
                pidchannel_release_resource(pst_pes_filter->pst_pid_channel, XCONN_TYPE_LIVE, NULL);
                pidchannel_deallocate_slot(pst_pes_filter->pst_pid_channel);
                pst_pes_filter->pst_pid_channel = NULL;
            }
        }
        pes_filter_deallocate_slot(pst_pes_filter);

    }while(0);

    Mutex_Unlock(stfilter_context.filter_mutex);

    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Exit status %d", status));

    return status;
}

HDI_STATUS DisablePesFilterXt(DEVICE_NO device_no, UBYTE pes_data_filter_id, BOOLEAN IsTeletextFilter)
{
    HDI_STATUS      status              = OK;
    pes_filter_info *pst_pes_filter    = NULL;
    media_pipe      *pst_demux          = NULL;

    //return FEATURE_NOT_SUPPORTED;

    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Entry"));

    Mutex_Lock(stfilter_context.filter_mutex);

    DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "subt_pes_disable, device_no %d, pes_data_filter_id %d", device_no, pes_data_filter_id));

    do
    {
        if((NULL == (pst_demux = media_pipe_get_info(device_no))) || (!pst_demux->is_configured))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux %d device not available", device_no));
        }

        if(NULL == (pst_pes_filter = pes_filter_get_slot_by_filterId(device_no, pes_data_filter_id)))
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux %d device not available", device_no));
            status = NO_SPACE;
            break;
        }

        if(pst_pes_filter->FilterAllocated == FALSE)
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "filter not allocated for the pes_data_filter_id %d", pes_data_filter_id));
            status = FILTER_NOT_ALLOCATED;
            break;
        }

        if(pst_pes_filter->FilterUsed) //if the filter has been allocated and configured but the PID changed, free the existing filter and re-allocate.
        {
            pes_filter_release_resource(pst_pes_filter);

            pidchannel_release_resource(pst_pes_filter->pst_pid_channel, XCONN_TYPE_LIVE, NULL); // TBD - require changes for playback
            pidchannel_deallocate_slot(pst_pes_filter->pst_pid_channel);

            pst_pes_filter->pst_pid_channel = NULL;
            pst_pes_filter->FilterUsed      = FALSE;

            pes_filter_deallocate_slot(pst_pes_filter);

            if(OK != (status = AllocatePesFilterXt(device_no, pes_data_filter_id, IsTeletextFilter)))
            {
                DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "unable to allocate filter dmx %d, pes_data_filter_id %d", device_no, pes_data_filter_id));
                status = PARAMETER_ERROR;
            }
            else if(NULL == (pst_pes_filter = pes_filter_get_slot_by_filterId(device_no, pes_data_filter_id)))
            {
                DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "requested demux %d device not available", device_no));
                status = NO_SPACE;
                break;
            }
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "this was not handled earlier - dmx %d, xcon %d", device_no, pst_pes_filter->Xconn));
        }

    }while(0);

    Mutex_Unlock(stfilter_context.filter_mutex);

    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Exit status %d", status));

    return status;
}

