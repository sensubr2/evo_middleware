/*
    Copyright (c) BSKYB Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    BSKYB Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with BSKYB Limited.
    Use of this material without an express licence from BSKYB Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
/**
 * @mainpage PPPD - point to point protocol development
 *
 * pppd api
 * This file API definations exposed to pppd clients.
 *
 * @author Karim sayed
 * @version 1.0.0 Draft A
 * @date 22/07/2008
 *
 * @modification history
 * @author
 * @version
 * @date
 */

#include <stdbool.h>
#include <pppd_messages.h>
#include <pppd_client.h>
#include <ssm_api_componentrecord.h>
#include <ssm_common.h>
#include <ssm_api_searchcriteria.h>
#include <ssm_api_search.h>
#include <ssm_api.h>
#include <pppd_memman.h>
#include <pppd_log.h>
#include <pppd_itc.h>
#include <string.h>
#include <stdlib.h>
#include <malloc.h>
#include "modem_api.h"

/** @brief PPPD Version Number Length */
#define PPPD_VERSION_NUM_LEN 75

/** @brief PPPD Patch Number Length */
#define PATCH_NUMBER_LEN 50

/** @brief PPPD Client Data Structure */
PPPD_CLIENT_Info pppClientInfo;

/** @brief PPPD Client Count */
static int32_t nClientCount = 0;

/** @brief PPPD Client Count Mutex */
pthread_mutex_t usageCountSync;

#if 0
PPPD_callBackEntry_t g_PPPD_Client_CallBackEntry = {0U,NULL};
#endif


/**  */
/******************************************************************************************/
/**  @brief PPPD_CLIENT_Alloc function
  *
  *  @brief PPPD Client Process Malloc Function
  *
  *  @param[in]  size 		size requested
  *  @return void pointer to Allocated memory
  */
/******************************************************************************************/
void* PPPD_CLIENT_Alloc(uint32_t size)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	PPPD_LOG_INFO(("Requested memory of size = %d ",size));
	return PPPD_CLIENT_ALLOC(size);
}

/**  */
/******************************************************************************************/
/**  @brief PPPD_CLIENT_Free function
  *
  *  @brief PPPD Client Process Free Function
  *
  *  @param[in]  ptr		Pointer to be freed
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/
SYSTEM_STATUS PPPD_CLIENT_Free(void *ptr)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	PPPD_LOG_INFO(("Freeing memory pointed by ptr = %p \n",ptr));
	if(PPPD_CLIENT_FREE(ptr) != MEMMAN_API_STATUS_OK)
	{
		PPPD_LOG_ERROR(("PPPD_CLIENT_Free failed \n"));
	}
	return PPPD_STATUS_OK;
}

/**  */
/******************************************************************************************/
/**  @brief Validate_PPP_Params function
  *
  *  @brief Validates the PPP Open API Input Parameters
  *
  *  @param[in]  ptTTYConf		a pointer to PPPD_TTYConfiguration
  *  @param[in]  ptChatConf		a pointer to PPPD_ChatConfiguration
  *  @param[in]  ptUserConf		a pointer to PPPD_UserConfiguration
  *  @param[in]  ptProgressCB  		a pointer to PPPD_ProgressCB
  *  @param[in]  ptPhoneNums		a pointer to PPPD_PhoneNumbers
  *  @param[in]  minBaudRate		minimum baudreate
  *  @param[in]  maxBaudRate		maximum baudrate
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_INVALID_OPTIONS in case of invalid parameters
  */
/******************************************************************************************/
static SYSTEM_STATUS Validate_PPP_Params(PPPD_TTYConfiguration  *ptTTYConf,
		PPPD_UserConfiguration *ptUserConf,
		PPPD_ProgressCB *ptProgressCB, PPPD_PhoneNumbers *ptPhoneNums,
		PPPD_Baudrate minBaudRate, PPPD_Baudrate maxBaudRate)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	/* Check for Stop bits */
	if(ptTTYConf->StopBits < PPPD_STOP_BITS_DON_T_CARE
			|| ptTTYConf->StopBits > PPPD_STOP_BITS_2)
	{
		PPPD_LOG_ERROR((" Invalid StopBits = <%d> \n",ptTTYConf->StopBits));
		PPPD_LOG_FN_EXIT((PPPD_STATUS_INVALID_OPTIONS));
		return PPPD_STATUS_INVALID_OPTIONS;
	}
	/* Check for Parity bits */
	if(ptTTYConf->Parity < PPPD_PARITY_DON_T_CARE ||
			ptTTYConf->Parity > PPPD_PARITY_EVEN)
	{
		PPPD_LOG_ERROR((" Invalid Parity = <%d> \n",ptTTYConf->Parity));
		PPPD_LOG_FN_EXIT((PPPD_STATUS_INVALID_OPTIONS));
		return PPPD_STATUS_INVALID_OPTIONS;
	}
	/* Check for Data bits */
	if(ptTTYConf->DataBits < PPPD_DATA_BITS_DON_T_CARE ||
			ptTTYConf->DataBits > PPPD_DATA_BITS_8)
	{
		PPPD_LOG_ERROR((" Invalid DataBits = <%d> \n",ptTTYConf->DataBits));
		PPPD_LOG_FN_EXIT((PPPD_STATUS_INVALID_OPTIONS));
		return PPPD_STATUS_INVALID_OPTIONS;
	}
	/* Check for Flowcontrol */
	if(ptTTYConf->FlowControl < PPPD_FLOW_CONTROL_NONE ||
			ptTTYConf->FlowControl > PPPD_FLOW_CONTROL_DSR_DTR)
	{
		PPPD_LOG_ERROR((" Invalid FlowControl = <%d> \n",ptTTYConf->FlowControl));
		PPPD_LOG_FN_EXIT((PPPD_STATUS_INVALID_OPTIONS));
		return PPPD_STATUS_INVALID_OPTIONS;
	}
	/* Check for Baud rate: Note User can specify Dont care so that we choose max and min */
	if(minBaudRate < PPPD_BAUDRATE_DON_T_CARE ||
			minBaudRate > PPPD_BAUDRATE_460800)
	{
		PPPD_LOG_ERROR((" Invalid minBaudRate = <%d> \n",minBaudRate));
		PPPD_LOG_FN_EXIT((PPPD_STATUS_INVALID_OPTIONS));
		return PPPD_STATUS_INVALID_OPTIONS;
	}
	if(maxBaudRate < PPPD_BAUDRATE_DON_T_CARE ||
			maxBaudRate > PPPD_BAUDRATE_460800)
	{
		PPPD_LOG_ERROR((" Invalid maxBaudRate = <%d> \n",maxBaudRate));
		PPPD_LOG_FN_EXIT((PPPD_STATUS_INVALID_OPTIONS));
		return PPPD_STATUS_INVALID_OPTIONS;
	}
	if(minBaudRate > maxBaudRate) 
	{	
		/* This can happen only when user has set one of the baud rate as DONT CARE */
		if((minBaudRate == PPPD_BAUDRATE_DON_T_CARE) ||
				(maxBaudRate == PPPD_BAUDRATE_DON_T_CARE))
		{
			PPPD_LOG_INFO(("minBaudRate = %d, maxBaudRate = %d \n", minBaudRate, maxBaudRate));
		}
		else
		{
			PPPD_LOG_ERROR((" Invalid Baudrate range min = <%d>  max = <%d> \n",minBaudRate, maxBaudRate));
			PPPD_LOG_FN_EXIT((PPPD_STATUS_INVALID_OPTIONS));
			return PPPD_STATUS_INVALID_OPTIONS;
		}
	}
	/* Note Names / usernames / CHAP-PAP secrets can be NULL strings. But not NULL values */
	if((ptTTYConf->Name == NULL) ||
			(ptUserConf->UserName == NULL) ||
			(ptUserConf->ChapSecrets == NULL) ||
			(ptUserConf->PapSecrets == NULL))
	{
		PPPD_LOG_ERROR(("ptTTYConf->Name = %p ptUserConf->UserName = %p \
					ptUserConf->ChapSecrets = %p, ptUserConf->PapSecrets = %p \n",  
					ptTTYConf->Name, ptUserConf->UserName, 
					ptUserConf->ChapSecrets, ptUserConf->PapSecrets));

		PPPD_LOG_FN_EXIT((PPPD_STATUS_INVALID_OPTIONS));
		return PPPD_STATUS_INVALID_OPTIONS;
	}
	/* Support only PULSE / TONE */
	if((ptPhoneNums->DialType != PPPD_DIAL_TYPE_PULSE) && (ptPhoneNums->DialType != PPPD_DIAL_TYPE_TONE))
	{
		PPPD_LOG_ERROR((" Invalid Dial Type\n"));
		PPPD_LOG_FN_EXIT((PPPD_STATUS_INVALID_OPTIONS));
		return PPPD_STATUS_INVALID_OPTIONS;
	}
	PPPD_LOG_FN_EXIT((PPPD_STATUS_OK));
	return PPPD_STATUS_OK;
}

/**  */
/******************************************************************************************/
/**  @brief Read_PPP_DefaultSettings function
  *
  *  @brief Retrieves the Default PPP Configuration from a file
  *
  *  @param[in]  ptTTYConf		a pointer to PPPD_TTYConfiguration
  *  @param[in]  ptChatConf		a pointer to PPPD_ChatConfiguration
  *  @param[in]  ptUserConf		a pointer to PPPD_UserConfiguration
  *  @param[in]  pPPPConf  		a pointer to PPPD_PPPConfiguration
  *  @param[in]  pIPConf		a pointer to PPPD_IPConfiguration
  *  @param[in]  nValue			integer flag to check which all parameters to be read
  */
/******************************************************************************************/
#define IN_TTYCONFIG 0x01
#define IN_CHATCONFIG 0x02
#define IN_USERCONFIG 0x04
#define IN_PPPCONFIG 0x08
#define IN_IPCONFIG 0x10


