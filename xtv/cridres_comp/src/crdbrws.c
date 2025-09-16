/*****************************************************************************
*  Copyright (c) 2005  : NDS - News Digital Systems
*  
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*  
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  
*  Project Name        : XPUSH for Sky
*  Task/Module Name    : 
*  File Name           : crdbrws.c
*  Author              : Nitzachon Azani
*  Originated          : 9/26/2005
*  
*  Description         : The CRID Browser module implementation.
*                      : The CRDBRWS gather all CRID information through bDom document according to the client request.
*                      : The trigger for start working on a document is just call the constructor.
                       : One CRDBRWS object is supporting only 1 document, in order to support multi documents 
                       : a multiple CRDBRWS objects should be used
*  
******************************************************************************
*  
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  Revision: 1.0 $$Author: nazani $$Date: 9/26/2005 10:07:52 PM $
*  
******************************************************************************/

/*****************************************************************************
*                                     VSS                                    *
******************************************************************************
*$Archive: C:\Program Files\Microsoft Visual Studio\Common\MSDev98\Macros $ $Author: nazani $
*$Date: 9/26/2005 10:07:52 PM $ $Modtime: $
*$Revision: 1.0 $ $Workfile: $
*$History:  $ 	File history, VSS format
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include "xdebug_ng.h"
#include "tdate.h"
#include "xporting.h"

/* project include files */
#include "crdgeneral.h"
#include "crdbrws.h"
#ifdef TYPE_TO_STRING_ON
    #include "xtv1_037.h"
    #include "type2str.h"
#endif /*TYPE_TO_STRING_ON*/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CRID)

#ifdef XTVSER_CONFIG_MLC_XTVCRSL_SUPPORTED
	#define CRDBRWS_CAROUSEL "XCRL://PID:85"
#else
	#define CRDBRWS_CAROUSEL "CRSL://App:16,Prod:1"
#endif

#define CRDBRWS_MAX_TAG_SIZE 20
#define CRDBRWS_SERIES_ID_ATTRIBUTE			"SeriesID"
#define CRDBRWS_EVENT_TAG			"Event"
#ifdef TIMEOUT_8_MINUTES_PLUS_LED
/** test back at 8 minutes **/
    #define CRDBRWS_RECOVERY_TIMER_DURATION	(8 * 60 * 1000)
#else
/***** PD change timer to 2 hours ********/
    #define CRDBRWS_RECOVERY_TIMER_DURATION	(130 * 60 * 1000)
#endif
#define CRDBRWS_OPEN_RETRY_TIMEOUT_AFTER_RECOVERY_MILLI 20000 /*= 20 seconds , time for Open retry after bDom recovery*/
#define CRDBRWS_MESSAGE_RECOVERY	273 /*a valid range compatible with bDom messages*/

/*The events that CRDBRWS handle in the state machine*/
typedef enum _CRDBRWS_EVENT
{
	E_CRDBRWS_EVENT_LOAD_DOCUMENT,
	E_CRDBRWS_EVENT_DOCUMENT_LOADED,
	E_CRDBRWS_EVENT_MODULE_LOADED,
	E_CRDBRWS_EVENT_DOCUMENT_CLOSED,
    E_CRDBRWS_EVENT_CLOSE_DOCUMENT,
    E_CRDBRWS_EVENT_CLOSE_DOCUMENT_EXTERNAL
} CRDBRWS_EVENT;


#ifdef XTVSER_CONFIG_PRINT_DOCUMENT_ON
typedef struct _XLOCATION {
	XLOCATOR	locator;
	XTIME		time;
	XDURATION	duration;
} XLOCATION;
#endif /* XTVSER_CONFIG_PRINT_DOCUMENT_ON */


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
#ifdef CRIDRES_CONFIG_DEBUG_ON
static char *state_names[] = {	"E_CRDBRWS_STATE_INITIAL", 
	                            "E_CRDBRWS_STATE_PENDING_DOCUMENT",
	                            "E_CRDBRWS_STATE_PENDING_MODULE",
                                "E_CRDBRWS_STATE_PENDING_CLOSE",
                                "E_CRDBRWS_STATE_PENDING_CLOSE_EXTERNAL"};

static char *event_names[] = {	"E_CRDBRWS_EVENT_LOAD_DOCUMENT",
	                            "E_CRDBRWS_EVENT_DOCUMENT_LOADED",
	                            "E_CRDBRWS_EVENT_MODULE_LOADED",
                                "E_CRDBRWS_EVENT_DOCUMENT_CLOSED",
                                "E_CRDBRWS_EVENT_CLOSE_DOCUMENT",
                                "E_CRDBRWS_EVENT_CLOSE_DOCUMENT_EXTERNAL" };
#endif /*CRIDRES_CONFIG_DEBUG_ON*/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*Handle the callback calls from bdom*/
PRVFUNC void CRDBRWS_BdomNotification (_in_ DOMContext *bdom, 
                                       _in_ int type, 
                                       _in_ void *user_info);

/*The state machine of CRDBRWS*/
PRVFUNC void CRDBRWS_Fsm(_in_out_ CRDBRWS *this,
                         _in_ CRDBRWS_EVENT event);


/*===========================================================================*/
PRVFUNC XSTATUS CRDBRWS_OpenDocument(_in_out_ CRDBRWS *this);

PRVFUNC XSTATUS CRDBRWS_FindFirstModule(_in_out_ CRDBRWS *this);

PRVFUNC XSTATUS CRDBRWS_FindNextModule(_in_out_ CRDBRWS *this);

PRVFUNC XSTATUS CRDBRWS_ProcessModule(_in_out_ CRDBRWS *this);

PRVFUNC XSTATUS CRDBRWS_ProcessCRID(_in_out_ CRDBRWS *this,
                                    _in_ DOMNode *crid_node);

PRVFUNC void CRDBRWS_SetRecoveryTimer(_in_out_ CRDBRWS *this);
PRVFUNC void CRDBRWS_ClearRecoveryTimer(_in_out_ CRDBRWS *this);

PKGFUNC void CRDBRWS_RecoveryFunc (CRDBRWS *this);
/*No need to use these functions because our bDom lock every action it is doing
PRVFUNC XSTATUS CRDBRWS_LockDocument(_in_out_ CRDBRWS *this);

PRVFUNC XSTATUS CRDBRWS_UnlockDocument(_in_out_ CRDBRWS *this);*/

