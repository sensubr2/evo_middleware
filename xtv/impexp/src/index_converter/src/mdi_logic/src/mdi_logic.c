/*
    Copyright (c) NDS Limited 2007
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>			/* for string manipulation functions and XNULL definition */
#include "xdebug_ng.h"		/* for XDEBUG definitions */

/* project include files */
#include "mdi_logic.h"
#include "index_converter_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, IMPEXP)

#define XDEBUG_MDI_LOGIC_FILE_ID     1


/*
  The following is a XDEBUG patch:
  remove the trailing ':' from the definition so that we can add it in the
  source code and then the label: will be indented like a label
  should be.
*/

#define MDI_LOGIC_MAX_CONTEXTS	     INDEX_CONVERTER_MAX_SESSIONS

#define MDI_LOGIC_MAX_SCR_STREAMS    16

#define MDI_LOGIC_INVALID_HANDLE		 0xFFFFFFFF

/* 
	maximal length of string value 
	(including null-termination character '\0') 
 */
#define MDI_LOGIC_MAX_STRING_LENGTH	256

/*
	Define a type that is a given Context's offset within an array of
	MDI_LOGIC_MAX_CONTEXTS elements
 */
typedef	XUCHAR MDI_LOGIC_CONTEXT_OFF;

/*
	This macro use a modulo calculation in order to find the offset of the 
	given contextHandle in the array
 */
#define CONTEXT_HANDLES_OFFSET(contextHandle)	\
		((MDI_LOGIC_CONTEXT_OFF) ((contextHandle) % (MDI_LOGIC_MAX_CONTEXTS)))

typedef enum VAR_GROUP_TYPE_
{
	VAR_GROUP_TYPE_GLOBAL = 0,
	VAR_GROUP_TYPE_TIME_BASED,
	VAR_GROUP_TYPE_VPMT,
	VAR_GROUP_TYPE_PCR,
	VAR_GROUP_TYPE_TIMECODE,
	VAR_GROUP_TYPE_FRAME,
	VAR_GROUP_TYPE_PECM,
	VAR_GROUP_TYPE_SP,
	VAR_GROUP_TYPE_LAST
}VAR_GROUP_TYPE;

typedef struct VAR_GROUP_LAST_DATA_
{
	META_PACKET_NUM     pktNum;
	META_TIME	        time;
	META_PDL_POL_VAL    polarity;
	XBOOL			    inUse;
}VAR_GROUP_LAST_DATA;

/* 
	this type definition is located here to avoid a circular type 
	definition conflict between the definitions of the following 2
	structures which each structure contains a data field of type
	of the other structure
 */
typedef struct ES_PID_DATA_ ES_PID_DATA;

typedef struct ECM_PID_DATA_
{
	XUSHORT                ecmPid;
	ES_PID_DATA			   *pEsPidData[MDI_LOGIC_MAX_SCR_STREAMS];
	VAR_GROUP_LAST_DATA    pecmLastData;
	XBOOL				   inUse;
}ECM_PID_DATA;

struct ES_PID_DATA_
{
	XUSHORT 			   esPid;
	ECM_PID_DATA		   *pEcmPidData;
	VAR_GROUP_LAST_DATA    spLastData;
	XBOOL				   inUse;
};

/*TODO: change VAR_GROUP_TYPE_LAST-2 to a #define*/

typedef struct MDI_LOGIC_DESC_
{
	MDI_LOGIC_CONTEXT       contextHandle;
	/* 
		The following substruction of 2 stands for omitting 
		VAR_GROUP_TYPE_PECM, VAR_GROUP_TYPE_SP (for which the last data is
		stored separately in the ecmPidData and esPidData structures) and 
		VAR_GROUP_TYPE_LAST (for which no last data should be stored)
	 */
	VAR_GROUP_LAST_DATA     varGroupLastData[VAR_GROUP_TYPE_LAST-2];
	ECM_PID_DATA	        ecmPidData[MDI_LOGIC_MAX_SCR_STREAMS];
	ES_PID_DATA			    esPidData[MDI_LOGIC_MAX_SCR_STREAMS];
}MDI_LOGIC_DESC;

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

static MDI_LOGIC_DESC    mdiLogicDescs[MDI_LOGIC_MAX_CONTEXTS];



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*<<<<<<<<<<<<<<<<<<<< local (static) functions prototypes >>>>>>>>>>>>>>>>>>*/
static MDI_LOGIC_STATUS getContextDescByHandle(
	MDI_LOGIC_CONTEXT    contextHandle,
	MDI_LOGIC_DESC		 **ppContextDesc);

static void updateVarGroupPacketAndTime(
	VAR_GROUP_LAST_DATA    *pVarGroupLastData,
	META_PACKET_NUM		   packetsOff,
	META_TIME			   time);

static void updateGlobalAndVarGroupsData(
	VAR_GROUP_TYPE         varGroupType,
	VAR_GROUP_LAST_DATA    *pGlobalVarGroupLastData,
	VAR_GROUP_LAST_DATA    *pVarGroupLastData,
	META_PACKET_NUM		   packetsOff,
	META_TIME			   time,
	META_PDL_POL_VAL	   polarity);

static MDI_LOGIC_STATUS verifyPacketAndTime(
	VAR_GROUP_TYPE           varGroupType,
	VAR_GROUP_LAST_DATA      *pGlobalVarGroupLastData,
	VAR_GROUP_LAST_DATA      *pVarGroupLastData,
	ECM_PID_DATA             *pEcmPidData,
	ES_PID_DATA				 *pEsPidData,
	META_PACKET_NUM		     currPacketsOff,
	META_TIME				 currTime,
	XUSHORT				     currPid,
	META_PDL_POL_VAL		 currPolarity);

static MDI_LOGIC_STATUS verifyData(VAR_GROUP_TYPE         varGroupType,
								   VAR_GROUP_LAST_DATA    *pVarGroupLastData,
								   XUSHORT				  currPid,
								   META_PDL_POL_VAL		  currPolarity);

static MDI_LOGIC_STATUS getEcmPidDataByEcmPid(
	MDI_LOGIC_DESC			 *pContextDesc,
	XUSHORT                  ecmPid,
	ECM_PID_DATA             **ppEcmPidData);

static MDI_LOGIC_STATUS getEsPidDataByEsPid(
	MDI_LOGIC_DESC			 *pContextDesc,
	XUSHORT				     esPid,
	ES_PID_DATA				 **ppEsPidData);

static void getVarGroupLastDataByType(
	VAR_GROUP_TYPE           varGroupType,
	MDI_LOGIC_DESC			 *pContextDesc,
	ECM_PID_DATA             *pEcmPidData,
	ES_PID_DATA				 *pEsPidData,
	VAR_GROUP_LAST_DATA		 **ppVarGroupLastData);


/* printing functions are NOT compiled in non debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
static XULONG XI64Low(const XI64 *value);

static XLONG XI64Hi(const XI64 *value);

static char *mdiLogicStatusToString(MDI_LOGIC_STATUS logicStatus);
#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*<<<<<<<<<<<<<<<<<<<< MDI Logic interface implementation >>>>>>>>>>>>>>>>>>>*/