#define PPP_DefaultSettings_MEM_CLEANUP {\
	if((bTTYMem) && (pTTYConf->Name))\
	{\
		PPPD_CLIENT_Free(pTTYConf->Name);\
		pTTYConf->Name = NULL;\
	}\
	if(bUserMem)\
	{\
		if(pUserConf->UserName != NULL)\
		{\
			PPPD_CLIENT_Free(pUserConf->UserName);\
			pUserConf->UserName = NULL;\
		}\
		if(pUserConf->AusDomain != NULL)\
		{\
			PPPD_CLIENT_Free(pUserConf->AusDomain);\
			pUserConf->AusDomain = NULL;\
		}\
		if(pUserConf->ChapSecrets != NULL)\
		{\
			PPPD_CLIENT_Free(pUserConf->ChapSecrets);\
			pUserConf->ChapSecrets = NULL;\
		}\
		if(pUserConf->PapSecrets != NULL)\
		{\
			PPPD_CLIENT_Free(pUserConf->PapSecrets);\
			pUserConf->PapSecrets = NULL;\
		}\
	}\
	if(pLine != NULL)\
	{\
		PPPD_CLIENT_Free(pLine);\
	}\
	fclose(fp);\
}


static void Read_PPP_DefaultSettings(PPPD_TTYConfiguration *pTTYConf,
		PPPD_UserConfiguration *pUserConf, 	PPPD_PPPConfiguration *pPPPConf, 
		PPPD_IPConfiguration *pIPConf, uint32_t nValue)
{
	FILE *fp;
	char *pLine=NULL;
	size_t len = PPPD_DEF_CONFIG_LINE_LEN;
	ssize_t read;
	int nCnt, nMaxCnt;
	bool bTTYMem = false, bUserMem = false;

	PPPD_LOG_FN_ENTRY((__FUNCTION__));

	PPPD_LOG_INFO(("Reading From File"));
	/* nValue says which all the configuration which we need default setting */
	if(nValue == 0)
	{
		PPPD_LOG_INFO(("Nothing to read from PPPD Default configuration \n"));
		PPPD_LOG_FN_EXIT(0);
		return;
	}

	fp = fopen(PPPD_SERIAL_CONFIG_FILE, "r");
	if(fp == NULL)
	{
		PPPD_LOG_ERROR(("Failed to open the configuration file %s \n",PPPD_SERIAL_CONFIG_FILE));
		PPPD_LOG_FN_EXIT(0);
		return;
	}


	pLine = (char *)PPPD_CLIENT_Alloc(PPPD_DEF_CONFIG_LINE_LEN);
	if(pLine == NULL) 
	{

		PPPD_LOG_ERROR(("Failed to allocate memory of size = %d \n",PPPD_DEF_CONFIG_LINE_LEN));
		fclose(fp);
		PPPD_LOG_FN_EXIT(0);
		return;
	}
	/* Reading each line of the default configuration file */
	while ((read = getline(&pLine, &len, fp)) != -1)
	{
		pLine[strlen(pLine)-1]='\0';

		/* Check if the read line corresponds to TTY Configuration */
		if(pTTYConf && (nValue & IN_TTYCONFIG) && 
				(strcmp(pLine,"PPPD_TTYConfiguration")==0))
		{
			len = PPPD_DEF_CONFIG_LINE_LEN;
			read = getline(&pLine, &len, fp);
			pLine[strlen(pLine)-1]='\0';

			nMaxCnt = atoi(pLine);
			nCnt = 0;
			while(nCnt < nMaxCnt)
			{
				len = PPPD_DEF_CONFIG_LINE_LEN;
				read = getline(&pLine, &len, fp);
				pLine[strlen(pLine)-1]='\0';

				PPPD_LOG_INFO(("PPPD_TTYConfiguration = %s\n",pLine));
				switch(nCnt)
				{
					case 0: pTTYConf->Name = (char*)PPPD_CLIENT_Alloc(read+1);
							if(pTTYConf->Name == NULL)
							{
								PPPD_LOG_ERROR(("Failed to allocate memory of size = %d \n", read+1));
								PPP_DefaultSettings_MEM_CLEANUP;
								return;
							}
							bTTYMem = true;
							strcpy(pTTYConf->Name, pLine);
							break;
					case 1: pTTYConf->StopBits = atoi(pLine);
							break;
					case 2: pTTYConf->Parity = atoi(pLine);
							break;
					case 3: pTTYConf->DataBits = atoi(pLine);
							break;
					case 4: pTTYConf->FlowControl = atoi(pLine);
							break;
					case 5: pTTYConf->XOn = pLine[0];
							break;
					case 6: pTTYConf->XOff = pLine[0];
							break;
					case 7: pTTYConf->ModemLine = atoi(pLine);
							break;
				}
				nCnt++;
			}
			/* Read the end of the current configuration and semicolon in the file */
			len = PPPD_DEF_CONFIG_LINE_LEN;
			read = getline(&pLine, &len, fp);
			pLine[strlen(pLine)-1]='\0';

		}
		/* Check if the read line corresponds to User Configuration */
		else if (pUserConf && (nValue & IN_USERCONFIG) 
				&& (strcmp(pLine, "PPPD_UserConfiguration")==0))
		{
			len = PPPD_DEF_CONFIG_LINE_LEN;
			read = getline(&pLine, &len, fp);
			pLine[strlen(pLine)-1]='\0';
			nMaxCnt = atoi(pLine);
			PPPD_LOG_INFO(("Default Config:PPPD_UserConfiguration = %d Items\n",nMaxCnt));
			nCnt = 0;
			while(nCnt < nMaxCnt)
			{
				len = PPPD_DEF_CONFIG_LINE_LEN;
				read = getline(&pLine, &len, fp);
				pLine[strlen(pLine)-1]='\0';
				PPPD_LOG_INFO(("PPPD_UserConfiguration = %s\n",pLine));
				bUserMem = true;
				switch(nCnt)
				{
					case 0: pUserConf->UserName = (char*)PPPD_CLIENT_ALLOC(read+1);
							if(pUserConf->UserName == NULL)
							{
								PPPD_LOG_ERROR(("Failed to allocate memory of size = %d \n", read+1));
								PPP_DefaultSettings_MEM_CLEANUP;
								return;
							}
							strcpy(pUserConf->UserName,pLine);
							break;
					case 1: pUserConf->AusDomain = (char*)PPPD_CLIENT_ALLOC(read+1);
							if(pUserConf->AusDomain == NULL)
							{
								PPPD_LOG_ERROR(("Failed to allocate memory of size = %d \n", read+1));
								PPP_DefaultSettings_MEM_CLEANUP;
								return;
							}
							strcpy(pUserConf-> AusDomain,pLine);
							break;
					case 2:pUserConf->ChapSecrets = (char*)PPPD_CLIENT_ALLOC(read+1);
						   if(pUserConf->ChapSecrets == NULL)
						   {
							   PPPD_LOG_ERROR(("Failed to allocate memory of size = %d \n", read+1));
							   PPP_DefaultSettings_MEM_CLEANUP;
							   return;
						   }
						   strcpy(pUserConf-> ChapSecrets,pLine);
						   break;
					case 3: pUserConf->PapSecrets = (char*)PPPD_CLIENT_ALLOC(read+1);
							if(pUserConf->PapSecrets == NULL)
							{
								PPPD_LOG_ERROR(("Failed to allocate memory of size = %d \n", read+1));
								PPP_DefaultSettings_MEM_CLEANUP;
								return;
							}
							strcpy(pUserConf->PapSecrets,pLine);
							break;

					case 4: pUserConf->IsFilePath = atoi(pLine);
							break;
				}
				nCnt++;
			}
			/* Read the end of the current configuration and semicolon in the file */
			len = PPPD_DEF_CONFIG_LINE_LEN;
			read = getline(&pLine, &len, fp);
			pLine[strlen(pLine)-1]='\0';
		}
		/* Check if the read line corresponds to PPP Configuration */
		else if(pPPPConf && (nValue & IN_PPPCONFIG) 
				&& (strcmp(pLine, "PPPD_PPPConfiguration")==0))
		{
			len = PPPD_DEF_CONFIG_LINE_LEN;
			read = getline(&pLine, &len, fp);
			pLine[strlen(pLine)-1]='\0';
			nMaxCnt = atoi(pLine);
			nCnt = 0;
			while(nCnt < nMaxCnt)
			{
				len = PPPD_DEF_CONFIG_LINE_LEN;
				read = getline(&pLine, &len, fp);
				pLine[strlen(pLine)-1]='\0';
				PPPD_LOG_INFO(("PPPD_PPPConfiguration = %s\n",pLine));
				switch(nCnt)
				{
					case 0: pPPPConf->Asyncmap = atoi(pLine);
							break;
					case 1: pPPPConf->Compressions = atoi(pLine);
							break;
					case 2: pPPPConf->Debug = atoi(pLine);
							break;
					case 3: pPPPConf->Bytes_nr = atoi(pLine);
							break;
					case 4: pPPPConf->Bytes_nt = atoi(pLine);
							break;
				}
				nCnt++;
			}
			/* Read the end of the current configuration and semicolon in the file */
			len = PPPD_DEF_CONFIG_LINE_LEN;
			read = getline(&pLine, &len, fp);
			pLine[strlen(pLine)-1]='\0';
		}
		/* Check if the read line corresponds to IP Configuration */
		else if(pIPConf && (nValue & IN_IPCONFIG) 
				&& (strcmp(pLine, "PPPD_IPConfiguration")==0))
		{
			len = PPPD_DEF_CONFIG_LINE_LEN;
			read = getline(&pLine, &len, fp);
			pLine[strlen(pLine)-1]='\0';
			nMaxCnt = atoi(pLine);
			nCnt =0;
			while(nCnt < nMaxCnt)
			{
				len = PPPD_DEF_CONFIG_LINE_LEN;
				read = getline(&pLine, &len, fp);
				pLine[strlen(pLine)-1]='\0';
				PPPD_LOG_INFO(("PPPD_IPConfiguration = %s\n",pLine));
				switch(nCnt)
				{
					case 0: pIPConf->MRU = atoi(pLine);
							break;
					case 1: pIPConf->MTU = atoi(pLine);
							break;
					case 2: pIPConf->IPCPOptions = atoi(pLine);
							break;
				}
				nCnt++;
			}
			/* Read the end of the current configuration and semicolon in the file */
			len = PPPD_DEF_CONFIG_LINE_LEN;
			read = getline(&pLine, &len, fp);
			pLine[strlen(pLine)-1]='\0';
		}
		len = PPPD_DEF_CONFIG_LINE_LEN;
	}
	if(pLine != NULL)
	{
		PPPD_CLIENT_Free(pLine);
	}
	PPPD_LOG_FN_EXIT(0);
	return;
}

