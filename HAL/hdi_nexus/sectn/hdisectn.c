/****************************************************************************
 *     Copyright (c) 1998-2011, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: hdisectn.c $
 * $brcm_Revision: 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1 $
 * $brcm_Date: 12/2/11 5:21p $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/sectn/hdisectn.c $
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1   12/2/11 5:21p ksk
 * CSP478904: Merge field issue fixes from M3 #1. Not to lose any Pes
 * packet. #2. Not to lose any Psi filter resource.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/cnovak_NDS_HDI4_M3.1/1   6/2/10 6:42p cnovak
 * CSP321405: Fix check-in comment.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/4   4/26/10 4:59p ksk
 * CSP310969: Should check pes_data_filter_id at both
 * BCMDisablePesFilterXt() and DeallocatePesFilterXt()
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/3   4/23/10 3:52p ksk
 * CSP306783: Completebuffer msgsize should be same to getbuffer msgsize
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/2   4/21/10 10:48p ksk
 * CSP306783: Pes packet processing.
 * 1. Adding Wrap-around check
 * 2. Don't use 512-byte H/W buffer.(NDS prefer option1)
 * 3. Bug fix in DeallocatePesFilterXt(). Always stop,remove and
 * restart in Filterused=true.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/1   4/19/10 8:42p ksk
 * CSP306783: Remov FilterQualifier check in ConfigurePesFilterXt. It's
 * bug.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/23   11/30/09 4:35p cnovak
 * CSP273473: Call COREFreeSectionBuffer if we're unable to deliver a
 * section message.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/22   10/29/09 5:35p cnovak
 * CSP250816: Comment out debug msg instead of just changing the level.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/21   10/29/09 3:48p cnovak
 * CSP250816: Change debug level on msgs that may be expected.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_local/8   10/22/09 9:18p ksk
 * CSP259882: SectionMsgWaitingQ is cleared in PES section stop.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_local/7   10/22/09 9:05p ksk
 * CSP266009: To enhance system performance, SECTFILTER_NEGATIVE need to
 * be supported for PSI section version.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/19   10/16/09 1:52p cnovak
 * CSP250816: Rework the processing task to free up system time. Add PES
 * support to the processing task. Modify the mutex locking reduce the
 * size of the lock windows. Reduce the size of the filter buffers to
 * 16K.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/17   9/17/09 10:53a agadre
 * CSP250816: Made the following changes :
 * 1) Fix internal message queue leakage.
 * 2) Update XPT message read pointers before processing the section data
 * instead at after. This is in line with what we have done for other
 * projects.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/16   9/2/09 7:11a agadre
 * CSP250816: Minor code change to create the filter list as a queue.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/15   8/31/09 9:01a agadre
 * CSP250816: This checkin delivers the changes for the one buffer /
 * filter scheme as opposed to the one buffer / pid channel scheme. To
 * turn on this feature  NEXUS_USE_MSGLIB should be set to 'n' either on
 * the command line or in hdi4_config.inc. Currently the default is 'n' -
 * meaning we will be using the new scheme.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/14   8/13/09 8:45a agadre
 * CSP247148: Update the section driver to make the following changes
 * 1) Move buffer management into the HDI driver.
 * 2) Allocate all the message sessions at initialization. Do not open and
 * close session on every request and cancel.
 * 3) Add a task to get and parse the section buffer. This allows the high
 * priority section callback task to return quickly and not have to block
 * while we process the section buffer.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/13   8/3/09 2:11p agadre
 * CSP247148: This fixes an issue where we were getting invalid error
 * callbacks from NEXUS. The cause was that we were setting callback
 * functions for psiLengthError and crcError callbacks that are not
 * really supprted by NEXUS. This was generating phantom error callbacks
 * whenever a filter was closed.
 * The assert reported by customer was in the code that schedules interrupt
 * callbacks. So this appears to have fixed that issue as well.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/12   7/31/09 2:49p agadre
 * CSP241482: Although moving the the buffer management to the HDI drivers
 * should not affect anything, it seems to slow down the EPG UI. backing
 * ot the change for now till we find the root cause.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_local/1   7/10/09 2:12a ksk
 * CSP241482: Initial step to use Group Mater in HDI layer
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/10   4/29/09 3:57p cnovak
 * CSP226228: Move towards a standard naming convention for our functions.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/9   4/24/09 2:17p cnovak
 * CSP226246: Add default case to switch statement in
 * ProcessPsiSectionBuffer(). Fixes compiler warning with new header
 * files.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/7   3/19/09 2:09p agadre
 * CSP218293: Add a 1 seconds delay so that when running with QCTools we
 * do not get an error from COREGetSectionBuffer when we pass up the
 * sections too fast. The QCBUILD_HDI control this delay on/off. The
 * default is that this delay is off.
 *
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/7   1/29/09 5:34p cnovak
 * CSP202711: Add standard header.
 *
 ***************************************************************************/

#include "ucos.h"

/* NDS include files */
#include "hditype.h"
#include "xtvtypes.h"
#include "hdisectn.h"
#include "hdievent.h"

#include "bstd.h"
#include "type.h"
#include "bkni.h"
#include "blst_list.h"
#include "blst_squeue.h"

#include "hdidemux_impl.h"
#include "hdisectn_impl.h"
#include "bspcfg.h"
#include "bcmtaskpriority.h"

#include "nexus_platform.h"
#include "nexus_message.h"
#include "nexus_memory.h"
#include "nexus_parser_band.h"

BDBG_MODULE(hdisectn);

/****************************************************************************
    Variable declarations
****************************************************************************/
static HDISECTN_Context         		gSectionContext;
static SectionFilterList    			sectionFilterList;

static tPesFilter           			PesFilter[cMaxPesFilters];
static HDI_PL_PES_PACKET_COMPLETE_XT    pes_payload;
static uint8_t							PesBuffer[PES_SECTION_MAXSIZE];

HDI_STATUS DemuxGetXconn(DEVICE_NO demux_no, XCONNECTION *xconn);
HDI_STATUS DemuxGetMaxFilters(DEVICE_NO demux_no, UBYTE * pNumDataFilters, UBYTE * pNumSectFilters);
ULONG DemuxGetCompBand(XCONNECTION xconnection);
HDI_STATUS DEMUX_GetDemuxStatus(XCONNECTION xconn, DEMUX_DemuxStatus *pStatus);

/****************************************************************************
    Function declarations
****************************************************************************/
static void PsiMsgErrorCallback(void *context, int param);
static void SendSectionBuffer(tPsiSectionFilter *pPsiSectionFilter, int iSecLen, UBYTE *pucSecBuf);
static void ProcessPsiSectionBuffer(UBYTE *buf, int bufLen, tPsiSectionFilter *pPsiSectionFilter);
static HDI_STATUS GetMatchingPsiSectionFilter(TAG AcqTag, tPsiSectionFilter **ppPsiSectionFilter);
static void PsiMsgReadyCallback(void *context, int param);
static void ProcessPesBuffer(UBYTE *buf, int bufLen, tPesFilter *pPesFilter);
static void PesMsgReadyCallback(void *context, int param);
static int	GetPsiFilterBank(uint32_t ParserBand);
static void FillPsiFilter(NEXUS_MessageFilter *pFilter, SUB_TABLE_PARAMS *sub_table_filter_params_p);
static void Section_Filter_Task(void *param);

#define PES_CALLBACK_ARRIVED_EVENT		1
#define PSI_CALLBACK_ARRIVED_EVENT		2
/* Byte#1 is Setion SYNTAX which was NOT mapped in CDI, leaving a VOID here */
#define NEXUS_MSGFLTR_IDXOFF(loopIdx)  (((loopIdx>0)&&(loopIdx<NEXUS_MESSAGE_FILTER_SIZE))?loopIdx+1:loopIdx)

