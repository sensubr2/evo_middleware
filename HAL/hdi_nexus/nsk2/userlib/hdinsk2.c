/***************************************************************************
*     Copyright (c) 2002-2012, Broadcom Corporation
*     All Rights Reserved
*     Confidential Property of Broadcom Corporation
*
*  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
*  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
*  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
*
* $brcm_Workfile: hdinsk2.c $
* $brcm_Revision: $
* $brcm_Date: $
*
* Module Description: HDI 4.0 NSK2 Init code
*
* Revision History:
*
* $brcm_Log:  $
*  
***************************************************************************/

#include "nexus_platform.h"

#include "bstd.h"
#include "berr.h"
#include "bdbg.h"
#include "bkni.h"
#include <stdio.h>
#include <string.h>

#include <ucos.h>       /* uC/OS interface */
#include <ucosdrv.h>    /* uC/OS interface */
#include "ucospriv.h"   /* OSTaskCreate */

#include "bcmtaskpriority.h"
#include "type.h"
#include "xtvtypes.h"

#include "hditype.h"
#include "nsk2hdi.h" 
#include "nsk2hdi_bl.h" 
#include "nsk2hdi_usrlib.h"
#include "nsk2hdi_usrlib_priv.h"
#include "nsk2hdx_usrlib.h"
#include "nsk2hdi_test_mw.h"
#include "nsk2hdi_test_liveplay.h" 

#include "nexus_base.h"
#include "nexus_nsk2hdi.h"
#include "nexus_nsk2hdx.h"
#include "nexus_nsk2hdi_init.h"
#include "nexus_security_init.h"
#include "nexus_platform_features.h"
#include "nexus_memory.h"
#include "nsk2mw.h"

#include "hdidemux_impl.h"

BDBG_MODULE(hdinsk2);

/***************************************************************************
 *    Globals
 ****************************************************************************/
NEXUS_NSKHDX_SmartcardModuleHandle	g_SCModule;
NEXUS_NSKHDX_EmmHandle				g_NSKEmmHandle;
NEXUS_NSKHDX_EcmModuleHandle		g_NSKEcmModuleHandle; 

BKNI_EventHandle			EcmRcvMsgEvent;
BKNI_EventHandle			EmmRcvMsgEvent;
BKNI_EventHandle			RcvSCSem=NULL;

unsigned int sc_id;
NDS_ULONG NSK2XConnection;


/***************************************************************************
 *    Externs
 ****************************************************************************/
extern NDS_STATUS32 NSK2HDX_CardInserted(NDS_ULONG screader_id);
extern NDS_STATUS32 NSK2HDX_CardRemoved(NDS_ULONG  screader_id);
void HARM_CardInserted(NDS_ULONG screader_id);
extern void HARM_CardRemoved(NDS_ULONG screader_id);


/****************************************************************************
 *    Statics 
 ****************************************************************************/
static unsigned int audio_pid = 0x1FFF;
static unsigned int video_pid = 0x1FFF;

/****************************************************************************
 *    Static Function Prototypes
 ****************************************************************************/
static void NSK2_CLI_NSKHDX_Init(void);
static void nsk2EcmFilterAsyncCommThread(
		void *data
);
static void nsk2EmmFilterAsyncCommThread(
		void *data
);
static void NSK2_AllocateXConnection (NDS_ULONG *xconn);
int NSK2_CLI_FilterInitThread (    void);
static NEXUS_PidChannelHandle NSK2_GetAVPidChannel(unsigned int pid);






HDI_STATUS 
BCMNSK2_Init(void)
{

	NSK2_CLI_NSKHDX_Init(); 
	NSK2HDI_CaMasterDevice_Init();

	_NSK2HDX_SetEcmHwInfo(10);
	_NSK2HDX_SetEmmHwInfo(10);
	_NSK2HDX_SetScreaderHwInfo(&sc_id, 1);
	
	NSK2_AllocateXConnection(&NSK2XConnection);

	return OK;
}

void ecmProc(void *data){
	BSTD_UNUSED(data);

	BKNI_SetEvent(EcmRcvMsgEvent);
	return;

}

void emmProc(void *data){
	BSTD_UNUSED(data);
    
	BKNI_SetEvent(EmmRcvMsgEvent);
	return;

}

