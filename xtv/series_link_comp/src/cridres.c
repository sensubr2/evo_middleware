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
*  $Revision: 48 $$Author: Mkraus $$Date: 1/15/04 9:01p $
*
******************************************************************************/


/*==================================================
CRID RES-
stores BOOKED crids, and handle to access crids
NOTES:
1-LOCK-
To avoid dead locks, must lock DB before you lock document.
Note:as currentlly all dom lock is done inside StateHandler, may avoid the problem.
Also: maybe do db lock inside the call to dom lock, to solve the problem.
2-CLIENT DOM OPERATIONS
All kind of new dom functions aren't used yet.
3-DOM on DB 
currentlly will use bdom stuff.
Actually need to have a new DOM DB to be used in CRIDDOM modul


defines:
BDOM_FROM_DISK_DEMO-when mlc is un real , must load entire doc,
					and need to close doc when doing full update.
=======================================================*/
#include "xdebug_ng.h"
#include "xvod_p.h"
#include "bgtask.h"
#include "bdomapi.h"

#ifdef TYPE_TO_STRING_ON
    #include "type2str.h"
#endif /* TYPE_TO_STRING_ON */


XDEBUG_DEFINE_FILE(__FILE__, SERS)


#define SERCRIDRES_XML_FILE "series1"
/*===================================================================
Typedefs*/

typedef XULONG		XLOCATOR_HANDLE;
typedef DOMNode		XCRID;
typedef DOMNodeList XCRIDLIST;

/*timeout on modules arriving*/
#define SERCRIDRES_MODULE_TIMEOUT_DURATION (40*MILI_PER_SEC)


#ifdef TIMEOUT_8_MINUTES_PLUS_LED
/*timeout on table arriving*/
#define SERCRIDRES_TABLE_TIMEOUT_DURATION (8*MILI_PER_MIN)
#else
/*** increase to 2 hours ***/
#define SERCRIDRES_TABLE_TIMEOUT_DURATION (120*MILI_PER_MIN)
#endif

/* when to check expiration*/
#define SERCRIDRES_EXPIRATION_DURATION (MILI_PER_DAY)
/*after closing the doc, how much time to wait before re-opening */
#define SERCRIDRES_OPEN_AFTER_CLOSE (MILI_PER_SEC*5)
/*how much time after expiration day, a series should be expired*/
#define SERCRIDRES_EXPIRE_RANGE (MILI_PER_DAY)

typedef struct _CDB_CLIENT {
	CDBHANDLE cdb_handle;
	XULONG	  task_id;
	XBOOL 	used;
}CDB_CLIENT;

/*amount of views -one per task.
note dual need another one for second epg*/
#ifdef XTVSER_CONFIG_PLATFORM_DUAL_DECODE1
#define MAX_CDB_CLIENTS 4
#else
#define MAX_CDB_CLIENTS 3
#endif /*XTVSER_CONFIG_PLATFORM_DUAL_DECODE1*/

typedef struct _CRIDRES {
	XCHAR carousel_str [30];					/*carousel string with app id and producer id*/
	bdom_memory_handle memHandle;				/*bdom memory handle*/
	CDB_CLIENT cdb_handles [MAX_CDB_CLIENTS];	/*crid data base handles*/
	void *cdb_client_sem_handle;					/*semaphore for initiating db clients*/
	CDBHANDLE *booked_db;						/*booked crids db -the generic handle*/	
	XCRID_CONTEXT context;						/*the crid context*/
	XTIME last_exp_test;						/*last time when expiry test was checked*/			
	XBOOL failure_flag;							/*check if fail or abort message arrived and doc needs to be re-opened*/
	XSTATUS fatal_error;						/*fatal error status*/
	ALARM_REL reopen_timer;						/*incase of closing , waiting timer*/
	XULONG modules_counter;						/*FOR DEBUG:how many modules arrived*/
	ALARM_REL	debug_timer;					/*FOR DEBUG:debug_timer for loosing modules or docs*/
	XTIME last_module;							/*FOR DEBUG:when did last module arrived*/
	XTIME last_table;							/*FOR DEBUG:when did last table arrived*/
}CRIDRES;

static CRIDRES cridres_this;					/*object*/

#define SERCRIDRES_XCS_PID							(85)			/*PID of the XTV carusell */
#define SERCRIDRES_APP_ID				(16)			/*application id for poor man's carousel*/
#define SERCRIDRES_PROD_ID				(1)				/*producer id for poor man's carousel*/
#define SERCRIDRES_MEMORY_SIZE			30000			/*memory size for modules in bytes*/
static XCHAR cridres_memory [SERCRIDRES_MEMORY_SIZE];	/*memory allocated for bdom modules*/

/* [SY@NDS, 30/06/05] Warnings removal */
/*****************************************************************************\
\Extern Functions
\*****************************************************************************/
/* TODO: This declaration shall be removed once these functions are exported to 
* the XTVSer/inc library */
/*---------------------------------------------------------------------------*/
extern int bDOM_internal_setFullUpdateHandler(DOMContext *bdom,
											  FullUpdateHandler *handler);
/*---------------------------------------------------------------------------*/
/*****************************************************************************\
\Functions Declarations
\*****************************************************************************/

/*notify when opened*/
/*---------------------------------------------------------------------------*/
void SERCRIDRES_OpenNotify (_in_ DOMContext *bdom, _in_ int type, _in_ void *user_info);
/*!<
  \Description: notification when doc is opened
  \Parameters:
      \- bdom : context
      \- type : type of message
      \- user_info : user data
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
int SERCRIDRES_FullupdatePolicy (_in_ DOMContext *bdom);
/*!<
  \Description: callback function to be called incase of document full update
  \Parameters:
      \- bdom : bdom context
  \Returns:
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/

PRVFUNC CRIDRES* SERCRIDRES_getThis (void);
/*!<
  \Description: return this object
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/

/*--------------------------
open xml file
-----------------------------*/
PRVFUNC XSTATUS SERCRIDRES_OpenFile (_in_out_ CRIDRES *this  );

/*-----------------------------
close xml file
----------------------------*/
PRVFUNC XSTATUS SERCRIDRES_CloseFile (_in_out_ CRIDRES *this );
/*----------------------------------
reopen bdom after the doc was closed-called by the timer
--------------------------------------*/
PRVFUNC XSTATUS SERCRIDRES_ReopenFile (ALARM_REL *reopen_timer);
/*------------------------------------
Traverse tree function
------------------------------------*/

PUBFUNC XSTATUS SERCRIDRES_Traverse (_in_ CRIDRES *this,
								  _in_ XCRID_ID crid ,
							  _in_ XCRID_NODE *node);
/*------------------------------
recursive part of traverse locators
--------------------------------*/
PRVFUNC XSTATUS SERCRIDRES_TraverseRecursive (_in_ CRIDRES *this ,
										_in_ XCRID_ID crid ,
										_in_ XCRID_NODE *node );


/*------------------------------------------------------------
continue-if proceesed a program.
---------------------------------------------------------*/
PRVFUNC XSTATUS SERCRIDRES_StateHandler (_in_out_ CRIDRES *this ,
								  _in_ XUSHORT type );
/*--------------------------------
check for each crid in doc if it is booked.
work should stop if:
module should be loaded-i.e.request for next module cause error
node in process-need to wait for controller to continue
---------------------------------*/
PRVFUNC XSTATUS SERCRIDRES_SearchNextCrid (_in_ CRIDRES *this );
/*--------------------------------
look for the next module which needs to be loaded.
---------------------------------*/
PRVFUNC XSTATUS SERCRIDRES_SearchNextModule (_in_ CRIDRES *this );
/*--------------------------------
search for first module.
---------------------------------*/
PRVFUNC XSTATUS SERCRIDRES_SearchFirstModule (_in_ CRIDRES *this );
/*--------------------------------
search for first crid in module.
should stop , if module is unavailbale 
---------------------------------*/
PRVFUNC XSTATUS SERCRIDRES_SearchFirstCrid (_in_ CRIDRES *this );
/*--------------------------------
Check if a crid is booked.
if it is booked , store node, 
and call client to process it.
---------------------------------*/
PRVFUNC XSTATUS SERCRIDRES_ProcessCrid (_in_ CRIDRES *this );
/*----------------------------
check if a specific crid is expired
------------------------------*/
PRVFUNC XSTATUS SERCRIDRES_CheckExpiration (_in_ CRIDRES *this );
/*----------------------------
activate the bDom recovery
------------------------------*/
PUBFUNC void SERCRIDRES_RecoveryFunc (CRIDRES *this);

