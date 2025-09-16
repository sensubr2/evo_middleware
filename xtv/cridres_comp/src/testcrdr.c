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
*  File Name           : testcrdr.c
*  Author              : Nitzachon Azani
*  Originated          : 9/26/2005
*  
*  Description         : This is the CRIDResAPI module which handle the interface of CRIDResolver
*                      : and manger CRIDResStorage and the CRIDBrowser modules
*                      : The current mudule is only the base class for the api implementation!
*  
******************************************************************************
*  
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  Revision: 1.0 $$Author: nazani $$Date: 9/26/2005 6:32:38 PM $
*  
******************************************************************************/
/*===========================================================================*/

#ifdef XTVSER_CONFIG_TEST_CRIDRES_ON
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h"
#include "xtvtypes.h"
#include "xtvser_common.h"
#include "xgeneral.h"
#include "xpush_types.h"
#include "bgtask.h"
#include "alarm.h"
#include "tdate.h"

/* project include files */
#include "cridres.h"
#include "crdrmgr.h"
#include "querymgr.h"
#include "pushmgr.h"
#include "crdgeneral.h"
#include "crdstrg.h"
#include "crdbrws.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CRID)

#define TEST_CRIDRES_MSG_AWAKE 0x77 /*magic number for handling the Crid Resolver test module messages*/
#define TEST_CRIDRES_MSG_RESOLVED 0x78 /*magic number for handling the Crid Resolver test module messages*/
#define TEST_CRIDRES_TIMEOUT_FOR_TIMER 12345
#define TEST_CRIDRES_NUMBER_OF_CRIDS 10
#define TEST_CRIDRES_RANGE_FOR_RANDOM 10000

typedef struct _TEST_CRIDRES_CRID_RESULTS
{
    XPUSH_CRID crid; /*the crid value*/
	XCRIDRES_HANDLE handle; /*the handle to the crid (in the Crid Resolver)*/
    XULONG start_time; /*the time in seconds*/
    XULONG max_resolution_duration;
}TEST_CRIDRES_CRID_RESULTS;

typedef struct _TEST_CRIDRES
{
    ALARM_REL	debug_timer;
    TEST_CRIDRES_CRID_RESULTS crid_result_list[TEST_CRIDRES_NUMBER_OF_CRIDS];
}TEST_CRIDRES;

static char *crid_string_list[]={"10001",
                                "10002",
                                "10001",
                                "3803",
                                "10001",
                                "10002",
                                "10002",
                                "10001",
                                "3808",
                                "3809"};


/*****************************************************************************\
  \Constants
\*****************************************************************************/
static TEST_CRIDRES test_cridres,*this;
/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void TEST_CRIDRES_Init(void);
PRVFUNC XSTATUS TEST_CRIDRES_TimerAwake (_in_ ALARM_REL *debug_timer);
PRVFUNC void TEST_CRIDRES_HandleNotify (_in_ XMSG *msg);
/*PRVFUNC XSTATUS TEST_CRIDRES_CB_ResultAvailable(XULONG client_data_handle,XCRIDRES_HANDLE handle);*/
PRVFUNC int TEST_CRIDRES_GetRandomIndex (int range);
PRVFUNC XBOOL TEST_CRIDRES_IsItemHaveReferenceInCridres (int index);
PRVFUNC XBOOL TEST_CRIDRES_IsItemWasRequested (int index);
PRVFUNC void TEST_CRIDRES_PrintCridListResults (void);
PUBFUNC XSTATUS ORIGINAL_CRIDRES_HandleMsg ( _in_ XMSG *msg);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*Task message functions*/
/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_HandleMsg ( _in_ XMSG *msg)
{
    XDEBUG_DEFINE_FUNC(CRIDRES_HandleMsg)

    static XBOOL is_first_time=XTRUE;

    if(is_first_time)
    {
        TEST_CRIDRES_Init();
        is_first_time=XFALSE;
    }

    if( msg->XCLASS == BGTASK_MSG_CLASS_CRIDRES )
    {
        if( (msg->XTYPE == TEST_CRIDRES_MSG_RESOLVED)||(msg->XTYPE == TEST_CRIDRES_MSG_AWAKE) )
            TEST_CRIDRES_HandleNotify(msg);
        else
            return ORIGINAL_CRIDRES_HandleMsg(msg);
    }
    else
        return XSTATUS_ERROR;

    return XSTATUS_OK;
}