static void NSK2_CLI_NSKHDX_Init(void)
{
	NEXUS_NSKHDX_SmartcardHandle nsk_scChannel;
	NEXUS_NSKHDX_Smartcard_settings scSettings;
	
	NEXUS_NSKHDX_EmmSettings emmOpenSettings;
	NEXUS_NSKHDX_Ecm_DefaultSettings  ecmOpenSettings;
	
	NEXUS_CallbackDesc		insertCard;
	NEXUS_CallbackDesc		removeCard; 
	NEXUS_CallbackDesc		emmArrived;
	
	
	g_SCModule = NEXUS_NSKHDX_Smartcard_ModuleOpen();
	if(g_SCModule == NULL) {
		fprintf(stderr, "Unable to open SC module!\n"); 
	}
#ifndef NSK2_STANDALONE_TEST
	insertCard.callback = (NEXUS_Callback *)NSK2HDX_CardInserted;
	insertCard.context = NULL; 
	insertCard.param   = (int) NULL; 
	removeCard.callback = (NEXUS_Callback *)NSK2HDX_CardRemoved;
	removeCard.context = NULL; 
	removeCard.param   = NULL; 
	scSettings.scInsertCb = insertCard;
	scSettings.scRemoveCb = removeCard;
#else
	BKNI_CreateEvent(&RcvSCSem);
	insertCard.callback = (NEXUS_Callback *)HARM_CardInserted;
	insertCard.context = NULL; 
	insertCard.param   = NULL; 
	removeCard.callback = (NEXUS_Callback *)HARM_CardRemoved;
	removeCard.context = NULL; 
	removeCard.param   = NULL; 
	scSettings.scInsertCb = insertCard;
	scSettings.scRemoveCb = removeCard;
#endif
	scSettings.scUartCb   = NULL;
	scSettings.scRecvDecodeAtrCb = NULL; 

#if (BCHP_CHIP==7231) || (BCHP_CHIP==7358)
	sc_id = 0;
#elif (BCHP_CHIP==7422)||(BCHP_CHIP==7346)||(BCHP_CHIP==7425)
	sc_id =  1;
#endif
		
	nsk_scChannel = NEXUS_NSKHDX_Smartcard_Open(g_SCModule, sc_id, &scSettings);
	if(nsk_scChannel ==NULL)
	{
		fprintf(stderr, "Unable to open smartcard");
		return;
	}
	 /* Open EMM driver */
	NEXUS_NSKHDX_Emm_GetDefaultSettings(&emmOpenSettings);
	NEXUS_CallbackDesc_Init(&emmArrived); 
	emmArrived.callback = (NEXUS_Callback *)emmProc;
	emmOpenSettings.emmCallback = emmArrived;
	 g_NSKEmmHandle = NEXUS_NSKHDX_Emm_Open(&emmOpenSettings);
	 if(g_NSKEmmHandle ==NULL){
		 BDBG_ERR(("Fail to init EMM handle!\n")); 
		 return; 
	 }
 
 
	NEXUS_NSKHDX_Ecm_GetDefaultSettings(&ecmOpenSettings); 

	g_NSKEcmModuleHandle = NEXUS_NSKHDX_Ecm_ModuleOpen(&ecmOpenSettings); 
 
	if(g_NSKEcmModuleHandle==NULL){
		 BDBG_ERR(("Fail to init ECM handle!\n")); 
		 return; 
	}
	printf("%d of %s : module handle is %x\n", __LINE__, __FILE__, g_NSKEcmModuleHandle); 

	NSK2_CLI_FilterInitThread();
	printf("%d of %s : After Filter Init !\n", __LINE__, __FILE__);
	return; 
}

