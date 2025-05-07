/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DBManager: database access
*  File Name           :  dbman.h
*  Author              :  J L Cunningham
*  Originated          :  16/02/96
*
*  Description         :  Prototypes of function in dbmanger.c.
*                         Mainly function to notify other modules the arrival
*                         of a table.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.12  $$Author:   ramaraom  $$Date:   Nov 13 2006 17:13:16  $
*
******************************************************************************/

#ifndef DBMAN_INCLUDED
#define DBMAN_INCLUDED

 /*******************************************************************************
  *
  * enum for the type of network
  *
  ******************************************************************************/
 typedef enum _network_type_
 {
     NT_HOME_NETWORK,
     NT_OTHER_NETWORK,
     NT_INVALID
 }NETWORK_TYPE;

BOOLEAN CurrentTransportReference(TRANSPORT_REF *transport_reference, XCONNECTION xconnection);
XCONNECTION GetXconnectionByIndex(USHORT xconn_index);
DEVICE_NO GetDemuxDeviceNum(XCONNECTION xconnection);

#ifdef PSEUDO_PF
BOOLEAN GetDbmEitpfAvailable(XCONNECTION xconnection);
#endif /* PSEUDO_PF */

/* interface to external tasks */

extern void NewNit(USHORT network_id, USHORT table_id);
extern void NewSdt(TID_EXTENSIONS *sdt_tid_extn);
extern void ActualTransportReference(TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
#ifdef ENABLE_ATSC_SUPPORT
extern void ActualTVCTTransportReference(TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
#endif
extern void NewEitPf(TID_EXTENSIONS *eit_pf, XCONNECTION xconnection);
extern void NewEitRef(TID_EXTENSIONS *eit_ref);
extern void NewEitSc(TID_EXTENSIONS *eit_sc, EIT_SCHED_DAYS days);
extern void CodeDldSectionStatus(USHORT code_id, UBYTE section_number, STATUS status);
extern void NewBat(USHORT bouquet_id, UBYTE version_number);
extern void NewTdt(void);
extern void InitialiseSdtOthers(void);
extern void NewTot(COUNTRY_CODE country, UBYTE region, LONG offset);
extern BOOLEAN DBMAN_IsStepScanSearching(void);
extern void NotifyBATSignatureFailuretoAPP(USHORT bouquet_id);
/* CQ 877839 */
/*CQ 902622: Adding xconn param to it to identify the xconn for which the
  SDTA is received */
extern void NewSdta (TID_EXTENSIONS *sdta_tid_extn,XCONNECTION xconn);

/* CQ 881507 */
extern void SetEITFastLoadTimer(void);
extern void ResetEITFastLoadTimer(void);
ULONG DBMAN_TablestoScheduleforStepScan(void);
void PostSemsNewEitscSubtable(const SERVICE_REF* this_service_ref);

#ifdef ENABLE_EMD_SUPPORT
void PostNewSdtEvToEMD(TID_EXTENSIONS *tid_extn);
#endif /* ENABLE_EMD_SUPPORT */
#ifdef TIME_DATE_FROM_TOT
extern void NewTimeDateFromTot(ULONG current_time,USHORT date);
#endif/* TIME_DATE_FROM_TOT */
/*******************************************************************************
*
*  Function Name : GetXconnectionIndex
*  Description   : Function to obtain the index of the given xconnection
*
*  Parameters    : XCONNECTION
*  Changes       : None.
*  Returns       : USHORT
*
******************************************************************************/
USHORT GetXconnectionIndex(XCONNECTION xconnection);


/*******************************************************************************
 *
 *  Function Name : SubTableAvailable
 *  Description   : Update status of all the handles used in the
 *                  given array and call callback functions if they
 *                  exist. To be called when a new table arrive.
 *  Parameters    : SUB_TABLE_HANDLE* sub_table_handle[]
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
void SubTableAvailable(SUB_TABLE_HANDLE* sub_table_handle[]);


#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
/*******************************************************************************
 *
 *  Function Name : PDTSubTableUnavailable
 *  Description   : Update status of all the handles used in the
 *                  given array and call callback functions if they
 *                  exist. To be called when a new table arrive.
 *  Parameters    : SUB_TABLE_HANDLE* sub_table_handle[]
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

BOOLEAN PDTSubTableUnavailable(SUB_TABLE_HANDLE* sub_table_handle[], HANDLE PDT_SubTable_Handle);
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */


/*******************************************************************************
 *
 *  Function Name : SubTableUnavailable
 *  Description   : Update status of all the handles used in the
 *                  given array and call callback functions if they
 *                  exist. To be called when a new table is not available.
 *  Parameters    : SUB_TABLE_HANDLE* sub_table_handle[]
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
void SubTableUnavailable(SUB_TABLE_HANDLE* sub_table_handle[]);


/*******************************************************************************
 *
 *  Function Name : GetFreeHandle
 *  Description   : Get a free handle from the global array "subtable_handles"
 *                  and assign the given callback function.
 *
 *  Parameters    : void (*FnSTAvailable)(HANDLE sub_table_tag)
 *  Changes       :
 *  Returns       : SUB_TABLE_HANDLE *
 *
 ******************************************************************************/
SUB_TABLE_HANDLE *GetFreeHandle(void (*FnSTAvailable)(HANDLE sub_table_tag));


/*******************************************************************************
 *
 *  Function Name : DerefHandle
 *  Description   : Get handle structure given handle id.
 *  Parameters    : HANDLE handle
 *
 *  Changes       :
 *  Returns       : SUB_TABLE_HANDLE *
 *
 ******************************************************************************/
SUB_TABLE_HANDLE *DerefHandle(HANDLE handle);


/*******************************************************************************
 *
 *  Function Name : LockSISubTablePlayback
 *  Description   :
 *
 *  Parameters    : HANDLE subtable_tag
 *  Changes       :
 *  Returns       : UBYTE *
 *
 ******************************************************************************/
UBYTE * LockSISubTablePlayback(HANDLE subtable_tag);


/*******************************************************************************
 *
 *  Function Name : UnlockSISubTablePlayback
 *  Description   :
 *
 *  Parameters    : HANDLE subtable_tag
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void UnlockSISubTablePlayback(HANDLE subtable_tag);


/*******************************************************************************
 *
 *  Function Name : NextSISubTableSectionPlayback
 *  Description   :
 *
 *  Parameters    : HANDLE subtable_tag
 *  Changes       :
 *  Returns       : UBYTE *
 *
 ******************************************************************************/
UBYTE * NextSISubTableSectionPlayback(HANDLE subtable_tag);


/*******************************************************************************
 *
 *  Function Name : SubTableComplete
 *  Description   : Check if the number of acquired sections is the same of
 *                  the total number of sections in given subtable.
 *
 *  Parameters    : SUB_TABLE *sub_table
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN SubTableComplete(SUB_TABLE *sub_table);

/*******************************************************************************
 *
 *  Function Name : ProccessNewPMTPlaybackAvailable
 *  Description   :
 *
 *  Parameters    : HANDLE handle
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ProcessNewPMTPlaybackAvailable(void *payload);

/*******************************************************************************
 *
 *  Function Name : DBM_GetBouquetId
 *  Description   : Get the current bouquet id
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : bouquet ID
 *
 ******************************************************************************/
USHORT DBM_GetBouquetId(void);

/*******************************************************************************
 *
 *  Function Name : DBM_SetBouquetId
 *  Description   	: Set the current bouquet id
 *
 *  Parameters    	: bouquet_id
 *  Changes      	:
 *  Returns       	: None
 *
 ******************************************************************************/
void DBM_SetBouquetId(USHORT bouquet_id);

/*******************************************************************************
 *
 *  Function Name : GetNetworkType
 *  Description   : This function tells if the current network is the home network
 *                :   or the third party network.
 *  Parameters    : XCONNECTION xconnection
 *  Changes       : none
 *  Returns       : NETWORK_TYPE
 *
 ******************************************************************************/
NETWORK_TYPE GetNetworkType(XCONNECTION xconnection);

/*******************************************************************************
 *
 *  Function Name : DBMAN_IsSDTASectionValid
 *  Description   : This function deteremines the SDTA section validity which
 *                  will be always valid for NON satcr. In case of SATCR if
 *                  collision happened and section received is not for the
 *                  requested TS then this function will return FALSE.
 *
 *  Parameters    : XCONNECTION[in] & SECTION[in]
 *  Changes       : Updates TS detection states in case of SATCR
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN DBMAN_IsSDTASectionValid(XCONNECTION xconnection, SECTION *section);

/*******************************************************************************
 *
 *  Function Name : GetXconnectionTSStreamingStatus
 *  Description   : Get TS Stream status
 *  Parameters    : XCONNECTION xconnection & STATUS *ts_status
 *  Changes       : None
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
STATUS GetXconnectionTSStreamingStatus(XCONNECTION xconnection, STATUS *ts_status);

/*******************************************************************************
 *
 *  Function Name : SetXconnectiontTSStreamingStatus
 *  Description   : Set TS Stream status
 *  Parameters    : XCONNECTION xconnection & STATUS *ts_status
 *  Changes       : Transport Stream Status
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
STATUS SetXconnectiontTSStreamingStatus(XCONNECTION xconnection, STATUS ts_status);

/*******************************************************************************
 *
 *  Function Name : GetBatNitIdFromSubtable
 *  Description   : Parses the given subtable to provide the id.
 *  Parameters    : SUB_TABLE* sub_table
 *  Changes       : None
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT GetBatNitIdFromSubtable(SUB_TABLE* sub_table );

/*******************************************************************************
 *
 *  Function Name : DbmCheckIfXconnValid
 *  Description   : Check the availabilty of xconnection with DBMAN
 *
 *  Parameters  : XCONNECTION[IN]
 *  Changes     : None.
 *  Returns     : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN DbmCheckIfXconnValid(XCONNECTION xconnection);

#ifdef ENABLE_SATCR_SUPPORT
void DBM_SDTATimedout(SUB_TABLE *self);
#endif

#ifdef PPV_MULTIOFFER_SUPPORT
void NotifyMOXArrival( TAG tag, USHORT mox_ext_len, ULONG  error_code );
#endif /* PPV_MULTIOFFER_SUPPORT */

#ifdef DSMCC_USED
extern void NewDsmcc(USHORT es_pid, UBYTE dsmcc_msg_type, USHORT identity);
extern void DsmccTimeout (USHORT es_pid, UBYTE dsmcc_msg_type, USHORT identity);
#endif    /*(DMCC_USED)*/

#if (defined(NORTH_AMERICAN_CABLE) || defined(PSEUDO_PF))
void GeneratePseudoEITPf(XCONNECTION xconnection, USHORT service_id);
void InvalidateCurrentService(XCONNECTION xconn);
#endif /* NORTH_AMERICAN_CABLE */

#ifdef ENABLE_NWFILE_PLAYBACK
UBYTE* LockNwfPbkSISubTable(HANDLE subtable_tag);
void UnlockNwfPbkSISubTable(HANDLE subtable_tag);
BOOLEAN IsNwfPbkSubTable(HANDLE handle);
STATUS EnableNwfPbkSISubTable(void *payload);

void DisableNwfPbkSISubTable(HANDLE handle);

#endif /* ENABLE_NWFILE_PLAYBACK */

#ifdef OCT_USED
void NewOct(void);
#endif /*OCT_USED*/

/* DB MANAGER TASK EXTERNAL EVENT QUEUE */
#define DBM_FOREVER     0
#define DBM_WAIT_TICKS  1
#define DBM_TRY_TIMES   3

#define DBM_API_WAIT_TICKS      (5)
#define DBM_API_TRY_TIMES       (3)

#ifdef ENABLE_DATA_SERVICE

#define MAX_DATA_SERVICE_REQUEST    1
#define INVALID_SERVICE_TYPE        0

typedef struct data_service_pmt_request
{
    USHORT      service_id;
    BOOLEAN     enable_status;
    UBYTE       service_type;
    SUB_TABLE_HANDLE subtable_handle;
    BOOLEAN     valid_pmt_received;
    XCONNECTION xconnection;
} DATA_SERVCE_PMT_REQUEST;

BOOLEAN IsThisDataServiceId(USHORT service_id);
STATUS DeScheduleAllDataServiceTables(XCONNECTION xconnection);

#endif /* ENABLE_DATA_SERVICE */
#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
void NewTotReceivedForClient(void *payload);
#endif 
#endif    /*(DBMAN_INCLUDED)*/