#include "diagout.h"
#ifdef _DEBUG
#define DBG_MSG_SECTION(X)		NEXUS_SHIM_MSG(X)
#define DBG_WRN_SECTION(X) 		NEXUS_SHIM_WRN(X)
#define DBG_ERR_SECTION(X) 		NEXUS_SHIM_ERR(X)
#else
#define DBG_MSG_SECTION(X)
#define DBG_WRN_SECTION(X)
#define DBG_ERR_SECTION(X)
#endif //_DEBUG

static ULONG	TaskSectionFilterStack[(32 * 1024)/4];
#define			SECFLTRQ_SIZE				(200)
OS_EVENT 		*SECFLTRQ_EV_QUEUE;
static void		*secfltr_queue[SECFLTRQ_SIZE];

HDI_STATUS SECTN_Init(void)
{
    int			loop;
    OS_STATUS	os_status;
    BERR_Code   retCode;

	DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "cMaxPsiSectionFilters %d", cMaxPsiSectionFilters));

    /* Create message sessions */
    for(loop = 0; loop < cMaxPsiSectionFilters; loop++)
    {
        NEXUS_MessageSettings	MessageSettings		= {0};
        tPsiSectionFilter   	*pPsiSectionFilter	= NULL;

        pPsiSectionFilter = &(sectionFilterList.psiSectionFilterList[loop]);

        pPsiSectionFilter->FilterUsed			= false;
        pPsiSectionFilter->AcqParams.pid 		= 0xFFFF;

        NEXUS_Message_GetDefaultSettings(&MessageSettings);

        MessageSettings.dataReady.callback		= PsiMsgReadyCallback;
        MessageSettings.dataReady.context 		= pPsiSectionFilter;
        MessageSettings.dataReady.param 		= loop;

        MessageSettings.psiLengthError.callback = PsiMsgErrorCallback;
        MessageSettings.psiLengthError.context	= pPsiSectionFilter;
        MessageSettings.psiLengthError.param 	= eMsgErrorType_PsiLength;

        MessageSettings.crcError.callback		= PsiMsgErrorCallback;
        MessageSettings.crcError.context 		= pPsiSectionFilter;
        MessageSettings.crcError.param 			= eMsgErrorType_Crc;

        MessageSettings.overflow.callback		= PsiMsgErrorCallback;
        MessageSettings.overflow.context 		= pPsiSectionFilter;
        MessageSettings.overflow.param 			= eMsgErrorType_Overflow;

        MessageSettings.bufferSize				 = cPsiBufferSize;
        MessageSettings.maxContiguousMessageSize = cMaxMsgSize;

        pPsiSectionFilter->hMessage = NEXUS_Message_Open(&MessageSettings);

		DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pPsiSectionFilter 0x%X, hMessage 0x%X", pPsiSectionFilter, pPsiSectionFilter->hMessage));
    }
    gSectionContext.gAcqTag = 1;

    /* Allocate all the PES section memory */
    for(loop = 0; loop < cMaxPesFilters; loop++)
    {
        PesFilter[loop].FilterUsed			= false;
        PesFilter[loop].FilterAllocated 	= false;
    }

    if(BERR_SUCCESS != (retCode = BKNI_CreateMutex(&gSectionContext.hFilterMutex)))
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unable to create hFilterMutex"));
        return NOT_OK;;
    }

    if(BERR_SUCCESS != (retCode = BKNI_CreateMutex(&gSectionContext.hPesFilterMutex)))
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unable to create hPesFilterMutex"));
        return NOT_OK;;
    }

    /* Create a message processing task so we're not trying to send data to the middleware at high priority */
	{
	    unsigned int msgTaskPriority = 0;

		SECFLTRQ_EV_QUEUE = OSQCreate(secfltr_queue, SECFLTRQ_SIZE);

		if(SECFLTRQ_EV_QUEUE == NULL)
		{
			DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "SECFLTRQ_EV_QUEUE is NULL"));
		}

	    if(!BCMTaskMgr_GetTaskPriority(eTaskPriorityBand_LowNormal, &msgTaskPriority))
	    {
	        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unable to allocate task on priority band %d", eTaskPriorityBand_Normal));
	        BDBG_ASSERT(0);
	    }
		DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "msgTaskPriority %d", msgTaskPriority));

        msgTaskPriority = 134;
		if(OK != OSAddTask(Section_Filter_Task, msgTaskPriority, TaskSectionFilterStack, 32 * 1024))
		{
			DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "error in creating Section_Filter_Task"));
		}
	}
    return OK;
}

#define READ_16(BUF) 				(uint32_t)(((BUF)[0] << 8) | (BUF)[1])
#define PES_CHECK_START_CODE(BUF)	(((BUF)[0] == 0x00) && ((BUF)[1] == 0x00) && ((BUF)[2] == 0x01) && ((BUF)[3] == 0xBD))
#define PES_GET_SECTION_LENGTH(BUF)	(uint32_t)((READ_16( &(BUF)[4] )) & 0xFFFF)
#define MESSAGE_PAD(msg_len) 		(((msg_len) % 4) ? ((msg_len) + 4 - ((msg_len) % 4)) : (msg_len))

extern OS_EVENT *driver_sync_sem;

static void Section_Filter_Task(void *param)
{
    NEXUS_Error         ErrorCode;
    uint8_t             *pBuffer			= NULL;
    size_t              MsgSize				= 0;
	OSMsg				*msg				= NULL;
	UBYTE 				err					= 0;
	void 				*payload			= NULL;
	ULONG				msg_event			= 0;
    tPsiSectionFilter	*pPsiSectionFilter	= NULL;
    tPesFilter          *pPesFilter			= NULL;

    while(1)
    {
    	DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "about to wait for an event"));

		if(NULL == (msg = OSQPend(SECFLTRQ_EV_QUEUE, 0, &err)))
		{
			DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Q empty"));
			continue;
		}
		msg_event	= msg->msg_ev;
		payload 	= msg->msg_pl;

		if(msg_event == PSI_CALLBACK_ARRIVED_EVENT)
        {
        	DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "In PSI_CALLBACK_ARRIVED_EVENT 0x%X", payload));

            /* Don't allow filter changes while we're processing the message */
            BKNI_AcquireMutex(gSectionContext.hFilterMutex);

			pPsiSectionFilter = (tPsiSectionFilter *)(*((ULONG *)payload));

            if(pPsiSectionFilter->FilterUsed == false)
            {
                DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "PSI Filter already closed."));
                goto errPsiComplete;
            }

            if(NEXUS_SUCCESS != (ErrorCode = NEXUS_Message_GetBuffer(pPsiSectionFilter->hMessage,
            															(const void **)&pBuffer,
            															&MsgSize)))
            {
                DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unable to get message buffer"));
                goto errPsiComplete;
            }

            if(MsgSize == 0)
            {
                DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Section is empty for the Tag %d", pPsiSectionFilter->AcqTag));
                goto errPsiComplete;
            }

			//DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Tag 0x%X, Pid 0x%X, MsgSize %d", pPsiSectionFilter->AcqTag, pPsiSectionFilter->AcqParams.pid, MsgSize));

            ProcessPsiSectionBuffer((UBYTE *)pBuffer, MsgSize, pPsiSectionFilter);

			if(ErrorCode = NEXUS_Message_ReadComplete(pPsiSectionFilter->hMessage, MsgSize))
			{
            	DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_Message_ReadComplete error %d", ErrorCode));
            }