int NSK2_CLI_FilterInitThread (    void)
{
#if 0
	int rc;
	pthread_attr_t attr;
	struct sched_param sc_cfg;
	pthread_t  nsk2EcmFilterAsyncCommTask;	
	pthread_t  nsk2EmmFilterAsyncCommTask;	    
	unsigned int i; 
	BKNI_CreateEvent(&EcmRcvMsgEvent);	 
	BKNI_CreateEvent(&EmmRcvMsgEvent);	
	

	
	rc = pthread_attr_init(&attr);
	if (rc<0) {
		BDBG_ERR(("pthread_attr_init returned error %d", rc));
		return -1;
	}

	rc = pthread_attr_setschedpolicy(&attr, SCHED_FIFO);
	if(rc<0) {
		BDBG_ERR(("pthread_attr_setschedpolicy returned error %d", rc));
		return -1;
	}
	rc = pthread_attr_getschedparam(&attr, &sc_cfg);
	if (rc<0) {
		BDBG_ERR(("pthread_attr_getschedparam returned error %d", rc));
		return -1;
	}
	sc_cfg.sched_priority=sched_get_priority_max(SCHED_FIFO);
	rc = pthread_attr_setschedparam(&attr, &sc_cfg);
	if (rc<0) {
		BDBG_ERR(("pthread_attr_setschedparam returned error %d", rc));
		return -1;
	}

	rc = pthread_create(&nsk2EcmFilterAsyncCommTask, &attr, nsk2EcmFilterAsyncCommThread, NULL);
	if (rc<0) {
		BDBG_ERR(("Can't create a thread"));
		return -1;
	}

	sc_cfg.sched_priority=sched_get_priority_max(SCHED_FIFO)-1;
	rc = pthread_create(&nsk2EmmFilterAsyncCommTask, &attr, nsk2EmmFilterAsyncCommThread, NULL);
	if (rc<0) {
		BDBG_ERR(("Can't create a thread"));
		return -1;
	}
#else   
    unsigned int msgTaskPriority;
    NEXUS_ThreadSettings ThreadSettings;
    NEXUS_ThreadHandle threadHandle;

    BKNI_CreateEvent(&EcmRcvMsgEvent);
    BKNI_CreateEvent(&EmmRcvMsgEvent);

    NEXUS_Thread_GetDefaultSettings(&ThreadSettings);
    if (!BCMTaskMgr_GetTaskPriority(eTaskPriorityBand_Highest, &msgTaskPriority))
    {
        BDBG_ERR(("Unable to allocate task on priority band %d", eTaskPriorityBand_Highest));
        BDBG_ASSERT(0);
    }

    ThreadSettings.priority = msgTaskPriority;
    ThreadSettings.stackSize *= 2;
    threadHandle = NEXUS_Thread_Create("ECMFilterTask", nsk2EcmFilterAsyncCommThread, (void *) NULL,  &ThreadSettings);
        
    NEXUS_Thread_GetDefaultSettings(&ThreadSettings);
    if (!BCMTaskMgr_GetTaskPriority(eTaskPriorityBand_Normal, &msgTaskPriority))
    {
        BDBG_ERR(("Unable to allocate task on priority band %d", eTaskPriorityBand_Normal));
        BDBG_ASSERT(0);
    }

    ThreadSettings.priority = msgTaskPriority;
    ThreadSettings.stackSize *= 2;
    threadHandle = NEXUS_Thread_Create("EMMFilterTask", nsk2EmmFilterAsyncCommThread, (void *) NULL,  &ThreadSettings); 
#endif
	return 0;
}


static void nsk2EcmFilterAsyncCommThread(
		void *data
){
	BSTD_UNUSED(data);
	while(1){
		BKNI_WaitForEvent(EcmRcvMsgEvent, BKNI_INFINITE);
		BDBG_MSG(("Ecm Arrive....\n")); 
		NSK2HDX_Usrlib_CheckEcmBuffer();
	}

}
static void nsk2EmmFilterAsyncCommThread(
		void *data
){
	BSTD_UNUSED(data);
	while (1){
		BKNI_WaitForEvent(EmmRcvMsgEvent, BKNI_INFINITE);
		BDBG_MSG(("Emm Arrive....\n")); 
		NSK2HDX_Usrlib_CheckEmmBuffer(); 
	}

}