/*Callback from bDom asking policy for full update*/
PRVFUNC int CRDBRWS_FullupdatePolicy (DOMContext *bdom);

extern int bDOM_internal_setFullUpdateHandler(DOMContext *bdom,FullUpdateHandler *handler);

    PRVFUNC XSTATUS CRDBRWS_RecoveryTimerAwake(ALARM_REL *pTimer);


#ifdef XTVSER_CONFIG_PRINT_DOCUMENT_ON
    int rebuild_elem(DOMContext *bdom,DOMNode *el,int lev);
    extern PKGFUNC XSTATUS CRDDATA_ParseLocation (_in_ XSTRING locate_str_org,
									   _out_ XLOCATION *location );
    extern void b64_decode (const char * src, int srclength,  char * target,int *counter);
    extern PKGFUNC void CRDDATA_MemcpyToLong (_out_ unsigned long * target,
                                   _in_ unsigned char * src);
#endif /* XTVSER_CONFIG_PRINT_DOCUMENT_ON */


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*The constructor allocate the memory needed for the document and open the it 
  the next step is waiting for bDom notifications!
  The moment this function is been called the CRDBRWS is start working on the document.*/
PKGFUNC XSTATUS CRDBRWS_Construct(_in_out_ CRDBRWS *this,
                                  _in_ XUCHAR *document_name,
                                  _in_ CRDBRWS_CridQuery query_cb,
                                  _in_ CRDBRWS_CridResolution crid_resolution_cb,
								  _in_ void *prv_data)
{
    int stat=DOM_STATUS_OK;
    XSTATUS status=XSTATUS_OK;

    this->recovery_timer.milli=CRDBRWS_RECOVERY_TIMER_DURATION;
    this->recovery_timer.repeat=XTRUE;
    this->recovery_timer.timer_proc=CRDBRWS_RecoveryTimerAwake;
    this->recovery_timer.userdata=XNULL;

    this->state=E_CRDBRWS_STATE_INITIAL;
    this->crid_query_cb=query_cb;
    this->crid_resolved_cb=crid_resolution_cb;
	this->client_data=prv_data;
    this->is_recovery_timer_set=XFALSE;

    CRDDATA_Construct(&this->crddata); /*initialized crddata module*/

    stat=bDOM_addMemory(this->memory_chunk, CRDBRWS_DOCUMENT_ALLOCATED_MEMORY_SIZE, 0, &this->mem_handle);
    if( stat!=DOM_STATUS_OK )
        return XSTATUS_ERROR;
    memset(this->document_name,0,sizeof(this->document_name));
    strncpy(this->document_name,(char*)document_name,sizeof(this->document_name)-1);/*insure that we have null in the end*/
    status = CRDBRWS_OpenDocument(this);
    if( status != XSTATUS_OK )
    {
        bDOM_removeMemory(this->mem_handle);
        return XSTATUS_ERROR;
    }

    return XSTATUS_OK;
}

/*===========================================================================*/
/*The bDom callback function!
  All the messages fro bDom will be send to the message queue for further analysis
  because we don't want to process them in the bDom context.*/
PRVFUNC void CRDBRWS_BdomNotification (_in_ DOMContext *bdom, 
                                       _in_ int type, 
                                       _in_ void *user_info)
{
    XDEBUG_DEFINE_FUNC(CRDBRWS_BdomNotification)

    XSTATUS status=XSTATUS_OK;
	int stat;
    XMSG msg;
    XDEBUG_HIGH_REPORT_2(0u, "Got bDom event message:%d, bdom_ctx:0x%x",type,bdom);

	if (type==BDOM_DOCUMENT_LOADED){
		stat=bDOM_internal_setFullUpdateHandler(bdom,CRDBRWS_FullupdatePolicy);
        if(stat != DOM_STATUS_OK)
        {
            XDEBUG_ERROR_1(0u, "bDOM_internal_setFullUpdateHandler failed! status:%d\n",stat);
        }
	}
    /*Can be change in the future and be moved the message handling code to the Crid Api module*/
    msg.XTYPE = type;
    msg.info.l[0] = (XLONG) bdom;
    do
    {
        status=CRDMGR_SendMsg(&msg);
        XDEBUG_ASSERT( status ==  XSTATUS_OK);
        if(status != XSTATUS_OK)
            X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
    }while(status != XSTATUS_OK);
}

/*===========================================================================*/
/* This is a dispatch function which handle all the messages to CRDBRWS object 
   which actually are only bDom messages*/ 
PKGFUNC void CRDBRWS_HandleNotify (_in_out_ CRDBRWS *this,
                                   _in_ XMSG *msg)
{/*TODO: In the future need to move the message handling code to the Crid Api module*/
    XDEBUG_DEFINE_FUNC(CRDBRWS_HandleNotify)

    XSTATUS status = XSTATUS_OK;

    switch(msg->XTYPE)
    {
        case BDOM_DOCUMENT_LOADED:
            /*Document was loaded again*/
            this->module_counter=0;
            this->bdom_ctx=(void*)msg->info.l[0];/*Don't know why Mika override the original bDom reference?!  */
            CRDBRWS_ClearRecoveryTimer(this);
            CRDBRWS_SetRecoveryTimer(this);
            CRDBRWS_Fsm(this,E_CRDBRWS_EVENT_DOCUMENT_LOADED);
            break;
        
        case BDOM_DATA_LOADED:
            /*A module was loaded*/
            this->module_counter++;
            this->bdom_ctx=(void*)msg->info.l[0];/*Don't know why Mika override the original bDom reference?!  */
            CRDBRWS_Fsm(this,E_CRDBRWS_EVENT_MODULE_LOADED);
            break;

        case BDOM_DOCUMENT_CLOSED:
            CRDBRWS_Fsm(this,E_CRDBRWS_EVENT_DOCUMENT_CLOSED);
            break;

        case BDOM_DOCUMENT_EXTERNAL_CLOSE:
            XDEBUG_ERROR_0(0u, "BDOM external close document !!!\n");
			CRDBRWS_Fsm(this,E_CRDBRWS_EVENT_CLOSE_DOCUMENT_EXTERNAL);
            break;

        case BDOM_DOCUMENT_EXTERNAL_OPEN:
			XDEBUG_ERROR_0(0u, "OPEN document by external!!!\n");
            CRDBRWS_ClearRecoveryTimer(this);
            status = CRDBRWS_OpenDocument(this);
            XDEBUG_ASSERT( status ==  XSTATUS_OK);
            if( status != XSTATUS_OK )
                CRDBRWS_SetRecoveryTimer(this);/*we will try to recover again next time*/
            break;

        case CRDBRWS_MESSAGE_RECOVERY:
			/**** Call the actual recover function here !!!! ********/
			CRDBRWS_RecoveryFunc (this);
            break;

        case BDOM_DOCUMENT_FAILED:
        case BDOM_DATA_FAILED:
        case BDOM_DOCUMENT_ABORTED:
            /*Don't Care*/
            break;
        default:
			XDEBUG_CAUTION_1(0u, "A new event which is not handled  type:%d ",msg->XTYPE);
    }
}

