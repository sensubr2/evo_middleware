/******************************************************************************
 *
 * translator_to_high.c
 *
 * This file the  provides an interface between the GUI of the Harmonizer to the
 * the RASP High Level Driver. This file was developed for the Harmonizer tool.
 * This version was created for the Target.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 * modified by David Salis 11-7-01 
 *    - changed type for NotifyParamater in structure XTVTR_structure from RHI_XULONG
 *      to XULONG to be compatible with latest Rasp_hil.h; changed type also in fn XTVTR_EventNotify
 * modified by David Salis <dsalis@ndsisrael.com> 27.6.2001 
 *    - changed definition of XTVTR_RunRaspHigh to include passing along file names in
 *       its parameters and also for it to call the Metadata file production routine
 *       RecTestApp instead of calling XTVTR_SetEvents
 * modified by Tzvi Gerstl <tgerstl@ndsisrael.com> 2.3.2001
 *
 ******************************************************************************/

/* este file fue agregado en vez de comunication.h*/
#include "stdafx.h"
#include "RaspChip.h"
#include "Raspldi.h"
#include "Rasp_hil.h"
#include "interface.h"
#include "InterfaceToIrd.h"
#include "TranslatorToHigh.h"
#include "ndstypes.h"
#include "RecTestApp.h"
#include "PC_RaspXtvFsHook.h"
#include "RaspSimulatorMain.h"


/***************** LOCAL TYPES *************************************************/
typedef enum
{
	XTVTRANS_SUCCESS = 0,
	XTVTRANS_FAILURE
} XTVTRANS_STATUS;

typedef struct 
{
	XCONNECTION   Conection;
	RHI_NOTIFY_ID NotifyId;
	XULONG        PacketNumber;
    XULONG        NotifyParameter;
} XTVTR_structure;

typedef struct 
{
    XUSHORT              pid;
	INTERFACE_STRUCTURE	events;
} XTVTR_SetIRDstructure;

/***************** LOCAL FUNCTIONS **********************************************/
int     XTVTR_SetPCRinfile(XUSHORT TR_pid);
int     XTVTR_SetPIDinIRD(XUSHORT TR_pid);

/***************** LOCAL VARIABLES **********************************************/
int             i = 0;
int				creationComplete;
//FILE            *f1;
static XCONNECTION     XTVTR_Conection;
XUSHORT          localpid;
static XTVTRANS_STATUS status;
/*From the 15/11/2000 was ---> XTVTRANS_STATUS status;*/



extern void				   *TranslatorCreationSem;

/***************** FUNCTIONS ****************************************************/
/********************************************************************************/
void XTVTR_EventNotify (XCONNECTION   XTVTR_Connect,
					   RHI_NOTIFY_ID  XTVTR_NotifyId,
					   XULONG         XTVTR_PacketNumber,
                       XULONG         XTVTR_NotifyParam)
{
	XTVTR_structure  PrintStructure;
	XTVTR_structure  *PointToStructure;

	PrintStructure.Conection = XTVTR_Connect;
	PrintStructure.NotifyId = XTVTR_NotifyId;
	PrintStructure.PacketNumber = XTVTR_PacketNumber;
	PrintStructure.NotifyParameter = XTVTR_NotifyParam;

	PointToStructure = &PrintStructure;
	/*fwrite (PointToStructure,32,1,f1);*/
}

/*********************************************************************************/
int	XTVTR_RunRaspHigh(XUCHAR *metaDirName, XUCHAR *mpegFileName, XUCHAR *F2p, XUCHAR *ElU, XUCHAR *PlU,RASP_EVENT EventStructure[32], XUSHORT runchoice)
{
    XSTATUS   tStatus;

	if(runchoice == 2)
	{
	   /* 
	      Set the RASP events and generate the Metadata files
	    */
	    tStatus = RecTestApp((char*)metaDirName, (char*)mpegFileName, (char*)F2p, (char*)ElU, (char*)PlU, EventStructure);  
	}
	else
	{
		if(runchoice == 1)
		{
			XTVTR_Conection = 0;
		}
		tStatus = XTVHCOM_SetIRDEvents(EventStructure);
	}


	return (XTVTRANS_SUCCESS);
}