/*===================================================================
Internal functions*/
/*-------------------------------------
get crid resolver object
----------------------------------------*/
PRVFUNC CRIDRES* SERCRIDRES_getThis (void){
	//XDEBUG_DEFINE_FUNC_INFO_N("SERCRIDRES_getThis");
	return (&cridres_this);
}
/*-------------------------------------
get crid resolver object
----------------------------------------*/
PKGFUNC XSTATUS SERCRIDRES_getFatalError (void){
	//XDEBUG_DEFINE_FUNC_INFO_N("SERCRIDRES_getFatalError");
	return (cridres_this.fatal_error);
}

/*-------------------------------
crid resolver send notify function
---------------------------------*/
PUBFUNC XSTATUS SERCRIDRES_Notify (XNOTIFY *msg){
	//XDEBUG_DEFINE_FUNC_INFO_N("SERCRIDRES_Notify");

	/*currentlly live on xvod engine task*/
    XSTATUS stat = XSTATUS_OK;

	stat=SERCRIDRES_getFatalError ();
	if (stat==XSTATUS_OK){
    stat = BGTASK_SendMessage (msg);
	}
	return stat;
}
/*----------------------------
crid resolver notification function
---------------------------------*/
PKGFUNC XSTATUS SERCRIDRES_ReceiveMsg (XNOTIFY *msg){
	XDEBUG_DEFINE_FUNC(SERCRIDRES_ReceiveMsg)

	/*implementation depends if crid lives on control task,
	or have another task*/
	CRIDRES	*this; 
	XSTATUS stat=XSTATUS_OK;
	static int IsManualClose = 0;
	
	this=SERCRIDRES_getThis ();
	stat=SERCRIDRES_getFatalError ();

	if (stat==XSTATUS_OK){
        if  (msg->XCLASS == BGTASK_MSG_CLASS_SERIES){
			switch (msg->XTYPE){
			case CRID_TABLE_CLOSED:	
				XDEBUG_LOW_REPORT_0(0u, "DOCUMENT Closed msg\n");
				if(IsManualClose) {
					IsManualClose = 0;
					bDOM_freeContext(this->context.bdom);
					this->context.bdom = 0;
					break;
				}
			case CRID_TABLE_LOADED:
			case CRID_TABLE_DATA_LOADED:
			case CRID_TABLE_FAILED:			
			case CRID_TABLE_DATA_FAILED:			
			case CRID_TABLE_ABORTED:		
			//case CRID_TABLE_DATA_LOADED_CONTINUE:
				XDEBUG_HIGH_REPORT_2(0u, "0x%x,this:0x%x\n",msg->info.l[0],this->context.bdom);

				/*assume new doc is here and all crids need to be re-handled*/
				if (this->context.bdom==(void *)msg->XCRID_CONTEXT_DOC){
					stat=SERCRIDRES_StateHandler  (this,msg->type);
				}

			break;
			/********* RECOVERY *****************/
			case CRID_TABLE_MANUAL_CLOSE:		
				IsManualClose = 1;
				stat = CRIDDOM_Close (&(this->context));
				/*	don't want timer to kick in	*/
				ALARM_ClearREL (&(this->reopen_timer));

				break;
			case CRID_TABLE_MANUAL_OPEN:		
				stat=SERCRIDRES_OpenFile (this);
			break;
			
			default:
			break;
			}
		}
	}
	return (stat);
}
/*------------------------------------------------------------
handle dom messahes
---------------------------------------------------------*/
PRVFUNC XSTATUS SERCRIDRES_StateHandler	(_in_out_ CRIDRES *this ,
										_in_ XUSHORT type ){
	XDEBUG_DEFINE_FUNC(SERCRIDRES_StateHandler)


	XBOOL is_process_stopped=XFALSE;			/*is crid booked*/
	XCRID_NODE container_node;					/*container node, when waiting toi new module*/
	XCHAR tag_name [MAX_TAG_SIZE];				/*incase node wasn't found*/
	XBOOL should_lock_doc=XFALSE;				/*should doc be locked according to message type*/
	XSTATUS stat=XSTATUS_OK;							/*stat*/
	XSTATUS doc_stat=X_ERROR;					/*lock stat-crid doc*/
	XSTATUS container_stat=X_ERROR;				/*status of container node-when jump to new module*/
	XCATHANDLE cat_handle;						/*cat handle for finish process all*/

#ifdef SERIES_CONFIG_XVOD_DEBUG_ON
	XULONG ticks_start;
	XULONG ticks_range;
#endif /*SERIES_CONFIG_XVOD_DEBUG_ON*/

	stat=SERCRIDRES_getFatalError ();
	XDEBUG_HIGH_REPORT_1(0u, "START:0x%x\n",stat);
	
#ifdef SERIES_CONFIG_XVOD_DEBUG_ON
	ticks_start=X_NDS_OS_Get_Time_In_Ticks ();
#endif /*#ifdef SERIES_CONFIG_XVOD_DEBUG_ON*/
	
	/*check if message should cause locking document*/
	if (stat==XSTATUS_OK){
		switch (type){
		case CRID_TABLE_LOADED:
		case CRID_TABLE_DATA_LOADED:
			should_lock_doc=XTRUE;
		break;
		/*in other cases , don't lock document*/
		default:
			should_lock_doc=XFALSE;
		break;
		}
	}
	/*if doc needs to be locked, lock it*/
	if ((stat==XSTATUS_OK)&&(should_lock_doc==XTRUE))
		doc_stat=CRIDDOM_DocLock (&(this->context));
	if ((doc_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)&&(should_lock_doc==XTRUE))
		stat=doc_stat;

	/*check what kind of continue-module or crid*/
	if (stat==XSTATUS_OK){
		switch (type){
			/*crid doc was loaded-need to find first module,a nd first crid*/
		case CRID_TABLE_LOADED:
			/*XDEBUG_HIGH_REPORT_2(0u, "NEW CRIDTABLE ARRIVED:expected:%d,arrived:%d\n",
				this->context.num_of_modules,this->modules_counter);*/
			XDEBUG_LOW_REPORT_2(XDEBUG_LABU_MSG_FLAG ,"NEW CRIDTABLE ARRIVED:expected:%d,arrived:%d\n",
				this->context.num_of_modules,this->modules_counter);
			/*set debug_timer and debug_timer struct */
			this->modules_counter=0;
			this->context.num_of_modules=0;
			TDATE_GetCurrent (&(this->last_module));
			TDATE_GetCurrent (&(this->last_table));
			ALARM_ClearREL (&(this->debug_timer));
			/*display series*/
			SERIES_DisplayInternal (this->booked_db);
			this->context.in_process=XTRUE;

#ifdef SERIES_CONFIG_MILESTONES
			MIL_LOG_1 (stat,SERIES_TABLE_ARRIVED__CURRENT_TIME_d,this->last_table.time);
#endif	/*SERIES_CONFIG_MILESTONES*/

			if (stat==XSTATUS_OK){
				stat=SERCRIDRES_SearchFirstModule (this);
			}
			if (stat==XSTATUS_OK){
				stat=SERCRIDRES_SearchFirstCrid (this);
			}
		break;
		/*module was loaded -need to remove module watch and find first crid of module*/
	    case CRID_TABLE_DATA_LOADED:
		        /*set debug_timer and debug_timer struct*/
			this->modules_counter++;
			TDATE_GetCurrent (&(this->last_module));
			ALARM_ClearREL (&(this->debug_timer));
			EVBOOK_ResetBookCounter ();

#ifdef SERIES_CONFIG_MILESTONES
			MIL_LOG_1 (stat,SERIES_MODULE_ARRIVED__MODULE_d,this->modules_counter);
#endif	/*SERIES_CONFIG_MILESTONES*/

			XDEBUG_HIGH_REPORT_2(0u, "NEW MODULE ARRIVED:expected:%d,arrived:%d\n",
				this->context.num_of_modules,this->modules_counter);
			if (stat==XSTATUS_OK){
				stat=CRIDDOM_removeWatch (&(this->context),&(this->context.module_node));
			}
			if (stat==XSTATUS_OK){
				stat=SERCRIDRES_SearchFirstCrid (this);
			}
		break;
		/*if doc closed recursion of loop is stopped*/
		case CRID_TABLE_CLOSED:
 	bDOM_freeContext(this->context	.bdom); /* mika 30/06/2003- need bdom to support this- that is the added line */

			if (this->failure_flag==XTRUE){
				this->failure_flag=XFALSE;
		
				this->reopen_timer.repeat=XFALSE;
				this->reopen_timer.timer_proc=SERCRIDRES_ReopenFile;
				this->reopen_timer.userdata=XNULL;
				this->reopen_timer.milli=SERCRIDRES_OPEN_AFTER_CLOSE;
				stat=ALARM_SetREL (&(this->reopen_timer));
			}

			if (stat==XSTATUS_OK)
				stat=W_SERCRIDRES_BREAK_RECURSION;
		break;
		case CRID_TABLE_FAILED:			
			this->failure_flag=XTRUE;
			if (stat==XSTATUS_OK)
				stat=W_SERCRIDRES_FAILURE_MSG;
			break;

		case CRID_TABLE_ABORTED:
			this->failure_flag=XTRUE;
			if (stat==XSTATUS_OK)
				stat=W_SERCRIDRES_FAILURE_MSG;
			break;
		default:
			if (stat==XSTATUS_OK)
				stat=W_SERCRIDRES_FAILURE_MSG;
		break;
		}
		/*search for next crid or module*/
		while ((stat==XSTATUS_OK)&&(is_process_stopped==XFALSE)){
			if ((stat==XSTATUS_OK)&&(is_process_stopped==XFALSE)){
				stat=SERCRIDRES_SearchNextCrid (this);
			}
			/*assumption:if there is no next crid,
			an error is returned, 
			and we need to get next module*/
			if ((stat==E_CRIDDOM_BDOM_ERR)&&(is_process_stopped==XFALSE)){
				stat=SERCRIDRES_SearchNextModule (this);
				if ((stat==XSTATUS_OK)&&(is_process_stopped==XFALSE)){
					stat=SERCRIDRES_SearchFirstCrid (this);
				}
			}
		}
	}
	if (stat==W_SERCRIDRES_WAITING_FOR_MODULE){
#ifdef SERIES_CONFIG_MILESTONES
			MIL_LOG_1 (stat,SERIES_MODULE_ENDED__MODULE_d,this->modules_counter);
#endif	/*SERIES_CONFIG_MILESTONES*/

		XDEBUG_LOW_REPORT_0(0u, "wait for next module\n");
		/*!!!! this maybe redundent as crid is already released in next module*/
		stat=CRIDDOM_nodeRelease (&(this->context),&(this->context.crid_node));
		if (stat==XSTATUS_OK)
			stat=CRIDDOM_addWatch (&(this->context),&(this->context.module_node));
		if (stat==XSTATUS_OK)
			stat=CRIDDOM_minimize (&(this->context));
		/*set debug_timer to get next module*/
		if (stat==XSTATUS_OK){
		    this->debug_timer.milli=SERCRIDRES_MODULE_TIMEOUT_DURATION;
			ALARM_SetREL (&(this->debug_timer));
		}
		if (stat==XSTATUS_OK){
			stat=W_SERCRIDRES_WAITING_FOR_MODULE;
	}
	}
	else if (stat==W_SERCRIDRES_FINISHED_DOC){
#ifdef SERIES_CONFIG_MILESTONES
			MIL_LOG_0 (stat,SERIES_TABLE_ENDED__);
#endif	/*SERIES_CONFIG_MILESTONES*/

		XDEBUG_LOW_REPORT_0(0u, "finished doc\n");

		stat=CRIDDOM_nodeRelease (&(this->context),&(this->context.crid_node));
		if (stat==XSTATUS_OK){
			stat=CRIDDOM_nodeRelease (&(this->context),&(this->context.module_node));
		}
		if (stat==XSTATUS_OK){
			stat=SERCRIDRES_CheckExpiration (this);
		}
		this->context.in_process=XFALSE;
		/*set debug_timer to get next table*/
		if (stat==XSTATUS_OK){
		    this->debug_timer.milli=SERCRIDRES_TABLE_TIMEOUT_DURATION;
			ALARM_SetREL (&(this->debug_timer));
		}
		/*mika friedman MF@NDS added 09/07/2006 to delete temp bookings*/
		if (stat==XSTATUS_OK){
			XDEBUG_LOW_REPORT_1(0u, "delete temp items 0x%x\n",stat);
			stat=SEQ_GetCatalogHandle (&cat_handle);
			if (stat==XSTATUS_OK){
				stat=XCATALOG_FinishProcessAll (cat_handle,XFALSE);
			}
	}
	}/*stat==W_SERCRIDRES_FINISHED_DOC*/
	else if (stat !=XSTATUS_OK){
		XDEBUG_ERROR_1(0u, "UNEXPECTED_BDOM_ERR0x%x\n",stat);
	}
	if ((doc_stat==XSTATUS_OK)&&(should_lock_doc==XTRUE))
 		doc_stat=CRIDDOM_DocUnlock (&(this->context));
	if ((doc_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)&&(should_lock_doc==XTRUE))
		stat=doc_stat;

	/*try again to request module-note: we expect status to fail as */
	if (stat==W_SERCRIDRES_WAITING_FOR_MODULE){
		container_stat=CRIDDOM_nodeFirstChild (&(this->context),&(this->context.module_node),&container_node);
		if (container_stat==XSTATUS_OK)
			stat=CRIDDOM_elementTagName (&(this->context),&container_node,tag_name);
		if (container_stat==XSTATUS_OK)
			container_stat=CRIDDOM_nodeRelease (&(this->context),&container_node);

		/*for debug:*/
	}

	
	if (stat==W_SERCRIDRES_BREAK_RECURSION){
		XDEBUG_HIGH_REPORT_1(0u, "LoopBroken:%d\n",type);

	}
	else if (stat==W_SERCRIDRES_FAILURE_MSG){
		XDEBUG_ERROR_1(0u, "FAIL:%d\n",type);

	}
	/*!!! end of section to be removed*/
#ifdef SERIES_CONFIG_XVOD_DEBUG_ON
	ticks_range=X_NDS_OS_Get_Time_In_Ticks ()-ticks_start;
	XDEBUG_HIGH_REPORT_2(0u, "END:%d,0x%x\n",ticks_range,stat);
#endif /*SERIES_CONFIG_XVOD_DEBUG_ON*/

/*if we wait to next module , i.e. stat is:E_CRIDDOM_DATA_UNAVAILABLE
or doc has ended , i.e. stat is:W_SERCRIDRES_FINISHED_DOC
no need to return an error to upper level*/

	if ((stat==E_CRIDDOM_DATA_UNAVAILABLE)
		||(stat==W_SERCRIDRES_FINISHED_DOC)){
		XDEBUG_HIGH_REPORT_1(0u, "end of func:0x%x\n",stat);
		stat=XSTATUS_OK;
	}


	return (stat);
}
/*--------------------------------
check for each crid in doc if it is booked.
work should stop if:
module should be loaded-i.e.request for next module cause error
node in process-need to wait for controller to continue
---------------------------------*/
PRVFUNC XSTATUS SERCRIDRES_SearchNextCrid (_in_ CRIDRES *this ){

	//XDEBUG_DEFINE_FUNC_INFO_N("SERCRIDRES_SearchNextCrid")

	XCRID_NODE node;
	XSTATUS stat=XSTATUS_OK;				/*stat*/


		/*assumption:if there is a next sibling ,its a crid*/
		if (stat==XSTATUS_OK){
			stat=CRIDDOM_nodeNextSibling (&(this->context),&(this->context.crid_node),&node);
		}
		if (stat==XSTATUS_OK){
			stat=CRIDDOM_nodeRelease (&(this->context),&(this->context.crid_node));
		}
		if (stat==XSTATUS_OK){
			stat=CRIDDOM_Clone (&(this->context),&(this->context.crid_node),&node);
		}
		if (stat==XSTATUS_OK){
			stat=SERCRIDRES_ProcessCrid (this);
		}
	
	return (stat);
}
/*--------------------------------
look for the next module which needs to be loaded.
If there isn't finished, finsihed doc
---------------------------------*/
PRVFUNC XSTATUS SERCRIDRES_SearchNextModule (_in_ CRIDRES *this ){

	XDEBUG_DEFINE_FUNC(SERCRIDRES_SearchNextModule)

	XCRID_NODE module_node;			/*module node*/
	XSTATUS stat=XSTATUS_OK;				/*stat*/
	
	
	/*check if there is next module-if there is, search fo it, 
	else, set watch on last crid and stop*/
	if (stat==XSTATUS_OK){
		stat=CRIDDOM_nodeNextSibling (&(this->context),&(this->context.module_node),&module_node);

		/*there is next module-save it as current module, and start searching it*/
		if (stat==XSTATUS_OK){
			stat=CRIDDOM_Clone (&(this->context),&(this->context.module_node),&module_node);
			if (stat==XSTATUS_OK)
				stat=CRIDDOM_nodeRelease (&(this->context),&module_node);
			if (stat==XSTATUS_OK)
				stat=CRIDDOM_nodeRelease (&(this->context),&(this->context.crid_node));
		}
		/*no more modules*/
		else if (stat==E_CRIDDOM_BDOM_ERR){
				XDEBUG_LOW_REPORT_0(0u, "SERCRIDRES_SearchNextModule:no more crid, wait for update\n");
				stat=W_SERCRIDRES_FINISHED_DOC;
		}
		else if (stat !=XSTATUS_OK){
			XDEBUG_ERROR_1(0u, "UNEXPECTED_BDOM_ERR0x%x\n",stat);
		}
	}
	
	return (stat);
}
/*----------------------------------
search fo first module
----------------------------------*/
PRVFUNC XSTATUS SERCRIDRES_SearchFirstModule (_in_ CRIDRES *this ){

	XDEBUG_DEFINE_FUNC(SERCRIDRES_SearchFirstModule)

    XULONG num=0;
    XCRID_NODES children;
	XSTATUS stat=XSTATUS_OK;				/*stat*/

	/*get root element , and then first series module*/
	if (stat==XSTATUS_OK)
		stat=CRIDDOM_documentElement (&(this->context),&(this->context.root_node));
	/*for debug*/
	if (stat==XSTATUS_OK)
	    stat=CRIDDOM_nodeChildren (&(this->context),&(this->context.root_node),&children);
	if (stat==XSTATUS_OK)
	    stat=CRIDDOM_nodeListLength (&(this->context),&children,&num);
	
		    XDEBUG_HIGH_REPORT_2(0u, "number of modules:%d,stat:0x%x\n",num,stat);
		    if (stat==XSTATUS_OK){
			this->context.num_of_modules=num;
		    }
	/*end of debug*/
	if (stat==XSTATUS_OK)
		stat=CRIDDOM_nodeFirstChild (&(this->context),&(this->context.root_node),&(this->context.module_node));
	
	if (stat !=XSTATUS_OK){
		XDEBUG_ERROR_1(0u, "UNEXPECTED_BDOM_ERR0x%x\n",stat);
	}
	return (stat);
}
/*--------------------------------
search for first crid in module.
should stop , if module is unavailbale 
---------------------------------*/
PRVFUNC XSTATUS SERCRIDRES_SearchFirstCrid (_in_ CRIDRES *this ){

	XDEBUG_DEFINE_FUNC(SERCRIDRES_SearchFirstCrid)

	XCRID_NODE container_node;		/*container node*/
	XCHAR tag_name [MAX_TAG_SIZE];
	XSTATUS stat=XSTATUS_OK;				/*stat*/
	XSTATUS container_stat=X_ERROR;	/*handle stat*/

	if (stat==XSTATUS_OK){
		/*if first or not, try to get container-if unavaialbale-needs to load module*/
		if (stat==XSTATUS_OK)
			container_stat=CRIDDOM_nodeFirstChild (&(this->context),&(this->context.module_node),&container_node);
		if (stat==XSTATUS_OK)
			stat=container_stat;
		if (stat==XSTATUS_OK)
			stat=CRIDDOM_elementTagName (&(this->context),&container_node,tag_name);
		/*if container found try to get its child*/
		if (stat==XSTATUS_OK)
			stat=CRIDDOM_nodeFirstChild (&(this->context),&container_node,&(this->context.crid_node));
		if (container_stat==XSTATUS_OK)
			container_stat=CRIDDOM_nodeRelease (&(this->context),&container_node);
		if (stat==XSTATUS_OK)
			stat=container_stat;
		/*try to solve first program*/
		if (stat==XSTATUS_OK){
			stat=SERCRIDRES_ProcessCrid (this);
		}
	}

	if (stat==E_CRIDDOM_DATA_UNAVAILABLE){
		XDEBUG_LOW_REPORT_0(0u, "module unavailable,look for next\n");
		/*release container node*/
		stat=W_SERCRIDRES_WAITING_FOR_MODULE;
	}
	else if (stat !=XSTATUS_OK){
		XDEBUG_ERROR_1(0u, "UNEXPECTED_BDOM_ERR0x%x\n",stat);
	}
	else if (stat==XSTATUS_OK){
		XDEBUG_LOW_REPORT_1(0u, "module available %d\n",this->modules_counter);
		/*release container node*/
	}
	
	return (stat);
}
/*--------------------------------
Check if a crid is booked.
if it is booked , store node, 
and call client to process it.
---------------------------------*/
PRVFUNC XSTATUS SERCRIDRES_ProcessCrid (_in_ CRIDRES *this ){
	XDEBUG_DEFINE_FUNC(SERCRIDRES_ProcessCrid)

	XCRID_ID crid;					/*the crid in DB*/
	XTIME exp_time;					/*expiration time*/
	XBOOL is_found=XFALSE;			/*is crid found*/
	XSTATUS stat=XSTATUS_OK;				/*stat*/
	XSTATUS lock_stat=X_ERROR;		/*lock stat-db*/

	stat=SERCRIDRES_getFatalError ();
	if (stat==XSTATUS_OK)
		lock_stat=CRIDDB_WriteLock (this->booked_db);
	if ((lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	/*get crid id*/
	if (stat==XSTATUS_OK){
		stat=CRIDDOC_GetID (&(this->context),&(this->context.crid_node),&crid);
	}
	/*find crid in db (if exist)*/
	if (stat==XSTATUS_OK){
		stat=SERCRIDRES_FindByID (this->booked_db,&crid);
	}
	/*if crid is found, it needs to be processed:
	set expiration*/
	if (stat==XSTATUS_OK){
		is_found=XTRUE;/*set is found to be true, 
						we check later if crid was found, 
						to do delay's*/
		XDEBUG_HIGH_REPORT_0(0u, "found used crid\n");
		stat=CRIDDOC_GetExpiration (&(this->context),
										&(this->context.crid_node),
										&exp_time);
		/*if there was expiration time for the crid-set it.
		else set stat to ok*/
		if (stat==XSTATUS_OK){
			stat=CRIDDB_SetExpireTime (this->booked_db,exp_time);
		}
		/*if no expiry time exist*/
		else if (stat==E_CRIDDOM_BDOM_ERR){
			stat=XSTATUS_OK;
		}
	}		
	/*if crid is active, it needs to be processed:
	traverse all nodes*/
	if (stat==XSTATUS_OK){
		stat=SERCRIDRES_Traverse (this,
								crid,
								&(this->context.crid_node));
				
	}

	/*crid wasn't found*/
	if (stat==W_CRIDDB_NO_ITEM){
		stat=XSTATUS_OK;
	}
	/* might be tdate error*/
	else if (stat !=XSTATUS_OK){
		XDEBUG_ERROR_1(0u, "Traverse Failed:0x%x\n",stat);
		stat=XSTATUS_OK;
	}
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDB_WriteUnlock (this->booked_db);
	if ((lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;

	/*should loop continue.
	current code is synchronic, so process shouldn't be stopped. 
	in future, if processing active crid will stop process then 
	if (is_active==XTRUE) return status should change
	-maybe to break recursion*/

	if ((stat==XSTATUS_OK)&&(is_found==XTRUE)){
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ());
		if (EVBOOK_IsMaxBookCounter ()==XTRUE){
			stat=W_SERCRIDRES_BREAK_RECURSION ;
		}
	}


	return (stat);
}

/*-----------------------------
recursive function which process
crid dom in bdom
--------------------------*/
PRVFUNC XSTATUS SERCRIDRES_TraverseRecursive (_in_ CRIDRES *this ,
										_in_ XCRID_ID crid _in_,
										_in_ XCRID_NODE *main_node){

	XDEBUG_DEFINE_FUNC(SERCRIDRES_TraverseRecursive)


	XCHAR main_name [MAX_TAG_SIZE];			/*name of main node*/
	XCHAR ev_tag_name [MAX_TAG_SIZE];			/*name of event node*/
	XCRID_NODES events;					/*events children*/
	XCRID_NODE event_node;				/*locator node*/
	XULONG len=0;						/*length of children*/
	int i=0;							/*counter in loop*/
	XULONG num=0;						/*length of locations*/
	int j=0;							/*counter in loop*/
	/*NOTE: locations array gets static due to size of locator*/
	static XLOCATION locations [MAX_LOCATIONS];/*locators*/
	XCHAR cridstr [CRID_STR_SIZE];		/*crid string*/
	XSTATUS stat=XSTATUS_OK;

	memset (&locations,0,(sizeof (XLOCATION))*MAX_LOCATIONS);

	if (stat==XSTATUS_OK){
		stat=CRID_ToString (crid,cridstr);
	}
	if (stat==XSTATUS_OK){
		stat=CRIDDOM_elementTagName (&(this->context),main_node,(XCHAR*) main_name);
	}
	
	XDEBUG_HIGH_REPORT_2(0u, "1:<%15s>0x%x\n",main_name,stat);

	/*continue recursion for group crid */
	if (stat==XSTATUS_OK){
		if (xstrcmp((char *)main_name,SERIES_TAG)!=0){
			if (stat==XSTATUS_OK)
				stat=W_SERCRIDRES_BREAK_RECURSION;
		}
	}
	XDEBUG_HIGH_REPORT_2(0u, "2:<%15s>0x%x\n",main_name,stat);

	/*get all events of series*/
	if (stat==XSTATUS_OK)
		stat=CRIDDOM_nodeChildren (&(this->context),main_node,&events);
	/*get all series events*/
	if (stat==XSTATUS_OK)
		stat=CRIDDOM_nodeListLength (&(this->context),&events,&len);

	XDEBUG_HIGH_REPORT_2(0u, "3<%15s> len:%d\n",main_name,len);

	for (i=0;i<(int)len;i++) {
		if (stat==XSTATUS_OK){
			stat=CRIDDOM_nodeListItem(&(this->context),&events,i,&event_node);
		}
		if (stat==XSTATUS_OK){
		    stat=CRIDDOM_elementTagName (&(this->context),&event_node,ev_tag_name);
		}
		if ((stat==XSTATUS_OK)&&(strcmp (EVENT_TAG,(char *)ev_tag_name)==0)){
			if (stat==XSTATUS_OK){
			     stat=CRIDDOC_EventLocations (&(this->context),&event_node,locations,&num);
			}
			if (stat==XSTATUS_OK){
			      for (j=0;j<(int)num;j++){
				if (stat==XSTATUS_OK){
					stat=EVBOOK_HandleEvent (this->booked_db,
											&locations[j].locator,
											&locations[j].time
											);
				}
			      }
			}
			
		}
	}


	if (CRIDDOM_IsErr (stat)==XTRUE){
		XDEBUG_ERROR_2(0u, "%15s,0x%x\n",cridstr,stat);
		stat=XSTATUS_OK;
	}
	return (stat);
}
/*---------------------------------------------
find locators functions
--------------------------------*/
PUBFUNC XSTATUS SERCRIDRES_Traverse   (_in_ CRIDRES *this ,
									_in_ XCRID_ID crid ,
									_in_ XCRID_NODE *node ){

	XDEBUG_DEFINE_FUNC(SERCRIDRES_Traverse)


	XCHAR cridstr [CRID_STR_SIZE];	/*debug crid*/
	XSTATUS stat=XSTATUS_OK;				/*function status*/

	this=SERCRIDRES_getThis ();
	stat=SERCRIDRES_getFatalError ();


	if (stat==XSTATUS_OK){
		stat=CRID_ToString (crid,cridstr);
	}
	XDEBUG_HIGH_REPORT_2(0u, "crid <%15s>0x%x\n",cridstr,stat);

	
	/*here parts which need to appear in recursive function*/
	if (stat==XSTATUS_OK)
		stat=SERCRIDRES_TraverseRecursive (this,
											crid,
											node);
	return (stat);
}

/*----------------------
debug_timer notify-send message
-------------------------*/
PRVFUNC XSTATUS SERCRIDRES_LoadTimeout (_in_ ALARM_REL *debug_timer){
	XDEBUG_DEFINE_FUNC(SERCRIDRES_LoadTimeout)

	CRIDRES *this;
	XTIME current_time;
	XSTATUS stat=XSTATUS_OK;


	this=SERCRIDRES_getThis ();
	stat=TDATE_GetCurrent (&current_time);
	if (stat==XSTATUS_OK){
	    if (TDATE_Diff (current_time,this->last_module)>=SERCRIDRES_MODULE_TIMEOUT_DURATION){
		XDEBUG_ERROR_2(0u, "!!!!!!!!!!!ERROR MODULE DIDN'T ARRIVE !!!! Expected:%d,Got:%d\n",
		    this->context.num_of_modules,this->modules_counter);
	    }
	    if (TDATE_Diff (current_time,this->last_table)>=SERCRIDRES_TABLE_TIMEOUT_DURATION){
		XDEBUG_ERROR_2(0u, "!!!!!!!!!!!ERROR TABLE DIDN'T ARRIVE !!!! Expected:%d,Got:%d\n",
		    this->context.num_of_modules,this->modules_counter);
			/************ PD **************/
			SERCRIDRES_RecoveryFunc (this);
			ALARM_ClearREL (&(this->debug_timer));
			stat=ALARM_SetREL (&(this->debug_timer));
			return (stat);
		}
	 }
	ALARM_ClearREL (&(this->debug_timer));
	return (stat);
}

/*----------------------
bdom recovery function
-------------------------*/
/***************    RECOVERY FUNCTION  **********************/
PUBFUNC void SERCRIDRES_RecoveryFunc (CRIDRES *this)
{
	XDEBUG_DEFINE_FUNC(SERCRIDRES_RecoveryFunc)

	XDEBUG_ERROR_0(0u, "!!! RESETTING SERIES DOCUMENT (bdom)!!!\n");
	bDOM_resetDocumentRequest(this->context.bdom);
	XDEBUG_ERROR_0(0u, "Called reset all!!0x%x\n");
}

/*----------------------
reopen timer action
-------------------------*/
PRVFUNC XSTATUS SERCRIDRES_ReopenFile (_in_ ALARM_REL *reopen_timer){
	//XDEBUG_DEFINE_FUNC_INFO_N("SERCRIDRES_ReopenFile");

	CRIDRES *this;
	XSTATUS stat=XSTATUS_OK;

	this=SERCRIDRES_getThis ();
	stat=SERCRIDRES_OpenFile (this);
	ALARM_ClearREL (&(this->reopen_timer));
	return (stat);
}
/*----------------------------
check if a specific crid is expired
------------------------------*/
PRVFUNC XSTATUS SERCRIDRES_CheckExpiration (_in_ CRIDRES *this ){

	XDEBUG_DEFINE_FUNC(SERCRIDRES_CheckExpiration)


	XCHAR cridstr [CRID_STR_SIZE];	/*debug crid*/
	XTIME current_time;				/*current time*/
	XTIME exp_time;					/*expiration time of crids*/
	XCRID_ID crid;					/*crid*/
	XBOOL need_to_run=XFALSE;		/*should we run test expiration or not*/
	XSTATUS stat=XSTATUS_OK;				/*status of function*/
	XSTATUS lock_stat=X_ERROR;		/*locking status*/
#ifdef SERIES_CONFIG_XVOD_DEBUG_ON
	XCHAR current_str [40];
	XCHAR exp_str [40];
#endif

#ifdef SERIES_CONFIG_MILESTONES
	XULONG ser_id=0;
#endif /*SERIES_CONFIG_MILESTONES*/
	stat=SERCRIDRES_getFatalError ();
	/*get current time*/
	if (stat==XSTATUS_OK)
		stat=TDATE_GetCurrent (&current_time);
	/*check how much time has passed since last time we tested expiration*/
	if (stat==XSTATUS_OK){
		if (TDATE_Diff (current_time,this->last_exp_test)>=SERCRIDRES_EXPIRATION_DURATION){
			need_to_run=XTRUE;
			this->last_exp_test=current_time;
			XDEBUG_HIGH_REPORT_0(0u, "time to check\n");
		}/*need to test expiration*/
		else { /*if less time has passed we don't need yet to check expiration*/
			XDEBUG_HIGH_REPORT_0(0u, "not yet time to check\n");
		}/*expiration check isn't needed yet*/
	}
	
	/*store and retrieve expiration time*/
	if ((stat==XSTATUS_OK)&&(need_to_run==XTRUE)){
		lock_stat=CRIDDB_WriteLock (this->booked_db);
		if ((lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK))
			stat=lock_stat;
		if (stat==XSTATUS_OK)
			stat=CRIDDB_First (this->booked_db);
		while (stat==XSTATUS_OK){
			if (stat==XSTATUS_OK){
				stat=CRIDDB_GetCridID (this->booked_db,&crid);
				CRID_ToString (crid,cridstr);
			}
			if (stat==XSTATUS_OK){
				exp_time.milli=0;
				stat=CRIDDB_GetExpireTime (this->booked_db,&exp_time);
			}
			/*if current time is after expiration  time,
			and expiration time isn't 0, then crid expired.
			In this case crid is deleted, i-- and num--;*/
			if (stat==XSTATUS_OK){
				if ( (TDATE_Diff (current_time,exp_time)>SERCRIDRES_EXPIRE_RANGE) &&
					 (exp_time.time !=0) ){

#ifdef SERIES_CONFIG_MILESTONES
					/*this is dirty !!! we convert crid to series in a dirty way,
					because cridres doesn't know about series*/
					if (stat==XSTATUS_OK){
						ser_id = HexStrToXulong ((XCHAR *)crid.buf,0);
					}
					MIL_LOG_3 (stat,SERIES_HAS_EXPIRED__SER_ID_d_EXP_TIME_d_CURRENT_TIME_d,
						ser_id,exp_time.time,current_time.time);
#endif /*SERIES_CONFIG_MILESTONES*/

#ifdef SERIES_CONFIG_XVOD_DEBUG_ON
    #ifdef TYPE_TO_STRING_ON
			            stat=TYPE2STR_Xtime (current_time,(XUCHAR*)current_str);
						if (stat==XSTATUS_OK){
						    stat=TYPE2STR_Xtime (exp_time,(XUCHAR*)exp_str);
						}
						if (stat==XSTATUS_OK){
							XDEBUG_HIGH_REPORT_3(0u, "CRID EXPIRED:<%15s> current<%s> exp<%s>\n",
							cridstr,current_str,exp_str);
						}
    #endif /* TYPE_TO_STRING_ON */
#endif

				    stat=CRIDDB_ItemRemove (this->booked_db);
					/*mika changed 02/02/2003 -if failed to delete series from db, set status to XSTATUS_OK */
					if (stat !=XSTATUS_OK){
						XDEBUG_HIGH_REPORT_1(0u, "<%15s> failed to delete series\n",
					    cridstr);
						//stat=XSTATUS_OK;
					}/*end if stat != XSTATUS_OK*/

				}/* end of if program has expired*/
			}/*end if stat*/
			if (stat==XSTATUS_OK){
				stat=CRIDDB_Next (this->booked_db);
			}
		}/*end of while loop*/

		/*mika changed 02/02/2003 -if status means we finished passing on db, set status to XSTATUS_OK */
		if (stat==W_CRIDDB_NO_ITEM){
			stat=XSTATUS_OK;
		}
		/*end of change*/

		/*unlock db*/
		if (lock_stat==XSTATUS_OK)
			lock_stat=CRIDDB_WriteUnlock (this->booked_db);
		if ((lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK))
			stat=lock_stat;
	}
	return (stat);
}


/*----------------------------------------------
return series crid res client handle
----------------------------------------------*/
PKGFUNC XSTATUS SERCRIDRES_GetDBClient (_out_ CDBHANDLE **cdb_handle){
	XDEBUG_DEFINE_FUNC(SERCRIDRES_GetDBClient)

	int i;				/*loop counter*/
	int index=-1;		/*index in client list*/
	XULONG task_id;		/*current task id*/
	XSTATUS stat=XSTATUS_OK;
	XSTATUS sem_lock_stat=X_ERROR;

	/*check current task*/
	task_id=X_NDS_OS_Get_Task_Handle ();
	XDEBUG_LOW_REPORT_2(0u, "1:find task:0x%x,stat:0x%x\n",task_id,stat);

	/* [YS@NDS, 11/08/05] ShutDown Mechanism fix. 
	 * Check the CridRes status, as we added if termination process has already statred - 
	 * we shall not proceed. */
	stat=SERCRIDRES_getFatalError ();
	/* End of change */
	if (stat == XSTATUS_OK)
	{
	i=0;
	for (i=0;i<MAX_CDB_CLIENTS;i++){
		/*check if its same task*/

		XDEBUG_HIGH_REPORT_6(0u, "%d:1:db handle:[0x%x,0x%x]:task:0x%x,used:%d,stat:0x%x\n",i,
			cridres_this.cdb_handles [i].cdb_handle.db_handle,
			cridres_this.cdb_handles [i].cdb_handle.lock_counter,
			cridres_this.cdb_handles [i].task_id,
			cridres_this.cdb_handles [i].used,
			stat);

		if ((stat==XSTATUS_OK)&&
		(cridres_this.cdb_handles [i].task_id==task_id)&&
		(cridres_this.cdb_handles [i].used==XTRUE)){
			*cdb_handle=&(cridres_this.cdb_handles [i].cdb_handle );
			index =i;
			XDEBUG_HIGH_REPORT_2(0u, "got db handle:task:0x%x,index:%d\n",task_id,i);
			break;
		}
	}/*for */
	}
	/*if none exist create new one*/
	if ((stat==XSTATUS_OK)&&(index<0)){
		/*lock so no 2 clients will take same client*/
		if (stat==XSTATUS_OK){
			sem_lock_stat=X_NDS_OS_RequestSemaphore (cridres_this.cdb_client_sem_handle);
		}
		if ((sem_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
			stat=sem_lock_stat;
		}
		/*search for un use handle*/
		XDEBUG_HIGH_REPORT_2(0u, "2:create client for task:0x%x,stat:0x%x\n",task_id,stat);
		i=0;
		for (i=0;i<MAX_CDB_CLIENTS;i++){
	
			XDEBUG_HIGH_REPORT_6(0u, "%d:2:db handle:[0x%x,0x%x]:task:0x%x,used:%d,stat:0x%x\n",i,
			cridres_this.cdb_handles [i].cdb_handle.db_handle,
			cridres_this.cdb_handles [i].cdb_handle.lock_counter,
			cridres_this.cdb_handles [i].task_id,
			cridres_this.cdb_handles [i].used,
			stat);

			if ((stat==XSTATUS_OK)&&
			(cridres_this.cdb_handles [i].used==XFALSE)){
				stat=CRIDDB_Open (&(cridres_this.cdb_handles [i].cdb_handle));
			    if (stat==XSTATUS_OK){
					cridres_this.cdb_handles [i].task_id=task_id;
					cridres_this.cdb_handles [i].used=XTRUE;
					*cdb_handle=&(cridres_this.cdb_handles [i].cdb_handle );
					index=i;
					XDEBUG_LOW_REPORT_2(0u, "created db handle:task:0x%x,index:%d\n",task_id,i);
					break;
			    }/*if open suceeded*/
				else {
					XDEBUG_ERROR_3(0u, "Failed to create db handle:task:0x%x,index:%d,0x%x\n",task_id,i,stat);

				}
			}/*if entry wasn't used*/
		}/*for*/
		/*unlock - lock was so no 2 clients will take same client*/
		if (sem_lock_stat==XSTATUS_OK){
			sem_lock_stat=X_NDS_OS_ReleaseSemaphore (cridres_this.cdb_client_sem_handle);
		}
		if ((sem_lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK)){
			stat=sem_lock_stat;
		}
	}/*if no handle existed*/

	if ((stat==XSTATUS_OK)&&(index<0)){
		stat=E_SER_NO_MORE_CLIENTS;
		XDEBUG_ERROR_1(0u, "no more sl handles available:0x%x\n",stat);
		XDEBUG_ASSERT_ZERO ("no more sl handles available");
	}
	else if (stat !=XSTATUS_OK){
		XDEBUG_ERROR_1(0u, "failed to create a view:0x%x\n",stat);
	}
	
	XDEBUG_HIGH_REPORT_1(0u, "handle[0x%x]\n",cdb_handle);
	return stat;
}

/*================================================================
PUBLIC FUNCTIONS
================================================================*/
/*------------------------------
initilize crid resolver
-----------------------------*/
XSTATUS SERCRIDRES_Init (void)
{
	//XDEBUG_DEFINE_FUNC_INFO_N("SERCRIDRES_Init");

	CRIDRES *this;
	int i=0;
	int sem_stat=0;
	XSTATUS stat=XSTATUS_OK;
	
	this=SERCRIDRES_getThis ();
	this->fatal_error=XSTATUS_OK;

	for (i=0;i<MAX_CDB_CLIENTS;i++){
		this->cdb_handles [i].task_id=0;
		this->cdb_handles [i].used=XFALSE;
	}
	
	if (stat==XSTATUS_OK){
#ifndef SEM_DEBUG
		sem_stat=X_NDS_OS_CreateSemaphore (& (this->cdb_client_sem_handle),1);
#else
		sem_stat=X_NDS_OS_CreateSemaphore (& (this->cdb_client_sem_handle),1,"SERIES");
#endif
		if (sem_stat !=0){
			stat=X_ERROR;
		}

	}
	if (stat==XSTATUS_OK){
		//this->mlc_is_on=XFALSE;
		this->failure_flag=XFALSE;
	}
	if (stat !=XSTATUS_OK){
		this->fatal_error=stat;
	}
	return (stat);
}
/*------------------------------
run crid resolver
-----------------------------*/
XSTATUS SERCRIDRES_Run (void)
{
	XDEBUG_DEFINE_FUNC(SERCRIDRES_Run)

	CRIDRES *this;
	XTIME time;
	XSTATUS stat=XSTATUS_OK;

	this=SERCRIDRES_getThis ();
	stat=SERCRIDRES_getFatalError ();

	/*open crid db, and write to disk*/
	if (stat==XSTATUS_OK){
		/*stat=CRIDDB_Open (this->booked_db);*/
		/*stat=CRIDDB_Open (this->booked_db); with new code changes */
		/*mika 17/06/2003 changed this so criddb will actually point to the same handle series points too*/
		stat=SERCRIDRES_GetDBClient (&(this->booked_db));
	}
	/*get current time - to be used for timers, and deleting expired series*/
	if (stat==XSTATUS_OK){
		stat=TDATE_GetCurrent (&time);
	}
	if (stat==XSTATUS_OK){
		time=TDATE_Add (time,SERCRIDRES_EXPIRATION_DURATION*(-2));
		this->last_exp_test=time;
		/*mika changed 30/01/02 delete all expired series before getting the first document*/
		stat=SERCRIDRES_CheckExpiration (this);
		/*end of mika's change*/
	}
	if (stat==XSTATUS_OK){
		this->modules_counter=0;
		this->context.num_of_modules=0;
	}
	if (stat==XSTATUS_OK){
	        TDATE_GetCurrent (&(this->last_module));
		TDATE_GetCurrent (&(this->last_table));
		this->debug_timer.repeat=XTRUE;
		this->debug_timer.timer_proc=SERCRIDRES_LoadTimeout;
		this->debug_timer.userdata=XNULL;
		this->debug_timer.milli=SERCRIDRES_TABLE_TIMEOUT_DURATION;
		stat=ALARM_SetREL (&(this->debug_timer));
	}

#ifdef DUMMY_BDOM_FROM_AIR
	if (stat==XSTATUS_OK){
		RegistrerModuleCallback (SERCRIDRES_ModuleUpdate);
		PleaseGetModules(1, "Crid");
	}
#endif
	/*allocate memory for bdom and create carosuel string*/
	if (stat==XSTATUS_OK){
	
		bDOM_addMemory(cridres_memory, SERCRIDRES_MEMORY_SIZE, 0, &(this->memHandle));
		/*application id and producer id for opentv poor men's carousel*/
#ifdef XTVSER_CONFIG_MLC_XTVCRSL_SUPPORTED
		sprintf((char *)this->carousel_str, (char *)"XCRL://PID:%d", SERCRIDRES_XCS_PID);
#else
		sprintf((char *)this->carousel_str, (char *)"CRSL://App:%d,Prod:%d",SERCRIDRES_APP_ID,SERCRIDRES_PROD_ID);
#endif

		//ctx = bDOM_open(str, memHandle, "series1", DOM_ROOTVERSIONUPDATE,LOAD_DOC_ROOT, MikaSimulatorCB, 0);
	}

	if (stat==XSTATUS_OK){
		XDEBUG_HIGH_REPORT_0(0u, "OPEN FILE IMMIDIETLLY\n");
		stat=SERCRIDRES_OpenFile (this);
	}
	
	if (stat !=XSTATUS_OK){
		this->fatal_error=stat;
	}
	XDEBUG_HIGH_REPORT_1(0u, "0x%x\n",stat);
	return (stat);
}

/*------------------------------
term crid resolver
-----------------------------*/
XSTATUS SERCRIDRES_Term (void)
{
	XDEBUG_DEFINE_FUNC(SERCRIDRES_Term)
        /* We do not check the return status in the following calles as we shall 
         * perform each one whatsoever 
         */	

	CRIDRES *this;
	XSTATUS stat=XSTATUS_OK;
	
	/* [YS@NDS, 11/08/05] ShutDown Mechanism fix */
	this = SERCRIDRES_getThis ();
	stat = SERCRIDRES_getFatalError ();

	/* Set the Crid Resolver to NOT_AVAILABLE, as from now on we stop processing messages */
	this->fatal_error = XSTATUS_NOT_AVAILABLE;

    stat = CRIDDB_Term();

	XDEBUG_LOW_REPORT_1(0u, "0x%x\n",stat);
	/* End of change */
	return (stat);
}
/*-----------------------------------
is message belongs to crid res
-------------------------------------*/
PKGFUNC XBOOL SERCRIDRES_IsMsg (_in_ XMSG *msg){
	XDEBUG_DEFINE_FUNC(SERCRIDRES_IsMsg)

	XBOOL is_msg=XFALSE;
    if (msg->XCLASS == BGTASK_MSG_CLASS_SERIES){
		switch (msg->XTYPE){
			case CRID_TABLE_LOADED			:
			case CRID_TABLE_DATA_LOADED		:
			case CRID_TABLE_CLOSED			:
			case CRID_TABLE_FAILED			:
			case CRID_TABLE_DATA_FAILED		:
			case CRID_TABLE_ABORTED			:
			case CRID_TABLE_MANUAL_CLOSE	:
			case CRID_TABLE_MANUAL_OPEN		:
				is_msg=XTRUE;
				XDEBUG_HIGH_REPORT_1(0u, "[%15s]\n",XVOD_GetDebugStr(msg->type));
				break;
		}
	}
	return is_msg;
}

/*---------------------------------
open xml file
---------------------------*/
PRVFUNC XSTATUS SERCRIDRES_OpenFile (_in_out_ CRIDRES *this){
	XDEBUG_DEFINE_FUNC(SERCRIDRES_OpenFile)

	XSTATUS stat=XSTATUS_OK;
		
	stat=CRIDDOM_Open (&(this->context),(XCHAR *)this->carousel_str,(XCHAR *)this->memHandle,(XCHAR *)SERCRIDRES_XML_FILE,DOM_ROOTVERSIONUPDATE,LOAD_DOC_ROOT,SERCRIDRES_OpenNotify,XNULL);
	
	if (CRIDDOM_IsErr (stat)){
		XDEBUG_ERROR_1(0u, "failed!!!0x%x",stat);
	}
	return (stat);
}
/*---------------------------------
open xml file
---------------------------*/
PRVFUNC XSTATUS SERCRIDRES_CloseFile (_in_out_  CRIDRES *this  ){
	XDEBUG_DEFINE_FUNC(SERCRIDRES_CloseFile)

	XSTATUS stat=XSTATUS_OK;
	stat=CRIDDOM_Close (&(this->context));

	if (CRIDDOM_IsErr (stat)){
		XDEBUG_ERROR_1(0u, "failed!!!0x%x",stat);
	}
	return (stat);
}

/*------------------------------
what to do when full update
-----------------------------*/
int SERCRIDRES_FullupdatePolicy (DOMContext *bdom)
{
    XDEBUG_DEFINE_FUNC(SERCRIDRES_FullupdatePolicy)

    XDEBUG_HIGH_REPORT_0(0u, "FullUpdateHandler called - reopening\n");

    return DOM_FULL_UPDATE_REOPEN;
}

/*
typedef void (*bDOM_callback) (DOMContext *bdom, int message, void *user_info);
notify
*/
/*---------------------------------------------------------------------------*/
/*!<SERCRIDRES_OpenNotify (DOMContext *bdom, int type, void *user_info){
	
  \Description: the callback by bdom when doc needs to be re-opened
  \Parameters:
	\*bdom-the bdom context
	\type-type of callback
	\user_info-user information
  \Returns:
\*---------------------------------------------------------------------------*/
void SERCRIDRES_OpenNotify (DOMContext *bdom, int type, void *user_info){

	XDEBUG_DEFINE_FUNC(SERCRIDRES_OpenNotify)

	CRIDRES *this;
	XMSG msg;
	int bdom_stat=0;

	this=SERCRIDRES_getThis ();

	if (type==CRID_TABLE_LOADED){
		bdom_stat=bDOM_internal_setFullUpdateHandler(this->context.bdom,SERCRIDRES_FullupdatePolicy);
	}
	
	if (bdom_stat !=XSTATUS_OK){
		XDEBUG_ERROR_1(0u, "BDOM ERROR:0x%x\n",bdom_stat);
	}
	
    msg.XCLASS = BGTASK_MSG_CLASS_SERIES;
    msg.XTYPE = type;
    msg.XCRID_CONTEXT_DOC = (XLONG) bdom;
	SERCRIDRES_Notify (&msg);
}

/*-------------------------
crid listner function
--------------------*/
PKGFUNC void SERCRIDRES_FullupdateSimulate (DOMEvent *event){
	//XDEBUG_DEFINE_FUNC_INFO_N("FullUpdateSimulate");

	/*currentlly , 
	the only thing it needs to do is to send to crid res a message with update
	*/
	CRIDRES *this;
	XSTATUS stat=XSTATUS_OK;
	
	this=SERCRIDRES_getThis ();
	stat=SERCRIDRES_getFatalError ();
/*dirty !!! - imitate update by doing close and open*/
	if (stat==XSTATUS_OK){
		SERCRIDRES_CloseFile (this);
		SERCRIDRES_OpenFile (this);
	}
}

/*-----------------------------------------
add crid into DB
in:
crid:id of crid
booking_time-time of booking crid
expiration-time of crid expiration
private_data_ram-private data ram
private data disk-private data on disk
--------------------------------------------*/
XSTATUS SERCRIDRES_Add (CDBHANDLE *cdb_handle,
						 XCRID_ID *crid _in_,
                XCRID_TYPE *crid_type _in_,
				XTIME *booking_time _in_,
				XTIME *expiration_time _in_,
				XUCHAR *private_data_ram _in_,
				XUCHAR *private_data_disk _in_){

	XDEBUG_DEFINE_FUNC(SERCRIDRES_Add)

	XCHAR cridstr [CRID_STR_SIZE];			/*debug crid*/
	XTIME booking_time_;					/*actual activation time*/
	XTIME expiration_time_;					/*actual activation time*/
	XSTATUS stat=XSTATUS_OK;					/*function status*/
	XSTATUS lock_stat=X_ERROR;
	XUSHORT parent_channel_key=0;

	/*store in DB the crid with all the properties*/
	stat=SERCRIDRES_getFatalError ();

	if (stat==XSTATUS_OK){
		stat=CRID_ToString (*crid,cridstr);
	}
	/*lock*/
	if (stat==XSTATUS_OK)
		lock_stat=CRIDDB_WriteLock (cdb_handle);
	if ((lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;

	if (stat==XSTATUS_OK){
		stat=CRIDDB_FindByID (cdb_handle,crid);
	}
	/*if found return an error*/
	if (stat==XSTATUS_OK){
		stat=W_SERCRIDRES_CRID_EXIST;
	}
	else if (stat==W_CRIDDB_NO_ITEM){
		stat=XSTATUS_OK;
	}
	else {
		XDEBUG_LOW_REPORT_1(0u, "Wrong stat:0x%x\n",stat);
	}
	/*allocate new record*/
	if (stat==XSTATUS_OK)
		stat=CRIDDB_ItemNew (cdb_handle);
	/*set crid*/
	if (stat==XSTATUS_OK){
		stat=CRIDDB_SetCridID (cdb_handle,crid);
	}
    /* set crid type */
    if ( stat == XSTATUS_OK ){
        stat = CRIDDB_SetCridType (cdb_handle, crid_type);
	}
	/*set booking time*/
	if (stat==XSTATUS_OK){
		if (booking_time!=XNULL){
			stat=CRIDDB_SetBookingTime (cdb_handle,*booking_time);
		}
		else {
			TDATE_GetCurrent (&booking_time_);
			stat=CRIDDB_SetBookingTime (cdb_handle,booking_time_);
		}
	}

	/*set expiration time*/
	if (stat==XSTATUS_OK){
		if (expiration_time !=XNULL){
			stat=CRIDDB_SetExpireTime (cdb_handle,*expiration_time);
		}
		else {
			expiration_time_.milli=0;
			expiration_time_.time=0;
			stat=CRIDDB_SetExpireTime (cdb_handle,expiration_time_);
		}
	}
	/*set private data ram*/
	if (stat==XSTATUS_OK){
		if (private_data_ram !=XNULL){
			stat=CRIDDB_SetPrivDataRam (cdb_handle,private_data_ram);
		}
		else {
			stat=CRIDDB_SetPrivDataRam (cdb_handle,(XUCHAR *)DEF_PRIVATE_DATA_RAM);
		}
	}
	/*set private data disk*/
	if (stat==XSTATUS_OK){
		if (private_data_disk !=XNULL){
			stat=CRIDDB_SetPrivDataDisk (cdb_handle,private_data_disk);
		}
		else {
			stat=CRIDDB_SetPrivDataDisk (cdb_handle,(XUCHAR *) DEF_PRIVATE_DATA_DISK);
		}
	}
	/*MF@NDS added 9/8/2007 cq138888 & cq138728 initlize parent channel key to a default value-
	to avoid cases were its not initlized later*/
	if (stat==XSTATUS_OK){
		stat = CRIDDB_SetParentChannelKey (cdb_handle, &parent_channel_key);
	}
	/*end MF@NDS added 9/8/2007 cq138888 & cq138728 initlize parent channel key to a default value-*/

		/*unlock*/
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDB_WriteUnlock (cdb_handle);
	if ((lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	
	XDEBUG_HIGH_REPORT_1(0u, "SERCRIDRES_ADD 5:stat:0x%x\n",stat);

	return (stat);
}
/*-----------------------
delete crid from db
-----------------------*/
XSTATUS SERCRIDRES_Delete (CDBHANDLE *cdb_handle _in_,XCRID_ID *crid _in_) {

	XDEBUG_DEFINE_FUNC(SERCRIDRES_Delete)


	XSTATUS stat=XSTATUS_OK;
	XSTATUS lock_stat=X_ERROR;

	stat=SERCRIDRES_getFatalError ();
/*store in DB the crid with all the properties*/
	if (stat==XSTATUS_OK)
		lock_stat=CRIDDB_WriteLock (cdb_handle);
	if ((lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
	/*find handle*/
	if (stat==XSTATUS_OK)
		stat=SERCRIDRES_FindByID (cdb_handle,crid);
	/*if need to delete immidietlly*/
	if (stat==XSTATUS_OK){
		stat=CRIDDB_ItemRemove (cdb_handle);
		XDEBUG_HIGH_REPORT_1(0u, "0x%x\n",stat);
	}
	/*unlock*/
	if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDB_WriteUnlock (cdb_handle);
	if ((lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;

	return (stat);
}
/*-------------------------------------------------
find by crid
----------------------------------------------------*/
PKGFUNC XSTATUS SERCRIDRES_FindByID (CDBHANDLE *cdb_handle _in_,
								  XCRID_ID *crid _in_){

	//XDEBUG_DEFINE_FUNC_INFO_N("SERCRIDRES_FindByID");

	XSTATUS stat=XSTATUS_OK;

	stat=SERCRIDRES_getFatalError ();
	/*lock*/
	/*
	if (stat==XSTATUS_OK)
		lock_stat=CRIDDB_ReadLock (cdb_handle);
	if ((lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
		*/
	/*find*/
	if (stat==XSTATUS_OK)
		stat=CRIDDB_FindByID (cdb_handle,crid);
	/*unlock*/
	/*if (lock_stat==XSTATUS_OK)
		lock_stat=CRIDDB_ReadUnlock (cdb_handle);
	if ((lock_stat !=XSTATUS_OK)&&(stat==XSTATUS_OK))
		stat=lock_stat;
		*/
	return (stat);
}
/*===========================================================================*/
/*								EOF:cridres									 */
/*===========================================================================*/