unsigned int NSK2HDI_Test_AllocatePidChannel(
	XConnection_t *hXConn ,
	unsigned int pid,
	NSK2HDI_TEST_PidOwner owner
	)
{
	unsigned int i;

	/*Check if the Pid has been allocated before*/
	for ( i =0 ; i < NSK2HDI_TEST_PID_ENTRY_MAX ; i++ ) {
		if ( hXConn->pidInfo[i].owner != NSK2HDI_TEST_PidOwner_eUnused &&
			 hXConn->pidInfo[i].pid == pid )
			break;		
	}		

	/*Pid Has been allocated before , just return Pid Index */
#if 0
	if ( i < NSK2HDI_TEST_PID_ENTRY_MAX ){ 
		if (hXConn->pidInfo[i].owner != owner )
			if ( hXConn->pidInfo[i].owner == NSK2HDI_TEST_PidOwner_eDescramble ){
				 hXConn->pidInfo[i].owner = owner ;
			}else if ((hXConn->pidInfo[i].owner == NSK2HDI_TEST_PidOwner_eVideo && owner == NSK2HDI_TEST_PidOwner_ePcr ) || 
				 	  (hXConn->pidInfo[i].owner == NSK2HDI_TEST_PidOwner_ePcr && owner == NSK2HDI_TEST_PidOwner_eVideo ) ) {
				 hXConn->pidInfo[i].owner = NSK2HDI_TEST_PidOwner_eVideoPcr;
			}else if ( owner != NSK2HDI_TEST_PidOwner_eUnknown ){	
				BDBG_ERR(("pid = %d previous owner = %d cannot be shared with pidusage = %d \n",pid,hXConn->pidInfo[i].owner,owner));
			}	

		if ( bDescrambler )
			hXConn->pidInfo[i].bDescrambling = true;
				
		return i ;
	}
#else
	if ( i < NSK2HDI_TEST_PID_ENTRY_MAX ){ 
		if (hXConn->pidInfo[i].owner != owner ) {
			switch(hXConn->pidInfo[i].owner){
				case NSK2HDI_TEST_PidOwner_eDescramble:
					hXConn->pidInfo[i].owner = owner ;
					break;

				case NSK2HDI_TEST_PidOwner_eVideo:
					if ( owner == NSK2HDI_TEST_PidOwner_eDescramble )
						hXConn->pidInfo[i].bDescrambling = true;			
					else if (owner == NSK2HDI_TEST_PidOwner_ePcr)
						hXConn->pidInfo[i].owner = NSK2HDI_TEST_PidOwner_eVideoPcr;	
					
					break;			

				case NSK2HDI_TEST_PidOwner_eAudio:
					if ( owner == NSK2HDI_TEST_PidOwner_eDescramble )
						hXConn->pidInfo[i].bDescrambling = true;
					break;

				case NSK2HDI_TEST_PidOwner_ePcr:
					if (owner == NSK2HDI_TEST_PidOwner_eVideo)
						hXConn->pidInfo[i].owner = NSK2HDI_TEST_PidOwner_eVideoPcr;
					break;			

				default:	
					BDBG_ERR(("pid = %d (previous owner = %d) cannot be shared with new owner = %d \n",pid,hXConn->pidInfo[i].owner,owner));
					break;
					
			}
		}	
	
		BDBG_MSG(("NSK2HDI_Test_AllocatePidChannel :: Change index=%d Pid = %d Owner = %d bDescrambling=%d \n",
			i, hXConn->pidInfo[i].pid,hXConn->pidInfo[i].owner, hXConn->pidInfo[i].bDescrambling));

	
		return i ;
			
	}	
#endif
		
	/*Pid han not bee allocated before */ 
	/*Find a unused Pid entry to allocate Pid Channel */
	for ( i =0 ; i < NSK2HDI_TEST_PID_ENTRY_MAX ; i++ ) {
		if ( hXConn->pidInfo[i].owner == NSK2HDI_TEST_PidOwner_eUnused )
			break;		
	}		

	/* Error: can not find a unused Pid entry */
	if ( i == NSK2HDI_TEST_PID_ENTRY_MAX ) {
	
		for ( i =0 ; i < NSK2HDI_TEST_PID_ENTRY_MAX ; i++ ) {
			BDBG_ERR(("Descrambling = %d PidChHandle = 0x%x Owner = %d Pid = 0x%x\n", \
							hXConn->pidInfo[i].bDescrambling, hXConn->pidInfo[i].hPidCh, hXConn->pidInfo[i].owner, hXConn->pidInfo[i].pid));
		}		
		BDBG_ERR(("NSK2HDI_Test_AllocatePidChannel:: Can not find a unused Pid enrty in x-connection!\n"));
		return i ;
	}	

#if 0
	/*Allocate a new Pid Channel in this Pid entry*/
	hXConn->pidInfo[i].hPidCh = NEXUS_PidChannel_Open( hXConn->parseBand, pid , NULL);
	if ( hXConn->pidInfo[i].hPidCh == NULL ){
		BDBG_ERR(("NEXUS_PidChannel_Open() failed! @Line %d of %s \n",__LINE__,__FILE__));
		return NSK2HDI_TEST_PID_ENTRY_MAX;
	}	
#else
	/* Pid Channel is opened by HDI APIs for AV & PCR */
	if ((owner != NSK2HDI_TEST_PidOwner_eVideo) && (owner != NSK2HDI_TEST_PidOwner_eAudio) && (owner != NSK2HDI_TEST_PidOwner_ePcr))
	{
	
		NEXUS_PidChannelStatus pidchStatus;
		
		if (owner == NSK2HDI_TEST_PidOwner_eDescramble)	
		{
			NEXUS_PidChannelHandle hAVPidCh;
			
			/* Find out if the PID is one of the AV pid by querying HDI & reuse that PidChannel */
			hAVPidCh = NSK2_GetAVPidChannel(pid);			

			if (hAVPidCh != NULL)
			{		
				hXConn->pidInfo[i].hPidCh = hAVPidCh;
				}					
				else
				{	
				/*  This is required for Active channels */
					hXConn->pidInfo[i].hPidCh = NEXUS_PidChannel_Open( hXConn->parseBand, pid , NULL);
				}
			
#if 0	
		hXConn->pidInfo[i].hPidCh = NEXUS_PidChannel_Open( hXConn->parseBand, pid , NULL);
		if ( hXConn->pidInfo[i].hPidCh == NULL ){
			BDBG_ERR(("NEXUS_PidChannel_Open() failed! @Line %d of %s \n",__LINE__,__FILE__));
			return NSK2HDI_TEST_PID_ENTRY_MAX;
		}	
#endif					
			}
		else
		{
#define ECM_PIDCH_START 100 /* 120  */
			NEXUS_PidChannelSettings pidchsettings;
			NEXUS_PidChannel_GetDefaultSettings(&pidchsettings);
			pidchsettings.pidChannelIndex = ECM_PIDCH_START+i; /* need to refine */
			
			hXConn->pidInfo[i].hPidCh = NEXUS_PidChannel_Open( hXConn->parseBand, pid , &pidchsettings);
		}	

		if (hXConn->pidInfo[i].hPidCh)
		{
			NEXUS_PidChannel_GetStatus (hXConn->pidInfo[i].hPidCh, &pidchStatus);
			BDBG_MSG(("[ECM_DEBUG]Opening Pid Channel Handle 0x%x for Pid 0x%x owner = %d Pid Channel = %d\n",hXConn->pidInfo[i].hPidCh, pid, owner, pidchStatus.pidChannelIndex));		 
		}

	}
	else
	{
	
		BCMDEMUX_DemuxStatus demux_status;
		
		/* Just get the Pid channel number from HDI. TODO to remove this code. Never executed. */	
		BCMDEMUX_GetDemuxStatus(hXConn, &demux_status);
		switch (owner)
		{
			case NSK2HDI_TEST_PidOwner_eVideo:
				hXConn->pidInfo[i].hPidCh = demux_status.videoPidChannel;
				break;
				
			case NSK2HDI_TEST_PidOwner_eAudio :
				hXConn->pidInfo[i].hPidCh = demux_status.audioPidChannel;
				break;
				
			case NSK2HDI_TEST_PidOwner_ePcr :
				hXConn->pidInfo[i].hPidCh = demux_status.pcrPidChannel;
				break;
				
			default:
				break;
		}
	}
#endif

	hXConn->pidInfo[i].pid = pid ;
	hXConn->pidInfo[i].owner = owner;
#if 0	
	hXConn->pidInfo[i].bDescrambling = (owner == NSK2HDI_TEST_PidOwner_eDescramble) ? true : false ;		
#else
	if ( owner == NSK2HDI_TEST_PidOwner_eDescramble )
		hXConn->pidInfo[i].bDescrambling = true;
#endif

	hXConn->pidInfo[i].hCaPidProxy = NULL ;

	BDBG_MSG(("Allocate Index = %d  Pid = %d Owner = %d bDescrambling=%d \n",
		i, hXConn->pidInfo[i].pid,hXConn->pidInfo[i].owner, hXConn->pidInfo[i].bDescrambling));

	return i;
		
}