/**   */
/******************************************************************************************/
/**  @brief PPPD_Init function
  *
  *  @brief Intializes the PPPD Client Component Library
  *
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/
SYSTEM_STATUS PPPD_Init(void)
{
	SYSTEM_STATUS eStatus = PPPD_STATUS_OK;

	SYSTEM_STATUS   lret = PPPD_STATUS_FAILURE;


	/* Initialize the required resources only for the first time */
	if(nClientCount == 0)
	{
		/* Intialize the PPP Client Diag component */
		eStatus = PPPD_client_diaglog_init();
		if(eStatus != PPPD_STATUS_OK)
		{
			PPPD_PRINT_ERROR("PPPD_diaglog_init failed for Client Process \n");
			return PPPD_STATUS_FAILURE;
		}
		PPPD_LOG_FN_ENTRY((__FUNCTION__));
		lret = SYSTEMITC_API_Init();
		if(lret != SYSTEMITC_OK) 
		{
			PPPD_LOG_ERROR(("SYSTEMITC_API_Init failed \n"));
			if(PPPD_client_diaglog_term() != PPPD_STATUS_OK)
			{
				PPPD_LOG_ERROR(("PPPD_diaglog_term failed for Client process "));
			}
			else
			{
				PPPD_PRINT_INFO("PPPD_diaglog_term success for Client process");
			}
			return PPPD_STATUS_FAILURE;
		}
		else 
		{
			PPPD_LOG_INFO(("SYSTEMITC_API_Init Success \n"));
		}
		PPPD_LOG_INFO(("Initialized the Diag Component \n"));
		/* Intialize the mutex to sync the PPP usage counter */
		if(pthread_mutex_init(&usageCountSync, NULL) != 0)
		{
			PPPD_LOG_ERROR(("pthread_mutex_init failed for usageCountSync \n"));
			if(SYSTEMITC_API_Term() != SYSTEMITC_OK) 
			{
				PPPD_LOG_ERROR(("SYSTEMITC_API_Term failed \n"));
			}
			else 
			{
				PPPD_LOG_INFO(("SYSTEMITC_API_Term success \n"));
			}
			if(PPPD_client_diaglog_term() != PPPD_STATUS_OK)
			{
				PPPD_LOG_ERROR(("PPPD_diaglog_term failed for Client process "));
			}
			else
			{
				PPPD_PRINT_INFO("PPPD_diaglog_term success for Client process");
			}

			return PPPD_STATUS_FAILURE;
		}

		PPPD_LOG_INFO(("Initialized the usageCountSync Mutex \n"));
		/* Intialize the mutex to sync the PPP Client */
		if(pthread_mutex_init(&pppClientInfo.threadSync, NULL) != 0)
		{
			PPPD_LOG_ERROR(("pthread_mutex_init failed for threadSync \n"));
			if(pthread_mutex_destroy(&usageCountSync) != 0)
			{
				PPPD_LOG_ERROR(("pthread_mutex_destroy failed for usageCountSync \n"));
			}
			else
			{
				PPPD_LOG_INFO(("pthread_mutex_destroy success for usageCountSync \n"));
			}
			if(SYSTEMITC_API_Term() != SYSTEMITC_OK) 
			{
				PPPD_LOG_ERROR(("SYSTEMITC_API_Term failed \n"));
			}
			else 
			{
				PPPD_LOG_INFO(("SYSTEMITC_API_Term success \n"));
			}		
			if(PPPD_client_diaglog_term() != PPPD_STATUS_OK)
			{
				PPPD_LOG_ERROR(("PPPD_diaglog_term failed for Client process "));
			}
			else
			{
				PPPD_PRINT_INFO("PPPD_diaglog_term success for Client process");
			}

			return PPPD_STATUS_FAILURE;
		}

		PPPD_LOG_INFO(("Initialized the threadSync Mutex \n"));
		/* Initialize SSM client */
		eStatus = SSM_API_Init();
		if(eStatus != SSM_STATUS_OK)
		{
			PPPD_LOG_ERROR(("SSM_API_Init failed for Client Process \n"));
			if(pthread_mutex_destroy(&pppClientInfo.threadSync) != 0)
			{
				PPPD_LOG_ERROR(("pthread_mutex_destroy failed for threadSync \n"));
			}
			else
			{
				PPPD_LOG_INFO(("pthread_mutex_destroy success for threadSync \n"));
			}
			if(pthread_mutex_destroy(&usageCountSync) != 0)
			{
				PPPD_LOG_ERROR(("pthread_mutex_destroy failed for usageCountSync \n"));
			}
			else
			{
				PPPD_LOG_INFO(("pthread_mutex_destroy success for usageCountSync \n"));
			}
			if(SYSTEMITC_API_Term() != SYSTEMITC_OK) 
			{
				PPPD_LOG_ERROR(("SYSTEMITC_API_Term failed \n"));
			}
			else 
			{
				PPPD_LOG_INFO(("SYSTEMITC_API_Term success \n"));
			}	
			if(PPPD_client_diaglog_term() != PPPD_STATUS_OK)
			{
				PPPD_LOG_ERROR(("PPPD_diaglog_term failed for Client process "));
			}
			else
			{
				PPPD_PRINT_INFO("PPPD_diaglog_term success for Client process");
			}

			return PPPD_STATUS_FAILURE;

		}

		PPPD_LOG_INFO(("SSM_API_Init Success  \n"));
		/* Read the Memory Configuration File and Initialize the Memory Resources */
		eStatus = PPPD_client_memman_init();
		if(eStatus != PPPD_STATUS_OK)
		{
			PPPD_LOG_ERROR(("PPPD_memman_init failed \n"));
			if(SSM_API_Term() != SSM_STATUS_OK)
			{
				PPPD_LOG_ERROR(("SSM_API_Term failed for Client process \n"));
			}
			else
			{
				PPPD_LOG_INFO(("SSM_API_Term success for Client process \n"));
			}
			if(pthread_mutex_destroy(&pppClientInfo.threadSync) != 0)
			{
				PPPD_LOG_ERROR(("pthread_mutex_destroy failed for threadSync \n"));
			}
			else
			{
				PPPD_LOG_INFO(("pthread_mutex_destroy success for threadSync \n"));
			}
			if(pthread_mutex_destroy(&usageCountSync) != 0)
			{
				PPPD_LOG_ERROR(("pthread_mutex_destroy failed for usageCountSync \n"));
			}
			else
			{
				PPPD_LOG_INFO(("pthread_mutex_destroy success for usageCountSync \n"));
			}
			if(SYSTEMITC_API_Term() != SYSTEMITC_OK) 
			{
				PPPD_LOG_ERROR(("SYSTEMITC_API_Term failed \n"));
			}
			else 
			{
				PPPD_LOG_INFO(("SYSTEMITC_API_Term success \n"));
			}	
			if(PPPD_client_diaglog_term() != PPPD_STATUS_OK)
			{
				PPPD_LOG_ERROR(("PPPD_diaglog_term failed for Client process "));
			}
			else
			{
				PPPD_PRINT_INFO("PPPD_diaglog_term success for Client process");
			}

			return PPPD_STATUS_FAILURE;
		}

		PPPD_LOG_INFO(("PPPD_memman_init Success  \n"));
		/* Intialize the Client Side IPC Connection */
		eStatus = PPPD_CLIENT_ipc_init(&pppClientInfo.ipc_connection_handle);
		if(eStatus != PPPD_STATUS_OK)
		{
			PPPD_LOG_ERROR(("PPPD_CLIENT_ipc_init failed\n"));
			if(PPPD_client_memman_term() != PPPD_STATUS_OK)
			{
				PPPD_LOG_ERROR(("PPPD_memman_term failed for Client process \n"));
			}
			else
			{
				PPPD_LOG_INFO(("PPPD_memman_term successfor Client process \n"));
			}
			if(SSM_API_Term() != SSM_STATUS_OK)
			{
				PPPD_LOG_ERROR(("SSM_API_Term failed for Client process \n"));
			}
			else
			{
				PPPD_LOG_INFO(("SSM_API_Term success for Client process \n"));
			}
			if(pthread_mutex_destroy(&pppClientInfo.threadSync) != 0)
			{
				PPPD_LOG_ERROR(("pthread_mutex_destroy failed for threadSync \n"));
			}
			else
			{
				PPPD_LOG_INFO(("pthread_mutex_destroy success for threadSync \n"));
			}
			if(pthread_mutex_destroy(&usageCountSync) != 0)
			{
				PPPD_LOG_ERROR(("pthread_mutex_destroy failed for usageCountSync \n"));
			}
			else
			{
				PPPD_LOG_INFO(("pthread_mutex_destroy success for usageCountSync \n"));
			}
			if(SYSTEMITC_API_Term() != SYSTEMITC_OK) 
			{
				PPPD_LOG_ERROR(("SYSTEMITC_API_Term failed \n"));
			}
			else 
			{
				PPPD_LOG_INFO(("SYSTEMITC_API_Term success \n"));
			}
			if(PPPD_client_diaglog_term() != PPPD_STATUS_OK)
			{
				PPPD_LOG_ERROR(("PPPD_diaglog_term failed for Client process "));
			}
			else
			{
				PPPD_PRINT_INFO("PPPD_diaglog_term success for Client process");
			}
			return PPPD_STATUS_FAILURE;

		}
		pppClientInfo.dlist_head = NULL;
		pppClientInfo.IsInit = true;
		eStatus = PPPD_STATUS_OK;
	}

	/* Update the PPP Client Count */
	pthread_mutex_lock(&usageCountSync);
	PPPD_PRINT_INFO("nClientCount = %d \n", nClientCount);
	nClientCount++;
	PPPD_PRINT_INFO("nClientCount = %d \n", nClientCount);
	pthread_mutex_unlock(&usageCountSync);
	return eStatus;

}