int	XTVTR_RunRaspHighMultiple(MULTIPLE_RASP_INF *multipleRaspInf, XUSHORT runchoice)
{
	XSTATUS   tStatus;
	int curMultipleIndex;
	static MULTIPLE_RASP_INF tmpMultipleRaspInf[MAX_FILES];
	static int numOfMultiple=0;
	
	memcpy(&tmpMultipleRaspInf[numOfMultiple],multipleRaspInf,sizeof(tmpMultipleRaspInf[0]));
	numOfMultiple++;

	if(multipleRaspInf->isRunRasp)
	{
		for(curMultipleIndex=0;curMultipleIndex<numOfMultiple;curMultipleIndex++)
		{	
			if(runchoice == 1)//Rasp test PC simulation.
			{
				PCStatus = PC_FILTERING_FINISHED;
				XTVTR_Conection=tmpMultipleRaspInf[curMultipleIndex].XConnection;
				
				//open the events/f2p/full files.
				PC_RaspXtvFsHook_setFileNames(	(char*)tmpMultipleRaspInf[curMultipleIndex].MPEGFilePath, 
												(char*)tmpMultipleRaspInf[curMultipleIndex].F2PFilePath, 
												(char*)tmpMultipleRaspInf[curMultipleIndex].EventsFilePath,
												(char*)tmpMultipleRaspInf[curMultipleIndex].PayloadsFilePath,
												(char*)tmpMultipleRaspInf[curMultipleIndex].ECMPayloadsFilePath
												);

				//now start the simulation.
				RASPSIMULATORMAIN_StartPCSimulation(&tmpMultipleRaspInf[curMultipleIndex]);
			}
			else
			{
			    //now start the rasp on target.
			    tStatus = XTVHCOM_SetIRDMultipleRecordingEvents(&tmpMultipleRaspInf[curMultipleIndex]/*,howManyRecords*/);
			}
		}
		numOfMultiple=0;
	}
	return (XTVTRANS_SUCCESS);
}

