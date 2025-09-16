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
*  Project Name        :  XTV PSC
*  Task/Module Name    :
*  File Name           :  cridres
*  Author              :
*  Originated          :  8/21/01 17:50
*
*  Description         : CRID RESOLVER
*					   :
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 10 $$Author: Mkraus $$Date: 6/19/03 5:43p $
*
******************************************************************************/


/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3/XTVSer/Series/inc/CRIDRES.H $
*$Author: Mkraus $ 	mkrause
*$Date: 6/19/03 5:43p $
*$Modtime: 6/17/03 6:30p $
*$Revision: 10 $ 	VSS version number
*$Workfile: CRIDRES.H $ 	File name
*$History: CRIDRES.H $ 	File history, VSS format
 *
 * *****************  Version 10  *****************
 * User: Mkraus       Date: 6/19/03    Time: 5:43p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3/XTVSer/Series/inc
 * created GetDBClientFunction
 *
 * *****************  Version 9  *****************
 * User: Mkraus       Date: 3/27/03    Time: 3:30p
 * Updated in $/Tree/MODULES/XTVSer/Series_Phase3/inc
 * pvr2 and new bdom merge
 *
 * *****************  Version 9  *****************
 * User: Mkraus       Date: 2/19/03    Time: 7:03p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_NewbDOM/XTVSer/Series/inc
 * changes for new bdom&mlc
 *
 * *****************  Version 7  *****************
 * User: Mkraus       Date: 8/13/02    Time: 5:17p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 * SERCRIDRES_IsMsg, SEQ_IsMsg
 * CRIDRES relate to all bdom messages
 *
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 8/13/02    Time: 10:52a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 * added CRID_TABLE_CAROUSEL
 * Changed SERCRIDRES_Update to updateNotify
 *
 *
 * *****************  Version 5  *****************
 * User: Mkraus       Date: 7/31/02    Time: 5:36p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 * new db :
 * no rec handle, a new client handle
 * write lock and read lock
 * series calls crid res
 *
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 7/28/02    Time: 10:41a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 * 29.0.0-changes in crdres:
 * removed un-needed flags from context:waiting_for_modules and
 * bdom_loaded
 * new warning used for state machine:WATING_FOR_MODULES and finish
 * process
 * StateHandler function has changed:set/clear in_procee,add/remove
 * watches (except root)
 * functions get this,without context, or in_process flag
 * watch is set only when waiting for modules
 *
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 7/25/02    Time: 11:36a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 * removed crid monitor by timer
 *
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 7/16/02    Time: 12:31p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 * use timer for expiration
 *
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 7/07/02    Time: 12:21p
 * Created in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 *
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 7/07/02    Time: 11:02a
 * Created in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/inc
 *
 * *****************  Version 5  *****************
 * User: Mkraus       Date: 6/26/02    Time: 5:16p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 * SeriesBooker add and delete
 * EventBooker
 * crid booker
 * no need to handle failed property change
 * removed properties: series id, episode number, num of episodes
 * default crid handeling
 * no crid db monitoring
 *
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 6/19/02    Time: 11:00a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 *
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 6/12/02    Time: 7:29p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 * repalce msg.info.vp to msg.info.l
 *
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 5/30/02    Time: 11:17a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 * use cinfo instead of xinfo
 *
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 6:14p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 *
 * *****************  Version 1  *****************
 * User: Admin        Date: 5/20/02    Time: 5:58p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/XVOD/inc
 *
 * *****************  Version 1  *****************
 * User: Admin        Date: 5/20/02    Time: 5:56p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/XVOD/inc
 *
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 5:41p
 * Created in $/XVOD/inc
 *
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 5:28p
 * Created in $/XVOD/inc
 *
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 4:58p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/INC
 *
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 4:41p
 * Created in $/XVOD/inc
 *
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 5/20/02    Time: 4:33p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/XVOD/inc
 * new enviroment:
 * seq and evbook replace cmanager
 * only xpcl digi
 * no event info
 * one client to crid resolver
 *
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/19/02    Time: 1:16p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/XVOD/inc
 * xvod-series engine
 *
 * *****************  Version 31  *****************
 * User: Mkraus       Date: 5/12/02    Time: 5:10p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * added funcs:cridres_getEvent,getnumevents,deleteevents
 * added activity time to cridres add and delete
 *
 * *****************  Version 30  *****************
 * User: Mkraus       Date: 4/28/02    Time: 3:45p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * crid and upid are just ulong
 * series id is ulong
 * check if in process in state machine
 *
 * *****************  Version 29  *****************
 * User: Mkraus       Date: 4/28/02    Time: 9:51a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * cridres:changed notify function, added db wiritng through
 * monitoring,changed traverse,lock and unlock
 * cridres state machine:contain search functions and continue
 *
 * *****************  Version 28  *****************
 * User: Mkraus       Date: 2/28/02    Time: 10:41a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * client id to become a XUSHORT
 * Traverse return if expired
 *
 * *****************  Version 27  *****************
 * User: Mkraus       Date: 2/20/02    Time: 4:01p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * crid in db stored as a symbol char and a id-long
 * changes to series script
 * new string functions: xtoi,xatol,xstrlen
 *
 * *****************  Version 26  *****************
 * User: Mkraus       Date: 2/20/02    Time: 12:01p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * crid contain a number instead of a string
 *
 * *****************  Version 25  *****************
 * User: Mkraus       Date: 2/19/02    Time: 5:52p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * 14.1.0
 * new crid file and functions to clone,compare xpid and crid
 * convert string to crid and vice versa
 *
 * *****************  Version 24  *****************
 * User: Mkraus       Date: 2/19/02    Time: 4:21p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * changing event info request and import to be more generic-without
 * message
 * start changing crid from string to generic
 *
 * *****************  Version 23  *****************
 * User: Mkraus       Date: 2/17/02    Time: 3:20p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * 13.1.1
 * new functions to parse numbers from a string (depends on base)
 * XSTRING_NumParser
 * upid and crid size becomes 8 char instead of 64
 * check updates even with real bdom
 *
 * *****************  Version 22  *****************
 * User: Mkraus       Date: 1/15/02    Time: 7:24p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * new functions to cridres to run over the crid db-get num,and acces via
 * index
 *
 * *****************  Version 21  *****************
 * User: Mkraus       Date: 1/08/02    Time: 2:04p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * Traverse calls TrvaerseLocators with ifdef LOCATORS_ONLY
 *
 * *****************  Version 20  *****************
 * User: Mkraus       Date: 1/07/02    Time: 10:55a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * 10.0.0-check crid expiration
 * write to disk every commit
 * change booker api
 * book few crids one after the other
 * added set_filter_sort to to XPCL_Open,DB_Open and CRID_Open
 * pfilter calls history and profiler
 *
 * *****************  Version 19  *****************
 * User: Mkraus       Date: 1/02/02    Time: 6:51p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * handle updates notifications
 *
 * *****************  Version 18  *****************
 * User: Mkraus       Date: 1/02/02    Time: 12:39p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * resolve process work by checking if item exist and has locators
 *
 * *****************  Version 17  *****************
 * User: Mkraus       Date: 1/02/02    Time: 10:40a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * change functions names:
 * EVINFO_Request and Retrieve
 * SERCRIDRES_FindLocators to TraverseLocators
 * Traverse work with node functions
 * fixed bug in HISTORY_addNewItem
 *
 * *****************  Version 16  *****************
 * User: Mkraus       Date: 11/22/01   Time: 5:33p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * 8.1.5-changed crid id to be a structure which contains a fixed size
 * string
 * fixed last sscanf issues
 *
 * *****************  Version 15  *****************
 * User: Mkraus       Date: 10/22/01   Time: 1:20p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * findLocators contain more code
 * check basic ids list code
 *
 * *****************  Version 14  *****************
 * User: Mkraus       Date: 10/14/01   Time: 6:04p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * crid size changed
 *
 * *****************  Version 13  *****************
 * User: Mkraus       Date: 10/14/01   Time: 10:36a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * prepare ids list
 *
 * *****************  Version 12  *****************
 * User: Mkraus       Date: 10/10/01   Time: 6:46p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * preparations to new bdom thinking
 *
 * *****************  Version 11  *****************
 * User: Mkraus       Date: 9/30/01    Time: 11:29a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * bdom strings are copied in criddom
 *
 * *****************  Version 10  *****************
 * User: Mkraus       Date: 9/25/01    Time: 5:02p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * prepare criddom
 * cmanager calls crid res
 * add crid res search func:find locators
 *
 * *****************  Version 9  *****************
 * User: Mkraus       Date: 9/24/01    Time: 4:30p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * crid resolver calls db
 * prepare booking code
 *
 * *****************  Version 8  *****************
 * User: Mkraus       Date: 9/23/01    Time: 8:55p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * crid to work with bookers for owners and clients
 * more code for crid db
 *
 * *****************  Version 7  *****************
 * User: Nazani       Date: 23/09/01   Time: 17:45
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 *
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 9/06/01    Time: 10:54a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * changed crid function to be called crid res
 *
 * *****************  Version 5  *****************
 * User: Mkraus       Date: 9/06/01    Time: 10:37a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * added meta data to leaf
 *
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 9/05/01    Time: 4:25p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * added bdom things into enviroment
 *
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 8/29/01    Time: 7:23p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * prepare crid api
 *
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 8/23/01    Time: 7:23p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * added files to complete enviroment
 * check when record stopped if failed
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/src
 */