errPsiComplete:
            BKNI_ReleaseMutex(gSectionContext.hFilterMutex);
        }

		/* Handle PES data buffers */
		if(msg_event == PES_CALLBACK_ARRIVED_EVENT)
		{
			uint8_t		retry				= 0,
						moreAvailableRetry	= 0;
			uint16_t 	PesLength			= 0,
						PesCopiedSize 		= 0;

			DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "In PES_CALLBACK_ARRIVED_EVENT"));

			/* Don't allow filter changes while we're processing the message */
			BKNI_AcquireMutex(gSectionContext.hPesFilterMutex);

			pPesFilter = (tPesFilter*)(*((ULONG *)payload));

			if (pPesFilter->FilterUsed == false)
			{
				DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PES Filter already closed."));
				goto errPesComplete;
			}

			while((retry < PES_SECTION_RETRY) && (moreAvailableRetry < PES_SECTION_MORE_AVAILABLE_RETRY))
			{
				if(pPesFilter->FilterUsed == false)
				{
					DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PES Filter already closed."));
					goto errPesComplete;
				}
				retry++;

				if(NEXUS_SUCCESS != (ErrorCode = NEXUS_Message_GetBuffer(pPesFilter->hMessage,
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
					BKNI_Memcpy(PesBuffer + PesCopiedSize, pBuffer, MsgSize);

					if(ErrorCode = NEXUS_Message_ReadComplete(pPesFilter->hMessage, MsgSize))
					{
		            	DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_Message_ReadComplete error %d", ErrorCode));
		            }
					PesCopiedSize += MsgSize;
					continue;
				}

				if(PesCopiedSize < PES_PCKT_HDR_LENGTH)
				{
					/*Copy 6 bytes to check Start code and to extract PES length*/
					BKNI_Memcpy(PesBuffer + PesCopiedSize, pBuffer, PES_PCKT_HDR_LENGTH - PesCopiedSize);
				}

				if(!PES_CHECK_START_CODE(PesBuffer))
				{
					DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Cannot Find a Start Code."));
					if(ErrorCode = NEXUS_Message_ReadComplete(pPesFilter->hMessage, MsgSize))
					{
		            	DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_Message_ReadComplete error %d", ErrorCode));
		            }
					goto errPesComplete;
				}

				PesLength = PES_GET_SECTION_LENGTH(PesBuffer) + PES_PCKT_HDR_LENGTH;

				if(MsgSize >= (PesLength - PesCopiedSize))
				{
					/* Pes is completed*/
					BKNI_Memcpy(PesBuffer + PesCopiedSize, pBuffer, (PesLength - PesCopiedSize));

					if(ErrorCode = NEXUS_Message_ReadComplete(pPesFilter->hMessage, MESSAGE_PAD(PesLength - PesCopiedSize)))
					{
		            	DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_Message_ReadComplete error %d", ErrorCode));
		            }

					DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "PesLength %d, PesCopiedSize %d, MsgSize %d", PesLength, PesCopiedSize, MsgSize));

					/*Do Process Pes Sending to NDS core*/
					 ProcessPesBuffer((UBYTE *)PesBuffer, PesLength, pPesFilter);

					/*More Available*/
					if(PES_CHECK_START_CODE(pBuffer + MESSAGE_PAD(PesLength - PesCopiedSize)))
					{
						PesCopiedSize	= 0;
						retry			= 0;
						moreAvailableRetry++;
						continue;
					}
					break;
				}
				else
				{
					/*PES is unbounded*/
					BKNI_Memcpy(PesBuffer + PesCopiedSize, pBuffer, MsgSize);

					if(ErrorCode = NEXUS_Message_ReadComplete(pPesFilter->hMessage, MsgSize))
					{
		            	DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_Message_ReadComplete error %d", ErrorCode));
		            }
					DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Unbounded::PesLength = %d, PesCopiedSize = %d, MsgSize = %d",	PesLength, PesCopiedSize,MsgSize));

					PesCopiedSize += MsgSize;
					continue;
				}
			}
	errPesComplete:
	    	BKNI_ReleaseMutex(gSectionContext.hPesFilterMutex);
		}
		OSFreeMsgBuffer(msg);
    }
}

static void SendSectionBuffer(tPsiSectionFilter *pPsiSectionFilter, int iSecLen, UBYTE *pucSecBuf)
{
    HDI_PL_SECTION_ACQUIRED_XT      PlSecAcq;
    HDI_PL_NO_SECTION_BUFFER_XT     PlSecNoBuffer;
    OS_STATUS 						status;
    HDI_STATUS						rc;
    UBYTE   						*pBuffer	= NULL;
    TAG     						BufferId;

    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Tag: %d Send: %d", pPsiSectionFilter->AcqTag, iSecLen));

    if(OK == (rc = COREGetSectionBuffer(iSecLen, &pBuffer, &BufferId)))
    {
        BKNI_Memcpy(pBuffer, pucSecBuf, iSecLen);
        PlSecAcq.section_buffer_id	= BufferId;
        PlSecAcq.xconnection		= pPsiSectionFilter->Xconn;
        PlSecAcq.request_tag		= pPsiSectionFilter->RequestTag;
        PlSecAcq.event_qualifier 	= pPsiSectionFilter->EventQualifier;

        /* advised by NDS Collyer Mick */
        /*DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Posting HDI_EV_SECTION_ACQUIRED_XT event %d with %d bytes to core",
          PlSecAcq.event_qualifier, iSecLen));*/

        if(OS_NO_ERR != (status = OSQPostToCore(HDI_EV_SECTION_ACQUIRED_XT,
        										(void*)&PlSecAcq,
        										sizeof(HDI_PL_SECTION_ACQUIRED_XT))))
        {
            COREFreeSectionBuffer(BufferId);
        }
    }
    else
    {
        if((pPsiSectionFilter->RequestTag != NULL) && pPsiSectionFilter->EventQualifier)
        {
            PlSecNoBuffer.xconnection		= pPsiSectionFilter->Xconn;
            PlSecNoBuffer.request_tag 		= pPsiSectionFilter->RequestTag;
            PlSecNoBuffer.event_qualifier	= pPsiSectionFilter->EventQualifier;

            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Posting HDI_EV_NO_SECTION_BUFFER_XT, status = %d", rc));

            OSQPostToCore(HDI_EV_NO_SECTION_BUFFER_XT, (void*)&PlSecNoBuffer, sizeof (HDI_PL_NO_SECTION_BUFFER_XT));
        }
        else
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "tried to report a closed channel"));
        }
    }
}

static void ProcessPsiSectionBuffer(UBYTE *buf, int bufLen, tPsiSectionFilter *pPsiSectionFilter)
{
    int									i					= 0;
    int 								buffSize 			= bufLen;
    UBYTE 								*sectBuff			= buf,
    									section_number		= 0,
    									version				= 0,
    									current_next_ind	= 0,
    									section_syntax_ind	= 0,
    									carousel_bitmap		= 0,
    									table_id			= 0;
    USHORT 								sectLength			= 0,
    									pad					= 0;
    ACQUISITION_PARAMS  				*pAcqParams			= NULL;
    HDI_PL_SECTION_VERSION_UNCHANGED_XT PlSecVerUnchanged	= {0};

    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "bufLen %d, pid=%d", bufLen, pPsiSectionFilter->AcqParams.pid));

#if 0
    {
        int i;
        printf("Len = %d\n", bufLen);
        for (i = 0; i < bufLen; i++)
        {
            printf("%02x ", buf[i]);
            if (((i + 1) % 32) == 0)
                printf("\n");
        }
        printf("\n\n");
    }