/*********************************************************************************/
#if 0
int XTVTR_SetEvents( RASP_EVENT EventStructure[32], XUCHAR *mpegFileName, XUCHAR *F2p, XUCHAR *ElU, XUCHAR *PlU)
{
	/*SWaksman 2/18/2003*/
	static int isTranslatorCreationSemCreated=0;
	static int isRaspHighInit=0;
	const char			   *raspHiHello;
	/*ShlomiW 24.9.2001*/
	int e_PCR, e_SCR, e_OPCR, e_PUSI, e_RAND, e_DISC, e_PRIOR, e_SPLIC, e_ADAPT, e_PRIV, e_SECT;
	i = 0;

	//f1 = fopen("c:\\harm\\HighOut","wb");
	if ((status = (XTVTRANS_STATUS)raspChipInit((char*)mpegFileName, (char*)F2p, (char*)ElU, (char*)PlU)) != X_OK)
	{
		printf("raspChipInit status = %d!\n",
			   status);
		return XTVTRANS_FAILURE;
	}

	/*SWaksman 3/11/2003 to initialize the host just once*/
	if(!isRaspHighInit)
	{
		status =  (XTVTRANS_STATUS)RaspHighInit	(&XTVTR_EventNotify, &raspHiHello);
		if(status == X_OK)
			isRaspHighInit=1;
		NDS_OS_Time_Delay (1000);
	}
	while (EventStructure[i].pid != 0x2000 && i < 32)
        {
		    /*Tzvi Gerstl 17.8.2000
		Tiene que ser cambiado por un switch case*/
		/*SWaksman 3/30/2003 set zero for all the flags.*/
		e_PCR=e_SCR=e_OPCR=e_PUSI=e_RAND=e_DISC=e_PRIOR=e_SPLIC=e_ADAPT=e_PRIV=e_SECT=0;
		/**************  SET PCR EVENT ********************************/
		if ((EventStructure[i].event_descriptor & PCR_FLAG) == PCR_FLAG)
		{
			localpid = EventStructure[i].pid;
			status = (XTVTRANS_STATUS)RaspAddPcrFilter	(XTVTR_Conection, localpid);
			e_PCR = 1;
		}
		/*****************  SET POLARITY CHANGE EVENT ****************************/
		if (((EventStructure[i].event_descriptor & CHANGES_ES_TO_NOT_SCRAMBLED) == CHANGES_ES_TO_NOT_SCRAMBLED)||
			((EventStructure[i].event_descriptor & CHANGES_ES_TO_EVEN_SCRAMBLED) == CHANGES_ES_TO_EVEN_SCRAMBLED)||
			((EventStructure[i].event_descriptor & CHANGES_ES_TO_ODD_SCRAMBLED) == CHANGES_ES_TO_ODD_SCRAMBLED))			
		{
			localpid = EventStructure[i].pid;
			status = (XTVTRANS_STATUS)RaspAddPolarityFilter	(XTVTR_Conection, localpid);
			e_SCR = 1;
		}
/**************  SET OPCR EVENT *******************************/
		if ((EventStructure[i].event_descriptor & OPCR_FLAG) == OPCR_FLAG)
		{
			localpid = EventStructure[i].pid;
			status = (XTVTRANS_STATUS)RaspAddOPcrFilter	(XTVTR_Conection, localpid );
			e_OPCR = 1;
		}
		/**************  SET PUSI EVENT *******************************/
		if ((EventStructure[i].event_descriptor & PAYLOAD_UNIT_START_INDICATOR) == PAYLOAD_UNIT_START_INDICATOR)
		{
			localpid = EventStructure[i].pid;
			status = (XTVTRANS_STATUS)RaspAddPUSIFilter	(XTVTR_Conection, localpid );
			e_PUSI = 1;
		}
		/**************  SET RANDOM ACCESS EVENT **********************/
		if ((EventStructure[i].event_descriptor & RANDOM_ACCESS_INDICATOR) == RANDOM_ACCESS_INDICATOR)
		{
			localpid = EventStructure[i].pid;
			status = (XTVTRANS_STATUS)RaspAddRANDOMFilter (XTVTR_Conection, localpid );
			e_RAND = 1;
		}
		/**************  SET DISCONTINUITY INDICATOR EVENT ************/
		if ((EventStructure[i].event_descriptor & DISCONTINUITY_INDICATOR) == DISCONTINUITY_INDICATOR)
		{
			localpid = EventStructure[i].pid;
			status = (XTVTRANS_STATUS)RaspAddDISCFilter (XTVTR_Conection, localpid );
			e_DISC = 1;
		}
		/**************  SET ES PRIORITY INDICATOR EVENT **************/
		if ((EventStructure[i].event_descriptor & ES_PRIORITY_INDICATOR) == ES_PRIORITY_INDICATOR)
		{
			localpid = EventStructure[i].pid;
			status = (XTVTRANS_STATUS)RaspAddPRIORITYFilter (XTVTR_Conection, localpid );
			e_PRIOR = 1;
		}
		/**************  SET SPLICING POINT FLAG EVENT ****************/
		if ((EventStructure[i].event_descriptor & SPLICING_POINT_FLAG) == SPLICING_POINT_FLAG)
		{
			localpid = EventStructure[i].pid;
			status = (XTVTRANS_STATUS)RaspAddSPLICINGFilter (XTVTR_Conection, localpid );
			e_SPLIC = 1;
		}
		/**************  SET ADAPTATION FIELD EXTENSION FLAG EVENT ****/
		if ((EventStructure[i].event_descriptor & ADAPTATION_FIELD_EXTENSION_FLAG) == ADAPTATION_FIELD_EXTENSION_FLAG)
		{
			localpid = EventStructure[i].pid;
			status = (XTVTRANS_STATUS)RaspAddADAPTFilter (XTVTR_Conection, localpid );
			e_ADAPT = 1;
		}
		/**************  SET TRANSPORT PRIVATE DATA FLAG EVENT ********/
		if ((EventStructure[i].event_descriptor & TRANSPORT_PRIVATE_DATA_FLAG) == TRANSPORT_PRIVATE_DATA_FLAG)
		{
			localpid = EventStructure[i].pid;
			status = (XTVTRANS_STATUS)RaspAddPDATAFilter (XTVTR_Conection, localpid );
			e_PRIV = 1;
		}
		/**************  SET ENTIRE SECTION FILTER MATCH EVENT ********/
		if ((EventStructure[i].event_descriptor & ENTIRE_SECTION_FILTER_MATCH) == ENTIRE_SECTION_FILTER_MATCH)
		{
			localpid = EventStructure[i].pid;
			status = (XTVTRANS_STATUS)RaspAddSectMatchFilter (XTVTR_Conection, localpid );
			e_SECT = 1;
		}
		/**************  SET FIRST PACKET AND TICK ********************/
		if ((e_PCR == 0) & (e_SCR == 0) & (e_OPCR == 0) & (e_PUSI == 0) & (e_RAND == 0) & 
			(e_DISC == 0) & (e_PRIOR == 0) & (e_SPLIC == 0) & (e_ADAPT == 0) & (e_PRIV == 0) &
			(e_SECT == 0))
		{
			localpid = EventStructure[i].pid;
			status = (XTVTRANS_STATUS)RaspAddGenericPidFilter (XTVTR_Conection,localpid);
		}
		i++;
	}

/*SWaksman 2/18/2003 put it inside run rasp high*/
/*	XTVTR_Conection = 0;*/
	if(!isTranslatorCreationSemCreated)
	{
		if (NDS_OS_CreateSemaphore(&TranslatorCreationSem, 0) != NDS_OS_STATUS_OK)/*will be released in raspChip.cpp*/
			return(XTVTRANS_FAILURE);
		isTranslatorCreationSemCreated=1;
	}
	else
	{
		if (NDS_OS_RequestSemaphore(TranslatorCreationSem) != NDS_OS_STATUS_OK)/*will be released in raspChip.cpp*/
			return(XTVTRANS_FAILURE);
	}
	if ( RaspStart(XTVTR_Conection) != X_OK)
		return(XTVTRANS_FAILURE);
	creationComplete = (NDS_OS_RequestSemaphore(TranslatorCreationSem) == NDS_OS_STATUS_OK);
	NDS_OS_Time_Delay (10);
//	fclose(f1);
	
	return (XTVTRANS_SUCCESS);
}
#endif
/*******************************************************************************************************************/