#ifndef SERCRIDRES_H
#define SERCRIDRES_H


#define W_SERCRIDRES_BREAK_RECURSION		150		/*traverse action is stooped*/
#define W_SERCRIDRES_WAITING_FOR_MODULE	151		/*waiting for next module to arrive*/
#define W_SERCRIDRES_FINISHED_DOC			152		/*document parsing is finished , waiting for next doc to arrive*/
#define W_SERCRIDRES_FAILURE_MSG			153		/*dom document failure message arrived*/

#define W_SERCRIDRES_CRID_EXIST			155		/*crid already stored*/


/*types-need to think maybe this should be improved to 0 binary*/
#define DEF_PRIVATE_DATA_RAM	"0"
#define DEF_PRIVATE_DATA_DISK	"0000"


#define CRID_TABLE_LOADED			BDOM_DOCUMENT_LOADED
#define CRID_TABLE_DATA_LOADED		BDOM_DATA_LOADED
#define CRID_TABLE_CLOSED			BDOM_DOCUMENT_CLOSED
#define CRID_TABLE_FAILED			BDOM_DOCUMENT_FAILED
#define CRID_TABLE_DATA_FAILED		BDOM_DATA_FAILED
#define CRID_TABLE_ABORTED			BDOM_DOCUMENT_ABORTED
#define CRID_TABLE_RECOVERY			(BDOM_DOCUMENT_ABORTED + 20)
#define CRID_TABLE_MANUAL_CLOSE		BDOM_DOCUMENT_EXTERNAL_CLOSE
#define CRID_TABLE_MANUAL_OPEN		BDOM_DOCUMENT_EXTERNAL_OPEN