/******************************************************************************************/
/**  @brief PPPD_Term function
  *
  *  @brief Terminates the PPPD Client Component Library
  *
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/
SYSTEM_STATUS PPPD_Term(void)
{
	if(pppClientInfo.IsInit == false)
	{
		PPPD_PRINT_ERROR(("PPPD Client is not initialised "));
		return	PPPD_STATUS_FAILURE;
	}
	PPPD_LOG_FN_ENTRY((__FUNCTION__));

	/* Decrement the client count */
	pthread_mutex_lock(&usageCountSync);
	PPPD_LOG_INFO(("nClientCount = %d \n", nClientCount));
	nClientCount--;
	PPPD_LOG_INFO(("nClientCount = %d \n", nClientCount));
	pthread_mutex_unlock(&usageCountSync);

	/* Free the Client Resources allocated if the count is 0 */
	if(nClientCount == 0)
	{
		PPPD_LOG_INFO((" Client Library Cleanup... \n"));
		if(PPPD_CLIENT_ipc_term(pppClientInfo.ipc_connection_handle) != PPPD_STATUS_OK)
		{
			PPPD_LOG_ERROR(("PPPD_CLIENT_ipc_term failed \n"));
		}
		else
		{
			PPPD_LOG_INFO(("PPPD_CLIENT_ipc_term success \n"));
		}
		if(PPPD_client_memman_term() != PPPD_STATUS_OK)
		{
			PPPD_LOG_ERROR(("PPPD_memman_term failed for Client process \n"));
		}
		else
		{
			PPPD_LOG_INFO(("PPPD_memman_term successfor Client process \n"));
		}
		if(SSM_API_Term() != SSM_STATUS_OK)
		{
			PPPD_LOG_ERROR(("SSM_API_Term failed for Client process \n"));
		}
		else
		{
			PPPD_LOG_INFO(("SSM_API_Term success for Client process \n"));
		}
		if(pthread_mutex_destroy(&pppClientInfo.threadSync) != 0)
		{
			PPPD_LOG_ERROR(("pthread_mutex_destroy failed for threadSync \n"));
		}
		else
		{
			PPPD_LOG_INFO(("pthread_mutex_destroy success for threadSync \n"));
		}
		if(pthread_mutex_destroy(&usageCountSync) != 0)
		{
			PPPD_LOG_ERROR(("pthread_mutex_destroy failed for usageCountSync \n"));
		}
		else
		{
			PPPD_LOG_INFO(("pthread_mutex_destroy success for usageCountSync \n"));
		}
		if(SYSTEMITC_API_Term() != SYSTEMITC_OK) 
		{
			PPPD_LOG_ERROR(("SYSTEMITC_API_Term failed \n"));
		}
		else 
		{
			PPPD_LOG_INFO(("SYSTEMITC_API_Term success \n"));
		}
		if(PPPD_client_diaglog_term() != PPPD_STATUS_OK)
		{
			PPPD_LOG_ERROR(("PPPD_diaglog_term failed for Client process "));
		}
		else
		{
			PPPD_PRINT_INFO("PPPD_diaglog_term success for Client process ");
		}
		pppClientInfo.IsInit = false;
	}
	PPPD_LOG_FN_EXIT((PPPD_STATUS_OK));
	return PPPD_STATUS_OK;
}

/** */
/******************************************************************************************/
/**  @brief PPPD_GetVersionString function
  *
  *  @brief Retrieves the PPPD Client Component Version
  *
  *  @param[in]  pStaticVersionString		a pointer to version string
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/
SYSTEM_STATUS PPPD_GetVersionString(char *pStaticVersionString)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	if(pStaticVersionString)
	{
		char pppd_version[PPPD_VERSION_NUM_LEN] = {0};
		if(PPPD_PATCH_VERSION == 0)
		{
			sprintf(pppd_version, "%d.%d.%d", PPPD_MAJOR_VERSION, PPPD_MEDIUM_VERSION, PPPD_MINOR_VERSION);
		}
		else
		{
			char patch_no[PATCH_NUMBER_LEN] = {0};
			int index = 0;
			int aindex = 0;
			for(index = 1;index<PPPD_PATCH_VERSION; index++)
			{	
				sprintf(&patch_no[aindex], "p%d+",index);
				aindex += 3;
			}
			sprintf(&patch_no[aindex], "p%d",index);

			snprintf(pppd_version, PPPD_VERSION_NUM_LEN, "%d.%d.%d-%s", 
					PPPD_MAJOR_VERSION, PPPD_MEDIUM_VERSION, PPPD_MINOR_VERSION, patch_no);
		}
		CREATE_VERSION_STRING(PPPD_NAME, PPPD_DATE, pppd_version, pStaticVersionString);
		PPPD_LOG_INFO(("Version String = %s \n", pStaticVersionString));

		return PPPD_STATUS_OK;
	}
	else
	{
		return PPPD_STATUS_FAILURE;
	}
}

/******************************************************************************************/
/**  @brief PPPD_Open function
  *
  *  @brief Opens the PPP Connection
  *
  *  @param[in]  cptTTYConf		a pointer to PPPD_TTYConfiguration
  *  @param[in]  cptChatConf		a pointer to PPPD_ChatConfiguration
  *  @param[in]  cptUserConf		a pointer to PPPD_UserConfiguration
  *  @param[in]  cptPPPConf  		a pointer to PPPD_PPPConfiguration
  *  @param[in]  cptIPConf		a pointer to PPPD_IPConfiguration
  *  @param[in]  ptAppConf		a pointer to PPPD_AppConfiguration
  *  @param[in]  ptProgressCB  		a pointer to PPPD_ProgressCB
  *  @param[in]  ptPhoneNums		a pointer to PPPD_PhoneNumbers
  *  @param[in]  minBaudRate		minimum baudreate
  *  @param[in]  maxBaudRate		maximum baudrate
  *  @param[in]  timeout		timeout value
  *  @param[in]  interfaceName		PPPD interface name of type PPPD_IfName
  *  @param[out] void
  *  @return PPPD_STATUS_OK if successful else PPPD_STATUS_FAILURE
  */
/******************************************************************************************/
#define PPPD_OPEN_MEM_CLEANUP  \
				if(nValue & IN_TTYCONFIG)\
				{\
					if(ptTTYConf != NULL)\
					{\
						if(ptTTYConf->Name != NULL)\
							PPPD_CLIENT_FREE(ptTTYConf->Name);\
						PPPD_CLIENT_FREE(ptTTYConf);\
					}\
				}\
				if(nValue & IN_USERCONFIG)\
				{\
					if(ptUserConf != NULL)\
					{\
						if(ptUserConf->UserName)\
							PPPD_CLIENT_FREE(ptUserConf->UserName);\
						if(ptUserConf->AusDomain)\
							PPPD_CLIENT_FREE(ptUserConf->AusDomain);\
						if(ptUserConf->ChapSecrets)\
							PPPD_CLIENT_FREE(ptUserConf->ChapSecrets);\
						if(ptUserConf->PapSecrets)\
							PPPD_CLIENT_FREE(ptUserConf->PapSecrets);\
						PPPD_CLIENT_FREE(ptUserConf);\
					}\
				}\
				if(nValue & IN_PPPCONFIG)\
				{\
					if(ptPPPConf != NULL)\
						PPPD_CLIENT_FREE(ptPPPConf);\
				}\
				if(nValue & IN_IPCONFIG)\
				{\
					if(ptIPConf != NULL)\
						PPPD_CLIENT_FREE(ptIPConf);\
				}
				