NSK2HDI_TEST_STATUS NSK2HDI_Test_FreePidChannel(
	XConnection_t *hXConn ,
	unsigned int pid,
	NSK2HDI_TEST_PidOwner owner
	)	
{
	unsigned int i;

	for ( i = 0 ; i < NSK2HDI_TEST_PID_ENTRY_MAX ; i++ ) 
	{
		if ( pid == hXConn->pidInfo[i].pid )
			break;
	}

	if ( i == NSK2HDI_TEST_PID_ENTRY_MAX ) {
		BDBG_ERR(("NSK2HDI_Test_FreePidChannel:: Can not find a Pid = %d in x-connection!\n",pid ));
		return NSK2HDI_TEST_STATUS_FAILED;
	}		

#if 0
	if ( owner == NSK2HDI_TEST_PidOwner_eDescramble ) {
		hXConn->pidInfo[i].bDescrambling = false ;	
	} else {
		/*Pid Channle is still used by PCR or Video Decoder, can not close it now */
		if ( hXConn->pidInfo[i].owner == NSK2HDI_TEST_PidOwner_eVideoPcr ) {
			if ( owner == NSK2HDI_TEST_PidOwner_eVideo ) 
				hXConn->pidInfo[i].owner = NSK2HDI_TEST_PidOwner_ePcr;		
			
			if ( owner == NSK2HDI_TEST_PidOwner_ePcr ) 
				hXConn->pidInfo[i].owner = NSK2HDI_TEST_PidOwner_eVideo;		
					
			return NSK2HDI_TEST_STATUS_OK;
		}
		
		hXConn->pidInfo[i].owner =  NSK2HDI_TEST_PidOwner_eDescramble ;
	}

	/* Pid Channel still be used by eithor Descrmber or Video/Audio Decoder , can not close it now */
	if( (hXConn->pidInfo[i].bDescrambling == true) ||
		(hXConn->pidInfo[i].owner !=  NSK2HDI_TEST_PidOwner_eDescramble) )  
		return NSK2HDI_TEST_STATUS_OK;

#else

	if (hXConn->pidInfo[i].owner == owner ) {
		if (hXConn->pidInfo[i].owner == NSK2HDI_TEST_PidOwner_eDescramble) {		
			hXConn->pidInfo[i].owner = NSK2HDI_TEST_PidOwner_eUnused;
			hXConn->pidInfo[i].bDescrambling = false ;	
		}else {
			if (hXConn->pidInfo[i].bDescrambling)
				hXConn->pidInfo[i].owner = NSK2HDI_TEST_PidOwner_eDescramble;
			else
				hXConn->pidInfo[i].owner = NSK2HDI_TEST_PidOwner_eUnused;
		}	
	}else {	
		switch(owner){
			case NSK2HDI_TEST_PidOwner_eDescramble:
				if ( hXConn->pidInfo[i].bDescrambling )
					hXConn->pidInfo[i].bDescrambling = false;
				else
					BDBG_ERR(("pid = %d is not being descrambled now! \n",pid ));	

				break;

			case NSK2HDI_TEST_PidOwner_eVideo:
				if (hXConn->pidInfo[i].owner == NSK2HDI_TEST_PidOwner_eVideoPcr)
					hXConn->pidInfo[i].owner = NSK2HDI_TEST_PidOwner_ePcr ;
				else 
					BDBG_ERR(("pid = %d (previous owner = %d) cannot npt be removed by owner = %d \n",pid,hXConn->pidInfo[i].owner,owner));
				
				break;			

			case NSK2HDI_TEST_PidOwner_ePcr:
				if (hXConn->pidInfo[i].owner == NSK2HDI_TEST_PidOwner_eVideoPcr)
					hXConn->pidInfo[i].owner = NSK2HDI_TEST_PidOwner_eVideo;
				else 
					BDBG_ERR(("pid = %d (previous owner = %d) cannot npt be removed by owner = %d \n",pid,hXConn->pidInfo[i].owner,owner));
					
				break;			

			default:
				BDBG_ERR(("pid = %d (previous owner = %d) is not shared by owner = %d \n",pid,hXConn->pidInfo[i].owner,owner));
				
				break;
		}	
	}
	
	/* Pid Channel still be used by eithor Descrmber or Video/Audio Decoder , can not close it now */
	if (hXConn->pidInfo[i].owner !=  NSK2HDI_TEST_PidOwner_eUnused ) { 
		BDBG_MSG(("NSK2HDI_Test_FreePidChannel :: Change index=%d Pid = %d Owner = %d bDescrambling=%d \n",
			i, hXConn->pidInfo[i].pid,hXConn->pidInfo[i].owner, hXConn->pidInfo[i].bDescrambling));

		return NSK2HDI_TEST_STATUS_OK;
	}	
#endif

	/* Pid Channel is not used by both Descrmber and Video/Audio Decoder , close it now */
	BDBG_MSG(("Free Index = %d  Pid = %d Owner = %d bDescrambling=%d \n",
		i, hXConn->pidInfo[i].pid,hXConn->pidInfo[i].owner, hXConn->pidInfo[i].bDescrambling));

#if 0
	NEXUS_PidChannel_Close(hXConn->pidInfo[i].hPidCh);
#else
	/* Pid Channel is handled by HDI APIs for AV & PCR */
	if ((owner != NSK2HDI_TEST_PidOwner_eVideo) && (owner != NSK2HDI_TEST_PidOwner_eAudio) && (owner != NSK2HDI_TEST_PidOwner_ePcr))
	{
		NEXUS_PidChannelStatus pidchStatus;
		if (owner != NSK2HDI_TEST_PidOwner_eDescramble)	
		{
			if (hXConn->pidInfo[i].hPidCh)
			{
				NEXUS_PidChannel_GetStatus (hXConn->pidInfo[i].hPidCh, &pidchStatus);
				BDBG_MSG(("[ECM_DEBUG]Closing Pid Channel Handle 0x%x for Pid 0x%x owner = %d PidChannel = %d\n",hXConn->pidInfo[i].hPidCh, hXConn->pidInfo[i].pid, owner, pidchStatus.pidChannelIndex));
				NEXUS_PidChannel_Close(hXConn->pidInfo[i].hPidCh);
			}
		}
		else
		{
			if ((hXConn->pidInfo[i].pid != audio_pid) && (hXConn->pidInfo[i].pid != video_pid))
			{
				if (hXConn->pidInfo[i].hPidCh)
				{			
					NEXUS_PidChannel_Close(hXConn->pidInfo[i].hPidCh);
					BDBG_MSG(("[ECM_DEBUG] Closing Pid Channel Handle 0x%x for Pid 0x%x owner = %d [%d]\n",hXConn->pidInfo[i].hPidCh, hXConn->pidInfo[i].pid, owner, __LINE__));		
				}
			}			
		}
	}		
	else
	{
		BDBG_ERR(("[ECM_DEBUG]NOT Closing Pid Channel Handle 0x%x for Pid 0x%x owner = %d [%d]\n",hXConn->pidInfo[i].hPidCh, hXConn->pidInfo[i].pid, owner, __LINE__));
	}
#endif

	hXConn->pidInfo[i].owner = NSK2HDI_TEST_PidOwner_eUnused;
	hXConn->pidInfo[i].pid = NEXUS_TEST_INITAL_PID_VALUE;
	hXConn->pidInfo[i].hPidCh = NULL ;
	hXConn->pidInfo[i].bDescrambling = false;
	hXConn->pidInfo[i].hCaPidProxy = NULL ;

	return NSK2HDI_TEST_STATUS_OK;
	
}