/***************    RECOVERY FUNCTION  **********************/
PKGFUNC void CRDBRWS_RecoveryFunc (CRDBRWS *this)
{
    XDEBUG_DEFINE_FUNC(CRDBRWS_RecoveryFunc)
    static XBOOL need_internal_open=XFALSE;

    /*If the state is "idle" we probably failed during the last Open*/
    if(this->state == E_CRDBRWS_STATE_INITIAL)
    {
    /*If we already ask for bDom recovery lets try to open a context 
    because we are not going to get an open/close message for the bDom recovery mechanism*/
        if(need_internal_open == XTRUE)
        {
            CRDBRWS_ClearRecoveryTimer(this);
            this->recovery_timer.milli=CRDBRWS_RECOVERY_TIMER_DURATION;/*a short one - we don't want to wait too much*/
            CRDBRWS_SetRecoveryTimer(this);
            CRDBRWS_OpenDocument(this);/*try to recover*/
            XDEBUG_ERROR_0(0u, "!!! TRY TO OPEN (AFTER BDOM RECOVERY)!!!\n"); 
            need_internal_open = XFALSE;
        }
        else /*lets ask for recovery anyway in order to verify that the next time will not fail*/
        {
            CRDBRWS_ClearRecoveryTimer(this);
            this->recovery_timer.milli=CRDBRWS_OPEN_RETRY_TIMEOUT_AFTER_RECOVERY_MILLI;/*lets fix the timeout- back to normal*/
            CRDBRWS_SetRecoveryTimer(this);
            need_internal_open = XTRUE;
            XDEBUG_ERROR_0(0u, "!!! NO CRIDRES CONTEXT, ASK FOR RECOVER (bdom)!!!\n");  
	        bDOM_resetDocumentRequest(this->bdom_ctx);
	        XDEBUG_ERROR_0(0u, "Called reset all!!\n");
        }
    }
    else
    {
	    XDEBUG_ERROR_0(0u, "!!! RESETTING CRIDRES DOCUMENT (bdom)!!!\n");  
	    bDOM_resetDocumentRequest(this->bdom_ctx);
	    XDEBUG_ERROR_0(0u, "Called reset all!!\n");
    }
}

/*===========================================================================*/
PRVFUNC XSTATUS CRDBRWS_OpenDocument(_in_out_ CRDBRWS *this)
{
    XDEBUG_DEFINE_FUNC(CRDBRWS_OpenDocument)

    this->bdom_ctx = bDOM_open(CRDBRWS_CAROUSEL, this->mem_handle, this->document_name, DOM_ROOTVERSIONUPDATE,LOAD_DOC_ROOT, CRDBRWS_BdomNotification,XNULL);
    if( this->bdom_ctx==XNULL )
    {
        CRDBRWS_SetRecoveryTimer(this);
        return XSTATUS_ERROR;
    }

    this->num_of_modules=0;
    this->module_counter=0;
    CRDBRWS_Fsm(this,E_CRDBRWS_EVENT_LOAD_DOCUMENT);/*notify the state machine*/

    return XSTATUS_OK;
}

/*===========================================================================*/
/* The brain of the CRDBRWS object (the state machine).
   The fsm function handle the document loading of the bDom document
   First we wait for BDOM_DOCUMENT_LOADED message from bDom that means that a new document is loaded!
   In order to navigate the document we still need to waite fro the data modules to be loaded.
   The data modules are loaded in a cyclic mode.
   The moment a data module is loaded we need to process it quickly and release it fast (be calling to bDOM_minimize) 
   before the next module is been broadcast in order not to miss it.
   BDom will not load a module if it will not "requested" which means calling to the "Series Container" 
   and ask for its tag name, in this case "CRDBRWS_ProcessModule" will return "CRDBRWS_MODULE_NOT_AVAILABLE" 
   and will triggerd next module loading.*/