SYSTEM_STATUS PPPD_Open(const PPPD_TTYConfiguration  *cptTTYConf,
                        const PPPD_ChatConfiguration *cptChatConf,
                        const PPPD_UserConfiguration *cptUserConf,
                        const PPPD_PPPConfiguration  *cptPPPConf,
                        const PPPD_IPConfiguration   *cptIPConf,
                        const PPPD_AppConfiguration  *ptAppConf,
                        const PPPD_ProgressCB        *ptProgressCB,
                        const PPPD_PhoneNumbers      *ptPhoneNums,
                        PPPD_Baudrate                 minBaudRate,
                        PPPD_Baudrate                 maxBaudRate,
                        uint32_t                      timeout,
                        PPPD_IfName                   interfaceName)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));

	if(pppClientInfo.IsInit == false)
	{
		PPPD_PRINT_ERROR(("PPPD Client is not initialised "));
		return	PPPD_STATUS_FAILURE;
	}
	if(ptAppConf == NULL ||	ptPhoneNums == NULL)
	{
		PPPD_LOG_ERROR(("ptAppConf = %p, ptPhoneNums = %p \n", \
					ptAppConf, ptPhoneNums));
		PPPD_LOG_FN_EXIT((PPPD_STATUS_INVALID_OPTIONS));
		return PPPD_STATUS_INVALID_OPTIONS;
	}
	uint32_t nCount = 0;
	PPPD_LOG_INFO(("ptPhoneNums->NbPhoneNumbers = %d \n", ptPhoneNums->NbPhoneNumbers));

	while(nCount < ptPhoneNums->NbPhoneNumbers)
	{
		if(ptPhoneNums->PhoneNumber == NULL)
		{
			PPPD_LOG_ERROR(("ptPhoneNums->PhoneNumber is NULL \n"));
			PPPD_LOG_FN_EXIT((PPPD_STATUS_INVALID_OPTIONS));
			return PPPD_STATUS_INVALID_OPTIONS;
		}

		char *pTempPhone = ptPhoneNums->PhoneNumber[nCount];
		if(pTempPhone == NULL)
		{
			PPPD_LOG_ERROR(("ptPhoneNums->PhoneNumber[%d] = %p \n", nCount, ptPhoneNums->PhoneNumber[nCount]));
			PPPD_LOG_FN_EXIT((PPPD_STATUS_INVALID_OPTIONS));
			return PPPD_STATUS_INVALID_OPTIONS;
		}
		else 
		{
			PPPD_LOG_INFO(("Pointer ptPhoneNums->PhoneNumber[%d] = %p, Number = %s \n", \
						nCount, ptPhoneNums->PhoneNumber[nCount], (char *)ptPhoneNums->PhoneNumber[nCount]));
		}
		nCount++;
	}

	PPPD_LOG_INFO((" Trying to Lock the mutex \n"));
	if(pthread_mutex_lock(&pppClientInfo.threadSync) != 0)
	{
		PPPD_LOG_ERROR(("pthread_mutex_lock failed for threadSync \n"));
		PPPD_LOG_FN_EXIT((PPPD_STATUS_FAILURE));
		return PPPD_STATUS_FAILURE;
	}
	else
	{
		PPPD_LOG_INFO(("pthread_mutex_lock success for threadSync \n"));
	}
	PPPD_TTYConfiguration *ptTTYConf;
	PPPD_UserConfiguration *ptUserConf;
	PPPD_PPPConfiguration *ptPPPConf;
	PPPD_IPConfiguration *ptIPConf;

	SYSTEM_STATUS eStatus;

	ptTTYConf = (PPPD_TTYConfiguration *) cptTTYConf;
	ptUserConf = (PPPD_UserConfiguration *)cptUserConf;
	ptPPPConf = (PPPD_PPPConfiguration *)cptPPPConf;
	ptIPConf = (PPPD_IPConfiguration *)cptIPConf;
	uint32_t nValue = 0;
	if(ptTTYConf == NULL)
	{
		PPPD_LOG_INFO(("ptTTYConf is NULL, Default Configuration to be read \n"));
		ptTTYConf = (PPPD_TTYConfiguration*)PPPD_CLIENT_ALLOC(sizeof(PPPD_TTYConfiguration));
		if(ptTTYConf == NULL) 
		{
			PPPD_LOG_ERROR(("Failed to allocate memory of size = %d \n", sizeof(PPPD_TTYConfiguration)));
			PPPD_OPEN_MEM_CLEANUP;
			if(pthread_mutex_unlock(&pppClientInfo.threadSync) != 0)
			{
				PPPD_LOG_ERROR(("pthread_mutex_unlock failed for threadSync \n"));
			}
			else
			{
				PPPD_LOG_INFO(("pthread_mutex_unlock success for threadSync \n"));
			} 
			return PPPD_STATUS_FAILURE;
		}

		nValue = nValue | IN_TTYCONFIG;
	}
	if(ptUserConf == NULL)
	{
		PPPD_LOG_INFO(("ptUserConf is NULL, Default Configuration to be read \n"));
		ptUserConf= (PPPD_UserConfiguration*)PPPD_CLIENT_ALLOC(sizeof(PPPD_UserConfiguration));
		if(ptUserConf == NULL)
		{
			PPPD_LOG_ERROR(("Failed to allocate memory of size = %d \n", sizeof(PPPD_UserConfiguration)));
			PPPD_OPEN_MEM_CLEANUP; 
			if(pthread_mutex_unlock(&pppClientInfo.threadSync) != 0)
			{
				PPPD_LOG_ERROR(("pthread_mutex_unlock failed for threadSync \n"));
			}
			else
			{
				PPPD_LOG_INFO(("pthread_mutex_unlock success for threadSync \n"));
			} 
			return PPPD_STATUS_FAILURE;
		}
		nValue = nValue | IN_USERCONFIG;
	}
	if(ptPPPConf == NULL)
	{
		PPPD_LOG_INFO(("ptPPPConf is NULL, Default Configuration to be read \n"));
		ptPPPConf=(PPPD_PPPConfiguration*)PPPD_CLIENT_ALLOC(sizeof(PPPD_PPPConfiguration));
		if(ptPPPConf == NULL)
		{
			PPPD_LOG_ERROR(("Failed to allocate memory of size = %d \n", sizeof(PPPD_PPPConfiguration)));
			PPPD_OPEN_MEM_CLEANUP; 
			if(pthread_mutex_unlock(&pppClientInfo.threadSync) != 0)
			{
				PPPD_LOG_ERROR(("pthread_mutex_unlock failed for threadSync \n"));
			}
			else
			{
				PPPD_LOG_INFO(("pthread_mutex_unlock success for threadSync \n"));
			} 
			return PPPD_STATUS_FAILURE;
		}
		nValue = nValue | IN_PPPCONFIG;
	}
	if(ptIPConf == NULL)
	{
		PPPD_LOG_INFO(("ptIPConf is NULL, Default Configuration to be read \n"));
		ptIPConf =(PPPD_IPConfiguration*)PPPD_CLIENT_ALLOC(sizeof(PPPD_IPConfiguration));
		if(ptIPConf == NULL)
		{
			PPPD_LOG_ERROR(("Failed to allocate memory of size = %d \n", sizeof(PPPD_IPConfiguration)));
			PPPD_OPEN_MEM_CLEANUP; 
			if(pthread_mutex_unlock(&pppClientInfo.threadSync) != 0)
			{
				PPPD_LOG_ERROR(("pthread_mutex_unlock failed for threadSync \n"));
			}
			else
			{
				PPPD_LOG_INFO(("pthread_mutex_unlock success for threadSync \n"));
			} 
			return PPPD_STATUS_FAILURE;
		}
		nValue = nValue | IN_IPCONFIG;
	}

	PPPD_LOG_INFO(("Reading from Configuration file... \n"));

	/* Read missing configuration parameters from PPP Default configurations file */
	if(nValue)
	{
		Read_PPP_DefaultSettings(ptTTYConf, ptUserConf, ptPPPConf, ptIPConf, nValue);
	}

	PPPD_LOG_INFO(("Validating the parameters .... \n"));
	/* Validate the parameters sent by application and if taken from configuration file */
	eStatus = Validate_PPP_Params(ptTTYConf, ptUserConf,
			(PPPD_ProgressCB *)ptProgressCB, (PPPD_PhoneNumbers *)ptPhoneNums,
			minBaudRate, maxBaudRate);
	if(eStatus != PPPD_STATUS_OK)
	{
		PPPD_LOG_ERROR(("Validate_pppd_open_param failed \n"));
		PPPD_OPEN_MEM_CLEANUP; 
		if(pthread_mutex_unlock(&pppClientInfo.threadSync) != 0)
		{
			PPPD_LOG_ERROR(("pthread_mutex_unlock failed for threadSync \n"));
		}
		else
		{
			PPPD_LOG_INFO(("pthread_mutex_unlock success for threadSync \n"));
		} 
		return PPPD_STATUS_FAILURE;
	}

	PPPD_itc_info itc_info;
	PPPD_LOG_INFO(("Creating PPPD_itc_init \n"));
	if(PPPD_client_itc_init(&itc_info) != PPPD_STATUS_OK)
	{
		PPPD_LOG_ERROR(("PPPD_itc_init failed \n"));
		eStatus = PPPD_STATUS_FAILURE;
		PPPD_OPEN_MEM_CLEANUP;
		if(pthread_mutex_unlock(&pppClientInfo.threadSync) != 0)
		{
			PPPD_LOG_ERROR(("pthread_mutex_unlock failed for threadSync \n"));
		}
		else
		{
			PPPD_LOG_INFO(("pthread_mutex_unlock success for threadSync \n"));
		} 
		return PPPD_STATUS_FAILURE;
	}
	else
	{
		PPPD_LOG_INFO(("PPPD_itc_init success \n"));
	}

	IPC_MessageId msg_id;
	msg_id  = (IPC_MessageId)itc_info.itc_handle;
	PPPD_CLIENT_Msg clt_msg;
	clt_msg.ClientOpenMsg.type = PPPD_OPEN;

	/* If the TTY Configurations are DONT CARE, then resetting to minimum value */
	/* If the Baudrate Configuration is DONT CARE, this will be taken care of in MM Client*/
	if(ptTTYConf->StopBits == PPPD_STOP_BITS_DON_T_CARE)
	{
		ptTTYConf->StopBits = PPPD_STOP_BITS_1;
		PPPD_LOG_INFO(("PPPD_STOP_BITS_DON_T_CARE: Reset to %d \n",ptTTYConf->StopBits));
	}
	if(ptTTYConf->Parity == PPPD_PARITY_DON_T_CARE)
	{
		ptTTYConf->Parity = PPPD_PARITY_NONE;
		PPPD_LOG_INFO(("PPPD_PARITY_DON_T_CARE: Reset to %d \n",ptTTYConf->Parity));
	}
	if(ptTTYConf->DataBits == PPPD_DATA_BITS_DON_T_CARE)
	{
		ptTTYConf->DataBits = PPPD_DATA_BITS_8;
		PPPD_LOG_INFO(("PPPD_DATA_BITS_DON_T_CARE: Reset to %d \n",ptTTYConf->DataBits));
	}

	strcpy(clt_msg.ClientOpenMsg.TTYName, ptTTYConf->Name);
	PPPD_LOG_INFO(("ptTTYConf.Name %s \n",clt_msg.ClientOpenMsg.TTYName));

	memcpy(&clt_msg.ClientOpenMsg.ptTTYConf, ptTTYConf, sizeof(PPPD_TTYConfiguration));

	strcpy(clt_msg.ClientOpenMsg.AuthInfo.UserName, ptUserConf->UserName);
	strcpy(clt_msg.ClientOpenMsg.AuthInfo.AusDomain, ptUserConf->AusDomain);
	strcpy(clt_msg.ClientOpenMsg.AuthInfo.ChapSecrets, ptUserConf->ChapSecrets);
	strcpy(clt_msg.ClientOpenMsg.AuthInfo.PapSecrets, ptUserConf->PapSecrets);
	clt_msg.ClientOpenMsg.AuthInfo.IsFilePath = ptUserConf->IsFilePath;
	PPPD_LOG_INFO(("AuthInfo.UserName %s \n",clt_msg.ClientOpenMsg.AuthInfo.UserName));
	PPPD_LOG_INFO(("AuthInfo.ChapSecrets %s \n",clt_msg.ClientOpenMsg.AuthInfo.ChapSecrets));
	PPPD_LOG_INFO(("AuthInfo.PapSecrets %s \n",clt_msg.ClientOpenMsg.AuthInfo.PapSecrets));

	memcpy(&clt_msg.ClientOpenMsg.ptPPPConf, ptPPPConf,sizeof(PPPD_PPPConfiguration));
	memcpy(&clt_msg.ClientOpenMsg.ptIPConf, ptIPConf,sizeof(PPPD_IPConfiguration));
	memcpy(&clt_msg.ClientOpenMsg.ptAppConf, ptAppConf, sizeof(PPPD_AppConfiguration));
	PPPD_OPEN_MEM_CLEANUP; 
	/*progresscb structure */
	PPPD_ProgressCB* progresscb = NULL;
	if(ptProgressCB != NULL)
	{
		/*allocate the memory and copy the structure pointer */
		progresscb = PPPD_CLIENT_ALLOC(sizeof(PPPD_ProgressCB));
		if(progresscb == NULL)
		{
			PPPD_LOG_ERROR(("progresscb memory alloc fails"));
		}
		else
		{
			PPPD_LOG_INFO(("progresscb memory alloc success"));
			memcpy(progresscb, ptProgressCB, sizeof(PPPD_ProgressCB));

		}	
		clt_msg.ClientOpenMsg.ptProgressCb = (uint32_t)progresscb;
	}
	else
	{
		clt_msg.ClientOpenMsg.ptProgressCb = 0;
	}

	PPPD_LOG_INFO(("Count of Phone Numbers = %d \n",ptPhoneNums->NbPhoneNumbers));
	clt_msg.ClientOpenMsg.NumList.NbPhoneNumbers = ptPhoneNums->NbPhoneNumbers;
	clt_msg.ClientOpenMsg.NumList.DialType = ptPhoneNums->DialType;
	for(nCount = 0; nCount <ptPhoneNums->NbPhoneNumbers; nCount++)
	{
		strcpy(clt_msg.ClientOpenMsg.NumList.PhoneNumber[nCount],ptPhoneNums->PhoneNumber[nCount]);
		PPPD_LOG_INFO(("PhoneNumber[%d] = %s\n",nCount, clt_msg.ClientOpenMsg.NumList.PhoneNumber[nCount]));
	}

	PPPD_LOG_INFO(("minBaudRate = %d, maxBaudRate = %d \n",minBaudRate, maxBaudRate));
	clt_msg.ClientOpenMsg.minBaudRate = minBaudRate;
	clt_msg.ClientOpenMsg.maxBaudRate =  maxBaudRate;
	clt_msg.ClientOpenMsg.timeout = timeout;

	PPPD_LOG_INFO(("IPC_CLIENT_SEND: Open Message, Type = %d \n", clt_msg.ClientOpenMsg.type));
	eStatus = IPC_CLIENT_Send(pppClientInfo.ipc_connection_handle, msg_id,
			(uint8_t* )&clt_msg, sizeof(PPPD_CLIENT_Msg));


	PPPD_ITCMsg itc_msg;
	if(eStatus == IPC_CLIENT_STATUS_OK)
	{
		PPPD_LOG_INFO(("IPC_CLENT_SEND success... Waiting for response from Server itc_info.itc_handle %x",itc_info.itc_handle));
		uint32_t nMsgSize = sizeof(PPPD_ITCMsg);
		eStatus = PPPD_client_itc_receive(&itc_info, 
				&itc_msg, 
				nMsgSize, 
				SYSTEMITC_API_PEND_FOREVER);
	}
	if(!SYSTEM_STATUS_IS_OK(eStatus))
	{
		PPPD_LOG_ERROR(("IPC_CLIENT_Send/Recieve fails \n"));
		if(PPPD_client_itc_destroy(&itc_info) != PPPD_STATUS_OK)
		{
			PPPD_LOG_ERROR(("PPPD_itc_destroy failed \n"));
		}
		else
		{
			PPPD_LOG_INFO(("PPPD_itc_destroy success \n"));
		}
		if(pthread_mutex_unlock(&pppClientInfo.threadSync) != 0)
		{
			PPPD_LOG_ERROR(("pthread_mutex_unlock failed for threadSync \n"));
		}
		else
		{
			PPPD_LOG_INFO(("pthread_mutex_unlock success for threadSync \n"));
		}
		if(progresscb) {
			PPPD_CLIENT_FREE(progresscb);
		}
		PPPD_LOG_FN_EXIT((PPPD_STATUS_FAILURE));
		return PPPD_STATUS_FAILURE;
	}
	PPPD_LOG_INFO(("PPPD_itc_receive success \n "));

	PPPD_SERVER_OpenMsg* open_msg;
	open_msg = itc_msg.recv_msg;
	if(open_msg->ret_status != PPPD_STATUS_OK)
	{
		PPPD_LOG_ERROR(("PPPD Server Process returned Open Failure \n"));
		if(progresscb)
			PPPD_CLIENT_FREE(progresscb);
		eStatus =  open_msg->ret_status;
	}
	else
	{
		PPPD_LOG_INFO(("PPPD Server Process returned Open Success, with interface name = %s \n", open_msg->interfaceName));
		PPPD_CLIENT_DeviceInterface interface_info;
		strcpy(interface_info.interface_name, open_msg->interfaceName);
		interface_info.progress_info = (PPPD_ProgressCB *)progresscb;

		PPPD_LOG_INFO(("PPPD Client listhead = %p\n", pppClientInfo.dlist_head));
		/* Add client to Linked List */
		eStatus = PPPD_AddListNode(&pppClientInfo.dlist_head, &interface_info);
		if(eStatus == PPPD_STATUS_OK)
		{
			PPPD_LOG_INFO(("PPPD Client listhead=%p name=%s\n", pppClientInfo.dlist_head, pppClientInfo.dlist_head->interface_name));

			strcpy((char *)pppClientInfo.component_name, (char *)PPPD_NAME);
			strcpy((char *)interfaceName, interface_info.interface_name);
			PPPD_LOG_INFO(("PPPD_Open Success, with interface name = %s \n", interfaceName));
			eStatus =  PPPD_STATUS_OK;
		}
		else
		{
			PPPD_LOG_ERROR(("PPPD_AddListNode failed \n"));
			eStatus = PPPD_STATUS_FAILURE;
		}
	}
	/* Free the message pointer allocated by client ipc */
	PPPD_CLIENT_FREE(open_msg);

	if(PPPD_client_itc_destroy(&itc_info) != PPPD_STATUS_OK)
	{
		PPPD_LOG_ERROR(("PPPD_itc_destroy failed \n"));
	}
	else
	{
		PPPD_LOG_INFO(("PPPD_itc_destroy success \n"));
	}
	if(pthread_mutex_unlock(&pppClientInfo.threadSync) != 0)
	{
		PPPD_LOG_ERROR(("pthread_mutex_unlock failed for threadSync \n"));
	}
	else
	{
		PPPD_LOG_INFO(("pthread_mutex_unlock success for threadSync \n"));
	}
	PPPD_LOG_FN_EXIT((eStatus));
	return eStatus;
}