#endif

    /* MPEG section must be at least 7 bytes for us to parse various header fields */
    if(buffSize < 7)
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "section data is too short"));
        return;
    }

    while(buffSize >= 7)
    {
        i++;
        table_id			= *(sectBuff+0);
        section_syntax_ind	= (*(sectBuff+1)) & 0x80;
        sectLength 			= ((*(sectBuff+1) & 0x0F)<<8) | *(sectBuff+2);
        sectLength 			+= 3;  // 12-bit length does not include first 3 bytes, so add them back
        version 			= (*(sectBuff+5) & 0x3e) >> 1;
        current_next_ind 	= (*(sectBuff+5)) & 0x1;
        section_number 		= *(sectBuff+6);
        carousel_bitmap 	= *(sectBuff+5);
#if 0
        {
            int k;
            printf("Tag = %d\n", pPsiSectionFilter->AcqTag);
            for (k = 0; k < 16; k++)
            {
                printf("%02x ", sectBuff[k]);
            }
            printf("\n");
        }
#endif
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
        if((sectLength % 4) == 0)
        {
            pad = 0;
        }
        else
        {
            pad = 4 - (sectLength % 4);
        }

        /* skip all curent_next_indicator = 0 section, if section_syntax_indicator is 1;
	        skip all sections for just disabled channel, there is case core called cancel
	        channel, flag is set but interrupt comes at this point but request_tag, event_qualifier
	        have been reset. There also is chance that channel has been enabled but record has
	        not finished, so the enable is set the last to make sure the return data is valid.
	        Therefor there is chance we will skip a useful section when we enable a channel but
	        have not finished the recording.
        */
        if(!pPsiSectionFilter->FilterUsed)
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Filter disabled, skipped Pid=%d", pPsiSectionFilter->AcqParams.pid));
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

        pAcqParams = &(pPsiSectionFilter->AcqParams);

        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "MPEG section: table_id=0x%X, id=%x, len=%d, len=%d, ver=%d, sectn=%d, lastsec=%d bufsize=%d",
            				table_id, *sectBuff, sectLength, sectLength, version, section_number, *(sectBuff+7), buffSize));

        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "req: mask=%d, 1stsec=%d, lastsec=%d, ver=%d", pAcqParams->acquisition_mask,
				            pAcqParams->first_section_number,
				            pAcqParams->last_section_number,
				            pAcqParams->version_number));

        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pad = %d acquisition_mask = %d", pad, pAcqParams->acquisition_mask));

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
	                PlSecVerUnchanged.xconnection		= pPsiSectionFilter->Xconn;
	                PlSecVerUnchanged.request_tag		= pPsiSectionFilter->RequestTag;
	                PlSecVerUnchanged.event_qualifier 	= pPsiSectionFilter->EventQualifier;

	                if((PlSecVerUnchanged.request_tag != NULL) && PlSecVerUnchanged.event_qualifier)
	                {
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
	                PlSecVerUnchanged.xconnection		= pPsiSectionFilter->Xconn;
	                PlSecVerUnchanged.request_tag 		= pPsiSectionFilter->RequestTag;
	                PlSecVerUnchanged.event_qualifier 	= pPsiSectionFilter->EventQualifier;
	                if((PlSecVerUnchanged.request_tag != NULL) && PlSecVerUnchanged.event_qualifier)
	                {
	                    DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "SECT"));
	                    OSQPostToCore(HDI_EV_SECTION_VERSION_UNCHANGED_XT,
	                                	(void*)&PlSecVerUnchanged,
	                                 	sizeof (HDI_PL_SECTION_VERSION_UNCHANGED_XT));
	                }
	                else
	                {
	                    DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "tried to report a closed channel 2"));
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

        /*
        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "MPEG section: id=%x, len=%d, len=%d, ver=%d, sectn=%d, lastsec=%d bufsize=%d",
            *sectBuff, sectLength, sectLength, version, section_number, *(sectBuff+7), buffSize));
        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "req: mask=%d, 1stsec=%d, lastsec=%d, ver=%d",
                     pAcqParams->acquisition_mask,
                     pAcqParams->first_section_number,
                     pAcqParams->last_section_number,
                     pAcqParams->version_number));
        */

        SendSectionBuffer(pPsiSectionFilter, sectLength, sectBuff);

        sectBuff += (sectLength + pad);
        buffSize -= (sectLength + pad);
    } /* end of while */
}

static HDI_STATUS GetMatchingPsiSectionFilter(TAG AcqTag, tPsiSectionFilter **ppPsiSectionFilter)
{
	int	loop = 0;

	*ppPsiSectionFilter = NULL;

    for(loop = 0; loop < cMaxPsiSectionFilters; loop++)
    {
        if((sectionFilterList.psiSectionFilterList[loop].AcqTag) == AcqTag)
        {
        	*ppPsiSectionFilter = &sectionFilterList.psiSectionFilterList[loop];
        	break;
        }
	}
	return (*ppPsiSectionFilter ? OK : NOT_OK);
}

static void PsiMsgReadyCallback(void *context, int param)
{
	HDI_STATUS	status 		= NOT_OK;
	ULONG		context_ptr	= (ULONG)context;

	if(OK != (status = OSQPostPayload(SECFLTRQ_EV_QUEUE, PSI_CALLBACK_ARRIVED_EVENT, &context_ptr, sizeof(context_ptr))))
	{
		DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "context_ptr &0x%X 0x%X 0x%X, status %d", &context_ptr, context_ptr, context, status));
	}
}

static void ProcessPesBuffer(UBYTE *buf, int bufLen, tPesFilter *pPesFilter)
{
	USHORT					pes_fid;
	DEVICE_NO 				device_no;
	USHORT 					filter_qualifier;
	PACKET_TRANSFER_PARAMS  buffer_p;
	HDI_STATUS 				status;

	if((!pPesFilter->FilterUsed) || (!pPesFilter->FilterAllocated))
	{
		DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "ProcessPesBuffer : Filter already closed."));
		return;
	}

	if(bufLen == 0)
	{
		return;
	}

	pes_fid				= pPesFilter->FilterId;
	device_no 			= pPesFilter->DemuxNum;
	filter_qualifier	= pPesFilter->FilterQualifier;
	BKNI_Memset((void *) &buffer_p, 0, sizeof(buffer_p));

	if(OK != (status = CORERequestPesTransferXt(device_no, pes_fid, filter_qualifier, bufLen, &buffer_p)))
	{
		/*NO_SPACE cause a Testtool failure but it should NDS minicore issue. Does it happen at Bob?*/
		DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "CORERequestPesTransferXt = %d", status));
		return;
	}

	BKNI_Memcpy(buffer_p.write_p, buf, buffer_p.main_transfer_size);
	if(buffer_p.additional_transfer_size)
	{
		BKNI_Memcpy(buffer_p.buffer_start_p, &buf[buffer_p.main_transfer_size],
		buffer_p.additional_transfer_size);
	}

	if(OK != (status = COREPesTransferredXt(device_no, pes_fid, filter_qualifier)))
	{
		DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "COREPesTransferredXt = %d", status));
		return;
	}

	pes_payload.number_bytes_transferred	= bufLen;
	pes_payload.transfer_start_p			= buffer_p.write_p;
	pes_payload.device_no 					= device_no;
	pes_payload.pes_data_filter_id 			= pes_fid;
	pes_payload.filter_qualifier 			= filter_qualifier;
	OSQPostToCore(HDI_EV_PES_PACKET_COMPLETE_XT, (void*)&pes_payload,sizeof (HDI_PL_PES_PACKET_COMPLETE_XT));

	return;
}

static void PesMsgReadyCallback(void *context, int param)
{
	HDI_STATUS	status		= NOT_OK;
	ULONG		context_ptr	= (ULONG)context;

	if(OK != (status = OSQPostPayload(SECFLTRQ_EV_QUEUE, PES_CALLBACK_ARRIVED_EVENT, &context_ptr, sizeof(context_ptr))))
	{
		DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "context_ptr &0x%X 0x%X 0x%X, status %d", &context_ptr, context_ptr, context, status));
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
    int loopIdx=0;

    /* Reset filter */
    BKNI_Memset(pFilter->coefficient, 0x00, NEXUS_MESSAGE_FILTER_SIZE);
    BKNI_Memset(pFilter->mask, 0xff, NEXUS_MESSAGE_FILTER_SIZE);
    BKNI_Memset(pFilter->exclusion, 0xff, NEXUS_MESSAGE_FILTER_SIZE);

    for(loopIdx=0;loopIdx<DEMUX_SECT_FILTER_CONFIG_LENGTH;loopIdx++)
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
    }

}

