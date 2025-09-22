/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Harmonizer
*  Task/Module Name    :
*  File Name           : SerialFileTransferring.cpp
*  Author              : Shlomo Waksman
*  Originated          : 30/07/01 
*
*  Description         : The file is responsible for manage file transferring through serial
*					   : port but after shut down of the communication layer.
*					   : Its development was postpone for a while because of the use of the.
*					   : communication layer for this purpose (see PushCompareParser.cpp).
*					   :			
*					   : The communication module was developed for the Harmonizer tool(RASP/XTVFS), but it is 
*					   : a general module that gives the ability to comunicate the Target(IRD) and the
*					   : Host (PC).
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1 $$Author: Obental $$Date: 7/20/05 9:01p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /XTV/XTVHarmonizer/HarmG4/Host/engine/src/SerialFileTransferring.cpp $Author: SWaksman
*$Date: 7/20/05 9:01p $Modtime:
*$Revision: 1 $Workfile:
*$History: SerialFileTransferring.cpp $ 	File history, VSS format
 * 
 * *****************  Version 1  *****************
 * User: Obental      Date: 7/20/05    Time: 9:01p
 * Created in $/XTV/XTVHarmonizer/HarmG4/Host/engine/src
 * copy Host(GUI) files from ClearCase to SourceSafe
 * Version G4 4.0.6
 * Source: 
 * From Stream:       G4env_proj\G4env_proj_Integration
 * base line:             G4env_proj_07_20_2005_G4_406.4626
 * Selector: baseline:G4env_proj_07_20_2005_G4_406.4626@\SkyLA_PVOB
 * 
 * *****************  Version 2  *****************
 * User: Swaksman     Date: 11/15/01   Time: 9:44a
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/SRC
 * Set header to be VSS compliant.
*/

// #include "stdafx.h"
// #include<stdio.h>
// #include<conio.h>
// #include<stdlib.h>
// #include<memory.h> 
// 
// 
// #include "XtvTypes.h"
// 
// 
// extern NDS_OS_MAIN_FUNCTION			SerialFileTransferringTask;
// 
// extern NDS_HANDLE						SerialFileTransferring_handle;
// 
// static HANDLE hCom;
// 
// XSTATUS SerialFileTransferringAPP()
// {
// 	FILE *PCFile;
// 	const char *filePath;
// 	XUCHAR chunk[CHUNK_SIZE],data[MSG_LEN];
// 	XACTION PutOrGet;
// 	COM_init();
// 	if((hCom=getHCOM())==0)
// 		return X_ERROR;//error
// 	PutOrGet=getPutGet();
// 	switch(PutOrGet)
// 	{
// 	case PUT_FILE:
// 		filePath=getTransferFilePath(LOCAL_FILE);
// 		PCFile = fopen(filePath,"rb");
// 		if(!PCFile)
// 		{
// 		//	sprintf(logStr,"Fail to open the script file :%s.",scriptPath);
// 		}
// 		filePath=getTransferFilePath(DISTANT_FILE);
// 		strcpy((char*)data,filePath);
// 		NDS_SendCOMmsg(4,MSG_LEN,50,0,0,data);
// 		fread(chunk,1,CHUNK_SIZE,PCFile);
// 		break;
// 	}
// 	return X_OK;
// }
// 











// void SerialFileTransferringTask(void				   *dummy)
// {
// 	SerialFileTransferringAPP();
// }