/*
#define BDOM_DOCUMENT_LOADED 200
#define BDOM_DOCUMENT_UPDATED 201
#define BDOM_DATA_LOADED 202

#define BDOM_DOCUMENT_FAILED 203
#define BDOM_DATA_FAILED 204
#define BDOM_DES_WAITING 205
#define BDOM_DOCUMENT_CLOSED 206
#define BDOM_DOCUMENT_ABORTED 207
*/

/*as there is no vfp in new message definition*/
#define XCRID_CONTEXT_DOC	info.l[0]



#define CRID_NOTIFY_CLASS XVOD_NOTIFY_CLASS


/*===========================================================================*/
PKGFUNC XSTATUS SERCRIDRES_Init (void);
/*!<
  \Description: Init
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
PKGFUNC XSTATUS SERCRIDRES_Run (void);
/*!<
  \Description: Fireup-start cridres work
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
PKGFUNC XSTATUS SERCRIDRES_Term (void);
/*!<
  \Description: Termination
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS SERCRIDRES_GetDBClient (_out_ CDBHANDLE **pCdb_handle);
/*!<
  \Description: return a criddb handle to be used by this task
  \Parameters: 
      \- pCdb_handle : db handle
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS SERCRIDRES_FindByID (_in_out_ CDBHANDLE *db_handle ,
								  _in_ XCRID_ID *crid );
/*!<
  \Description: find crid entry in db
  \Parameters: 
      \- db_handle : db handle
      \- crid : crid to be searched
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS SERCRIDRES_Add (_in_out_ CDBHANDLE *db_handle,
					 _in_ XCRID_ID *crid ,
					 _in_ XCRID_TYPE *crid_type,
					 _in_ XTIME *booking_time ,
					 _in_ XTIME *expiration_time ,
					 _in_ XUCHAR *private_data_ram ,
					 _in_ XUCHAR *private_data_disk );
/*!<
  \Description: 
  \Parameters: 
      \- db_handle : db handle
      \- crid : crid to be added
      \- booking_time : crid booking time
      \- expiration_time : crid expiration time
      \- private_data_ram : private data to be cached in ram
      \- private_data_disk : private data to be stored in disk
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS SERCRIDRES_Delete(_in_out_ CDBHANDLE *db_handle,
					   _in_ XCRID_ID *crid );
/*!<
  \Description: delete an entry in db
  \Parameters: 
      \- db_handle : db handle
      \- crid : crid to delete
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
PKGFUNC XSTATUS SERCRIDRES_ReceiveMsg (_in_ XNOTIFY *notify);
/*!<
  \Description: handle recieved message
  \Parameters: 
      \- notify : message recieved
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS SERCRIDRES_Notify (_in_ XNOTIFY *notify);
/*!<
  \Description: Send notification
  \Parameters: 
      \- notify : message to send
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XBOOL SERCRIDRES_IsMsg (_in_ XMSG *msg);
/*!<
  \Description:check if message is a cridres message 
  \Parameters: 
      \- msg : message
  \Returns: true if its a cridres message,false otherwise
\*===========================================================================*/

/*-------------------
crid res update
------------------*/
PKGFUNC void SERCRIDRES_FullupdateSimulate (_in_ DOMEvent *event);



#endif