static void FillPsiFilter(NEXUS_MessageFilter *pFilter, SUB_TABLE_PARAMS *sub_table_filter_params_p)
{
    UBYTE   	*mask_addr,
    			*coef_addr;
    USHORT  	ext1,
    			ext2,
    			ext3;

    /* Initial filter to all pass */
    mask_addr = (UBYTE*)(pFilter->mask);
    coef_addr = (UBYTE*)(pFilter->coefficient);

    ext1 = sub_table_filter_params_p->table_id_extension_1;
    ext2 = sub_table_filter_params_p->table_id_extension_2;
    ext3 = sub_table_filter_params_p->table_id_extension_3;

    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "FillPsiFilter: subtable: id=%x, e1=%x, e2=%x, e3=%x, mask=%x",
                  sub_table_filter_params_p->table_id,
                  sub_table_filter_params_p->table_id_extension_1,
                  sub_table_filter_params_p->table_id_extension_2,
                  sub_table_filter_params_p->table_id_extension_3,
                  sub_table_filter_params_p->sub_table_id_mask));

    switch(sub_table_filter_params_p->sub_table_id_mask)
    {
        case EXTENSIONS_123:
        {
            *(UBYTE*)(coef_addr+9)	= (ext3 >> 8) & 0xff;
            *(UBYTE*)(coef_addr+10) = ext3 & 0xff;
            *(UBYTE*)(mask_addr+9) 	= 0;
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
    HDI_PL_SECTION_CORRUPTED_XT sSectionCorrupted	= {0};
    tPsiSectionFilter           *pPsiSectionFilter	= (tPsiSectionFilter *)context;

    BKNI_AcquireMutex(gSectionContext.hFilterMutex);

    if(!pPsiSectionFilter->FilterUsed)
    {
        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pid %d Filter already closed.", pPsiSectionFilter->AcqParams.pid));
        goto errComplete;
    }

    if(param == eMsgErrorType_Crc)
    {
        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "CRC Error pid %d type = %d.", pPsiSectionFilter->AcqParams.pid, param));

        sSectionCorrupted.xconnection		= pPsiSectionFilter->Xconn;
        sSectionCorrupted.request_tag 		= pPsiSectionFilter->RequestTag;
        sSectionCorrupted.event_qualifier 	= pPsiSectionFilter->EventQualifier;

        OSQPostToCore(HDI_EV_SECTION_CORRUPTED_XT, (void*)&sSectionCorrupted, sizeof(HDI_PL_SECTION_CORRUPTED_XT));
    }
	else
	{
		DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "error"));
	}

errComplete:
    BKNI_ReleaseMutex(gSectionContext.hFilterMutex);
}

tPsiSectionFilter* AcquireFreeSectionFilter(void)
{
	int					loop;
	tPsiSectionFilter	*pPsiSectionFilter = NULL;

	//mutex not required as request & cancel from dbmanager only. and this api is called only in request.
    for(loop = 0; loop < cMaxPsiSectionFilters; loop++)
    {
        if((sectionFilterList.psiSectionFilterList[loop].FilterUsed) == false)
        {
        	pPsiSectionFilter = &(sectionFilterList.psiSectionFilterList[loop]);
        	pPsiSectionFilter->FilterUsed = true;
        	break;
        }
	}
	return pPsiSectionFilter;
}

int ReleaseSectionFilter(tPsiSectionFilter *pPsiSectionFilter)
{
	int loop;

	BKNI_AcquireMutex(gSectionContext.hFilterMutex);

    for(loop = 0; loop < cMaxPsiSectionFilters; loop++)
    {
        if(pPsiSectionFilter == &(sectionFilterList.psiSectionFilterList[loop]))
        {
        	pPsiSectionFilter->FilterUsed = false;
        	break;
        }
	}
	BKNI_ReleaseMutex(gSectionContext.hFilterMutex);
	return OK;
}

HDI_STATUS HDISHIM_RequestSectionAcquisitionXt (
                                            DEVICE_NO device_no,
                                            XCONNECTION xconnection,
                                            SECTION_FILTER_PARAMS *filter_params_p,
                                            USHORT  event_qualifier,
                                            TAG request_tag,
                                            TAG  *acquisition_tag_p)
{
    NEXUS_PidChannelHandle      PidChannel;
    NEXUS_PidChannelSettings    PidChannelSettings;
    NEXUS_MessageStartSettings  MsgStartSettings;
    NEXUS_Error                 ErrorCode           = NEXUS_SUCCESS;
    HDI_STATUS                  RetCode;
    tPsiSectionFilter           *pPsiSectionFilter;
    XCONNECTION                 Xconn;
    uint32_t                    ParserBand;
    ULONG                       NumDemuxDevices;

    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "device_no %d", device_no));

    NumDemuxDevices = DemuxGetNumDevices();

    if((request_tag == NULL) ||
        (filter_params_p == NULL) ||
        (acquisition_tag_p == NULL) ||
        (device_no >= NumDemuxDevices))
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
        return PARAMETER_ERROR;
    }

    DBG_WRN_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "device_no %d, Pid %d, Event %d", device_no, filter_params_p->pid, event_qualifier));

    if(DemuxGetXconn(device_no, &Xconn) != OK)
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid device no"));
        return NO_XCONNECTION;
    }

    if(NULL == (pPsiSectionFilter = AcquireFreeSectionFilter()))
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unable to allocate filter"));
        return NO_SECTION_FILTER;
    }

    ParserBand = DemuxGetCompBand(Xconn);

    NEXUS_PidChannel_GetDefaultSettings(&PidChannelSettings);

    PidChannelSettings.requireMessageBuffer = true;
    PidChannel = NEXUS_PidChannel_Open(ParserBand, filter_params_p->pid, &PidChannelSettings);

    if(PidChannel == NULL)
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "No free PID channels"));
        ErrorCode = NEXUS_UNKNOWN;
        goto errComplete;
    }
    pPsiSectionFilter->hPidChannel = PidChannel;
    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pPsiSectionFilter = %p", pPsiSectionFilter));

    /* Copy off all the acq params */
    pPsiSectionFilter->AcqParams.acquisition_mask  = ACQUIRE_SUB_TABLE;
    pPsiSectionFilter->AcqParams.version_number    = (filter_params_p->value[3] & 0x3E) >> 1;
    pPsiSectionFilter->AcqParams.pid               = filter_params_p->pid;

    pPsiSectionFilter->RequestTag       = request_tag;
    pPsiSectionFilter->Xconn            = Xconn;
    pPsiSectionFilter->EventQualifier   = event_qualifier;

    NEXUS_Message_GetDefaultStartSettings(pPsiSectionFilter->hMessage, &MsgStartSettings);
    MsgStartSettings.pidChannel = PidChannel;
    MsgStartSettings.format     = NEXUS_MessageFormat_ePsi;
    if (filter_params_p->control_word & DEMUX_SECT_FILTER_CW_ONE_SHOT) {
        // Single Shot mode
        MsgStartSettings.bufferMode = NEXUS_MessageBufferMode_eOneMessage;
    } else {
        // Normal mode
        MsgStartSettings.bufferMode = NEXUS_MessageBufferMode_eContinuous;
    }
    MsgStartSettings.bank       = GetPsiFilterBank(ParserBand);

    /* Set filter */
    FillPsiOpenSctnFilter(&MsgStartSettings.filter, filter_params_p);

    MsgStartSettings.filterGroup    = false;
    if (filter_params_p->control_word & DEMUX_SECT_FILTER_CW_IS_CRC_REQUIRED) {
        MsgStartSettings.psiCrcDisabled = false;
    } else {
        MsgStartSettings.psiCrcDisabled = true;
    }
    MsgStartSettings.psfCrcDisabled = true;
    MsgStartSettings.buffer         = NULL;
    MsgStartSettings.bufferSize     = cPsiBufferSize;

    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Starting Nexus message colletion"));

    ErrorCode = NEXUS_Message_Start(pPsiSectionFilter->hMessage, &MsgStartSettings);

    if(ErrorCode != NEXUS_SUCCESS)
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error starting message filter."));
    }

    /* Assign acquisition tag and increment it */
    *acquisition_tag_p          = (TAG) gSectionContext.gAcqTag;
    pPsiSectionFilter->AcqTag   = (TAG) gSectionContext.gAcqTag;
    gSectionContext.gAcqTag++;

    DBG_WRN_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "ErrorCode %d, pid 0x%X, hMessage 0x%X, Tag 0x%X, pPsiSectionFilter 0x%X, FilterUsed %d",
                    ErrorCode, filter_params_p->pid, pPsiSectionFilter->hMessage, gSectionContext.gAcqTag, pPsiSectionFilter, pPsiSectionFilter->FilterUsed));