PRVFUNC void CRDBRWS_Fsm(_in_out_ CRDBRWS *this,
                            _in_ CRDBRWS_EVENT event)
{
    XDEBUG_DEFINE_FUNC(CRDBRWS_Fsm)

    XSTATUS status=XSTATUS_OK;
    int bdom_stat=DOM_STATUS_OK;

    XDEBUG_HIGH_REPORT_2(0u, "ENTER  state:%s got event:%s ",state_names[this->state],event_names[event]);

    switch(this->state)
    {
        case E_CRDBRWS_STATE_INITIAL:
            switch(event)
            {
                case E_CRDBRWS_EVENT_LOAD_DOCUMENT:
                    CRDBRWS_SetRecoveryTimer(this);
                    this->state=E_CRDBRWS_STATE_PENDING_DOCUMENT;
                    break;

                case E_CRDBRWS_EVENT_CLOSE_DOCUMENT_EXTERNAL:
                    /*Nothing to do here*/
                    break;

                case E_CRDBRWS_EVENT_CLOSE_DOCUMENT:
                case E_CRDBRWS_EVENT_DOCUMENT_LOADED:
                case E_CRDBRWS_EVENT_MODULE_LOADED:
                case E_CRDBRWS_EVENT_DOCUMENT_CLOSED:
                    XDEBUG_ASSERT_ZERO("WRONG EVENTS IN THIS STATE!!!");
                    break;
                    
                default:
                    XDEBUG_ASSERT_ZERO("THE EVENT IS NOT EXIST!!!");
            }
            break;

        case E_CRDBRWS_STATE_PENDING_DOCUMENT:
            switch(event)
            {
                case E_CRDBRWS_EVENT_DOCUMENT_LOADED:
					XDEBUG_LOW_REPORT_1(0u, "The document was loaded!!! bdom:0x%X",this->bdom_ctx);
                    status = CRDBRWS_FindFirstModule(this);
                    if (status == XSTATUS_OK)
                    {
                        status = CRDBRWS_ProcessModule(this);
                        if(status == CRDBRWS_MODULE_NOT_AVAILABLE)
                        {
						    bDOM_minimize(this->bdom_ctx);
                        }
                            this->state=E_CRDBRWS_STATE_PENDING_MODULE;
                        }
                    else
                    {
                        XDEBUG_ERROR_1(0u, "Failed to find the first module! : bdom_ctx:0x%x",this->bdom_ctx);
                    }
                    break;

                case E_CRDBRWS_EVENT_CLOSE_DOCUMENT:
                    bdom_stat = bDOM_close(this->bdom_ctx);
                    if(bdom_stat != DOM_STATUS_OK)
                    {
                        bDOM_freeContext(this->bdom_ctx);
                        CRDBRWS_ClearRecoveryTimer(this);
                        this->state=E_CRDBRWS_STATE_INITIAL;
                    }
                    else 
                        this->state=E_CRDBRWS_STATE_PENDING_CLOSE;
                    break;

                case E_CRDBRWS_EVENT_CLOSE_DOCUMENT_EXTERNAL:
                    bdom_stat = bDOM_close(this->bdom_ctx);
                    if(bdom_stat != DOM_STATUS_OK)
                    {
                        bDOM_freeContext(this->bdom_ctx);
                        CRDBRWS_ClearRecoveryTimer(this);
                    	CRDBRWS_SetRecoveryTimer(this);
                        this->state=E_CRDBRWS_STATE_INITIAL;
                    }
                    else 
                    {
	                    this->state=E_CRDBRWS_STATE_PENDING_CLOSE_EXTERNAL;
					}
                    break;

                case E_CRDBRWS_EVENT_DOCUMENT_CLOSED:
                    /*The document was closed probably because of an error*/
                    bDOM_freeContext(this->bdom_ctx);
					this->bdom_ctx = 0;
                    CRDBRWS_ClearRecoveryTimer(this);
                    CRDBRWS_SetRecoveryTimer(this);
                    this->state=E_CRDBRWS_STATE_INITIAL;
                    break;

                case E_CRDBRWS_EVENT_LOAD_DOCUMENT:
                case E_CRDBRWS_EVENT_MODULE_LOADED:
                    XDEBUG_ASSERT_ZERO("WRONG EVENTS IN THIS STATE!!!");
                    break;
                    
                default:
                    XDEBUG_ASSERT_ZERO("THE EVENT IS NOT EXIST!!!");
            }
            break;

        case E_CRDBRWS_STATE_PENDING_MODULE:
            switch(event)
            {
                case E_CRDBRWS_EVENT_DOCUMENT_LOADED:
                    /*We get a document update*/
                    this->state=E_CRDBRWS_STATE_PENDING_DOCUMENT;
                    CRDBRWS_Fsm(this,E_CRDBRWS_EVENT_DOCUMENT_LOADED);
                    break;

                case E_CRDBRWS_EVENT_MODULE_LOADED:
                    status=CRDBRWS_ProcessModule(this);
					if(status != CRDBRWS_MODULE_NOT_AVAILABLE)
					{/*Ask for the next module*/
                        if(status != XSTATUS_OK)
                            XDEBUG_WARNING_2(0u, "An error occure in this module:%d - moving to the next one!!! bdom:0x%X",this->module_counter,this->bdom_ctx);
						bdom_stat=CRDBRWS_FindNextModule(this);
						if(bdom_stat != XSTATUS_OK) /*If there no more modules so we just need to wait to the next update*/
							this->state=E_CRDBRWS_STATE_PENDING_DOCUMENT;
						else /*Else we are moving to the next module*/
							CRDBRWS_Fsm(this,E_CRDBRWS_EVENT_MODULE_LOADED);
					}
					else
					{/*we are waiting for the next module*/
						bDOM_minimize(this->bdom_ctx);
					}
                    break;

                 case E_CRDBRWS_EVENT_CLOSE_DOCUMENT:
                    bdom_stat = bDOM_close(this->bdom_ctx);
                    if(bdom_stat != DOM_STATUS_OK)
                    {
                        bDOM_freeContext(this->bdom_ctx);
                        CRDBRWS_ClearRecoveryTimer(this);
	                    CRDBRWS_SetRecoveryTimer(this);
                        this->state=E_CRDBRWS_STATE_INITIAL;
                    }
                    else 
                        this->state=E_CRDBRWS_STATE_PENDING_CLOSE;
                    break;

                case E_CRDBRWS_EVENT_CLOSE_DOCUMENT_EXTERNAL:
                    bdom_stat = bDOM_close(this->bdom_ctx);
                    if(bdom_stat != DOM_STATUS_OK)
                    {
                        bDOM_freeContext(this->bdom_ctx);
                        CRDBRWS_ClearRecoveryTimer(this);
                    CRDBRWS_SetRecoveryTimer(this);
                        this->state=E_CRDBRWS_STATE_INITIAL;
                    }
                    else 
                    	this->state=E_CRDBRWS_STATE_PENDING_CLOSE_EXTERNAL;
                    break;

                case E_CRDBRWS_EVENT_DOCUMENT_CLOSED:
                    /*The document was closed probably because of an error*/
                    bDOM_freeContext(this->bdom_ctx);
                    CRDBRWS_ClearRecoveryTimer(this);
                    CRDBRWS_SetRecoveryTimer(this);
                    this->state=E_CRDBRWS_STATE_INITIAL;
                    break;

                case E_CRDBRWS_EVENT_LOAD_DOCUMENT:
                    XDEBUG_ASSERT_ZERO("WRONG EVENTS IN THIS STATE!!!");
                    break;
                    
                default:
                    XDEBUG_ASSERT_ZERO("THE EVENT IS NOT EXIST!!!");
            }
            break;

        case E_CRDBRWS_STATE_PENDING_CLOSE:
            switch(event)
            {
                case E_CRDBRWS_EVENT_DOCUMENT_LOADED:
                case E_CRDBRWS_EVENT_MODULE_LOADED:
                    /*Nothing to be done here!*/
                    break;

                case E_CRDBRWS_EVENT_CLOSE_DOCUMENT_EXTERNAL:
                    /*Do nothing we hope that the message will come finally!*/
                    /*TODO: Add trace*/
                    break;

                case E_CRDBRWS_EVENT_DOCUMENT_CLOSED:
                    bDOM_freeContext(this->bdom_ctx);
                    CRDBRWS_ClearRecoveryTimer(this);
                    CRDBRWS_SetRecoveryTimer(this);
                    this->state=E_CRDBRWS_STATE_INITIAL;
                    break;

                case E_CRDBRWS_EVENT_LOAD_DOCUMENT:
                case E_CRDBRWS_EVENT_CLOSE_DOCUMENT:
                    XDEBUG_ASSERT_ZERO("WRONG EVENTS IN THIS STATE!!!");
                    break;
                    
                default:
                    XDEBUG_ASSERT_ZERO("THE EVENT IS NOT EXIST!!!");
            }
            break;

        case E_CRDBRWS_STATE_PENDING_CLOSE_EXTERNAL:
            switch(event)
            {
                case E_CRDBRWS_EVENT_DOCUMENT_LOADED:
                case E_CRDBRWS_EVENT_MODULE_LOADED:
                    /*Nothing to be done!*/
                    break;

                case E_CRDBRWS_EVENT_CLOSE_DOCUMENT:
                    /*nothing to be done here!*/
                    break;

                case E_CRDBRWS_EVENT_CLOSE_DOCUMENT_EXTERNAL:
                    XDEBUG_ASSERT_ZERO("EXTERNAL DOCUMENT CLOSE SHOULD NOT BE CALLED AGAIN!!!");
                    break;

                case E_CRDBRWS_EVENT_DOCUMENT_CLOSED:
					XDEBUG_LOW_REPORT_0(0u, "The document was closed!!!");
                    bDOM_freeContext(this->bdom_ctx);
                    CRDBRWS_ClearRecoveryTimer(this);
                    CRDBRWS_SetRecoveryTimer(this);
                    this->state=E_CRDBRWS_STATE_INITIAL;
                    break;

                case E_CRDBRWS_EVENT_LOAD_DOCUMENT:
                    XDEBUG_ASSERT_ZERO("WRONG EVENTS IN THIS STATE!!!");
                    break;
                    
                default:
                    XDEBUG_ASSERT_ZERO("THE EVENT IS NOT EXIST!!!");
            }
            break;

        default:
            XDEBUG_ASSERT_ZERO("THE STATE IS NOT EXIST!!!");
    }
    XDEBUG_LOW_REPORT_2(0u, "EXIT  state:%s got event:%s ",state_names[this->state],event_names[event]);
}

