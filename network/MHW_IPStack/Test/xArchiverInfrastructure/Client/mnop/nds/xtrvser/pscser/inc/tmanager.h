/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: represents tuner manager

  ===========================================================================
  VSS file:    $Workfile: TMANAGER.h $    $Revision: 33 $
  VSS last change:    $Author: Rnimrod $    $Date: 7/26/04 2:47p $    $Modtime: 7/19/04 12:54p $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* this #define is just for the test */
#define MAX_TUNER 2

#define Q_Size 1

#define FREE_STATUS			0x0		/* 0000 0000	Empty Status */
#define LIVE_STATUS			0x2		/* 0000 0010	Live Status	 */
#define RECORD_STATUS		0x4		/* 0000 0100	Record Status*/
#define EXCLUSIVE_STATUS	0x8		/* 0000 1000	Exclusive Status*/

#define	IS_INC_LIVE_STATUS(val)				(((val) & LIVE_STATUS) != 0)			/* Is tuner status include Live */
#define	IS_INC_RECORD_STATUS(val)			(((val) & RECORD_STATUS) != 0)		/* Is tuner status include Record */
#define	IS_INC_EXCLUSIVE_STATUS(val)		(((val) & EXCLUSIVE_STATUS) != 0)		/* Is tuner status include Exclusive */

#define	IS_FREE_STATUS(val)					((val) == FREE_STATUS)				/* Is tuner status equal Empty status only */
#define	IS_LIVE_STATUS(val)					((val) == LIVE_STATUS)				/* Is tuner status equal Live status only */
#define	IS_IAPP_STATUS(val)					((val) == EXCLUSIVE_STATUS)			/* Is tuner status equal Exclusive status only - meaning IAPP */
#define IS_EXCLUSIVE_RECORD_STATUS(val)     (IS_INC_RECORD_STATUS(val) && IS_INC_EXCLUSIVE_STATUS(val))  /* Is tuner status include Exclusive Record status */

#define	CLR_LIVE_STATUS(val)				((val) &= ~LIVE_STATUS)				/* Clear Live status from tuner status */
#define	CLR_RECORD_STATUS(val)				((val) &= ~RECORD_STATUS)				/* Clear Record status from tuner status */
#define	CLR_EXCLUSIVE_STATUS(val)			((val) &= ~EXCLUSIVE_STATUS)			/* Clear Exclusive status from tuner status */


typedef struct {
	XLOCATOR src;
	XLOCATOR dest;
	XPRIORITY tunerPriority;
	XULONG strategy;
	XULONG action;
} TunerRequest;

typedef enum
{
    SIGNAL_NOT_OK,
    SIGNAL_OK
} SIGNAL_STATUS;