/*===========================================================================*/
PRVFUNC void TEST_CRIDRES_Init(void)
{
    XDEBUG_DEFINE_FUNC(TEST_CRIDRES_Init)

    int i;

    this=&test_cridres;

    /*Initialized the the crid list*/
    for(i=0;i<TEST_CRIDRES_NUMBER_OF_CRIDS;i++)
    {
        strcpy((char*)this->crid_result_list[i].crid.buf,(char*)crid_string_list[i]); 
        this->crid_result_list[i].handle=0xFFFF; /*point that we shouldn't have a handle for it in CRID Resolver*/
        this->crid_result_list[i].start_time= 0; /*point that wew didn't ask for resolution yet*/
        this->crid_result_list[i].max_resolution_duration=0;
    }

    /*Start the timer*/
    this->debug_timer.repeat=XTRUE;
	this->debug_timer.timer_proc=TEST_CRIDRES_TimerAwake;
	this->debug_timer.userdata=XNULL;
	this->debug_timer.milli=TEST_CRIDRES_TIMEOUT_FOR_TIMER;
	ALARM_SetREL (&(this->debug_timer));
}

/*===========================================================================*/
PRVFUNC XSTATUS TEST_CRIDRES_TimerAwake (_in_ ALARM_REL *debug_timer)
{
	XDEBUG_DEFINE_FUNC(TEST_CRIDRES_TimerAwake)

    XMSG msg;

    msg.XCLASS = BGTASK_MSG_CLASS_CRIDRES; 
    msg.XTYPE = TEST_CRIDRES_MSG_AWAKE;
    BGTASK_SendMessage(&msg);
    
	/*ALARM_ClearREL (&(this->debug_timer));*/

	return (0);
}

/*===========================================================================*/
PRVFUNC void TEST_CRIDRES_HandleNotify (_in_ XMSG *msg)
{
    
	XDEBUG_DEFINE_FUNC(TEST_CRIDRES_HandleNotify)

    XSTATUS stat;
    XRESOLVE_INFO info;
    XTIME current_time;
    XULONG new_duration;
    int random_action=0, random_index;
    XCRID_HANDLE xpush_handle;

    switch(msg->XTYPE)
    {
        case TEST_CRIDRES_MSG_AWAKE:
            random_action=TEST_CRIDRES_GetRandomIndex(3);
            random_index=TEST_CRIDRES_GetRandomIndex(TEST_CRIDRES_NUMBER_OF_CRIDS);
            if(random_action)
            {
                xpush_handle.id=random_index;
                xpush_handle.row=0;
                if(random_action==1)
                {/*delete*/
                    stat=CRIDRES_Delete(xpush_handle);
                    if( stat != XSTATUS_OK )
                    {
                        if(TEST_CRIDRES_IsItemHaveReferenceInCridres(random_index))
                            XDEBUG_LOW_REPORT_2(0u, "Why CRIDRES_Delete failed the crid:%d is refrenced in CRIDRES! stat:%d!!!",random_index,stat);
                    }
                    else
                    {
                        if(!TEST_CRIDRES_IsItemHaveReferenceInCridres(random_index))
                            XDEBUG_LOW_REPORT_2(0u, "CRIDRES_Delete succeded but the crid:%d don't have reference in cridres! stat:%d!!!",random_index,stat);
                        this->crid_result_list[random_index].handle = 0xffff;
                        this->crid_result_list[random_index].start_time=0;
                    }
                }
                else
                {/*release*/
                    stat=CRIDRES_ReleaseHandle(this->crid_result_list[random_index].handle);
                    if( stat != XSTATUS_OK )
                    {
                        if(TEST_CRIDRES_IsItemHaveReferenceInCridres(random_index))
                            XDEBUG_LOW_REPORT_2(0u, "Why CRIDRES_ReleaseHandle failed the crid:%d is refrenced in CRIDRES! stat:%d!!!",random_index,stat);
                    }
                    else
                    {
                        if(!TEST_CRIDRES_IsItemHaveReferenceInCridres(random_index))
                            XDEBUG_LOW_REPORT_2(0u, "CRIDRES_ReleaseHandle succeded but the crid:%d don't have reference in cridres! stat:%d!!!",random_index,stat);
                        this->crid_result_list[random_index].handle = 0xffff;
                        this->crid_result_list[random_index].start_time=0;
                    }
                }
            }
            else
            {/*Add Action*/
                xpush_handle.id=random_index;
                xpush_handle.row=0;
                stat=CRIDRES_Add(this->crid_result_list[random_index].crid,xpush_handle);
                if( stat != XSTATUS_OK )
                {
                    if( TEST_CRIDRES_IsItemWasRequested(random_index) )
                        XDEBUG_LOW_REPORT_2(0u, "The crid:%d is not added because the list is full! stat:%d!!!",random_index,stat);
                    else
                        XDEBUG_LOW_REPORT_2(0u, "The crid:%d is not added because the list is full, but it should be already exist!!! stat:%d!!!",random_index,stat);
                }
                else
                {
                    TDATE_GetCurrent(&current_time);
                    this->crid_result_list[random_index].start_time=current_time.time;
                }
            }
            break;
        case TEST_CRIDRES_MSG_RESOLVED:
            stat=CRIDRES_GetInfo(msg->info.l[0],&info);
            if(stat == XSTATUS_OK)
            {
                if( TEST_CRIDRES_IsItemWasRequested(info.crid.handle.id) )
                {
                    this->crid_result_list[info.crid.handle.id].handle=msg->info.l[0]; /*set the CRIDRES handle in the crid list*/
                    TDATE_GetCurrent(&current_time);
                    new_duration = current_time.time - this->crid_result_list[info.crid.handle.id].start_time;
                    if( new_duration > this->crid_result_list[info.crid.handle.id].max_resolution_duration )
                        this->crid_result_list[info.crid.handle.id].max_resolution_duration=new_duration; /*take the maximum duration*/
                    this->crid_result_list[info.crid.handle.id].start_time=current_time.time;
                }
                else 
                {
                    XDEBUG_LOW_REPORT_1(0u, "Resolved a crid:%d but it is not referenced!!!",info.crid.handle.id);
                }
            }
            else
            {
                if( !TEST_CRIDRES_IsItemHaveReferenceInCridres(info.crid.handle.id) )
                    XDEBUG_LOW_REPORT_2(0u, "CRIDRES_GetInfo faild but the crid:%d is referenced in CRIDRES!!! stat:%d",info.crid.handle.id,stat);
            }
            break;
    }
    TEST_CRIDRES_PrintCridListResults();
}