/*===========================================================================*/
/*Find the first module in the bDom document*/
PRVFUNC XSTATUS CRDBRWS_FindFirstModule(_in_out_ CRDBRWS *this)
{
    XDEBUG_DEFINE_FUNC(CRDBRWS_FindFirstModule)

    int bdom_stat;
    DOMNode root;
    DOMNodeList module_list;

    /*Load the root module*/
    bdom_stat=DOM_documentElement (this->bdom_ctx,&root);
    if( bdom_stat == DOM_STATUS_OK )
    {
        bdom_stat=DOM_nodeChildren (this->bdom_ctx,&root,&module_list);
        if( bdom_stat == DOM_STATUS_OK )
        {
            this->num_of_modules=DOM_nodeListLength (this->bdom_ctx,&module_list);
            if(this->num_of_modules < 0 )
                return XSTATUS_ERROR;
            /*Retrieve the first child = Series Module*/
            bdom_stat=DOM_nodeFirstChild(this->bdom_ctx,&root,&this->current_module_node);
            if( bdom_stat == DOM_STATUS_OK )
            {
                XDEBUG_LOW_REPORT_2(0u, "Find the first module reference module:0x%x, bdom_ctx:0x%x",&this->current_module_node,this->bdom_ctx);
                return XSTATUS_OK;
            }
        }
    }

    return XSTATUS_ERROR;
}

/*===========================================================================*/
/*Find the next module in the bDom document*/
PRVFUNC XSTATUS CRDBRWS_FindNextModule(_in_out_ CRDBRWS *this)
{
    XDEBUG_DEFINE_FUNC(CRDBRWS_FindNextModule)

    int bdom_stat;
    DOMNode next_module_node;

    /*Get the next module*/
    bdom_stat=DOM_nodeNextSibling(this->bdom_ctx,&this->current_module_node,&next_module_node);
    if( bdom_stat != DOM_STATUS_OK )
	{
		XDEBUG_LOW_REPORT_1(0u, "Finish loading the last module!!! ;-) bdom_ctx:0x%x",this->bdom_ctx);
		return XSTATUS_ERROR;
	}
	XDEBUG_HIGH_REPORT_2(0u, "Move to the next module:0x%x, bdom_ctx:0x%x",&next_module_node,this->bdom_ctx);
    memcpy(&this->current_module_node,&next_module_node,sizeof(DOMNode));
    
    return XSTATUS_OK;
}

/*===========================================================================*/
/*Process the current module
  If the module is not availble return CRDBRWS_MODULE_NOT_AVAILABLE*/