/** */
/******************************************************************************************/
/**  @brief PPPD_Close function
  *
  *  @brief Closes the PPP Connection
  *
  *  @param[in]  interfaceName		pppd interface name
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/
SYSTEM_STATUS PPPD_Close(PPPD_IfName interfaceName)
{
	if(pppClientInfo.IsInit == false)
	{
		PPPD_PRINT_ERROR(("PPPD Client is not initialised "));
		return	PPPD_STATUS_FAILURE;
	}
	PPPD_LOG_FN_ENTRY((__FUNCTION__));

	if(pthread_mutex_lock(&pppClientInfo.threadSync) != 0)
	{
		PPPD_LOG_ERROR(("pthread_mutex_lock failed for threadSync \n"));
		PPPD_LOG_FN_EXIT((PPPD_STATUS_FAILURE));
		return PPPD_STATUS_FAILURE;
	}

	PPPD_LOG_INFO(("Set modem connection status to closing\n"));
	MODEM_SetConnectionStatus(MODEM_CONN_STATUS_CLOSING);

	
	PPPD_itc_info itc_info;
	if(PPPD_client_itc_init(&itc_info) != PPPD_STATUS_OK)
	{
		PPPD_LOG_ERROR(("PPPD_itc_init failed \n"));
		if(pthread_mutex_unlock(&pppClientInfo.threadSync) != 0)
		{
			PPPD_LOG_ERROR(("pthread_mutex_unlock failed for threadSync \n"));
		}
		else
		{
			PPPD_LOG_INFO(("pthread_mutex_unlock success for threadSync \n"));
		}
		PPPD_LOG_FN_EXIT((PPPD_STATUS_FAILURE));
		
		PPPD_LOG_INFO(("Set modem connection status to idle\n"));
		MODEM_SetConnectionStatus(MODEM_CONN_STATUS_IDLE);
		return PPPD_STATUS_FAILURE;
	}
	else
	{
		PPPD_LOG_INFO(("PPPD_itc_init success \n"));
	}

	IPC_MessageId msg_id;
	msg_id  = (IPC_MessageId)itc_info.itc_handle;

	PPPD_CLIENT_Msg clt_msg;
	clt_msg.ClientOpenMsg.type = PPPD_CLOSE;
	strcpy(clt_msg.ClientCloseMsg.interfaceName, interfaceName);
	PPPD_LOG_INFO(("Application Interface name = %s \n", interfaceName));

	PPPD_LOG_INFO(("IPC_CLIENT_SEND: Close Message pppClientInfo.ipc_connection_handle %x\n ",pppClientInfo.ipc_connection_handle));
	SYSTEM_STATUS eStatus;
	eStatus = IPC_CLIENT_Send(pppClientInfo.ipc_connection_handle, msg_id,
			(uint8_t*)&clt_msg, sizeof(PPPD_CLIENT_Msg));
	PPPD_ITCMsg itc_msg;
	if(eStatus == IPC_CLIENT_STATUS_OK)
	{
		PPPD_LOG_INFO(("IPC_CLENT_SEND success... Waiting for response from Server  itc_info->itc_handle  %x\n",itc_info.itc_handle));
		uint32_t nMsgSize = sizeof(PPPD_ITCMsg);
		eStatus = PPPD_client_itc_receive(&itc_info, 
				&itc_msg, 
				nMsgSize, 
				SYSTEMITC_API_PEND_FOREVER);
		
	 PPPD_LOG_INFO(("IPC_CLENT_SEND success... after receiving message"));

	}

	if(!SYSTEM_STATUS_IS_OK(eStatus))
	{
		PPPD_LOG_ERROR(("IPC_CLENT_SEND/RECIEVE failed \n"));
		if(PPPD_client_itc_destroy(&itc_info) != PPPD_STATUS_OK)
		{
			PPPD_LOG_ERROR(("PPPD_itc_destroy failed \n"));
		}
		else
		{
			PPPD_LOG_INFO(("PPPD_itc_destroy success \n"));
		}
		if(pthread_mutex_unlock(&pppClientInfo.threadSync) != 0)
		{
			PPPD_LOG_ERROR(("pthread_mutex_unlock failed for threadSync \n"));
		}
		else
		{
			PPPD_LOG_INFO(("pthread_mutex_unlock success for threadSync \n"));
		}
		PPPD_LOG_FN_EXIT((PPPD_STATUS_FAILURE));
		PPPD_LOG_INFO(("Set modem connection status to idle\n"));
		MODEM_SetConnectionStatus(MODEM_CONN_STATUS_IDLE);

		return PPPD_STATUS_FAILURE;
	}

	PPPD_LOG_INFO(("PPPD_itc_receive success \n"));

	PPPD_SERVER_CloseMsg *recv_msg  = itc_msg.recv_msg;
	eStatus = recv_msg->ret_status;
	if(eStatus != PPPD_STATUS_OK)
	{
		PPPD_LOG_ERROR(("PPPD Server process returned failure for Close \n"));
		eStatus = PPPD_STATUS_FAILURE;
	}
	else
	{
		PPPD_LOG_INFO(("PPPD Server process returned success for Close \n"));
		eStatus = PPPD_DelListNode(&pppClientInfo.dlist_head, interfaceName);
		if(eStatus != PPPD_STATUS_OK)
		{
			PPPD_LOG_ERROR(("PPPD_DelListNode failed \n"));
		}
		PPPD_LOG_INFO(("ppp close success \n"));
		eStatus = PPPD_STATUS_OK;
	}

	/* Free the message pointer allocated by client ipc */
	PPPD_CLIENT_FREE(recv_msg);

	if(PPPD_client_itc_destroy(&itc_info) != PPPD_STATUS_OK)
	{
		PPPD_LOG_ERROR(("PPPD_itc_destroy failed \n"));
	}
	else
	{
		PPPD_LOG_INFO(("PPPD_itc_destroy success \n"));
	}
	if(pthread_mutex_unlock(&pppClientInfo.threadSync) != 0)
	{
		PPPD_LOG_ERROR(("pthread_mutex_unlock failed for threadSync \n"));
	}
	else
	{
		PPPD_LOG_INFO(("pthread_mutex_unlock success for threadSync \n"));
	}
	PPPD_LOG_FN_EXIT((eStatus));
	
	PPPD_LOG_INFO(("Set modem connection status to idle\n"));
	MODEM_SetConnectionStatus(MODEM_CONN_STATUS_IDLE);
	return eStatus;
}