errComplete:
    if(ErrorCode == NEXUS_SUCCESS)
    {
        RetCode = OK;
    }
    else
    {
        RetCode = NOT_OK;
        ReleaseSectionFilter(pPsiSectionFilter);
        if(PidChannel)
        {
            NEXUS_PidChannel_Close(PidChannel);
        }
    }
    DBG_WRN_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Return %s %d, TAG %d", ((RetCode == OK) ? "Success" : "Failure"), RetCode, *acquisition_tag_p));

    return RetCode;
}


HDI_STATUS HDISHIM_RequestSectionAcquisitionXtEx(DEVICE_NO				device_no,
                                            XCONNECTION        xconnection,
                                            SUB_TABLE_PARAMS   	*sub_table_filter_params_p,
                                            ACQUISITION_PARAMS 	*acquisition_filter_params_p,
                                            USHORT             	event_qualifier,
                                            TAG                	request_tag,
                                            TAG                	*acquisition_tag_p)
{
    NEXUS_PidChannelHandle      PidChannel;
    NEXUS_PidChannelSettings    PidChannelSettings;
    NEXUS_MessageStartSettings  MsgStartSettings;
    NEXUS_Error					ErrorCode			= NEXUS_SUCCESS;
    HDI_STATUS  				RetCode;
    tPsiSectionFilter   		*pPsiSectionFilter;
    XCONNECTION 				Xconn;
    uint32_t    				ParserBand;
    ULONG       				NumDemuxDevices;

    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "device_no %d", device_no));
    xconnection = xconnection;

    NumDemuxDevices = DemuxGetNumDevices();

    if((request_tag == NULL) ||
        (sub_table_filter_params_p == NULL) ||
        (acquisition_filter_params_p == NULL) ||
        (acquisition_tag_p == NULL) ||
        (acquisition_filter_params_p->acquisition_mask > ACQUIRE_SUB_TABLE_VERSION_NEGATIVE) ||
		(device_no >= NumDemuxDevices))
    {
		DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
        return PARAMETER_ERROR;
    }

    switch(sub_table_filter_params_p->sub_table_id_mask)
    {
        case EXTENSIONS_123:
        case EXTENSIONS_12:
        case EXTENSIONS_1:
        case EXTENSIONS_NONE:   /* table id only */
        {
        }
        break;

        default:
        {
            DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR : Invalid table id %d", sub_table_filter_params_p->sub_table_id_mask));
            return PARAMETER_ERROR;
        }
    }

    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "device_no %d, Pid %d, Event %d", device_no, acquisition_filter_params_p->pid, event_qualifier));

    if(DemuxGetXconn(device_no, &Xconn) != OK)
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid device no"));
        return NO_XCONNECTION;
    }

	if(NULL == (pPsiSectionFilter = AcquireFreeSectionFilter()))
	{
		DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unable to allocate filter"));
		return NO_SECTION_FILTER;
	}

    ParserBand = DemuxGetCompBand(Xconn);

    NEXUS_PidChannel_GetDefaultSettings(&PidChannelSettings);

    PidChannelSettings.requireMessageBuffer = true;
    PidChannel = NEXUS_PidChannel_Open(ParserBand, acquisition_filter_params_p->pid, &PidChannelSettings);

    if(PidChannel == NULL)
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "No free PID channels"));
        ErrorCode = NEXUS_UNKNOWN;
        goto errComplete;
    }
    pPsiSectionFilter->hPidChannel = PidChannel;
    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pPsiSectionFilter = %p", pPsiSectionFilter));

    /* Copy off all the acq params */
    BKNI_Memcpy((void *) &pPsiSectionFilter->AcqParams, acquisition_filter_params_p, sizeof(ACQUISITION_PARAMS));
    BKNI_Memcpy((void *) &pPsiSectionFilter->SubTableParams, sub_table_filter_params_p, sizeof(SUB_TABLE_PARAMS));

    pPsiSectionFilter->RequestTag		= request_tag;
    pPsiSectionFilter->Xconn			= Xconn;
    pPsiSectionFilter->EventQualifier	= event_qualifier;

    //DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "PidChannel = 0x%X, ParserBand 0x%X, pid 0x%X, hMessage 0x%X", PidChannel, ParserBand, acquisition_filter_params_p->pid, pPsiSectionFilter->hMessage));

    NEXUS_Message_GetDefaultStartSettings(pPsiSectionFilter->hMessage, &MsgStartSettings);
    MsgStartSettings.pidChannel	= PidChannel;
    MsgStartSettings.format		= NEXUS_MessageFormat_ePsi;
    MsgStartSettings.bufferMode = NEXUS_MessageBufferMode_eContinuous;
    MsgStartSettings.bank		= GetPsiFilterBank(ParserBand);

    /* Set filter */
    BKNI_Memset(&(MsgStartSettings.filter.mask), 0xff, NEXUS_MESSAGE_FILTER_SIZE);
    BKNI_Memset(&(MsgStartSettings.filter.coefficient), 0x00, NEXUS_MESSAGE_FILTER_SIZE);
    BKNI_Memset(&(MsgStartSettings.filter.exclusion), 0xff, NEXUS_MESSAGE_FILTER_SIZE);
    FillPsiFilter(&MsgStartSettings.filter, sub_table_filter_params_p);
    /*If acquisition_mask == ACQUIRE_SUB_TABLE_VERSION_NEGATIVE, only different version number
    have to pass through the filter*/

    if(acquisition_filter_params_p->acquisition_mask == ACQUIRE_SUB_TABLE_VERSION_NEGATIVE)
    {
    	MsgStartSettings.filter.coefficient[4]	= ((acquisition_filter_params_p->version_number<<1) & 0x3E);
		MsgStartSettings.filter.exclusion[4]	= 0xC1;
    }

    //DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "section req: acq_mask=%d, 1stsec=%d, lastsec=%d, version=%d", acquisition_filter_params_p->acquisition_mask, acquisition_filter_params_p->first_section_number, acquisition_filter_params_p->last_section_number, acquisition_filter_params_p->version_number));

    MsgStartSettings.filterGroup	= false;
    MsgStartSettings.psiCrcDisabled = false;
    MsgStartSettings.psfCrcDisabled = true;
    MsgStartSettings.buffer 		= NULL;
    MsgStartSettings.bufferSize 	= cPsiBufferSize;

    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Starting Nexus message colletion"));

    ErrorCode = NEXUS_Message_Start(pPsiSectionFilter->hMessage, &MsgStartSettings);

    if(ErrorCode != NEXUS_SUCCESS)
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error starting message filter."));
    }

    /* Assign acquisition tag and increment it */
    *acquisition_tag_p			= (TAG) gSectionContext.gAcqTag;
    pPsiSectionFilter->AcqTag	= (TAG) gSectionContext.gAcqTag;
    gSectionContext.gAcqTag++;

	DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "ErrorCode %d, pid 0x%X, table_id 0x%X, hMessage 0x%X, Tag 0x%X, pPsiSectionFilter 0x%X, FilterUsed %d",
					ErrorCode, acquisition_filter_params_p->pid, sub_table_filter_params_p->table_id, pPsiSectionFilter->hMessage, gSectionContext.gAcqTag, pPsiSectionFilter, pPsiSectionFilter->FilterUsed));