PRVFUNC XSTATUS CRDBRWS_ProcessModule(_in_out_ CRDBRWS *this)
{
    XDEBUG_DEFINE_FUNC(CRDBRWS_ProcessModule)

    int bdom_stat;
    DOMNode container_node,crid_node,next_crid_node;
    char tag_name[CRDBRWS_MAX_TAG_SIZE];
	char *tag_name_ref; /*tag name string reference*/

#ifdef XTVSER_CONFIG_PRINT_DOCUMENT_ON
    XDEBUG_HIGH_REPORT_0(XDEBUG_LABU_MSG_FLAG ,"Start printing the current module as part of the Pvod document:");
    XDEBUG_HIGH_REPORT_1(XDEBUG_RAW_MSG_FLAG|XDEBUG_LABU_MSG_FLAG ,"Module number: %d",this->module_counter);
    rebuild_elem(this->bdom_ctx,&this->current_module_node,0);
    XDEBUG_HIGH_REPORT_0(XDEBUG_LABU_MSG_FLAG ,"End of module printing!");
#endif /*XTVSER_CONFIG_PRINT_DOCUMENT_ON*/

    /*Try to get the Container*/
    bdom_stat=DOM_nodeFirstChild(this->bdom_ctx,&this->current_module_node,&container_node);
    if( bdom_stat != DOM_STATUS_OK )
    {
        XDEBUG_ERROR_3(0u, "[DOM_nodeFirstChild]bDom error:%d for module:0x%x, bdom_ctx:0x%x",bdom_stat,&this->current_module_node,this->bdom_ctx);
        return CRDBRWS_BDOM_ERROR;
    }
    /*Get the Container tag name */
    bdom_stat=DOM_elementTagName(this->bdom_ctx,&container_node,(char **)&tag_name_ref);
    if( bdom_stat == DOM_DATA_NOT_AVAILABLE )
    {
        XDEBUG_HIGH_REPORT_2(0u, "[DOM_elementTagName]Waiting for module! status:%d  : bdom_ctx:0x%x",bdom_stat,this->bdom_ctx);
        return CRDBRWS_MODULE_NOT_AVAILABLE;
    }
    else if ( bdom_stat < DOM_STATUS_OK )
    {
        XDEBUG_ERROR_3(0u, "[DOM_elementTagName]bDom error:%d for module:0x%x, bdom_ctx:0x%x",bdom_stat,&this->current_module_node,this->bdom_ctx);
        return CRDBRWS_BDOM_ERROR;
    }
	/*Copy the tag name string*/
    memset(tag_name,0,sizeof(tag_name));
	strncpy(tag_name,tag_name_ref,sizeof(tag_name)-1);/*insure that we have null in the end*/
	XDEBUG_HIGH_REPORT_2(0u, "Module is available status:%d  : bdom_ctx:0x%x",bdom_stat,this->bdom_ctx);

    /*Get the first CRID*/
    bdom_stat=DOM_nodeFirstChild(this->bdom_ctx,&container_node,&crid_node);
    if( bdom_stat < DOM_STATUS_OK )
    {
        XDEBUG_WARNING_1(0u, "bDom error occure when getting container! : bdom_ctx:0x%x",this->bdom_ctx);
        return CRDBRWS_BDOM_ERROR;
    }

    /*Loop over all the crids*/
    while(bdom_stat == DOM_STATUS_OK)
    {
        XDEBUG_LOW_REPORT_2(0u, "Process crid:0x%x, bdom_ctx:0x%x",&crid_node,this->bdom_ctx);
        /*Process the CRID*/
        CRDBRWS_ProcessCRID(this,&crid_node);/*Don't need to check the return value*/

        bdom_stat=DOM_nodeNextSibling(this->bdom_ctx,&crid_node,&next_crid_node);
        /*if we failed the loop will break so don't care if we memcpy*/
		memcpy(&crid_node,&next_crid_node,sizeof(DOMNode));
    }

    return XSTATUS_OK;
}


/*===========================================================================*/
/*Process the CRID information and call to CRDDATA object in order to 
  pars and retrieve the data according to the current project*/