NSK2MW_STATUS Nsk2mw_AddPid(unsigned long xconn,unsigned long pid,NSK2MW_PidType pidType,unsigned long *pidChannelNum)

{
	NEXUS_PidChannelStatus pidStatus;
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	unsigned int i;
	NSK2HDI_TEST_PidOwner pidOwner;
	NDS_ULONG nsk2x_connection;

	nsk2x_connection = NSK2_GetXConnection ();
	hXConn = (XConnection_t *)nsk2x_connection;

	switch(pidType){
		case NSK2MW_PidType_eDescramble:
			pidOwner = NSK2HDI_TEST_PidOwner_eDescramble ;
			break;

		case NSK2MW_PidType_eEcm:
			pidOwner = NSK2HDI_TEST_PidOwner_eEcm;
			break;
			
		case NSK2MW_PidType_eEmm:
			pidOwner = NSK2HDI_TEST_PidOwner_eEmm ;
			break;

		default:	
			BDBG_ERR(("pidType = %d is not supported in NSK2 \n",pidType ));
			return NSK2MW_STATUS_INVALID_REQUEST; 				
			
	}

	/*NSK2HDI_Test_AllocatePidChannel() will check if PID hase been allocated before. 
		If allocated before, the used Pid entry index will return ;
		Otherwise, a new Pid Channel will be allocated and return its Pid entry index */
	i = NSK2HDI_Test_AllocatePidChannel(hXConn,pid,pidOwner);
	if ( i == NSK2HDI_TEST_PID_ENTRY_MAX ) {
		return NSK2MW_STATUS_FAILED;
	}	

	if (hXConn->pidInfo[i].hPidCh)
	{
		NEXUS_PidChannel_GetStatus ( hXConn->pidInfo[i].hPidCh , &pidStatus);
		*pidChannelNum = pidStatus.pidChannelIndex;
	}
	else
	{
		return NSK2MW_STATUS_FAILED;
	}
	
	return NSK2MW_STATUS_OK;
}