errComplete:
    if(ErrorCode == NEXUS_SUCCESS)
    {
        RetCode = OK;
    }
    else
    {
        RetCode = NOT_OK;
        ReleaseSectionFilter(pPsiSectionFilter);
        if(PidChannel)
        {
            NEXUS_PidChannel_Close(PidChannel);
        }
    }
    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Return %s %d, TAG %d", ((RetCode == OK) ? "Success" : "Failure"), RetCode, *acquisition_tag_p));

    return RetCode;
}

HDI_STATUS HDICancelSectionAcquisitionXt(DEVICE_NO device_no, TAG acquisition_tag)
{
    tPsiSectionFilter   *pPsiSectionFilter	= NULL;
    HDI_STATUS          RetCode				= OK;
    static TAG          PrevTag 			= NULL;
    ULONG               NumDemuxDevices		= 0;

    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "device_no %d, AcqTag %p", device_no, acquisition_tag));

    if(acquisition_tag == NULL)
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "acquisition tag is NULL"));
        return PARAMETER_ERROR;
    }

    if(PrevTag == acquisition_tag)
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "acquisition tag is same"));
        return NO_ACQUISITION;
    }

    if(device_no >= (NumDemuxDevices = DemuxGetNumDevices()))
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid demux #%d", device_no));
        return PARAMETER_ERROR;
    }

    if(GetMatchingPsiSectionFilter(acquisition_tag, &pPsiSectionFilter) != OK)
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "No matching filter for tag %p found", acquisition_tag));
    	BKNI_ReleaseMutex(gSectionContext.hFilterMutex);
        RetCode = NO_ACQUISITION;
        goto errComplete;
    }
	BKNI_AcquireMutex(gSectionContext.hFilterMutex);
    pPsiSectionFilter->FilterUsed = false;
    NEXUS_Message_Stop(pPsiSectionFilter->hMessage);
    NEXUS_PidChannel_Close(pPsiSectionFilter->hPidChannel);
	BKNI_ReleaseMutex(gSectionContext.hFilterMutex);

	DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "RetCode 0x%X", RetCode));

errComplete:

    return RetCode;
}

HDI_STATUS DeallocateTeletextFilterXt(DEVICE_NO device_no)
{
    DeallocatePesFilterXt(device_no, cTeletextFilterId, true);
}

HDI_STATUS AllocateTeltextFilter(DEVICE_NO device_no)
{
    AllocatePesFilterXt(device_no, cTeletextFilterId, true);
}

HDI_STATUS ConfigureTeltextFilter(DEVICE_NO				device_no,
										USHORT 				pid,
										DEMUX_Callback		callback,
										void				*context,
										int					param)
{
    return ConfigurePesFilterXt(device_no, cTeletextFilterId, 0xd0d0, pid, callback, context, param, true);

}

HDI_STATUS	ConfigurePesFilterXt(DEVICE_NO		device_no,
									UBYTE 			pes_data_filter_id,
			                        USHORT 			filter_qualifier,
			                        USHORT			pid,
			                        void 			*callback,
			                        void			*context,
			                        int				param,
			                        BOOLEAN 		IsTeletextFilter)
{
    NEXUS_PidChannelHandle      PidChannel;
    NEXUS_PidChannelSettings    PidChannelSettings;
    NEXUS_MessageStartSettings  MsgStartSettings;
    NEXUS_MessageSettings MessageSettings;
    NEXUS_Error ErrorCode;
    HDI_STATUS  RetCode = OK;
    tPesFilter  *pPesFilter;
    XCONNECTION Xconn;
    uint32_t    ParserBand;
    ULONG       NumDemuxDevices;
    UBYTE       NumDataFilters;
    UBYTE       NumSectFilters;

    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "fid=%d, pid=%d", pes_data_filter_id, pid));

    if(device_no >= (NumDemuxDevices = DemuxGetNumDevices()))
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid demux #%d", device_no));
        return PARAMETER_ERROR;
    }

    if(DemuxGetXconn(device_no, &Xconn) != OK)
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid device no"));
        return NO_XCONNECTION;
    }

    DemuxGetMaxFilters(device_no, &NumDataFilters, &NumSectFilters);

    if((!IsTeletextFilter) && (pes_data_filter_id >= NumDataFilters))
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pes_data_filter_id %d >= maximum number of data filters(%d)",
                  			pes_data_filter_id, NumDataFilters));
        return PARAMETER_ERROR;
    }

    /* Qualify the PID value */
    if((pid < 0x20) || (pid > 0x1FFE))
    {
        return PARAMETER_ERROR;
    }

    BKNI_AcquireMutex(gSectionContext.hPesFilterMutex);

    pPesFilter = &PesFilter[pes_data_filter_id];

    if(pPesFilter->FilterAllocated == false)
    {
        /* HDISectnAllocatePesFilterXt() must to be called first */
        RetCode = FILTER_NOT_ALLOCATED;
        goto errComplete;
    }

    /* If the filter has been allocated and configured but the PID changed,
       we need to free the existing filter and re-allocate.
    */
    if(pPesFilter->FilterUsed)
    {
        /*To clear previous filtering*/
	 	NEXUS_Message_Stop(pPesFilter->hMessage);
        NEXUS_Message_Close(pPesFilter->hMessage);
        NEXUS_PidChannel_Close(pPesFilter->hPidChannel);

        pPesFilter->FilterUsed = FALSE;
    }
    ParserBand = DemuxGetCompBand(Xconn);

    /* Means we are managing a teletext PES filter. In that case we use the passed in PID channel handle
 	   and not create a new one
 	*/
    NEXUS_PidChannel_GetDefaultSettings(&PidChannelSettings);
    PidChannelSettings.requireMessageBuffer = true;

    if(NULL == (PidChannel = NEXUS_PidChannel_Open(ParserBand, pid, &PidChannelSettings)))
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unable to allocat a PID channel for filter"));
        RetCode = NOT_OK;
        goto errComplete;
    }

    pPesFilter->hPidChannel = PidChannel;

    NEXUS_Message_GetDefaultSettings(&MessageSettings);
    if(callback == NULL)
    {
        MessageSettings.dataReady.callback	= PesMsgReadyCallback;
        MessageSettings.dataReady.context	= pPesFilter;
    }
    else
    {
        MessageSettings.dataReady.callback 	= callback;
        MessageSettings.dataReady.context	= pPesFilter;
    }
    MessageSettings.bufferSize = cPesBufferSize;
    MessageSettings.maxContiguousMessageSize = cMaxMsgSize;
    pPesFilter->hMessage = NEXUS_Message_Open(&MessageSettings);

    DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "hMessage 0x%X, hPidChannel 0x%X, pid 0x%X", pPesFilter->hMessage, pPesFilter->hPidChannel, pid));

    /* Copy off all the acq params */
    pPesFilter->Xconn			= Xconn;
    pPesFilter->FilterQualifier = filter_qualifier;
    pPesFilter->Pid				= pid;
    pPesFilter->FilterId		= pes_data_filter_id;

    NEXUS_Message_GetDefaultStartSettings(pPesFilter->hMessage, &MsgStartSettings);
    MsgStartSettings.pidChannel	= PidChannel;
    MsgStartSettings.format		= NEXUS_MessageFormat_ePes;
    MsgStartSettings.bufferMode = NEXUS_MessageBufferMode_eContinuous;
    MsgStartSettings.bank		= GetPesFilterBank(ParserBand);

    /* Set filter so get everything */
    BKNI_Memset(&(MsgStartSettings.filter.mask), 0xff, NEXUS_MESSAGE_FILTER_SIZE);
    BKNI_Memset(&(MsgStartSettings.filter.coefficient), 0x00, NEXUS_MESSAGE_FILTER_SIZE);
    BKNI_Memset(&(MsgStartSettings.filter.exclusion), 0xff, NEXUS_MESSAGE_FILTER_SIZE);

    MsgStartSettings.filterGroup	= false;
    MsgStartSettings.psiCrcDisabled	= false;
    MsgStartSettings.psfCrcDisabled = true;
    MsgStartSettings.buffer			= NULL;
    MsgStartSettings.bufferSize		= cPesBufferSize;

    pPesFilter->FilterUsed = true;

    if( NEXUS_SUCCESS != (ErrorCode = NEXUS_Message_Start(pPesFilter->hMessage, &MsgStartSettings)))
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error starting message filter."));
    }