/*===========================================================================*/
MDI_LOGIC_STATUS MdiLogicInit(void)
{
	int i, j, k;

	XDEBUG_DEFINE_FUNC(MdiLogicInit)

	for(i = 0; i < MDI_LOGIC_MAX_CONTEXTS; i++)
	{
		mdiLogicDescs[i].contextHandle = MDI_LOGIC_INVALID_HANDLE;
		/* 
			The following substruction of 2 stands for omitting 
			VAR_GROUP_TYPE_PECM, VAR_GROUP_TYPE_SP (for which the last data is
			stored separately in the pecmData and spData structures) and 
			VAR_GROUP_TYPE_LAST (for which no last data should be stored)
		 */
		for(j = 0; j < (VAR_GROUP_TYPE_LAST-2); j++)
		{
			mdiLogicDescs[i].varGroupLastData[j].inUse = XFALSE;
		}
		for(j = 0; j < MDI_LOGIC_MAX_SCR_STREAMS; j++)
		{
			mdiLogicDescs[i].ecmPidData[j].inUse = XFALSE;
			mdiLogicDescs[i].ecmPidData[j].pecmLastData.inUse = XFALSE;
			for(k = 0; k < MDI_LOGIC_MAX_SCR_STREAMS; k++)
			{
				mdiLogicDescs[i].ecmPidData[j].pEsPidData[k] = XNULL;
			}

			mdiLogicDescs[i].esPidData[j].inUse = XFALSE;
			mdiLogicDescs[i].esPidData[j].spLastData.inUse = XFALSE;
			mdiLogicDescs[i].esPidData[j].pEcmPidData = XNULL;
		}
	}
	
	XDEBUG_HIGH_REPORT_0(0u, "MDI Logic module initialized"); 
	return (MDI_LOGIC_SUCCESS);
}

/*===========================================================================*/
MDI_LOGIC_STATUS MdiLogicOpenPdlSession(MDI_LOGIC_CONTEXT    *pContextHandle)
{	
	XDEBUG_DEFINE_FUNC(MdiLogicOpenPdlSession)
	
	MDI_LOGIC_STATUS		status;
	XUSHORT 		  count;	
	
	status			= MDI_LOGIC_SUCCESS;
	*pContextHandle = MDI_LOGIC_INVALID_HANDLE;
	
	for(count=0;count<MDI_LOGIC_MAX_CONTEXTS;count++)
	{
	 	if (mdiLogicDescs[count].contextHandle == MDI_LOGIC_INVALID_HANDLE)
		{			
		 	mdiLogicDescs[count].contextHandle = (count+1);
			*pContextHandle = mdiLogicDescs[count].contextHandle ;
			XDEBUG_LOW_REPORT_1(0u, "New session is opened - allocated context:%x",*pContextHandle);    
			break;
	 	}

	}
	/* If there are no unused entries, then return error */
	if(*pContextHandle == MDI_LOGIC_INVALID_HANDLE)
	{
		status = MDI_LOGIC_FAIL_NO_AVAIL_CONTEXT;
		XDEBUG_ERROR_0(0u, "Error when trying to open new session - no context "
			"handle available to be allocated");
	}

	return (status);
}

/*===========================================================================*/
MDI_LOGIC_STATUS MdiLogicClosePdlSession(
	MDI_LOGIC_CONTEXT    contextHandle,
	MDI_LOGIC_STATUS     *pMdiFilesStatus)
{	
	int						 i, j;
	MDI_LOGIC_STATUS		 status;
	MDI_LOGIC_DESC			 *pContextDesc;
	VAR_GROUP_LAST_DATA		 *pPmtVarGroupLastData;

	XDEBUG_DEFINE_FUNC(MdiLogicClosePdlSession)
	
	status = MDI_LOGIC_SUCCESS;

	/*
		Get the context's descriptor; Return error if the given context handle
		is not in the contexts array
	 */
	status = getContextDescByHandle(contextHandle, &pContextDesc);
	if(status != MDI_LOGIC_SUCCESS)
	{
		XDEBUG_ERROR_1(0u, "Error when trying to close session - Invalid "
			"context handle: %x", contextHandle);
	}
	else /* We did find the handle's entry */
	{
		/* update the returned value of MDI Files status */
		getVarGroupLastDataByType(VAR_GROUP_TYPE_VPMT,
								  pContextDesc,
								  XNULL,
								  XNULL,
							      &pPmtVarGroupLastData);

		/* 
			TBD: is the returned status - pMdiFilesStatus - 
			affected only by VPMT occurence? 
		 */
		/* 
			if VPMT PDL event WAS NOT received for the given PDL session - 
			return a missing event status 
		 */
        
		if(pPmtVarGroupLastData->inUse == XTRUE)
	{
			*pMdiFilesStatus = MDI_LOGIC_SUCCESS;
		}
		else /* VPMT event was not received */
		{
			*pMdiFilesStatus = MDI_LOGIC_MISSING_EVENT;
		}

    
		/* Invalidate the context descriptor for the given context handle */
		pContextDesc->contextHandle	= MDI_LOGIC_INVALID_HANDLE;
		/* 
			The following substruction of 2 stands for omitting 
			VAR_GROUP_TYPE_PECM, VAR_GROUP_TYPE_SP (for which the last data is
			stored separately in the pecmData and spData structures) and 
			VAR_GROUP_TYPE_LAST (for which no last data should be stored)
		 */
		for(i = 0; i < (VAR_GROUP_TYPE_LAST-2); i++)
		{
			pContextDesc->varGroupLastData[i].inUse = XFALSE;
		}

		for(i = 0; i < MDI_LOGIC_MAX_SCR_STREAMS; i++)
		{
			pContextDesc->ecmPidData[i].inUse = XFALSE;
			pContextDesc->ecmPidData[i].pecmLastData.inUse = XFALSE;
			for(j = 0; j < MDI_LOGIC_MAX_SCR_STREAMS; j++)
			{
				pContextDesc->ecmPidData[i].pEsPidData[j] = XNULL;
			}

			pContextDesc->esPidData[i].inUse = XFALSE;
			pContextDesc->esPidData[i].spLastData.inUse = XFALSE;
			pContextDesc->esPidData[i].pEcmPidData = XNULL;
		}
	} /* end of else (valid context handle) */

	return (status);
}