NSK2MW_STATUS Nsk2mw_RemovePid(unsigned long xconn,unsigned long pid,NSK2MW_PidType pidType )
{
	NSK2HDI_TEST_STATUS ret;
	NSK2HDI_TEST_PidOwner pidOwner;
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NDS_ULONG nsk2x_connection;

	nsk2x_connection = NSK2_GetXConnection ();
	hXConn = (XConnection_t *)nsk2x_connection;

	switch(pidType){
		case NSK2MW_PidType_eDescramble:
			pidOwner = NSK2HDI_TEST_PidOwner_eDescramble ;
			break;

		case NSK2MW_PidType_eEcm:
			pidOwner = NSK2HDI_TEST_PidOwner_eEcm;
			break;
			
		case NSK2MW_PidType_eEmm:
			pidOwner = NSK2HDI_TEST_PidOwner_eEmm ;
			break;

		default:	
			BDBG_ERR(("pidType = %d is not supported in NSK2 \n",pidType ));
			return NSK2MW_STATUS_INVALID_REQUEST; 				
			
	}

	ret = NSK2HDI_Test_FreePidChannel(hXConn,pid,pidOwner);
	if (ret != 0 )
		return NSK2MW_STATUS_FAILED; 

	return NSK2MW_STATUS_OK;
}


