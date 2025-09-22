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
*  File Name           : RASPmessageparser.cpp
*  Author              : Tzvi Gerstl
*  Originated          : 30/07/01 
*
*  Description         : For each action in add1 are called the relevant set of functions.
*					   : 
*					   : In this file the ELU and the F2P are imported from the IRD.
*					   : As well these files are compared with the created files in the Host (PC).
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

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "stdafx.h"
#include "XtvTypes.h"
#include "RASPmessageparser.h"

XUCHAR                   PCStatus;
XUCHAR                   IRDStatus;

/************ DEFINITIONS ****************************************************/
#define TARGET_MSG_LEN      20

#define RASP_ERROR_HANDLING_MESSAGE				160		/* for SendMsg2PC add1 */
#define MULTI_FILTERING_MESSAGE					170		/* for SendMsg2PC add1 */
#define IRD_MULTI_RECORDING_MESSAGE_ARRIVED		1		/* for SendMsg2PC add2 */
#define IRD_START_MULTI_RECORDING_MESSAGE		5		/* for SendMsg2PC add2 */
#define IRD_END_MULTI_RECORDING_MESSAGE			10		/* for SendMsg2PC add2 */

//for multiple rasp record check boxes.
#define ADDITIONAL_INF_PRINT_LOG_TO_FILE			0x1
#define ADDITIONAL_INF_WRITE_TICKS_TO_ELU			0x2
#define ADDITIONAL_INF_WRITE_EVENTS_TO_DEBUG_PORT	0x4


/************ LOCAL VARIABLES ************************************************/
//FILE			*TargetELU;
XTVPARS_STATUS	status;

/************ LOCAL FUNCTIONS ************************************************/
XTVPARS_STATUS XTVHarmImportFiles();
XTVPARS_STATUS XTVHarmCompareF2P();
XTVPARS_STATUS XTVHarmCompareELU();
XTVPARS_STATUS XTVHarmWriteTargetEvent(message_item item);