PRVFUNC XSTATUS CRDBRWS_ProcessCRID(_in_out_ CRDBRWS *this,
                                    _in_ DOMNode *crid_node)
{
    XDEBUG_DEFINE_FUNC(CRDBRWS_ProcessCRID)

    int bdom_stat = DOM_STATUS_OK;
    int index;
    XBOOL is_att=XTRUE;
    int stat=0;
    XPUSH_CRID crid;
	XUCHAR *crid_ref; /*crid string reference*/
    XUCHAR tag_name[CRDBRWS_MAX_TAG_SIZE];
	XUCHAR *tag_name_ref; /*tag name string reference*/
    XUCHAR *attribute_str_ref; /*tag name string reference*/
    XUCHAR *event_att;
    DOMNodeList event_list;
    int number_of_events=0;
    DOMNode event_node;
    XRESOLVE_INFO info;
    XDATA event_att_data;

#ifdef CRIDRES_CONFIG_DEBUG_ON
    XUCHAR  locator_string [XPUSH_MAX_LOCATOR_STRING_LEN];/*for debug only*/
    XUCHAR time_str[26];/*for debug only*/
#endif /*CRIDRES_CONFIG_DEBUG_ON*/

    /*Get the CRID id*//*TODO: need to change from here to be a specific code for XPUSH and not series*/
    bdom_stat=DOM_elementAttribute(this->bdom_ctx,crid_node,CRDBRWS_SERIES_ID_ATTRIBUTE,(char **)&crid_ref);
    if( bdom_stat < DOM_STATUS_OK )
    {
        XDEBUG_ERROR_1(0u, "bDom error occure when retrieving the CRID! : bdom_ctx:0x%x",this->bdom_ctx);
        return CRDBRWS_BDOM_ERROR;
    }
	/*Copy the CRID string*/
    memset((char*)crid.buf,0,sizeof(crid.buf));
    strncpy((char*)crid.buf,(char*)crid_ref,sizeof(crid.buf)-1);/*insure that we have null in the end*/
    XDEBUG_HIGH_REPORT_2(0u, "The CRID:0x%s : bdom_ctx:0x%x",(char*)crid.buf,this->bdom_ctx);

    /*Reset the resolve structure*/
    memset((void *)&info,0,sizeof(XRESOLVE_INFO));

    /*Check if the CRID is relevant for resolution through the callback function*/
#ifndef CRIDRES_CONFIG_RESOLVED_ALL
    stat=this->crid_query_cb(this->client_data,&crid,&info.crid.handle);
#else
    stat=XTRUE;
#endif /* CRIDRES_CONFIG_RESOLVED_ALL */

    /*Resolve the CRID*/
    if(stat==XTRUE)
    {
        MIL_LOG_1(XSTATUS_OK,CRID_RESOLVER_PROCESS_CRID__NAME_s,(char*)crid.buf);
        /*Get the CRID tag name */
        bdom_stat=DOM_elementTagName(this->bdom_ctx,crid_node,(char **)&tag_name_ref);
        if( bdom_stat != DOM_STATUS_OK )
        {
            XDEBUG_CAUTION_1(0u, "bDom error occure when retrieving CRID tag name! : bdom_ctx:0x%x",this->bdom_ctx);
            /*return CRDBRWS_BDOM_ERROR;*/
        }
		/*Copy the tag name string*/
        memset((char*)tag_name,0,sizeof(tag_name));
		strncpy((char*)tag_name,(char*)tag_name_ref,sizeof(tag_name)-1);/*insure that we have null in the end*/
        XDEBUG_HIGH_REPORT_2(0u, "CRID tag name:%s : bdom_ctx:0x%x",tag_name,this->bdom_ctx);

        /*Start to handle the events*/
        bdom_stat=DOM_nodeChildren (this->bdom_ctx,crid_node,&event_list);
        if( bdom_stat == DOM_STATUS_OK )
        {
            number_of_events=DOM_nodeListLength (this->bdom_ctx,&event_list);
            if(number_of_events < 0 )
                return XSTATUS_ERROR;

           /*Loop on all the events with the index*/
            for(index=0;index<number_of_events;index++)
            {
                bdom_stat=DOM_nodeListItem(this->bdom_ctx,&event_list,index,&event_node);
                if( bdom_stat != DOM_STATUS_OK )
                {
                    XDEBUG_ERROR_1(0u, "bDom error occure when retrieving the Event node! : bdom_ctx:0x%x",this->bdom_ctx);
                    return CRDBRWS_BDOM_ERROR;
                }
                bdom_stat=DOM_elementTagName(this->bdom_ctx,&event_node,(char **)&tag_name_ref);
                if( bdom_stat < DOM_STATUS_OK )
                {
                    XDEBUG_ERROR_1(0u, "bDom error occure when retrieving the Event tag name! : bdom_ctx:0x%x",this->bdom_ctx);
                    continue;
                }
				/*Copy the tag name string*/
                memset((char*)tag_name,0,sizeof(tag_name));
				strncpy((char*)tag_name,(char*)tag_name_ref,sizeof(tag_name)-1);/*insure that we have null in the end*/
                XDEBUG_HIGH_REPORT_2(0u, "Event name:%s bdom_ctx:0x%x the current version:%d\n",tag_name ,this->bdom_ctx);
                /*check if it is an event*/
                if(strcmp (CRDBRWS_EVENT_TAG,(char*)tag_name)==0)
                {
                    /*Clear the relevant fields of the event in the XRESOLVE_INFO structure CQ92916 5/2/2006 12:53:48 PM*/
                    CRDDATA_ClearData(&this->crddata,&info);

                    /*staring the loop*/
                    is_att = CRDDATA_GetFirstAtt(&this->crddata,&event_att);
                    while (is_att == XTRUE )
                    {
                        bdom_stat=DOM_elementAttribute(this->bdom_ctx,&event_node,(char*)event_att,(char **)&attribute_str_ref);
                        if( bdom_stat >= DOM_STATUS_OK )
                        {
                            event_att_data.data=(XUCHAR*)attribute_str_ref;
                            event_att_data.length=strlen((char*)attribute_str_ref);

                            CRDDATA_GetInfo (&this->crddata,&event_att_data,&info);
                            /*we don't care if the function succeed or not because we always move forward*/
                        }
#ifdef CRIDRES_CONFIG_DEBUG_ON
                        else
                            XDEBUG_LOW_REPORT_2(0u, "The attribute name:%s is missing!  bdom_ctx:0x%x",event_att,this->bdom_ctx);
#endif /*CRIDRES_CONFIG_DEBUG_ON*/

                        is_att = CRDDATA_GetNextAtt(&this->crddata,&event_att);
                    }

                    /*Send the structure back to CRIDAPI module!*/
#ifdef CRIDRES_CONFIG_DEBUG_ON
    #ifdef TYPE_TO_STRING_ON
                    if( info.result.loc_info_size >0 )
                    {
                        TYPE2STR_Xlocator(&(info.result.loc_info[0].locator),locator_string);
                        TYPE2STR_Xtime (info.result.loc_info[0].start_time,time_str);
                        XDEBUG_LOW_REPORT_4(0u, "Report XPUSH: locator:%s, start_time:%s, duration:%d, prog_id:%d",locator_string,time_str,info.result.loc_info[0].duration,info.result.ucrid_info.ucrid);
                    }
    #endif /* TYPE_TO_STRING_ON */
#endif /*CRIDRES_CONFIG_DEBUG_ON*/
                    if( CRDDATA_IsValid(&this->crddata,&info) )
                        this->crid_resolved_cb(this->client_data,&info);
                    else
                        XDEBUG_WARNING_2(0u, "The Program id (UCRID):%d in CRID:0x%s was filtered out",info.result.ucrid_info.ucrid,(char*)crid.buf);
                }
            }
        }  
    }

    return XSTATUS_OK;
}




PRVFUNC void CRDBRWS_SetRecoveryTimer(_in_out_ CRDBRWS *this)
{
    if(this->is_recovery_timer_set == XTRUE)
    {
        ALARM_ClearREL(&this->recovery_timer);
        this->is_recovery_timer_set=XFALSE;
    }
    ALARM_SetREL(&this->recovery_timer);
    this->is_recovery_timer_set=XTRUE;
}

PRVFUNC void CRDBRWS_ClearRecoveryTimer(_in_out_ CRDBRWS *this)
{  
    if(this->is_recovery_timer_set == XTRUE)
    {
        ALARM_ClearREL(&this->recovery_timer);
        this->is_recovery_timer_set=XFALSE;
    }
}








/*No need to use these functions because our bDom lock every action it is doing*/
#if 0
/*===========================================================================*/
PRVFUNC XSTATUS CRDBRWS_LockDocument(_in_out_ CRDBRWS *this)
{
	if(this->is_document_locked == XFALSE)
	{
		bDOM_lockDocument(this->bdom_ctx);
		this->is_document_locked=XTRUE;
	}

	return XSTATUS_OK;
}


/*===========================================================================*/
PRVFUNC XSTATUS CRDBRWS_UnlockDocument(_in_out_ CRDBRWS *this)
{
	if(this->is_document_locked == XTRUE)
	{
		bDOM_unlockDocument(this->bdom_ctx);
		this->is_document_locked=XFALSE;
	}

	return XSTATUS_OK;
}
#endif /*0*/

/*===========================================================================*/
PRVFUNC int CRDBRWS_FullupdatePolicy (DOMContext *bdom)
{
    XDEBUG_DEFINE_FUNC(SERCRIDRES_FullupdatePolicy)

    XDEBUG_HIGH_REPORT_0(0u, "Returned DOM_FULL_UPDATE_REOPEN!!!");

    return DOM_FULL_UPDATE_REOPEN;
}