/*===========================================================================*/
MDI_LOGIC_STATUS MdiLogicCheckPdlEventData(MDI_LOGIC_CONTEXT    contextHandle,
                                           META_PDL_EVENT       *pPdlEvent)
{
	MDI_LOGIC_STATUS		 status;
	MDI_LOGIC_DESC			 *pContextDesc;
	VAR_GROUP_TYPE           varGroupType;
	META_PDL_POL_VAL		 currPolarity;
	ECM_PID_DATA             *pCurrEcmPidData;
	ES_PID_DATA				 *pCurrEsPidData;
	VAR_GROUP_LAST_DATA		 *pCurrVarGroupLastData;
	VAR_GROUP_LAST_DATA		 *pGlobalVarGroupLastData;

	XDEBUG_DEFINE_FUNC(MdiLogicCheckPdlEventData)

	status = MDI_LOGIC_SUCCESS;
	pCurrEcmPidData = XNULL;
	pCurrEsPidData = XNULL;
	currPolarity = META_PDL_POL_VAL_CLEAR;

	/*TODO: move over the code and replace main branch to be first in all
	if sentences*/

	/* TODO: divide this function to several small functions */

	/*
		Get the context's descriptor; Return error if the given context handle
		is not in the contexts array
	 */
	status = getContextDescByHandle(contextHandle, &pContextDesc);
	if(status != MDI_LOGIC_SUCCESS)
	{
		XDEBUG_ERROR_1(0u, "Error when trying to access the context - Invalid "
			"context handle: %x", contextHandle);
	}
	else /* We did find the handle's entry */
	{
		switch(pPdlEvent->type)
		{
			case META_PDL_EVENT_TYPE_TIME_BASED:
				varGroupType = VAR_GROUP_TYPE_TIME_BASED;
				break;
			case META_PDL_EVENT_TYPE_VPMT:
				varGroupType = VAR_GROUP_TYPE_VPMT;
				break;
			case META_PDL_EVENT_TYPE_PECM:
				status = getEcmPidDataByEcmPid(pContextDesc,
											   pPdlEvent->pid,
											   &pCurrEcmPidData);
				if(status != MDI_LOGIC_SUCCESS)
				{
					XDEBUG_ERROR_1(0u, "Error when trying to locate the ECM PID "
						"data - ECM PID %d was not added", pPdlEvent->pid);
					XERR_GO(status == MDI_LOGIC_SUCCESS);
				}

				currPolarity = pPdlEvent->data.pecmData.polarity;
				varGroupType = VAR_GROUP_TYPE_PECM;
				break;
			case META_PDL_EVENT_TYPE_PCR:
				varGroupType = VAR_GROUP_TYPE_PCR;
				break;
			case META_PDL_EVENT_TYPE_TIMECODE:
				varGroupType = VAR_GROUP_TYPE_TIMECODE;
				break;
			case META_PDL_EVENT_TYPE_FRAME:
				varGroupType = VAR_GROUP_TYPE_FRAME;
				break;
			case META_PDL_EVENT_TYPE_SP:
				status = getEsPidDataByEsPid(pContextDesc,
											 pPdlEvent->pid,
											 &pCurrEsPidData);
				if(status != MDI_LOGIC_SUCCESS)
				{
					XDEBUG_ERROR_1(0u, "Error when trying to locate the ES PID "
						"data - ES PID %d was not added", pPdlEvent->pid);
					XERR_GO(status == MDI_LOGIC_SUCCESS);
				}

				currPolarity = pPdlEvent->data.scramble_polarity_data.polarity;
				varGroupType = VAR_GROUP_TYPE_SP;
				break;
			case META_PDL_EVENT_TYPE_TRANS_TYPE:
			case META_PDL_EVENT_TYPE_LAST:
			default:
				/*
					META_PDL_EVENT_TYPE_FIXED_DATA, 
					META_PDL_EVENT_TYPE_TRANS_TYPE,
					and META_PDL_EVENT_TYPE_ENCOD_TYPE are PDL event types
					that are unexpected to be checked by the MDI Logic, and
					therefore treated as any other unexpected PDL event type
				 */
				/*XDEBUG_ERROR_1(0u, "Error when checking event data - Unexpected "
				"event type: %s", MetaPdlEventTypeToString(pPdlEvent->type));
				 */
				XERR_RAISE(status, MDI_LOGIC_UNEXPECTED_EVENT);
				break;
		} /* end of switch (on PDL event type) */
		
		/* 
			get pointers for both current event's variable group last data
			and global variable list last data
		 */
		getVarGroupLastDataByType(varGroupType,
								  pContextDesc,
								  pCurrEcmPidData,
								  pCurrEsPidData,
								  &pCurrVarGroupLastData);

		getVarGroupLastDataByType(VAR_GROUP_TYPE_GLOBAL,
							  pContextDesc,
							  XNULL,
							  XNULL,
							  &pGlobalVarGroupLastData);

		/* If not the 1st event to be checked */
		if(pGlobalVarGroupLastData->inUse == XTRUE)
		{
			/* verify packet and time */
			status =  verifyPacketAndTime(varGroupType,
										  pGlobalVarGroupLastData,
										  pCurrVarGroupLastData,
										  pCurrEcmPidData,
										  pCurrEsPidData,
										  pPdlEvent->packet,
										  pPdlEvent->timeOffset,
										  pPdlEvent->pid,
										  currPolarity);
			if(status != MDI_LOGIC_SUCCESS)
			{
				XDEBUG_ERROR_1(0u, "Error during packet/time verification: %s",
					mdiLogicStatusToString(status));
				XERR_GO(status == MDI_LOGIC_SUCCESS);
			}
			
			/* 
				If the current PDL event type is PECM or Scrambling polarity,
				and a PDL event of the same type preceded it (and on the 
				same PID)
		     */
		    if(   (  (pPdlEvent->type == META_PDL_EVENT_TYPE_PECM)  
			       ||(pPdlEvent->type == META_PDL_EVENT_TYPE_SP))
			   && (pCurrVarGroupLastData->inUse == XTRUE))
			{
				/* verify data */
				status = verifyData(varGroupType,
									pCurrVarGroupLastData,
								    pPdlEvent->pid,
									currPolarity);
				if(status != MDI_LOGIC_SUCCESS)
				{
					XDEBUG_ERROR_1(0u, "Error during data verification: %s",
						mdiLogicStatusToString(status));
					XERR_GO(status == MDI_LOGIC_SUCCESS);
				}				
			}
		} /* end of if (not the 1st event to be stored) */

	    /* 
			If is expected PDL event type and the first event to be stored 
			OR NOT the first event to be stored -
			update the data of the variable group for this specific event's 
			type and of the variable group representing the global list
         */
		updateGlobalAndVarGroupsData(varGroupType,
									 pGlobalVarGroupLastData,
									 pCurrVarGroupLastData,
									 pPdlEvent->packet,
									 pPdlEvent->timeOffset,
									 currPolarity);	

	} /* end of else (valid context handle) */

XDEBUG_EXIT_POINT;
	return (status);
}