/*===========================================================================*/
/*PRVFUNC TEST_CRIDRES_CB_Query (this->client_data_handle,crid,handle,&is_stored);

    return is_stored;
}*/

/*===========================================================================*/
PUBFUNC XSTATUS TEST_CRIDRES_CB_ResultAvailable(_in_ XULONG client_data_handle,_in_ XCRIDRES_HANDLE handle)
{
    XDEBUG_DEFINE_FUNC(TEST_CRIDRES_CB_ResultAvailable)

    XMSG msg;

    msg.XCLASS = BGTASK_MSG_CLASS_CRIDRES; 
    msg.XTYPE = TEST_CRIDRES_MSG_RESOLVED;
    msg.info.l[0]=handle;
    BGTASK_SendMessage(&msg);
}

/*===========================================================================*/
PRVFUNC int TEST_CRIDRES_GetRandomIndex (int range)
{
    XDEBUG_DEFINE_FUNC(TEST_CRIDRES_GetRandomIndex)

    XTIME current_time;
    static int random=0;

    TDATE_GetCurrent(&current_time);
    random= ( ((current_time.time%TEST_CRIDRES_RANGE_FOR_RANDOM)+current_time.milli+random)%range );
    return random;
}

/*===========================================================================*/
PRVFUNC XBOOL TEST_CRIDRES_IsItemHaveReferenceInCridres (int index)
{
    XDEBUG_DEFINE_FUNC(TEST_CRIDRES_IsItemHaveReferenceInCridres)

    if(this->crid_result_list[index].handle == 0xffff)
        return XFALSE;
    return XTRUE;
}

/*===========================================================================*/
PRVFUNC XBOOL TEST_CRIDRES_IsItemWasRequested (int index)
{
    XDEBUG_DEFINE_FUNC(TEST_CRIDRES_IsItemWasRequested)

    if(this->crid_result_list[index].start_time == 0)
        return XFALSE;
    return XTRUE;
}

/*===========================================================================*/
PRVFUNC void TEST_CRIDRES_PrintCridListResults (void)
{
    XDEBUG_DEFINE_FUNC(TEST_CRIDRES_PrintCridListResults)

    char crid_list_outputA[TEST_CRIDRES_NUMBER_OF_CRIDS*80+240];
    char crid_list_outputB[TEST_CRIDRES_NUMBER_OF_CRIDS*80+240];
    int i;

    memset(crid_list_outputA,0,sizeof(crid_list_outputA));
    memset(crid_list_outputB,0,sizeof(crid_list_outputB));

    sprintf(crid_list_outputA,"TEST_CRIDRES_PrintCridListResults:\n");
    sprintf(crid_list_outputB,"%s=======================================================\n",crid_list_outputA);
    sprintf(crid_list_outputA,"%s|crid_name|   handle   |   start_time  |   duration   |\n",crid_list_outputB);
    sprintf(crid_list_outputB,"%s=======================================================\n",crid_list_outputA);
    for(i=0;i<TEST_CRIDRES_NUMBER_OF_CRIDS;i++)
    {
        sprintf(crid_list_outputA,"%s|%s     |   %6d   |  %10d   | %10d   |\n",
            crid_list_outputB,
            this->crid_result_list[i].crid,
            this->crid_result_list[i].handle,
            this->crid_result_list[i].start_time,
            this->crid_result_list[i].max_resolution_duration);
        sprintf(crid_list_outputB,"%s",crid_list_outputA);
    }
    i=sprintf(crid_list_outputB,"%s=======================================================\n",crid_list_outputA);
    XDEBUG_HIGH_REPORT_1(XDEBUG_RAW_MSG_FLAG,"%s",crid_list_outputB);
}

#endif /*XTVSER_CONFIG_TEST_CRIDRES_ON*/