static void NSK2_AllocateXConnection (NDS_ULONG *xconn)
{
	XConnSettings_t XConnSettings;	
	XConnection_t *xConnHandle; 	
	LivePlaySettings livePlaySettings;
	NSK2HDI_TEST_LivePlay_t *livePlayHandle ; 
	int i;

	BKNI_Memset(&XConnSettings, 0, sizeof(XConnSettings_t));

	XConnSettings.ioChType = NSK2HDI_TEST_IoType_eLivePlay;

	
	/* Alloc memory from the system heap */
	if ((xConnHandle = (XConnection_t *) BKNI_Malloc( sizeof( XConnection_t))) == NULL) {
		*xconn = NULL;
		return;
	}

	BKNI_Memset(xConnHandle, 0, sizeof( XConnection_t )); 
	
	xConnHandle->settings = XConnSettings;

	
    BKNI_Memset(&livePlaySettings, 0, sizeof(LivePlaySettings));
	
	livePlaySettings.parserBand = NEXUS_ParserBand_e0;
	livePlaySettings.videoCodec = NEXUS_VideoCodec_eMpeg2; 
	livePlaySettings.audioCodec = NEXUS_AudioCodec_eMpeg;

	/* Alloc memory from the system heap */
	if ((livePlayHandle = (NSK2HDI_TEST_LivePlay_t *) BKNI_Malloc( sizeof( NSK2HDI_TEST_LivePlay_t))) == NULL) {
		*xconn = NULL;
		return;
	}

	BKNI_Memset(livePlayHandle, 0, sizeof( NSK2HDI_TEST_LivePlay_t ));
	
	livePlayHandle->settings = livePlaySettings;
	livePlayHandle->inputBand = NEXUS_InputBand_e3;

	xConnHandle->ioChHandle = (NSK2HDI_HANDLE *)livePlayHandle;
	xConnHandle->parseBand = livePlaySettings.parserBand;


	for ( i =0 ; i < NSK2HDI_TEST_PID_ENTRY_MAX ; i++ ) {
		xConnHandle->pidInfo[i].owner = NSK2HDI_TEST_PidOwner_eUnused;
		xConnHandle->pidInfo[i].pid = NEXUS_TEST_INITAL_PID_VALUE;
		xConnHandle->pidInfo[i].hPidCh = NULL ;
		xConnHandle->pidInfo[i].bDescrambling = false;
		xConnHandle->pidInfo[i].hCaPidProxy = NULL ;
	}		

	*xconn = (NDS_ULONG)xConnHandle;

}


NDS_ULONG NSK2_GetXConnection (void)
{
	return NSK2XConnection;
}


static  NEXUS_PidChannelHandle NSK2_GetAVPidChannel(unsigned int pid)
{
	BCMDEMUX_DemuxStatus demux_status;
	NEXUS_PidChannelStatus pidchStatus;
	XCONNECTION xconn;
	NEXUS_PidChannelHandle hAVPidCh = NULL;
	
	BCMDemuxGetXconn(0, &xconn);

	/* Get the Pid channel numbers from HDI */	
	BCMDEMUX_GetDemuxStatus(xconn, &demux_status);

	if ((demux_status.videoPidChannel == NULL) && (demux_status.audioPidChannel == NULL))
	{		
		hAVPidCh = NULL;	
	}
	else
	{
		/* first check if video pid matches */
		if (demux_status.videoPidChannel != NULL)
		{
			NEXUS_PidChannel_GetStatus (demux_status.videoPidChannel, &pidchStatus);
			if (pidchStatus.pid == pid)
			{
				hAVPidCh = demux_status.videoPidChannel;
				/* save the pid. required when freeing the pid channel */
				video_pid = pid;
			}
		}
		
		if (demux_status.audioPidChannel != NULL)
		{
			NEXUS_PidChannel_GetStatus (demux_status.audioPidChannel, &pidchStatus);
			if (pidchStatus.pid == pid)
			{
				hAVPidCh = demux_status.audioPidChannel;
				/* save the pid. required when freeing the pid channel */
				audio_pid = pid;				
			}					
		}
	}

	return hAVPidCh;
}