/*===========================================================================*/
MDI_LOGIC_STATUS MdiLogicAddCaComp(MDI_LOGIC_CONTEXT    contextHandle,
								  XUSHORT 				ecmPid)
{
	int						 i = -1;
	int						 freeEcmPidSlotIndex = -1;
	XBOOL					 foundSlotForEcmPid;
    MDI_LOGIC_STATUS		 status;
	MDI_LOGIC_DESC			 *pContextDesc;

	XDEBUG_DEFINE_FUNC(MdiLogicAddCaComp)

	status = MDI_LOGIC_SUCCESS;
	foundSlotForEcmPid = XFALSE;

	/*
		Get the context's descriptor; Return error if the given context handle
		is not in the contexts array
	 */
	status = getContextDescByHandle(contextHandle, &pContextDesc);
	if(status != MDI_LOGIC_SUCCESS)
	{
		XDEBUG_ERROR_1(0u, "Error when trying to access the context - Invalid "
			"context handle: %x", contextHandle);
		XERR_GO(status == MDI_LOGIC_SUCCESS);
	}
	else /* We did find the handle's entry */
	{
		/* 
			search for a free slot for the new ECM PID and make sure
			that this ECM PID was not already added
		*/
		for(i = 0; i < MDI_LOGIC_MAX_SCR_STREAMS; i++)
		{
			/* if there is a free slot for the new ECM PID */
			if(    foundSlotForEcmPid == XFALSE 
				&& (pContextDesc->ecmPidData[i].inUse == XFALSE))
			{
				/* save the index of the free slot */
				foundSlotForEcmPid = XTRUE;
				freeEcmPidSlotIndex = i;
			}

			/* if the new ECM PID was already added before */
			if(    (pContextDesc->ecmPidData[i].inUse == XTRUE)
				&& (pContextDesc->ecmPidData[i].ecmPid == ecmPid))
			{
				XDEBUG_ERROR_1(0u, "Error when trying to add CA component %d - ECM "
					"PID already exist!", ecmPid);
				XERR_RAISE(status, MDI_LOGIC_FAILURE);
			}
		}
		
		/* if found a free slot for the new ECM PID */
		if(foundSlotForEcmPid)
		{
			pContextDesc->ecmPidData[freeEcmPidSlotIndex].ecmPid = ecmPid;
			pContextDesc->ecmPidData[freeEcmPidSlotIndex].inUse = XTRUE;
		}
		else /* !foundSlotForEcmPid */
		{
			XDEBUG_ERROR_1(0u, "Error when trying to add CA component %d - too "
				"many ecm PIDs", ecmPid);
			XERR_RAISE(status, MDI_LOGIC_FAILURE);
		}
	}

XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
MDI_LOGIC_STATUS MdiLogicAddStreamComp(MDI_LOGIC_CONTEXT    contextHandle,
									  XUSHORT               esPid,
									  XUSHORT 			    ecmPid)
{
	int						 i = -1;
	int						 freeEsPidSlotIndex = -1;
	int						 freeCoupledEsPidSlotIndex = -1;
	XBOOL					 foundSlotForEsPid; 
	XBOOL					 foundSlot4CoupledEsPid;
    MDI_LOGIC_STATUS		 status;
	MDI_LOGIC_DESC			 *pContextDesc;
	ECM_PID_DATA             *pCoupledEcmPidData;

	XDEBUG_DEFINE_FUNC(MdiLogicAddStreamComp)

	status = MDI_LOGIC_SUCCESS;
	foundSlotForEsPid = XFALSE;
	foundSlot4CoupledEsPid = XFALSE;

	/* TODO: divide this function to several small functions */

	/*
		Get the context's offset; Return error if the given context handle
		is not in the contexts array
	 */
	status = getContextDescByHandle(contextHandle, &pContextDesc);
	if(status != MDI_LOGIC_SUCCESS)
	{
		XDEBUG_ERROR_1(0u, "Error when trying to access the context - Invalid "
			"context handle: %x", contextHandle);
		XERR_GO(status == MDI_LOGIC_SUCCESS);
	}
	else /* We did find the handle's entry */
	{
		/* search for a free slot for the new ES PID */
		for(i = 0; i < MDI_LOGIC_MAX_SCR_STREAMS; i++)
		{
			/* if there is a free slot for the new ES PID */
			if(    (foundSlotForEsPid == XFALSE)
				&& (pContextDesc->esPidData[i].inUse == XFALSE))
			{
				foundSlotForEsPid = XTRUE;
				freeEsPidSlotIndex = i;
			} 

			/* if the new ES PID was already added before */
			if(    (pContextDesc->esPidData[i].inUse == XTRUE)
				&& (pContextDesc->esPidData[i].esPid == esPid))
			{
				XDEBUG_ERROR_1(0u, "Error when trying to add stream component %d "
					"- ES PID already exist!", esPid);
				XERR_RAISE(status, MDI_LOGIC_FAILURE);
			}
		} /*end of for (searching a slot for ES PID)*/

		/* if found a free slot for the new ES PID */
		if(foundSlotForEsPid)
		{
			pContextDesc->esPidData[freeEsPidSlotIndex].esPid = esPid;
			pContextDesc->esPidData[freeEsPidSlotIndex].inUse = XTRUE;
			
			/* search for the coupled ECM PID */
			status = getEcmPidDataByEcmPid(pContextDesc,
										   ecmPid,
										   &pCoupledEcmPidData);
			if(status != MDI_LOGIC_SUCCESS)
			{
				XDEBUG_ERROR_2(0u, "Error when trying to add stream component "
					"%d - coupled ecm PID %d does not exist", esPid,
					ecmPid);
				XERR_RAISE(status, MDI_LOGIC_FAILURE);
			}

			/* 
				save a pointer from this ES PID to the coupled
				ECM PID 
			 */
			pContextDesc->esPidData[freeEsPidSlotIndex].pEcmPidData = 
				pCoupledEcmPidData;
						
			/* 
				search for a free slot for a pointer to the new
				ES PID in the coupled ES PIDs list of the coupled
				ECM PID
			 */
			for(i = 0; i < MDI_LOGIC_MAX_SCR_STREAMS; i++)
			{
				/* 
					if there is a free slot for a pointer to the
					new ES PID 
				*/
				if(    (foundSlot4CoupledEsPid == XFALSE)
					&& (pCoupledEcmPidData->pEsPidData[i]== XNULL))
				{
					foundSlot4CoupledEsPid = XTRUE;
					freeCoupledEsPidSlotIndex = i;
				}

				/* 
					if the pointer to the new ES PID was already 
					added before 
				 */
				if(    (pCoupledEcmPidData->pEsPidData[i]!= XNULL)
					&& (pCoupledEcmPidData->
					pEsPidData[i]->esPid == esPid))
				{
					XDEBUG_ERROR_2(0u, "Error when trying to add stream "
						"component %d - this ES PID was already "
						"coupled with ECM PID %d", esPid, ecmPid);
					XERR_RAISE(status, MDI_LOGIC_FAILURE);
				}
			} /* end of for
			    (searching a place for the ES PID pointer) */
					
			/* 
				if found a free slot for a pointer to the
				new ES PID
			 */
			if(foundSlot4CoupledEsPid)
			{
				pCoupledEcmPidData->
					pEsPidData[freeCoupledEsPidSlotIndex] = 
					&pContextDesc->esPidData[freeEsPidSlotIndex];
			}
			else /* !foundSlot4CoupledEsPid */
			{
				XDEBUG_ERROR_2(0u, "Error when trying to add stream "
					"component %d - coupled ECM PID %d has too "
					"many attached ES PIDs", esPid, ecmPid);
				XERR_RAISE(status, MDI_LOGIC_FAILURE);
			}
		}
		else /* !foundSlotForEsPid */
		{
			XDEBUG_ERROR_1(0u, "Error when trying to add stream component %d - "
				"too many ES PIDs", esPid);
				XERR_RAISE(status, MDI_LOGIC_FAILURE);
		}
	} /* end of else (We did find the handle's entry) */

XDEBUG_EXIT_POINT;
	return (status);
}


/*<<<<<<<<<<<<<<<<< local (static) functions implementation >>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
/**   @brief Gets a pointer to the context descriptor for the given context 
  *          handle
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[out] ppContextDesc a pointer to the pointer of the contest 
  *				  descriptor for the given context handle
  *	  @return MDI_LOGIC_SUCCESS If this request was successfully processed
  *	  @return MDI_LOGIC_FAIL_INVALID_CONTEXT If this request failed due to
  *           invalid context parameter
  */
/*---------------------------------------------------------------------------*/
static MDI_LOGIC_STATUS getContextDescByHandle(
	MDI_LOGIC_CONTEXT    contextHandle,
	MDI_LOGIC_DESC		 **ppContextDesc)
{

	MDI_LOGIC_STATUS		 status;
	XULONG Index = 0;

	XDEBUG_DEFINE_FUNC(getContextDescByHandle)
	
	status = MDI_LOGIC_SUCCESS;

	Index = contextHandle-1;
	if (mdiLogicDescs[Index].contextHandle != contextHandle)
	{
		status = MDI_LOGIC_FAIL_INVALID_CONTEXT;
		XDEBUG_ERROR_1(0u, "Error when trying to locate the context - Invalid "
			"context handle: %x", contextHandle);		
	}
	else /* The entry at this handle's offset contains the handle */
	{
		/* 
			return the pointer to the contest descriptor 
			for the given context handle 
		 */
		*ppContextDesc = &mdiLogicDescs[Index]; 
	}

	return (status);
}

/*---------------------------------------------------------------------------*/
/**   @brief Updates the packets offset and the time of the variable group
  *			 from the given type and of the given context
  *          (and also mark this variable group data as in use)
  *   @param[in] pVarGroupLastData a pointer to the given variable group last
  *				 data
  *   @param[in] packetsOff the packets offset to update to
  *   @param[in] time the time to update to
  */
/*---------------------------------------------------------------------------*/
static void updateVarGroupPacketAndTime(
	VAR_GROUP_LAST_DATA    *pVarGroupLastData,
	META_PACKET_NUM		   packetsOff,
	META_TIME			   time)
{	
	/* update the packets offset */
	XI64Set(&pVarGroupLastData->pktNum, &packetsOff);

	/* update the time */
	XI64Set(&pVarGroupLastData->time, &time);
					
	/* mark that this variable group data is in use */
	pVarGroupLastData->inUse = XTRUE;
}

/*---------------------------------------------------------------------------*/
/**   @brief Updates the variable group from a given type and of the given
  *          context
  *
  *          Updates the packets offset, the time and - only for PECM and 
  *          scrambling polarity events - the polarity value.
  *          Updates also for the variable group representing the global list
  *   @param[in] varGroupType the type of the variable group
  *   @param[in] pGlobalVarGroupLastData a pointer to the global variable 
  *				 group last data
  *   @param[in] pVarGroupLastData a pointer to the given variable group last
  *				 data
  *   @param[in] packetsOff the packets offset to update to
  *   @param[in] time the time to update to
  *   @param[in] polarity the polarity value to update to
  */
/*---------------------------------------------------------------------------*/
static void updateGlobalAndVarGroupsData(
	VAR_GROUP_TYPE           varGroupType,
	VAR_GROUP_LAST_DATA		 *pGlobalVarGroupLastData,
	VAR_GROUP_LAST_DATA		 *pVarGroupLastData,
	META_PACKET_NUM		     packetsOff,
	META_TIME				 time,
	META_PDL_POL_VAL		 polarity)
{
	/* 
		update the last event global parameter for all the
		global variables list
	 */
	updateVarGroupPacketAndTime(pGlobalVarGroupLastData,
								packetsOff,
								time);

	/*
		update the last event global parameter for this PDL
		event type
	 */
	updateVarGroupPacketAndTime(pVarGroupLastData,
								packetsOff,
								time);

	/* if PDL event type is PECM or scrambling polarity */
	if(   (varGroupType == VAR_GROUP_TYPE_PECM) 
		||(varGroupType == VAR_GROUP_TYPE_SP))
	{
		/* update the polarity value */
		pVarGroupLastData->polarity = polarity;
	}
}

/*---------------------------------------------------------------------------*/
/**   @brief  Verify the packet and time of the current PDL event against a 
  *			  set of MDI Logic requirements      
  *   @param[in] varGroupType the type of the variable group
  *   @param[in] pGlobalVarGroupLastData a pointer to the global variable 
  *				 group last data
  *   @param[in] pVarGroupLastData a pointer to the given variable group last
  *				 data
  *   @param[in] pEcmPidData a pointer to the ECM_PID_DATA structure
  *              for the given ECM PID (if current event type is PECM)
  *   @param[in] pEsPidData a pointer to the ES_PID_DATA structure
  *              for the given ES PID (if current event type is SP)
  *   @param[in] currPacketsOff the packets offset of the current PDL event 
  *   @param[in] currTime the time of the current PDL event
  *   @param[in] currPid the pid of the current PDL event
  *   @param[in] currPolarity the polarity value of the current PDL event
  *	  @return MDI_LOGIC_SUCCESS If the PDL event packet or time verification
  *           resulted in success
  *	  @return MDI_LOGIC_OUT_OF_ORDER If the PDL event packet or time 
  *			  verification failed due to out of order error
  *	  @return MDI_LOGIC_WRONG_PACKET ???
  *	  @return MDI_LOGIC_WRONG_TIME ???
  *	  @return MDI_LOGIC_WRONG_EVENT ???
  */
/*---------------------------------------------------------------------------*/
static MDI_LOGIC_STATUS verifyPacketAndTime(
	VAR_GROUP_TYPE           varGroupType,
	VAR_GROUP_LAST_DATA      *pGlobalVarGroupLastData,
	VAR_GROUP_LAST_DATA      *pVarGroupLastData,
	ECM_PID_DATA             *pEcmPidData,
	ES_PID_DATA				 *pEsPidData,
	META_PACKET_NUM		     currPacketsOff,
	META_TIME				 currTime,
	XUSHORT				     currPid,
	META_PDL_POL_VAL		 currPolarity)
{
	/* TODO: divide this function to several small functions */
	/* TODO: move the polarity checks to verifyData */

	int					i;
	MDI_LOGIC_STATUS    status;

	XDEBUG_DEFINE_FUNC(verifyPacketAndTime)
	
	status = MDI_LOGIC_SUCCESS;

	/* 
		verify that the current event's packet/time is BIGGER OR EQUAL
		to the packet/time of the last event saved 
		FOR THE GLOBAL VARIABLES LIST:

		packet(current event) >= packet(last event)
		time(current event) >= time(last event)
     */
	if(!XI64GE(&currPacketsOff, &pGlobalVarGroupLastData->pktNum))
	{
		XDEBUG_ERROR_4(0u, "Error during packet verification - Out of order:\n"
			"\t curr. event packet: %#x:%#x\n\t last global-list event "
			"packet: %#x:%#x", 
			XI64Hi(&currPacketsOff),
			XI64Low(&currPacketsOff), 
			XI64Hi(&pGlobalVarGroupLastData->pktNum), 
			XI64Low(&pGlobalVarGroupLastData->pktNum));
		XERR_RAISE(status, MDI_LOGIC_OUT_OF_ORDER);
	}

	if(!XI64GE(&currTime, &pGlobalVarGroupLastData->time))
	{
		XDEBUG_ERROR_4(0u, "Error during time verification - Out of order:\n"
			"\t curr. event time: %#x:%#x\n\t last global-list event "
			"time: %#x:%#x", 
			XI64Hi(&currTime),
			XI64Low(&currTime), 
			XI64Hi(&pGlobalVarGroupLastData->time), 
			XI64Low(&pGlobalVarGroupLastData->time));
		XERR_RAISE(status, MDI_LOGIC_OUT_OF_ORDER);
	}

	/* If this event is NOT the FIRST event OF ITS TYPE */
	if(pVarGroupLastData->inUse == XTRUE)
	{
		/* 
			verify that the current event's packet/time is BIGGER then the
			packet/time of the previous event OF THE SAME TYPE (and on the
			same PID):

			packet(current event) > packet(previous event of same type)
			time(current event) >= time(previous event of same type)
		 */
		if(!XI64GR(&currPacketsOff, &pVarGroupLastData->pktNum))
		{
			XDEBUG_ERROR_5(0u, "Error during packet verification - Out of order:\n"
				"\t curr. event packet: %#x:%#x\n\t prev. event of the same "
				"type packet: %#x:%#x\n\t event PID: %d", 
				XI64Hi(&currPacketsOff),
				XI64Low(&currPacketsOff), 
				XI64Hi(&pVarGroupLastData->pktNum),
				XI64Low(&pVarGroupLastData->pktNum),
				currPid);
			XERR_RAISE(status, MDI_LOGIC_OUT_OF_ORDER);
		}

		if(!XI64GE(&currTime, &pVarGroupLastData->time))
		{
			XDEBUG_ERROR_5(0u, "Error during time verification - Out of order:\n"
				"\t curr. event time: %#x:%#x\n\t prev. event of the same "
				"type time: %#x:%#x\n\t event PID: %d", 
				XI64Hi(&currTime),
				XI64Low(&currTime), 
				XI64Hi(&pVarGroupLastData->time), 
				XI64Low(&pVarGroupLastData->time),
				currPid);
			XERR_RAISE(status, MDI_LOGIC_OUT_OF_ORDER);
		}
	} /* end of if (not the first event of its type) */

	/* 
		If current PDL event type IS SCRAMBLING POLARITY, and if at least
		one PDL event of type PECM preceded it (on its coupled ECM PID) -

		Verify that the current event's packet/time is BIGGER then the
		packet/time of the last event OF PECM TYPE and that their
		polarity IS THE SAME (assuming that current SP value is not Clear):

		packet(current SP event) > packet(last PECM event)
		time(current SP event) > time(last PECM event)
		polarity(current SP event) = polarity(last PECM event)	
	*/
	if(    (varGroupType == VAR_GROUP_TYPE_SP)
		&& (pEsPidData->pEcmPidData->pecmLastData.inUse == XTRUE))
	{
		if(!XI64GR(&currPacketsOff,
			&pEsPidData->pEcmPidData->pecmLastData.pktNum))
		{
			XDEBUG_ERROR_6(0u, "Error during packet verification - Wrong packet:\n"
				"\t curr. SP event packet: %#x:%#x\n\t last PECM event "
				"packet: %#x:%#x\n\t ES PID: %d\n\t coupled ECM PID: %d", 
				XI64Hi(&currPacketsOff),
				XI64Low(&currPacketsOff), 
				XI64Hi(&pEsPidData->pEcmPidData->pecmLastData.pktNum), 
				XI64Low(&pEsPidData->pEcmPidData->pecmLastData.pktNum),
				currPid,
				pEsPidData->pEcmPidData->ecmPid);
			XERR_RAISE(status, MDI_LOGIC_WRONG_PACKET);
		}

		if(!XI64GR(&currTime,
			&pEsPidData->pEcmPidData->pecmLastData.time))
		{
			XDEBUG_ERROR_6(0u, "Error during time verification - Wrong time:\n"
				"\t curr. SP event time: %#x:%#x\n\t last PECM event "
				"time: %#x:%#x\n\t ES PID: %d\n\t coupled ECM PID: %d", 
				XI64Hi(&currTime),
				XI64Low(&currTime), 
				XI64Hi(&pEsPidData->pEcmPidData->pecmLastData.time), 
				XI64Low(&pEsPidData->pEcmPidData->pecmLastData.time),
				currPid,
				pEsPidData->pEcmPidData->ecmPid);
			XERR_RAISE(status, MDI_LOGIC_WRONG_TIME);
		}

		if(currPolarity != META_PDL_POL_VAL_CLEAR)
		{
			if(currPolarity != pEsPidData->pEcmPidData->pecmLastData.polarity)
			{
			/*	XDEBUG_ERROR_4(0u, "Error during event verification - Wrong event:"
					"\n\t curr. SP event polarity: %s\n\t last PECM event "
					"polarity: %s\n\t ES PID: %d\n\t coupled ECM PID: %d", 
					MetaPdlPolValToString(currPolarity), 
					MetaPdlPolValToString(
						pEsPidData->pEcmPidData->pecmLastData.polarity),
					currPid,
					pEsPidData->pEcmPidData->ecmPid);
			 */
				XERR_RAISE(status, MDI_LOGIC_WRONG_EVENT);
			}
		} /* end of if (curr. SP value is nor Clear neither Clear with ECMs) */
	} /* end of if (PDL event type IS SCRAMBLING POLARITY) */

	/* 
		If current PDL event type IS PECM , and if at least
		one PDL event of type Scrambling polarity preceded it (on at least one
		of its coupled ES PIDs) -

		Verify that the current event's packet/time is BIGGER then the
		packet/time of the last event OF SP TYPE and that their
		polarity IS OPPOSITE:

		packet(current PECM event) > packet(last SP event)
		time(current PECM event) > time(last SP event)
		polarity(current PECM event) != polarity(last SP event)
	*/
	if(varGroupType == VAR_GROUP_TYPE_PECM)
	{
		/* moving over coupled ES PIDs list for this ECM PID */
		for(i = 0; i < MDI_LOGIC_MAX_SCR_STREAMS; i++)
		{
			if(pEcmPidData->pEsPidData[i] != XNULL)
			{
				if(pEcmPidData->pEsPidData[i]->inUse == XTRUE)
				{
			if(pEcmPidData->pEsPidData[i]->spLastData.inUse == XTRUE)
			{
				if(!XI64GR(&currPacketsOff,
					&pEcmPidData->pEsPidData[i]->spLastData.pktNum))
				{
					XDEBUG_ERROR_6(0u, "Error during packet verification - Wrong "
						"packet:\n\t curr. PECM event packet: %#x:%#x\n\t "
						"last SP event packet: %#x:%#x\n\t ECM PID: %d\n\t "
						"coupled ES PID: %d", 
						XI64Hi(&currPacketsOff),
						XI64Low(&currPacketsOff), 
						XI64Hi(&pEcmPidData->pEsPidData[i]->spLastData.pktNum), 
						XI64Low(
						&pEcmPidData->pEsPidData[i]->spLastData.pktNum),
						currPid,
						pEcmPidData->pEsPidData[i]->esPid);
					XERR_RAISE(status, MDI_LOGIC_WRONG_PACKET);
				}

				if(!XI64GR(&currTime,
					&pEcmPidData->pEsPidData[i]->spLastData.time))
				{
					XDEBUG_ERROR_6(0u, "Error during time verification - Wrong "
						"time:\n\t curr. PECM event time: %#x:%#x\n\t "
						"last SP event time: %#x:%#x\n\t ECM PID: %d\n\t "
						"coupled ES PID: %d", 
						XI64Hi(&currTime),
						XI64Low(&currTime), 
						XI64Hi(&pEcmPidData->pEsPidData[i]->spLastData.time), 
						XI64Low(&pEcmPidData->pEsPidData[i]->spLastData.time),
						currPid,
						pEcmPidData->pEsPidData[i]->esPid);
					XERR_RAISE(status, MDI_LOGIC_WRONG_TIME);
				}

				if(currPolarity == 
					pEcmPidData->pEsPidData[i]->spLastData.polarity)
				{
				/*	XDEBUG_ERROR_4(0u, "Error during event verification - Wrong "
						"event:\n\t curr. PECM event polarity: %s\n\t "
						"last SP event polarity: %s\n\t ECM PID: %d\n\t "
						"coupled ES PID: %d", 
						MetaPdlPolValToString(currPolarity), 
						MetaPdlPolValToString(
							pEcmPidData->pEsPidData[i]->spLastData.polarity),
						currPid,
						pEcmPidData->pEsPidData[i]->esPid);
				 */
					XERR_RAISE(status, MDI_LOGIC_WRONG_EVENT);
				}
					} /* end of if (at least one SP change event occured already on this coupled ES PID) */
			}/* end of if (current slot contains a coupled ES PID) */
			} /* end of if (current slot is not XNULL) */
		} /* end of for (moving over coupled ES PIDs list for this ECM PID) */
	} /* end of if (PDL event type IS PECM) */

XDEBUG_EXIT_POINT;
	return (status);
}

/*---------------------------------------------------------------------------*/
/**   @brief Verify the data/payload of the current PDL event against a set 
  *          of MDI Logic requirements
  *   @param[in] varGroupType the type of the variable group
  *   @param[in] pVarGroupLastData a pointer to the given variable group last
  *				 data
  *   @param[in] currPid the pid of the current PDL event
  *   @param[in] currPolarity the polarity value of the current PDL event
  *	  @return MDI_LOGIC_SUCCESS ???
  *	  @return MDI_LOGIC_WRONG_EVENT ???
  */
/*---------------------------------------------------------------------------*/
static MDI_LOGIC_STATUS verifyData(VAR_GROUP_TYPE         varGroupType,
								   VAR_GROUP_LAST_DATA    *pVarGroupLastData,
								   XUSHORT				  currPid,								  
								   META_PDL_POL_VAL		  currPolarity)
{
	MDI_LOGIC_STATUS    status;
	META_PDL_EVENT_TYPE currPdlEventType;

	XDEBUG_DEFINE_FUNC(verifyData)
	
	status = MDI_LOGIC_SUCCESS;

	/* 
		Asserting that verifyData() is called ONLY for PDL event type of
		PECM or Scrambling polarity (will be removed in non-debug version)
	 */
	XDEBUG_ASSERT(   (varGroupType == VAR_GROUP_TYPE_SP)
				  || (varGroupType == VAR_GROUP_TYPE_PECM));
	
	/* 
		Verify that the current event's polarity is DIFFERENT then the
		polarity of the previous event OF THE SAME TYPE (and on the same PID):

		polarity(current event) != polarity(previous event of same type)
	*/
	if(currPolarity == pVarGroupLastData->polarity)
	{
		/* 
			converting from variable group type to PDL event type
			(for debug reasons)
		 */
		if(varGroupType == VAR_GROUP_TYPE_SP)
		{
			currPdlEventType = META_PDL_EVENT_TYPE_SP;
		}
		else /* following the above assert => variable group type MUST be PECM */
		{
			currPdlEventType = META_PDL_EVENT_TYPE_PECM;
		}
		/*XDEBUG_ERROR_4(0u, "Error during event verification - Wrong event:\n"
			"\t event's type: %s\n\t curr. event polarity: %s\n"
			"\t last event of the same type polarity: %s\n\t event PID: %d",
			MetaPdlEventTypeToString(currPdlEventType),
			MetaPdlPolValToString(currPolarity), 
			MetaPdlPolValToString(pVarGroupLastData->polarity),
			currPid);
		*/
		XERR_RAISE(status, MDI_LOGIC_WRONG_EVENT);
	}

XDEBUG_EXIT_POINT;
	return (status);
}

/*---------------------------------------------------------------------------*/
/**   @brief Get a pointer to the ECM_PID_DATA by the given ECM PID
  *   @param[in] pContextDesc a pointer to the given context descriptor
  *   @param[in] ecmPid the ECM PID
  *   @param[out] ppEcmPidData a pointer to the pointer of the ECM PID data 
  *				  structure for the given ECM PID
  *	  @return MDI_LOGIC_SUCCESS If this request was successfully processed
  *	  @return MDI_LOGIC_FAILURE If the given ecmPid was not added previously
  *			  by a call to MdiLogicAddCaComp
  *	  @pre MdiLogicAddCaComp was called for the given ECM PID
  */
/*---------------------------------------------------------------------------*/
static MDI_LOGIC_STATUS getEcmPidDataByEcmPid(
	MDI_LOGIC_DESC			 *pContextDesc,
	XUSHORT                  ecmPid,
	ECM_PID_DATA             **ppEcmPidData)
{
	int					i;
	MDI_LOGIC_STATUS    status;
	XBOOL				foundEcmPid;

	XDEBUG_DEFINE_FUNC(getEcmPidDataByEcmPid)
	
	status = MDI_LOGIC_SUCCESS;
	foundEcmPid = XFALSE;

	/* search for a ECM_PID_DATA structure with the given ECM PID  */
	for(i = 0; (i < MDI_LOGIC_MAX_SCR_STREAMS) && (foundEcmPid == XFALSE); i++)
	{
		/* if the ECM PID was found */
		if(pContextDesc->ecmPidData[i].ecmPid == ecmPid)
		{
			foundEcmPid = XTRUE;
			*ppEcmPidData = &pContextDesc->ecmPidData[i];
		}
	}

	/* the given ECM PID was not found */
	if(foundEcmPid == XFALSE)
	{
		XDEBUG_ERROR_1(0u, "Error when trying to locate data for ECM PID "
			"%d - this CA component was not added", ecmPid);
		XERR_RAISE(status, MDI_LOGIC_FAILURE);
	}

XDEBUG_EXIT_POINT;
	return (status);
}

/*---------------------------------------------------------------------------*/
/**   @brief Get a pointer to the ES_PID_DATA by the given ES PID
  *   @param[in] pContextDesc a pointer to the given context descriptor
  *   @param[in] esmPid the elementary stream PID
  *   @param[out] ppEsPidData a pointer to the pointer of the ES PID data 
  *				  structure for the given ES PID
  *	  @return MDI_LOGIC_SUCCESS If this request was successfully processed
  *	  @return MDI_LOGIC_FAILURE If the given esPid was not added previously
  *			  by a call to MdiLogicAddStreamComp
  *	  @pre MdiLogicAddStreamComp was called for the given ES PID
  */
/*---------------------------------------------------------------------------*/
static MDI_LOGIC_STATUS getEsPidDataByEsPid(
	MDI_LOGIC_DESC			 *pContextDesc,
	XUSHORT				     esPid,
	ES_PID_DATA				 **ppEsPidData)
{
	int					i;
	MDI_LOGIC_STATUS    status;
	XBOOL				foundEsPid;

	XDEBUG_DEFINE_FUNC(getEsPidDataByEsPid)
	
	status = MDI_LOGIC_SUCCESS;
	foundEsPid = XFALSE;

	/* search for a ES_PID_DATA structure with the given ES PID  */
	for(i = 0; (i < MDI_LOGIC_MAX_SCR_STREAMS) && (foundEsPid == XFALSE); i++)
	{
		/* if the ES PID was found */
		if(pContextDesc->esPidData[i].esPid == esPid)
		{
			foundEsPid = XTRUE;
			*ppEsPidData = &pContextDesc->esPidData[i];
		}
	}

	/* the given ES PID was not found */
	if(foundEsPid == XFALSE)
	{
		XDEBUG_ERROR_1(0u, "Error when trying to locate data for ES PID "
			"%d - this stream component was not added", esPid);
		XERR_RAISE(status, MDI_LOGIC_FAILURE);
	}

XDEBUG_EXIT_POINT;
	return (status);
}

/*---------------------------------------------------------------------------*/
/**   @brief Get a pointer to the VAR_GROUP_LAST_DATA of the given type
  *   @param[in] varGroupType the type of the variable group
  *   @param[in] pContextDesc a pointer to the given context descriptor
  *   @param[in] pEcmPidData a pointer to the ECM_PID_DATA structure
  *              for the given ECM PID (if current event type is PECM)
  *   @param[in] pEsPidData a pointer to the ES_PID_DATA structure
  *              for the given ES PID (if current event type is SP)
  *   @param[out] ppVarGroupLastData a pointer to the pointer of the variable
  *				  group last data structure of the given variable group type
  */
/*---------------------------------------------------------------------------*/
static void getVarGroupLastDataByType(
	VAR_GROUP_TYPE           varGroupType,
	MDI_LOGIC_DESC			 *pContextDesc,
	ECM_PID_DATA             *pEcmPidData,
	ES_PID_DATA				 *pEsPidData,
	VAR_GROUP_LAST_DATA		 **ppVarGroupLastData)
{
	if(varGroupType == VAR_GROUP_TYPE_PECM)
	{
		*ppVarGroupLastData = &pEcmPidData->pecmLastData;
	}
	else if(varGroupType == VAR_GROUP_TYPE_SP)
	{
		*ppVarGroupLastData = &pEsPidData->spLastData;
	}
	else /* for all other possible variable group types */
	{
		*ppVarGroupLastData = &pContextDesc->varGroupLastData[varGroupType];
	}
}

/*---------------------------------------------------------------------------*/
/**   @brief Returns the value of the low part of a given XI64 value
  *   @param[in] value A pointer to the XI64 value 
  *	  @return An unsigned long value of the low part of the given XI64 value
  */
/*---------------------------------------------------------------------------*/
/* printing functions are NOT compiled in non debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
static XULONG XI64Low(const XI64 *value)
{
    XULONG low;
    XLONG high;
    XI64GetLong(value, &high, &low);
    return (low);
}

/*---------------------------------------------------------------------------*/
/**   @brief Returns the value of the high part of a given XI64 value
  *   @param[in] value A pointer to the XI64 value 
  *	  @return A long value of the high part of the given XI64 value
  */
/*---------------------------------------------------------------------------*/
static XLONG XI64Hi(const XI64 *value)
{
    XULONG low;
    XLONG high;
    XI64GetLong(value, &high, &low);
    return (high);
}

/*---------------------------------------------------------------------------*/
/**   @brief Returns a string representation of MDI_LOGIC_STATUS
  *   @param[in] logicStatus a MDI_LOGIC_STATUS enum
  *	  @return a string representing the MDI Logic status
  */
/*---------------------------------------------------------------------------*/
static char *mdiLogicStatusToString(MDI_LOGIC_STATUS logicStatus)
{
	static char resultString[MDI_LOGIC_MAX_STRING_LENGTH];

	XDEBUG_DEFINE_FUNC(mdiLogicStatusToString)

	strcpy(resultString, "Illegal MDI_LOGIC_STATUS");
	
    switch(logicStatus) 
    {
		case MDI_LOGIC_SUCCESS:
			strcpy(resultString, "MDI_LOGIC_SUCCESS");
			break;
		case MDI_LOGIC_FAILURE:
			strcpy(resultString, "MDI_LOGIC_FAILURE");
			break;
		case MDI_LOGIC_FAIL_INVALID_CONTEXT:
			strcpy(resultString, "MDI_LOGIC_FAIL_INVALID_CONTEXT");
			break;
		case MDI_LOGIC_FAIL_NO_AVAIL_CONTEXT:
			strcpy(resultString, "MDI_LOGIC_FAIL_NO_AVAIL_CONTEXT");
			break;
		case MDI_LOGIC_OUT_OF_ORDER:
			strcpy(resultString, "MDI_LOGIC_OUT_OF_ORDER");
			break;
		case MDI_LOGIC_MISSING_EVENT:
			strcpy(resultString, "MDI_LOGIC_MISSING_EVENT");
			break;
		case MDI_LOGIC_UNEXPECTED_EVENT:
			strcpy(resultString, "MDI_LOGIC_UNEXPECTED_EVENT");
			break;
		case MDI_LOGIC_INVALID_PARAM:
			strcpy(resultString, "MDI_LOGIC_INVALID_PARAM");
			break;
		case MDI_LOGIC_WRONG_EVENT:
			strcpy(resultString, "MDI_LOGIC_WRONG_EVENT");
			break;
		case MDI_LOGIC_WRONG_PACKET:
			strcpy(resultString, "MDI_LOGIC_WRONG_PACKET");
			break;
		case MDI_LOGIC_WRONG_TIME:
			strcpy(resultString, "MDI_LOGIC_WRONG_TIME");
			break;
		case MDI_LOGIC_STATUS_LAST:
			strcpy(resultString, "MDI_LOGIC_STATUS_LAST");
			break;
    }
	
	if(strcmp(resultString, "Illegal MDI_LOGIC_STATUS") == 0)
	{
		XDEBUG_ASSERT_ZERO("Invalid MDI_LOGIC_STATUS to print");
	}

    return (resultString);
}
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

/* EOF */