typedef struct
{
	XLOCATOR xloc;
	XLONG TunerNum;
	SIGNAL_STATUS SignalStatus;
	XBOOL IsManualRecord;
	XTIME LastSignalChange;
	XBOOL AllSignalStatus;
	XUCHAR TunerStatus;
	XPRIORITY TunerPriority;
	XCONNECTION xconn;
	XBOOL TunerLocked;
	XPROGRAM_ID CurrProg_id;
	XBOOL is_snatch_allowed;
}TUNER_INFO;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_TunerInit(void);
/*!<
  \Description: the PSC will use this function to initialise the tuner manager
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_Notify(_in_  E_PSC_EVENT event,
							  _in_  PSC_EVENT_DATA * pEventData);
/*!<
  \Description: Notify the module about an event
  \Parameters:
      \- event : event
      \- eventData : event data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_AllocateTuner(XLOCATOR xloc,
									   XUCHAR TunerStatus,
									   XULONG* TunerNumber,
									   XBOOL isQueryOnly,
									   XBOOL isManualRecord,
									   XPRIORITY priority);
/*!<
  \Description: the PSC will use this function to allocate a tuner
				the manager will keep all the info
  \Parameters:
		In:
		  \- xloc :
		  \- TunerStatus :
		  \- setXsiPipe :
		  \- isQueryOnly :
		  \- isManualRecord :
		  \- priority :
		Out:
		  \- TunerNumber : the manager will return a free tuner
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_ReleaseTuner(XULONG TunerNumber,
									  XUCHAR TunerStatus);
/*!<
  \Description: the PSC will use this function to turn a tuner to free
				the manager will release all the tuner ressources
  \Parameters:
		In:
		  \- cat_handle :
		  \- TunerNumber : the tuner number that the PSC want to release
		  \- TunerStatus :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_GetTunerInfo(XULONG TunerNumber,
									  XUCHAR *TunerStatus,
									  XLOCATOR *xloc);
/*!<
  \Description: the PSC will use this function to ask the tuner manager info
				on a specific tuner
  \Parameters:
		In:
		  \- TunerNumber :
		Out:
		  \- TunerStatus :
		  \- xloc :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_ChangeTunerStatus(XULONG TunerNumber,
										   XUCHAR TunerStatus);
/*!<
  \Description:
  \Parameters:
      \- TunerNumber :
      \- TunerStatus :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_SaveXconnection(XULONG TunerNumber,
										 XCONNECTION xconn);
/*!<
  \Description:
  \Parameters:
      \- TunerNumber :
      \- xconn :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_GetTunerByEventRef(XLOCATOR xloc,
											XULONG *TunerNumber);
/*!<
  \Description:
  \Parameters:
      \- xloc :
      \- TunerNumber :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_GetTunerByService(XLOCATOR xloc,
											XBOOL is_exclusive,
											XULONG *TunerNumber);
/*!<
  \Description:
  \Parameters:
      \- xloc :
      \- TunerNumber :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_GetTunerByProgId(XPROGRAM_ID prog_id,
										  XULONG *TunerNumber);
/*!<
  \Description:
  \Parameters:
      \- prog_id :
      \- TunerNumber :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_QueryTunerByPipe(XCONNID xconn,
										  XULONG *TunerNumber );
/*!<
  \Description:
  \Parameters:
      \- xconn :
      \- TunerNumber :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_QueryPipe(XULONG TunerNumber,
								   XUCHAR TunerStatus,
								   XCONNID* xconn);
/*!<
  \Description:
  \Parameters:
      \- TunerNumber :
      \- TunerStatus :
      \- xconn :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_QueryFreePipe(void);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_GetLiveTuner(XULONG *TunerNumber);
/*!<
  \Description:
  \Parameters:
      \- TunerNumber :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_GetLiveXloc(XLOCATOR* livexloc);
/*!<
  \Description:
  \Parameters:
      \- livexloc :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_AddLiveToCatalog(XPROGRAM_ID  *live_id,
										  XLOCATOR *src);
/*!<
  \Description:
  \Parameters:
      \- live_id :
      \- src :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_CheckIFInsertLiveToCatalog(XCATHANDLE cat_handle,
													XPROGHANDLE prog_handle,
													XBOOL *res);
/*!<
  \Description:
  \Parameters:
      \- cat_handle :
      \- prog_handle :
      \- res :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_RemoveLiveFromCatalog(void);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_CloseLivePipe(void);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_LockTuner(XULONG TunerNumber);
/*!<
  \Description:
  \Parameters:
      \- TunerNumber :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_UnLockTuner(XULONG TunerNumber);
/*!<
  \Description:
  \Parameters:
      \- TunerNumber :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_IsTunerLocked(XULONG TunerNumber,
									   XBOOL *isLocked);
/*!<
  \Description:
  \Parameters:
      \- TunerNumber :
      \- isLocked :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_GetProgId(XULONG TunerNumber,
								   XPROGRAM_ID * prog_id);
/*!<
  \Description:
  \Parameters:
      \- TunerNumber :
      \- prog_id :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_GetXconnection(XULONG TunerNumber,
								   XCONNECTION * xcon);
/*!<
  \Description:
  \Parameters:
      \- TunerNumber :
      \- prog_id :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_GetPriority(_in_ XULONG TunerNumber,
								   _out_ XPRIORITY *pPriority);
/*!<
  \Description: Retrieves the priority of a tuner
  \Parameters:
      \- TunerNumber : the tuner to retrieve priority for
      \- pPriority :  the tuner priority
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_SaveProgId(XULONG TunerNumber,
									XPROGRAM_ID prog_id);
/*!<
  \Description:
  \Parameters:
      \- TunerNumber :
      \- prog_id :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_EnQueueTunerRequest(TunerRequest *toAdd);
/*!<
  \Description:
  \Parameters:
      \- toAdd :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_DeQueueTunerRequest(TunerRequest * ToRet);
/*!<
  \Description:
  \Parameters:
      \- ToRet :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL   TMANAGER_DefferedQueueIsExist(void);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_EmptyDefferedQueue(void);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_GetNumOfRecords(int* NumOfRecoredTuners);
/*!<
  \Description:
  \Parameters:
      \- NumOfRecoredTuners :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_GetFirstRecordTuner(XULONG * tunerNumber);
/*!<
  \Description:
  \Parameters:
      \- tunerNumber :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_sendTunerConflictNotification(XPROGRAM_ID prog_id,
													   XBOOL is_resolved,
													   XBOOL b_interactive);
/*!<
  \Description:
  \Parameters:
      \- prog_id :
      \- is_resolved :
      \- b_interactive :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_GetNotRealRecord(XCONNECTION *connid,
										  XPROGRAM_ID *prog_id);
/*!<
  \Description:
  \Parameters:
      \- connid :
      \- prog_id :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_StopRecordGuardedTime(XULONG TunerNumber);
/*!<
  \Description:
  \Parameters:
      \- TunerNumber :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_InPreRecordMode(XCATHANDLE cat_handle,
										 XPROGHANDLE prog_handle,
										 XBOOL *IsPreRecording);
/*!<
  \Description:
  \Parameters:
      \- cat_handle :
      \- prog_handle :
      \- IsPreRecording :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_UpdateTunerInfo(XULONG TunerNumber,
										 XLOCATOR Xloc ,
										 XUCHAR TunerStatus);
/*!<
  \Description:
  \Parameters:
      \- TunerNumber :
      \- Xloc :
      \- TunerStatus :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_UpdateSignalInfo(PSC_EVENT_DATA *pEvent_data);
/*!<
  \Description:
  \Parameters:
      \- params :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_PrintTunerInfo(void);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_IsTunedToService(XLOCATOR *locator,
										  XBOOL *IsTuned);
/*!<
  \Description:
  \Parameters:
      \- channel_key :
      \- svlId :
      \- IsTuned :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_AreTunersBusy(XBOOL *isBusy);
/*!<
  \Description:
  \Parameters:
      \- isBusy :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_IsSameService(XLOCATOR *first_xloc,
									XLOCATOR *sec_xloc,
									XBOOL *pIsSame);
/*!<
  \Description: returns whether two locators are on the same service
  \Parameters:
      \- first_xloc :
      \- sec_xloc :
      \- isSame :
  \Returns:
\*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_IsActualyInGuardTime(XCATHANDLE cat_handle,
											  XPROGHANDLE prog_handle,
											  XBOOL *startGuardTime);
/*!<
  \Description:
  \Parameters:
      \- cat_handle :
      \- prog_handle :
      \- startGuardTime :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_CheckTwoTuners(XLOCATOR xlocSrc,
										XBOOL *pSameChannel,
										XPROGRAM_ID* pProgIdToStop,
										XBOOL *pOnEGT);
/*!<
  \Description:
  \Parameters:
      \- cat_handle :
      \- XlocSrc :
      \- SameChannel :
      \- ProgHandleToStop :
      \- TunerToStop :
      \- OnEGT :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_GetSnatchAllowed(XULONG TunerNumber,
											   XBOOL *pIs_allowed);
/*!<
  \Description: Queries whether snatching the recording is allowed on that tuner or not.
  \Parameters:
      \- TunerNumber : the tuner querying for.
      \- pIs_allowed : whether snatching the recording for this tuner is allowed.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_SetSnatchAllowed(XULONG TunerNumber,
											   XBOOL is_allowed);
/*!<
  \Description: Sets whether snatching the recording is allowed on that tuner or not.
  \Parameters:
      \- TunerNumber : the tuner querying for.
      \- is_allowed : whether snatching the recording for this tuner is allowed.
  \Returns:
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_GetTunersConnectionState (XPVR_TUNING_STATE *tunersConnState, XDURATION *stateDuration);
/*!<
  \Description:
  \Parameters:
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_IsExclusiveRecord( XCATHANDLE cat_handle,
											XPROGHANDLE prog_handle,
											XBOOL *isExclusiveRecord);
/*!<
  \Description:
  \Parameters:
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TMANAGER_SetTunerHolderMode(XULONG activeTunerNumber);
/*!<
  \Description: the function links/unlinks between a tuner and a tuner holder event in the catalog
                the number of avalible tuners is a global (ActiveTunerNumber). if the tuner number
				is bigger then that global is consider as a tuner holder.
  \Parameters: 
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/