/** */
/******************************************************************************************/
/**  @brief PPPD_GetOptions function
  *
  *  @brief Retrieves the PPP Connection Parameters
  *
  *  @param[in]  interfaceName		pppd interface name
  *  @param[out]  MTU			MTU on the tunnel interface
  *  @param[out]  MRU			MRU on the tunnel interface
  *  @param[out]  localAddress		local ip address
  *  @param[out]  peerAddress		peer ip address
  *  @param[out]  defaultGateway	default gateway address
  *  @param[out]  primaryDNS		primary DNS if negotiated
  *  @param[out]  secondaryDNS  	secondary DNS if negotiated
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/
SYSTEM_STATUS PPPD_GetOptions(PPPD_IfName        interfaceName,
                              uint32_t           *MTU,
                              uint32_t           *MRU,
                              PPPD_AddressString localAddress,
                              PPPD_AddressString peerAddress,
                              PPPD_AddressString defaultGateway,
                              PPPD_AddressString primaryDNS,
                              PPPD_AddressString secondaryDNS)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));

	if(pppClientInfo.IsInit == false)
	{
		PPPD_PRINT_ERROR(("PPPD Client is not initialised "));
		return	PPPD_STATUS_FAILURE;
	}
	if(MTU == NULL || MRU == NULL)
	{
		PPPD_LOG_ERROR(("MTU = %p, MRU = %p \n", MTU, MRU));
		return PPPD_STATUS_FAILURE;
	}
	if(pthread_mutex_lock(&pppClientInfo.threadSync) != 0)
	{
		PPPD_LOG_ERROR(("pthread_mutex_lock failed for threadSync \n"));
		return PPPD_STATUS_FAILURE;
	}
	else
	{
		PPPD_LOG_INFO(("pthread_mutex_lock success for threadSync \n"));
	}

	PPPD_itc_info itc_info;
	if(PPPD_client_itc_init(&itc_info) != PPPD_STATUS_OK)
	{
		PPPD_LOG_ERROR(("PPPD_itc_init failed \n"));
		if(pthread_mutex_unlock(&pppClientInfo.threadSync) != 0)
		{
			PPPD_LOG_ERROR(("pthread_mutex_unlock failed for threadSync \n"));
		}
		return PPPD_STATUS_FAILURE;
	}
	else
	{
		PPPD_LOG_INFO(("PPPD_itc_init success \n"));
	}

	IPC_MessageId msg_id;
	msg_id  = (IPC_MessageId)itc_info.itc_handle;

	PPPD_CLIENT_Msg clt_msg;
	clt_msg.ClientOptionsMsg.type = PPPD_OPTIONS;
	strcpy(clt_msg.ClientOptionsMsg.interfaceName, interfaceName);

	PPPD_LOG_INFO(("IPC_CLENT_SEND ==> PPPD_Option Message ... \n"));
	SYSTEM_STATUS eStatus;
	eStatus = IPC_CLIENT_Send(pppClientInfo.ipc_connection_handle, msg_id,
			(uint8_t*)&clt_msg, sizeof(PPPD_CLIENT_Msg));
	PPPD_ITCMsg itc_msg;
	if(eStatus == IPC_CLIENT_STATUS_OK)
	{

		uint32_t nMsgSize = sizeof(PPPD_ITCMsg);
		PPPD_LOG_INFO(("IPC_CLENT_SEND success... Waiting for response from Server"));
		eStatus = PPPD_client_itc_receive( &itc_info, 
				&itc_msg, 
				nMsgSize, 
				SYSTEMITC_API_PEND_FOREVER);
	}
	if(!SYSTEM_STATUS_IS_OK(eStatus))
	{
		PPPD_LOG_ERROR(("IPC_CLENT_SEND/RECIEVE failed \n"));
		if(PPPD_client_itc_destroy(&itc_info) != PPPD_STATUS_OK)
		{
			PPPD_LOG_ERROR(("PPPD_itc_destroy failed \n"));
		}
		else
		{
			PPPD_LOG_INFO(("PPPD_itc_destroy success \n"));
		}
		if(pthread_mutex_unlock(&pppClientInfo.threadSync) != 0)
		{
			PPPD_LOG_ERROR(("pthread_mutex_unlock failed for threadSync \n"));
		}
		else
		{
			PPPD_LOG_INFO(("pthread_mutex_unlock success for threadSync \n"));
		}
		return PPPD_STATUS_FAILURE;
	}

	PPPD_LOG_INFO(("PPPD_itc_receive success \n"));
	PPPD_SERVER_OptionsMsg* recv_msg  = itc_msg.recv_msg;

	if(recv_msg->ret_status != PPPD_STATUS_OK)
	{
		PPPD_LOG_ERROR(("PPPD Server process returned failure for GetOPtions \n"));
		eStatus =  PPPD_STATUS_FAILURE;
	}
	else
	{
		PPPD_LOG_INFO(("PPPD Server process returned success for GetOPtions \n"));
		*MTU = recv_msg->MTU;
		*MRU = recv_msg->MRU;
		strcpy(localAddress, recv_msg->localAddress);
		strcpy(peerAddress, recv_msg->peerAddress);
		strcpy(defaultGateway, recv_msg->defaultGateway);
		strcpy(primaryDNS, recv_msg->primaryDNS);
		strcpy(secondaryDNS, recv_msg->secondaryDNS);
		eStatus =  PPPD_STATUS_OK;
		PPPD_LOG_INFO(("Get options success \n"));
	}
	/* Free the message pointer allocated by client ipc */
	PPPD_CLIENT_FREE(recv_msg);

	if(PPPD_client_itc_destroy(&itc_info) != PPPD_STATUS_OK)
	{
		PPPD_LOG_ERROR(("PPPD_itc_destroy failed \n"));
	}
	else
	{
		PPPD_LOG_INFO(("PPPD_itc_destroy success \n"));
	}
	if(pthread_mutex_unlock(&pppClientInfo.threadSync) != 0)
	{
		PPPD_LOG_ERROR(("pthread_mutex_unlock failed for threadSync \n"));
	}
	else
	{
		PPPD_LOG_INFO(("pthread_mutex_unlock success for threadSync \n"));
	}
	PPPD_LOG_FN_EXIT((eStatus));
	return eStatus;
}

#if 0
/*!
 * @brief Register Client
 *          This is an API used by PPPD client to register its callback to configure the TCP/IP stack
 *  @param[in] callback callback registered by client to get XNET settings 
 *  @param[out] handle handle returned by PPPD to identify the client
 *  @retval #PPPD_STATUS_OK if success.
 *  @retval #PPPD_STATUS_FAILURE in case of failure.  
 */