errComplete:
    BKNI_ReleaseMutex(gSectionContext.hPesFilterMutex);

    return RetCode;
}

HDI_STATUS DeallocatePesFilterXt(DEVICE_NO device_no, UBYTE pes_data_filter_id, BOOLEAN IsTeletextFilter)
{
    tPesFilter  *pPesFilter;
    HDI_STATUS  RetCode;
    ULONG       NumDemuxDevices;
    UBYTE       NumDataFilters,
    			NumSectFilters;
    XCONNECTION	Xconn;

	DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Entry"));

	if(device_no >= (NumDemuxDevices = DemuxGetNumDevices()))
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid demux #%d", device_no));
        return PARAMETER_ERROR;
    }

    if(DemuxGetXconn(device_no, &Xconn) != OK)
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid device no"));
        return NO_XCONNECTION;
    }

    DemuxGetMaxFilters(device_no, &NumDataFilters, &NumSectFilters);
	DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "NumDataFilters %d, NumSectFilters %d", NumDataFilters, NumSectFilters));

    if((!IsTeletextFilter) && (pes_data_filter_id >= NumDataFilters))
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pes_data_filter_id %d >= maximum number of data filters%d",
                  				pes_data_filter_id, NumDataFilters));
        return PARAMETER_ERROR;
    }

    BKNI_AcquireMutex(gSectionContext.hPesFilterMutex);

    pPesFilter = &(PesFilter[pes_data_filter_id]);

    if(!pPesFilter->FilterAllocated)
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Filter %d not alocated", pes_data_filter_id));
        RetCode = FILTER_NOT_ALLOCATED;
    }
    else
    {
        RetCode = OK;
        pPesFilter->FilterAllocated = false;
        DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pPesFilter->FilterUsed %d", pPesFilter->FilterUsed));

        if(pPesFilter->FilterUsed)
        {
            NEXUS_Message_Stop(pPesFilter->hMessage);
            NEXUS_Message_Close(pPesFilter->hMessage);
            NEXUS_PidChannel_Close(pPesFilter->hPidChannel);

            pPesFilter->FilterUsed = false;
        }
    }
    BKNI_ReleaseMutex(gSectionContext.hPesFilterMutex);

    return RetCode;
}

HDI_STATUS SectnGetActiveFilters(DEVICE_NO demux_no, ULONG * pSectnFilters, ULONG * pDataFilters)
{
    *pSectnFilters = 0;
    *pDataFilters  = 0;
    return OK;
}

HDI_STATUS DisablePesFilterXt(DEVICE_NO device_no, UBYTE pes_data_filter_id, BOOLEAN IsTeletextFilter)
{
    tPesFilter	*pPesFilter;
    HDI_STATUS  RetCode;
    ULONG       NumDemuxDevices;
    UBYTE       NumDataFilters;
    UBYTE       NumSectFilters;
    XCONNECTION	Xconn;

	DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Entry device_no %d", device_no));

	if(device_no >= (NumDemuxDevices = DemuxGetNumDevices()))
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid demux #%d", device_no));
        return PARAMETER_ERROR;
    }

    if(DemuxGetXconn(device_no, &Xconn) != OK)
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid device no"));
        return NO_XCONNECTION;
    }

    DemuxGetMaxFilters(device_no, &NumDataFilters, &NumSectFilters);

    if ((!IsTeletextFilter) && (pes_data_filter_id >= NumDataFilters))
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pes_data_filter_id %d >= maximum number of data filters(%d)",
                  pes_data_filter_id, NumDataFilters));
        return PARAMETER_ERROR;
    }
    BKNI_AcquireMutex(gSectionContext.hPesFilterMutex);

    pPesFilter = &(PesFilter[pes_data_filter_id]);

    if(!pPesFilter->FilterAllocated)
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Filter %d not alocated", pes_data_filter_id));
        RetCode = FILTER_NOT_ALLOCATED;
    }
    else
    {
        RetCode = OK;
        if (pPesFilter->FilterUsed)
        {
            NEXUS_Message_Stop(pPesFilter->hMessage);
            NEXUS_Message_Close(pPesFilter->hMessage);
            NEXUS_PidChannel_Close(pPesFilter->hPidChannel);

            pPesFilter->FilterUsed = false;
        }
    }
    BKNI_ReleaseMutex(gSectionContext.hPesFilterMutex);

	DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Exit RetCode %d", RetCode));

    return RetCode;
}

HDI_STATUS AllocatePesFilterXt(DEVICE_NO device_no, UBYTE pes_data_filter_id, BOOLEAN IsTeletextFilter)
{
    tPesFilter  *pPesFilter;
    HDI_STATUS          RetCode;
    ULONG           NumDemuxDevices;
    UBYTE           NumDataFilters;
    UBYTE           NumSectFilters;
    XCONNECTION     Xconn;

	DBG_MSG_SECTION((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "demux %ld, pes_fid %d", device_no, pes_data_filter_id));

	if(device_no >= (NumDemuxDevices = DemuxGetNumDevices()))
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid demux #%d", device_no));
        return PARAMETER_ERROR;
    }

    if (DemuxGetXconn(device_no, &Xconn) != OK)
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid device no %d", device_no));
        return NO_XCONNECTION;
    }

    DemuxGetMaxFilters(device_no, &NumDataFilters, &NumSectFilters);

    if ((!IsTeletextFilter) && (pes_data_filter_id >= NumDataFilters))
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pes_data_filter_id %d >= maximum number of data filters(%d)",
                  pes_data_filter_id, NumDataFilters));
        return PARAMETER_ERROR;
    }

    BKNI_AcquireMutex(gSectionContext.hPesFilterMutex);

    pPesFilter = &(PesFilter[pes_data_filter_id]);

    if ((!IsTeletextFilter) && (pPesFilter->FilterAllocated == true))
    {
        DBG_ERR_SECTION((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "FILTER_IN_USE"));
        RetCode = FILTER_IN_USE;
    }
    else
    {
        pPesFilter->FilterAllocated = TRUE;
        pPesFilter->DemuxNum = device_no;

        /* We can't allocate the h/w filter until ConfigurePesFilterXt() is called.
        We need to know the PID before we can allocate a PID channel.
        */
        RetCode = OK;
    }
    BKNI_ReleaseMutex(gSectionContext.hPesFilterMutex);

    return RetCode;
}