/*===========================================================================*/
PRVFUNC XSTATUS CRDBRWS_RecoveryTimerAwake(ALARM_REL *pTimer)
{
    XDEBUG_DEFINE_FUNC(CRDBRWS_RecoveryTimerAwake)

    XMSG msg;

    XDEBUG_ERROR_0(0u, "<<<<<<<<<<<<<PVOD DOCUMENT NOT ARRIVED!!!>>>>>>>>>>>>>>>>");

    msg.XTYPE = CRDBRWS_MESSAGE_RECOVERY;
    
    CRDMGR_SendMsg(&msg);/*don't care if it succeed because otherwise it will be called later again!*/

    return XSTATUS_OK;
}


#ifdef XTVSER_CONFIG_PRINT_DOCUMENT_ON

/* ============================  Test document ================================ */

int rebuild_elem(DOMContext *bdom,DOMNode *el,int lev)
{
	int i,j;
	bDOMid n,cnt;
	char *elemname,*s,*t;
	DOMNode child,sib;
	DOMNode attr;
	DOMNodeList nl;
	DOMNamedNodeMap nnm;
    XLOCATION locator_info;
    XDATA locator_data,pvod_data;
    char  locator_string [XPUSH_MAX_LOCATOR_STRING_LEN];
    char pvod_str [18];
    int pvod_str_len;
    XULONG prog_id;
    char time_str[26];

    memset(&locator_data,0,sizeof(XDATA));
    memset(&pvod_data,0,sizeof(XDATA));

	if(lev > 25)
		return(0);
	if(DOM_nodeType(bdom,el) == TEXT_DOM) {
		if(DOM_cDATAText(bdom,el,&t))
			XDEBUG_HIGH_REPORT_1(XDEBUG_RAW_MSG_FLAG|XDEBUG_LABU_MSG_FLAG ,"%s",t);
		return(0);
	}
	DOM_elementTagName(bdom,el,&elemname);
	XDEBUG_HIGH_REPORT_0(XDEBUG_RAW_MSG_FLAG|XDEBUG_LABU_MSG_FLAG ,"\n");
	for(i = 0; i < lev; i++)
		XDEBUG_HIGH_REPORT_0(XDEBUG_RAW_MSG_FLAG|XDEBUG_LABU_MSG_FLAG ,"\t");
	XDEBUG_HIGH_REPORT_1(XDEBUG_RAW_MSG_FLAG,"<%s",elemname);
	if(DOM_nodeAttributes(bdom,el,&nnm) >= 0) {
		cnt = DOM_namedNodeMapLength(bdom,&nnm);
		for(j = 0; j < cnt; j++) {
			if(DOM_namedNodeMapItem(bdom,&nnm,j,&attr) < 0)
				continue;
			if(DOM_attributeName(bdom,&attr,&s) > 0) {
				DOM_attributeValue(bdom,&attr,&t);
                if(strcmp ("Locators",(char*)s)==0)
                {
                    locator_data.data=(XUCHAR*)t;
                    locator_data.length=strlen((char*)t);
                }
                else if(strcmp ("pushVOD",(char*)s)==0)
                {
                    pvod_data.data=(XUCHAR*)t;
                    pvod_data.length=strlen((char*)t);
                }
				XDEBUG_HIGH_REPORT_2(XDEBUG_RAW_MSG_FLAG|XDEBUG_LABU_MSG_FLAG ," %s=\"%s\"",s,*t ? t : "");
			}
		}
	}
	XDEBUG_HIGH_REPORT_0(XDEBUG_RAW_MSG_FLAG|XDEBUG_LABU_MSG_FLAG ,">");

#ifdef TYPE_TO_STRING_ON
    if( (locator_data.length != 0)||(pvod_data.length != 0) )
    {
        strcpy(locator_string,"No Locators");
        strcpy(time_str,"------");
        if(locator_data.length != 0)
        {
        /*Locator*/
            CRDDATA_ParseLocation(locator_data.data,&locator_info);
            TYPE2STR_Xlocator(&(locator_info.locator),(XUCHAR*)locator_string);
            TYPE2STR_Xtime (locator_info.time,(XUCHAR*)time_str);
            memset(&locator_data,0,sizeof(XDATA));
        }

        if(pvod_data.length != 0)
        {
         /*Pvod*/
            b64_decode ((char *)pvod_data.data, pvod_data.length,(char *) pvod_str,&pvod_str_len);
            pvod_str [pvod_str_len]='\0';
            CRDDATA_MemcpyToLong(&prog_id,(XUCHAR*)pvod_str);
            memset(&pvod_data,0,sizeof(XDATA));
        }
        /*Print the CRID parsing*/
        XDEBUG_HIGH_REPORT_4(XDEBUG_RAW_MSG_FLAG|XDEBUG_LABU_MSG_FLAG ,"\nExtended info: Locator:%s time:%s duration:%d program_id:%d",locator_string,time_str,locator_info.duration,prog_id);
    }
#endif /* TYPE_TO_STRING_ON */

	if(DOM_nodeChildren(bdom,el,&nl) >= 0) {
		cnt = DOM_nodeListLength(bdom,&nl);
		for(i = 0; i < cnt; i++) {
			if(i == 0) {
				if(DOM_nodeFirstChild(bdom,el,&child) < 0)
					break;
			}
			else {
				if(DOM_nodeNextSibling(bdom,&child,&sib) < 0)
					break;
				bDOM_copyNode(&child,&sib);
			}
			n = rebuild_elem(bdom,&child,lev+1);
		}
	}
	if(n > 0) {
		for(i = 0; i < lev; i++)
			XDEBUG_HIGH_REPORT_0(XDEBUG_RAW_MSG_FLAG|XDEBUG_LABU_MSG_FLAG ,"\t");
	}
	XDEBUG_HIGH_REPORT_1(XDEBUG_RAW_MSG_FLAG|XDEBUG_LABU_MSG_FLAG ,"</%s>\n",elemname);
	return(1);
}

/*int rebuild_tree(DOMContext *bdom)
{
	DOMNode rbel;

	if(DOM_documentElement(bdom,&rbel) >= 0) {
		rebuild_elem(bdom,&rbel,0);
		return(1);
	}
	else
		PDEBUG(PDBG_level7,"No Element Yet\n");
	
	return(0);
}*/

#endif /* XTVSER_CONFIG_PRINT_DOCUMENT_ON */