/* Assuming only one client */
SYSTEM_STATUS PPPD_RegisterClient(PPPD_XNET_NOTIFIER callback, PPPD_ClientHandle *handle)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));

	if(pppClientInfo.IsInit == false)
	{
		PPPD_PRINT_ERROR(("PPPD Client is not initialised "));
		return	PPPD_STATUS_FAILURE;
	}
	if(callback == NULL)
	{
		PPPD_LOG_ERROR(("Invalid Callback paased by client\n"));
		return PPPD_STATUS_FAILURE;
	}
	if(pthread_mutex_lock(&pppClientInfo.threadSync) != 0)
	{
		PPPD_LOG_ERROR(("pthread_mutex_lock failed for threadSync \n"));
		return PPPD_STATUS_FAILURE;
	}
	else
	{
		PPPD_LOG_INFO(("pthread_mutex_lock success for threadSync \n"));
	}

	PPPD_itc_info itc_info;
	if(PPPD_client_itc_init(&itc_info) != PPPD_STATUS_OK)
	{
		PPPD_LOG_ERROR(("PPPD_itc_init failed \n"));
		if(pthread_mutex_unlock(&pppClientInfo.threadSync) != 0)
		{
			PPPD_LOG_ERROR(("pthread_mutex_unlock failed for threadSync \n"));
		}
		return PPPD_STATUS_FAILURE;
	}
	else
	{
		PPPD_LOG_INFO(("PPPD_itc_init success \n"));
	}

	IPC_MessageId msg_id;
	msg_id  = (IPC_MessageId)itc_info.itc_handle;

	PPPD_CLIENT_Msg clt_msg;
	clt_msg.ClientRegisterMsg.type = PPPD_REGISTER_CLIENT;	
    /* Save the callback here  */
    g_PPPD_Client_CallBackEntry.notifyCallback = callback;

	PPPD_LOG_INFO(("IPC_CLENT_SEND ==> PPPD_RegisterClient Message 0x%x...\n",g_PPPD_Client_CallBackEntry.notifyCallback));
	SYSTEM_STATUS eStatus;
	eStatus = IPC_CLIENT_Send(pppClientInfo.ipc_connection_handle, msg_id,
			(uint8_t*)&clt_msg, sizeof(PPPD_CLIENT_Msg));
	PPPD_ITCMsg itc_msg;
	if(eStatus == IPC_CLIENT_STATUS_OK)
	{

		uint32_t nMsgSize = sizeof(PPPD_ITCMsg);
		PPPD_LOG_INFO(("IPC_CLENT_SEND success... Waiting for response from Server"));
		eStatus = PPPD_client_itc_receive( &itc_info, 
				&itc_msg, 
				nMsgSize, 
				SYSTEMITC_API_PEND_FOREVER);
	}
	if(!SYSTEM_STATUS_IS_OK(eStatus))
	{
		PPPD_LOG_ERROR(("IPC_CLENT_SEND/RECIEVE failed \n"));
		if(PPPD_client_itc_destroy(&itc_info) != PPPD_STATUS_OK)
		{
			PPPD_LOG_ERROR(("PPPD_itc_destroy failed \n"));
		}
		else
		{
			PPPD_LOG_INFO(("PPPD_itc_destroy success \n"));
		}
		if(pthread_mutex_unlock(&pppClientInfo.threadSync) != 0)
		{
			PPPD_LOG_ERROR(("pthread_mutex_unlock failed for threadSync \n"));
		}
		else
		{
			PPPD_LOG_INFO(("pthread_mutex_unlock success for threadSync \n"));
		}
		return PPPD_STATUS_FAILURE;
	}

	PPPD_LOG_INFO(("PPPD_itc_receive success \n"));
	PPPD_SERVER_RegisterClientMsg* recv_msg  = itc_msg.recv_msg;

	if(recv_msg->ret_status != PPPD_STATUS_OK)
	{
		PPPD_LOG_ERROR(("PPPD Server process returned failure for PPPD_RegisterClient\n"));
		eStatus =  PPPD_STATUS_FAILURE;
	}
	else
	{
		PPPD_LOG_INFO(("PPPD Server process returned success for PPPD_RegisterClient\n"));
		*handle = recv_msg->handle;		
        g_PPPD_Client_CallBackEntry.handle = recv_msg->handle;
		eStatus =  PPPD_STATUS_OK;
		PPPD_LOG_INFO(("Register Client success 0x%x\n",handle));
	}
	/* Free the message pointer allocated by client ipc */
	PPPD_CLIENT_FREE(recv_msg);    

    /* Should not be doing this now */

	if(PPPD_client_itc_destroy(&itc_info) != PPPD_STATUS_OK)
	{
		PPPD_LOG_ERROR(("PPPD_itc_destroy failed \n"));
	}
	else
	{
		PPPD_LOG_INFO(("PPPD_itc_destroy success \n"));
	}

	if(pthread_mutex_unlock(&pppClientInfo.threadSync) != 0)
	{
		PPPD_LOG_ERROR(("pthread_mutex_unlock failed for threadSync \n"));
	}
	else
	{
		PPPD_LOG_INFO(("pthread_mutex_unlock success for threadSync \n"));
	}
    
	PPPD_LOG_FN_EXIT((eStatus));
	return eStatus;
}

/*!
 * @brief Unregister Client
 *          This is an API used by PPPD client to unregister its callback 
 *  @param[in] handle handle to identify the registered callback
 *  @retval #PPPD_STATUS_OK if success.
 *  @retval #PPPD_STATUS_FAILURE in case of failure.  
 */
SYSTEM_STATUS PPPD_UnRegisterClient(PPPD_ClientHandle handle)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));

	if(pppClientInfo.IsInit == false)
	{
		PPPD_PRINT_ERROR(("PPPD Client is not initialised "));
		return	PPPD_STATUS_FAILURE;
	}
	if(handle == g_PPPD_Client_CallBackEntry.handle)
	{
		PPPD_LOG_ERROR(("Handle does not match\n"));
		return PPPD_STATUS_FAILURE;
	}
	if(pthread_mutex_lock(&pppClientInfo.threadSync) != 0)
	{
		PPPD_LOG_ERROR(("pthread_mutex_lock failed for threadSync \n"));
		return PPPD_STATUS_FAILURE;
	}
	else
	{
		PPPD_LOG_INFO(("pthread_mutex_lock success for threadSync \n"));
	}

    /* Should be reusing the previously created g_PPPD_itc_info */

	PPPD_itc_info itc_info;
	if(PPPD_client_itc_init(&itc_info) != PPPD_STATUS_OK)
	{
		PPPD_LOG_ERROR(("PPPD_itc_init failed \n"));
		if(pthread_mutex_unlock(&pppClientInfo.threadSync) != 0)
		{
			PPPD_LOG_ERROR(("pthread_mutex_unlock failed for threadSync \n"));
		}
		return PPPD_STATUS_FAILURE;
	}
	else
	{
		PPPD_LOG_INFO(("PPPD_itc_init success \n"));
	}


	IPC_MessageId msg_id;
	msg_id  = (IPC_MessageId)itc_info.itc_handle;

	PPPD_CLIENT_Msg clt_msg;
	clt_msg.ClientUnRegisterMsg.type = PPPD_UNREGISTER_CLIENT;	    

	PPPD_LOG_INFO(("IPC_CLENT_SEND ==> PPPD_UnRegisterClient Message 0x%x...\n",g_PPPD_Client_CallBackEntry.handle));
	SYSTEM_STATUS eStatus;
	eStatus = IPC_CLIENT_Send(pppClientInfo.ipc_connection_handle, msg_id,
			(uint8_t*)&clt_msg, sizeof(PPPD_CLIENT_Msg));
	PPPD_ITCMsg itc_msg;
	if(eStatus == IPC_CLIENT_STATUS_OK)
	{

		uint32_t nMsgSize = sizeof(PPPD_ITCMsg);
		PPPD_LOG_INFO(("IPC_CLENT_SEND success... Waiting for response from Server"));
		eStatus = PPPD_client_itc_receive( &itc_info, 
				&itc_msg, 
				nMsgSize, 
				SYSTEMITC_API_PEND_FOREVER);
	}
	if(!SYSTEM_STATUS_IS_OK(eStatus))
	{
		PPPD_LOG_ERROR(("IPC_CLENT_SEND/RECIEVE failed \n"));
		if(PPPD_client_itc_destroy(&itc_info) != PPPD_STATUS_OK)
		{
			PPPD_LOG_ERROR(("PPPD_itc_destroy failed \n"));
		}
		else
		{
			PPPD_LOG_INFO(("PPPD_itc_destroy success \n"));
		}
		if(pthread_mutex_unlock(&pppClientInfo.threadSync) != 0)
		{
			PPPD_LOG_ERROR(("pthread_mutex_unlock failed for threadSync \n"));
		}
		else
		{
			PPPD_LOG_INFO(("pthread_mutex_unlock success for threadSync \n"));
		}
		return PPPD_STATUS_FAILURE;
	}

	PPPD_LOG_INFO(("PPPD_itc_receive success \n"));
	PPPD_SERVER_RegisterClientMsg* recv_msg  = itc_msg.recv_msg;

	if(recv_msg->ret_status != PPPD_STATUS_OK)
	{
		PPPD_LOG_ERROR(("PPPD Server process returned failure for PPPD_UnRegisterClient\n"));
		eStatus =  PPPD_STATUS_FAILURE;
	}
	else
	{
		PPPD_LOG_INFO(("PPPD Server process returned success for PPPD_UnRegisterClient\n"));			
        g_PPPD_Client_CallBackEntry.handle = 0U;
		eStatus =  PPPD_STATUS_OK;		
	}
	/* Free the message pointer allocated by client ipc */
	PPPD_CLIENT_FREE(recv_msg);

    /* Here we should finally destroy */
	if(PPPD_client_itc_destroy(&itc_info) != PPPD_STATUS_OK)
	{
		PPPD_LOG_ERROR(("PPPD_itc_destroy failed \n"));
	}
	else
	{
		PPPD_LOG_INFO(("PPPD_itc_destroy success \n"));
	}
	if(pthread_mutex_unlock(&pppClientInfo.threadSync) != 0)
	{
		PPPD_LOG_ERROR(("pthread_mutex_unlock failed for threadSync \n"));
	}
	else
	{
		PPPD_LOG_INFO(("pthread_mutex_unlock success for threadSync \n"));
	}
	PPPD_LOG_FN_EXIT((eStatus));
	return eStatus;
}
#endif

