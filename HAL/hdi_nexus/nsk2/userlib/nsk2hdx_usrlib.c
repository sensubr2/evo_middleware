/***************************************************************************
 *     Copyright (c) 2003, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile:$
 * $brcm_Revision:$
 * $brcm_Date:$
 *
 * Module Description: This file contains Broadcom NDS ICAM client
 *                     OS independent APIs and data structures. 
 *                    			                    
 *
 * Revision History:
 *
 * $brcm_Log:$
 * 
 *
 ***************************************************************************/
#include <stdio.h>  
#include <stdlib.h> 



#include "bstd.h"
#include "bdbg.h"


#include "berr_ids.h"

#include "nexus_nsk2hdx.h"

#include "nsk2hdx_usrlib.h"
#include "highhdi121.h"



/* #define BDBG_MSG(x) BKNI_Printf x */

BDBG_MODULE(nsk2hdx);

extern NEXUS_NSKHDX_EmmHandle g_NSKEmmHandle;
extern NEXUS_NSKHDX_EcmModuleHandle g_NSKEcmModuleHandle; 

#ifdef NSK2_STANDALONE_TEST

extern void HARM_EcmArrived (unsigned long x_connection, unsigned short ecm_pid, unsigned char *ecm, unsigned char polarity);
#endif
extern unsigned long gXConnection;

NDS_STATUS CaDebugPrintLine (NDS_UBYTE *str){
	printf(str);
	printf("\n");
	return NSK2HDX_OK;
}


unsigned long GetXConnection(void){
	return gXConnection;
}

void NSK2HDX_Usrlib_CheckEcmBuffer(void)
{

	
	int j,k;
	NEXUS_NSKHDX_EcmMsg EcmMsg;
	uint8_t *pEcmbuffer;
	size_t len; 
	int rc;
			/* read ECM */
	for(k=0; k<NEXUS_NSKHDX_MAX_SUPPOTED_CHANNELS; k++){
		for(j=0; j<NEXUS_NSKHDX_NUM_ECM_BUFFERS; j++){

			/* Check for Odd polarity ECM */
			NEXUS_NSKHDX_Ecm_CheckBuffer(g_NSKEcmModuleHandle,k, j, &EcmMsg,(const void **)&pEcmbuffer,&len,NEXUS_NSKHDX_ECM_POLARITY_Odd); 
					
			if(pEcmbuffer!= NULL ){
#ifndef NSK2_STANDALONE_TEST
			BDBG_MSG(("@@@@calling Odd ECm arrived %x %x, %x, \n",  EcmMsg.ecm_pid, pEcmbuffer, EcmMsg.polarity));
			rc = NSK2HDX_EcmArrived(EcmMsg.x_connection_verifier, EcmMsg.ecm_pid, pEcmbuffer, EcmMsg.polarity);
			BDBG_MSG(("@@@@calling Odd ECm arrived done\n"));
#else	
			HARM_EcmArrived(EcmMsg.x_connection, EcmMsg.ecm_pid, pEcmbuffer, EcmMsg.polarity);
#endif
			}
						
			if(EcmMsg.ecmStatus == NEXUS_NSKHDX_ECM_OVERFLOW){
				BDBG_ERR(("Odd ECM Overflow!\n"));			
			}

			/* Check for Even polarity ECM */
			NEXUS_NSKHDX_Ecm_CheckBuffer(g_NSKEcmModuleHandle,k, j, &EcmMsg,(const void **)&pEcmbuffer,&len,NEXUS_NSKHDX_ECM_POLARITY_Even); 
					
			if(pEcmbuffer!= NULL ){
#ifndef NSK2_STANDALONE_TEST
			BDBG_MSG(("@@@@calling Even ECm arrived %x %x, %x, \n",	EcmMsg.ecm_pid, pEcmbuffer, EcmMsg.polarity));
			rc = NSK2HDX_EcmArrived(EcmMsg.x_connection_verifier, EcmMsg.ecm_pid, pEcmbuffer, EcmMsg.polarity);
			BDBG_MSG(("@@@@calling Even ECm arrived done\n"));
#else	

			HARM_EcmArrived(EcmMsg.x_connection, EcmMsg.ecm_pid, pEcmbuffer, EcmMsg.polarity);
#endif
					
			}
			if(EcmMsg.ecmStatus == NEXUS_NSKHDX_ECM_OVERFLOW){
				BDBG_ERR(("Even ECM Overflow!\n"));
			
			}
			
		}

	}
		

   return ; 
}

static unsigned int emm_num=0;

void NSK2HDX_Usrlib_CheckEmmBuffer(void)
{
	int i, j;

	unsigned int emm_overflow_num=0;
	uint8_t		emmStatus = NEXUS_NSKHDX_EMM_OK;
	unsigned int EmmReceiveStatus; 
	unsigned char **emm_buf; 
	NEXUS_NSKHDX_Emm_FilterParameters emmSettings;
	
	uint8_t *pEmmbuffer;
	size_t len; 

	if(NEXUS_NSKHDX_Emm_GetFilterParameters(g_NSKEmmHandle, &emmSettings)){
		BDBG_ERR((" Error getting emm settings...\n")); 	
	}; 

	for(i=0; i<NEXUS_NSKHDX_NUM_EMM_BUFFERS; i++){
		NEXUS_NSKHDX_Emm_CheckBuffer(g_NSKEmmHandle,i, (const void **)&pEmmbuffer, &len, &EmmReceiveStatus); 

		if(pEmmbuffer != NULL){
#ifndef NSK2_STANDALONE_TEST
			#if 0
			emm_num++;
			printf("\nemm_number = %d, %x, %x\n", emm_num,pEmmbuffer); 
			#endif
			emmStatus = NEXUS_NSKHDX_EMM_OK;
		
			BDBG_MSG(("Calling EMM arrive for buffer %d\n", i)); 
			NSK2HDX_EmmArrived(emmSettings.x_connection_verifier, pEmmbuffer );
			BDBG_MSG(("Calling EMM arrive for buffer %d  done\n", i)); 

			/*
			NSK2HDX_EmmProcessingFinished(EmmMsg.pEmmBuffer);
			*/
#else
			emm_num++;
			printf("\nemm_number = %d, %x\n", emm_num, pEmmbuffer ); 
			HARM_EmmArrived(GetXConnection(), pEmmbuffer );
#endif
	
  		}


		
		}

	if(EmmReceiveStatus == NEXUS_NSKHDX_EMM_OVERFLOW){
#ifndef NSK2_STANDALONE_TEST
		if(emmStatus != EmmReceiveStatus){
			emm_overflow_num++;
			emmStatus = EmmReceiveStatus;
			NSK2HDX_EmmBufferOverflow(emmSettings.x_connection);
			}													
#else
			printf("Over flow.....\n");
			HARM_EmmBufferOverflow(GetXConnection());

#endif
				
	}


   return ; 
}