/*****************************************************************************/
XTVPARS_STATUS RASPparser(message_item item){
    XUCHAR stamstatus;
    XUCHAR *null_data;
	MULTIPLE_RASP_INF t_mul_rasp_record_set;
	int i,dw,event_inf_size;
	null_data = NULL;//"";
//	SEND_DBNLog_MsgARGS(10,3,"Got in RASPParser Function.");
//	NDS_OS_Time_Delay (10000);
	switch (item.add1){
		case 130:             /*_IRD_RELAX*/
			//TargetELU = fopen("TargetELU","wb");
			SEND_DBNLog_MsgARGS(10,1,"XTVHARM - The STB was turned on.");
			IRDStatus = IRD_RELAX;
			break;
		case 131:             /*_IRD_READY*/
			stamstatus = IRD_RELAX;
			if (IRDStatus != stamstatus){
				SEND_DBNLog_MsgARGS(10,3,"XTVHARM - Please turn on and off the STB.");
				break;
			}
			else{
				SEND_DBNLog_MsgARGS(10,1,"XTVHARM - The STB is ready on.");
				IRDStatus = IRD_READY;
				break;
			}
		case 132:             /*_IRD_DATA_RECEIVED*/
			stamstatus = IRD_READY;
			if (IRDStatus == stamstatus){
				SEND_DBNLog_MsgARGS(10,3,"XTVHARM - The user data was received in STB.");
				SEND_DBNLog_MsgARGS(10,3,"XTVHARM - Pls. start the Symbionics.");
				IRDStatus = IRD_DATA_RECEIVED;
				break;
			}
			if (IRDStatus != stamstatus){
				SEND_DBNLog_MsgARGS(10,3,"XTVHARM - There is an error in the system.");
				SEND_DBNLog_MsgARGS(10,3,"XTVHARM - Turn off/on all the system.");
				break;
			}
		case 133:             /*_IRD_FILTERING*/
			stamstatus = IRD_DATA_RECEIVED;
			if (IRDStatus != stamstatus){
				SEND_DBNLog_MsgARGS(10,3,"XTVHARM - There is an error in the system.");
				SEND_DBNLog_MsgARGS(10,3,"XTVHARM - Turn off & on the entire system.");
				break;
			}
			else{
				SEND_DBNLog_MsgARGS(10,3,"XTVHARM - ...STB working.");
				SEND_DBNLog_MsgARGS(10,3,"XTVHARM - Pls. hold.");
				IRDStatus = IRD_FILTERING;
				break;
			}
		case 134:             /*_IRD_FILTERING_FINISHED	*/
			stamstatus = IRD_FILTERING;
			if (IRDStatus != stamstatus){
				SEND_DBNLog_MsgARGS(10,3,"XTVHARM - Sorry, the RASP filtering failed in the STB.");
				SEND_DBNLog_MsgARGS(10,3,"XTVHARM - Turn off & on the entire system.");
				break;
			}
			else{
				SEND_DBNLog_MsgARGS(10,3,"XTVHARM - STB finished filtering.");
				//fclose(TargetELU);
				IRDStatus = IRD_FILTERING_FINISHED;
				if (XTVHarmImportFiles() != XTVPARS_SUCCESS){
					SEND_DBNLog_MsgARGS(10,3,"XTV_HARM - Fail during the import of the files from the STB.");
					break;
				}
			}
			if (XTVHarmCompareF2P() != XTVPARS_SUCCESS){
				SEND_DBNLog_MsgARGS(10,3,"XTVHARM - F2P does not match.");
			}
			if (XTVHarmCompareELU() != XTVPARS_SUCCESS){
				SEND_DBNLog_MsgARGS(10,3,"XTVHARM - ELU does not match.");
			}
			break;
		case 136:            /*_IRD_SENDING_EVENT*/
			stamstatus = IRD_FILTERING;
			if (IRDStatus != stamstatus){
				SEND_DBNLog_MsgARGS(10,3,"XTVHARM - An Target-event was received when non expeceted.");
				break;
			}
			else{
				status = XTVHarmWriteTargetEvent(item);
				/*fwrite (PointToStructure,32,1,f1);*/
				if (status == XTVPARS_SUCCESS){
					SEND_DBNLog_MsgARGS(10,3,"XTVHARM - An event was received from the Target.");
					SEND_DBNLog_MsgARGS(10,3,"XTVHARM - The Target event was saved.");
				}
			}
			break;
		case MULTI_FILTERING_MESSAGE:
			switch(item.add2)
			{
			case IRD_MULTI_RECORDING_MESSAGE_ARRIVED:
				t_mul_rasp_record_set.tunerNumber=0;
				t_mul_rasp_record_set.XConnection=0;
				for(dw=0;dw<4;dw++)
				{
					t_mul_rasp_record_set.tunerNumber	+= item.data[ TUNER_DATA_OFFSET+dw]<<(3-dw)*8;
					t_mul_rasp_record_set.XConnection	+= item.data[ TUNER_DATA_OFFSET+4+dw]<<(3-dw)*8;
				}
				SEND_DBNLog_MsgARGS(10,3,"==========================RASP=============================");
				SEND_DBNLog_MsgARGS(10,3,"RASP Multi record message arrived to IRD");
				SEND_DBNLog_MsgARGS(10,3,"tuner number = %d xconnection = %d",t_mul_rasp_record_set.tunerNumber,t_mul_rasp_record_set.XConnection);
				
				t_mul_rasp_record_set.isRunRasp=(char)item.data[TUNER_DATA_OFFSET + 20];
				t_mul_rasp_record_set.additionalInf=(char)item.data[TUNER_DATA_OFFSET + 21];

				/* check if we want to write the log into a log file on disk */
				if((t_mul_rasp_record_set.additionalInf&ADDITIONAL_INF_PRINT_LOG_TO_FILE)==ADDITIONAL_INF_PRINT_LOG_TO_FILE)
					SEND_DBNLog_MsgARGS(10,3,"prints events printout log into file f2p%d\\logfile%d",t_mul_rasp_record_set.tunerNumber,t_mul_rasp_record_set.tunerNumber);

				/* check if we want to put the ticks also into the events file */
				if((t_mul_rasp_record_set.additionalInf&ADDITIONAL_INF_WRITE_TICKS_TO_ELU)==ADDITIONAL_INF_WRITE_TICKS_TO_ELU)
					SEND_DBNLog_MsgARGS(10,3,"logs ticks into file f2p%d\\elufile%d",t_mul_rasp_record_set.tunerNumber,t_mul_rasp_record_set.tunerNumber);
				
				/* check if we want to output the events to the debug print port */
				if((t_mul_rasp_record_set.additionalInf&ADDITIONAL_INF_WRITE_EVENTS_TO_DEBUG_PORT)==ADDITIONAL_INF_WRITE_EVENTS_TO_DEBUG_PORT)
					SEND_DBNLog_MsgARGS(10,3,"prints events to debug port");
				//print the pids
				for (i=0;i<(TUNER_DATA_OFFSET/sizeof(t_mul_rasp_record_set.EventStructure[0]));i++)
				{/* DVB and DSS are using the same fields in the same places in the union */
					t_mul_rasp_record_set.EventStructure[i].pid = 0;
					t_mul_rasp_record_set.EventStructure[i].event_descriptor = 0;
				}
				event_inf_size=sizeof(t_mul_rasp_record_set.EventStructure[0]);
				for(i=0;i<(TUNER_DATA_OFFSET/sizeof(t_mul_rasp_record_set.EventStructure[0]));i++)
				{/* DVB and DSS are using the same fields in the same places in the union */
					for(dw=0;dw<4;dw++)
						t_mul_rasp_record_set.EventStructure[i].event_descriptor	+= item.data[dw+ (i*event_inf_size) + 0 ]<<(3-dw)*8;
					for(dw=0;dw<2;dw++)
						t_mul_rasp_record_set.EventStructure[i].pid					+= item.data[dw+ (i*event_inf_size) + 4 ]<<(1-dw)*8;
				}
				i=0;
				/* DVB and DSS are using the same fields in the same places in the union */
				while(t_mul_rasp_record_set.EventStructure[i].pid < 0x2000)
					SEND_DBNLog_MsgARGS(10,3,"Record PID 0x%x - event descriptor 0x%x",t_mul_rasp_record_set.EventStructure[i].pid,t_mul_rasp_record_set.EventStructure[i++].event_descriptor);
				
				SEND_DBNLog_MsgARGS(10,3,"isRunRasp = %d",t_mul_rasp_record_set.isRunRasp);
				break;
			case IRD_START_MULTI_RECORDING_MESSAGE://after the record started.
				t_mul_rasp_record_set.tunerNumber=0;
				t_mul_rasp_record_set.XConnection=0;
				for(dw=0;dw<4;dw++)
				{
					t_mul_rasp_record_set.tunerNumber	+= item.data[ dw]<<(3-dw)*8;
					t_mul_rasp_record_set.XConnection	+= item.data[ 4+dw]<<(3-dw)*8;
				}
				SEND_DBNLog_MsgARGS(10,3,"Record on IRD started tuner number %d xconnection %d",t_mul_rasp_record_set.tunerNumber,t_mul_rasp_record_set.XConnection);
				break;
			case IRD_END_MULTI_RECORDING_MESSAGE:
				t_mul_rasp_record_set.tunerNumber=0;
				t_mul_rasp_record_set.XConnection=0;
				for(dw=0;dw<4;dw++)
				{
					t_mul_rasp_record_set.tunerNumber	+= item.data[ dw]<<(3-dw)*8;
					t_mul_rasp_record_set.XConnection	+= item.data[ 4+dw]<<(3-dw)*8;
				}
				SEND_DBNLog_MsgARGS(10,3,"Record on IRD finished tuner number %d xconnection %d",t_mul_rasp_record_set.tunerNumber,t_mul_rasp_record_set.XConnection);
				SEND_DBNLog_MsgARGS(10,3,"=============================RASP END==========================");
				break;
			}
			break;
		case RASP_ERROR_HANDLING_MESSAGE:
			SEND_DBNLog_MsgARGS(1,3,(char*)item.data);
			break;
		default:
			SEND_DBNLog_MsgARGS(1,3,"Default message %d",item.add1);
			break;
		}
	return(XTVPARS_SUCCESS);
}

/*****************************************************************************/
XTVPARS_STATUS XTVHarmWriteTargetEvent(message_item item){
    XUCHAR *Point2Msg;

	if (item.length == TARGET_MSG_LEN){
		Point2Msg = (XUCHAR*)item.data;
		//fwrite (Point2Msg,TARGET_MSG_LEN,1,TargetELU);
		return(XTVPARS_SUCCESS);
	}
	else{
		return(XTVPARS_FAILURE);
	}
}

/*****************************************************************************/
/*stam return functions, this functions needs to use the file API in the Target*/
XTVPARS_STATUS XTVHarmImportFiles(){
	return(XTVPARS_SUCCESS);
}

/*****************************************************************************/
XTVPARS_STATUS XTVHarmCompareF2P(){
	PCStatus = PC_FINISH_F2P_COMPARE;
	return(XTVPARS_SUCCESS);
}

/*****************************************************************************/
XTVPARS_STATUS XTVHarmCompareELU(){
	PCStatus = PC_FINISH_ELU_COMPARE;
	return(XTVPARS_SUCCESS);
}
