/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xpushcommon_common.h"

#include "xinfo.h"
#include "ctlg.h"
#ifdef XTVSER_FEATURE_EMD_SUPPORT
#include"dp_xtvutil.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, XPSH)

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
#ifdef XPUSH_CONFIG_SCHEDDEPTH_SUPPORT
static XTIME schedule_depth_threshold = XTIME_NULL;
#endif /*XPUSH_CONFIG_SCHEDDEPTH_SUPPORT*/
/*****************************************************************************\
  \Extern Functions
\*****************************************************************************/
/* TODO: This declaration shall be removed once these functions are exported to
* the XTVSer/inc library */
/*---------------------------------------------------------------------------*/
extern XSTATUS CATALOG_SetChangesLoop (XBOOL is_loop _in_);
/*---------------------------------------------------------------------------*/
extern XSTATUS CATALOG_ChangeLoopCommit (XCATHANDLE cat_handle _in_);
/*---------------------------------------------------------------------------*/
extern XSTATUS DBP_GetTranscodeTransID(_out_ XULONG *id);

/*---------------------------------------------------------------------------*/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHBOOKER_GetCatalogContentRef (_in_ XCATHANDLE         cat_handle,
                                              _in_ XPROGHANDLE        prog_handle,
                                              _out_ XPUSH_CONTENT_REF *content_ref );

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHBOOKER_SetCatalogContentRef (_in_ XCATHANDLE         cat_handle,
                                              _in_ XPROGHANDLE        prog_handle,
                                              _out_ XPUSH_CONTENT_REF *content_ref );



#ifdef XPUSH_CONFIG_LIMIT_FUTURE_BOOKINGS
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHBOOKER_LimitCheck (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                        _in_ XULONG              max_todo_size);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHBOOKER_LimitPush   (_in_ XSIGNUP_LIST_HANDLE signup_list_handle);

#ifdef XTVSER_DAI_BDL_DELIVERY
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHBOOKER_FindLargestDeletableItemFromCatalog (_in_ XCATHANDLE cat_handle, _out_ XPROGHANDLE *prog_handle_to_delete, _out_ XBOOL *item_found);

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHBOOKER_LimitBDL (_in_ XSIGNUP_LIST_HANDLE signup_list_handle);
#endif

/*---------------------------------------------------------------------------*/
#ifdef XPUSH_CONFIG_SCHEDDEPTH_SUPPORT
PRVFUNC XSTATUS XPUSHBOOKER_SetScheduleDepthThreshold(
                                            _in_ XTIME new_schedule_depth_threshold,
                                            _in_ XBOOL brute_force);
#endif /*XPUSH_CONFIG_SCHEDDEPTH_SUPPORT*/
/*---------------------------------------------------------------------------*/

#endif /*XPUSH_CONFIG_LIMIT_FUTURE_BOOKINGS*/

#define CRID_CSE_RECORD_PREFIX "CRID:///CSE/"
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_ProcessCrid (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                 _in_ XCATHANDLE cat_handle,
                                       _in_ XCRIDRES_HANDLE handle){
/*!<
  \Description: get info from crid resolver
  \Parameters:
    \signup_list_handle-db client with which need to access db
    \handle-handle to crid resolution info
  \Returns: X_OK if ok, error otherwize
\*---------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_ProcessCrid)
    XSTATUS         stat=X_OK;
    XSTATUS         handle_stat=X_ERROR;
    XRESOLVE_INFO   info;
    XSIGNUP_OBJ     *this;
    XUCHAR          time_str [TIME_STR_SIZE];
    XUCHAR          loc_str [XPUSH_MAX_LOCATOR_STRING_LEN];
    E_XSIGNUP_REJECTION_REASON reject_reason = E_XSIGNUP_REJECTION_REASON_NONE;

#if defined (XPUSH_CONFIG_DEBUG_ON) || defined (XPUSH_CONFIG_MILESTONE_DEBUG)
    XUCHAR          reject_str[32]; /* for debug */
#endif
    this=XSIGNUP_GetThis ();

    memset (&info,0,sizeof (XRESOLVE_INFO));

    /*tricky idea: if info is same as previous one then ignore it*/
    if (stat==X_OK){
        handle_stat=CRIDRES_GetInfo (handle,&info);
    }
    if ((handle_stat !=X_OK)&&(stat==X_OK)){
        stat=handle_stat;
    }
    XDEBUG_LOW_REPORT_1(0u, "get info:%x\n",stat);



    if (stat==X_OK)
    {
        XDEBUG_LOW_REPORT_3(0u, "info handle:%d,%d,EXP TIME:0X%X\n",info.crid.handle.id,info.crid.handle.row,info.crid.exp_time);
        XDEBUG_LOW_REPORT_1(0u, "info result:%d\n",info.result.ucrid_info.ucrid);
        if(info.result.loc_info_size !=0)
        {
            TYPE2STR_Xlocator (&(info.result.loc_info[0].locator),loc_str);
            TYPE2STR_Xtime (info.result.loc_info[0].start_time,time_str);
            XDEBUG_LOW_REPORT_2(0u, "info time:[%s],%d\n",time_str,info.result.loc_info[0].duration);
            XDEBUG_LOW_REPORT_3(0u, "info locator:[%d,%d],[%s]\n",info.crid.handle.id,info.crid.handle.row,loc_str);

#ifdef XPUSH_CONFIG_MILESTONE_DEBUG
            MIL_LOG_5(stat,XPUSH_BOOKING_ALGORITHM_START_BOOKING__SIGNUP_ID_d_SIGNUP_ROW_d_UCRID_d_START_TIME_s_DURATION_d,
                            info.crid.handle.id,
                            info.crid.handle.row,
                            info.result.ucrid_info.ucrid,
                            time_str,
                            info.result.loc_info[0].duration);
#elif defined XPUSH_CONFIG_DEBUG_ON
        XDEBUG_LOW_REPORT_6(0u, "XPUSH_BOOKING_ALGORITHM_START_BOOKING:%d,%d,%d,%s,%d,0x%x\n",
                            info.crid.handle.id,
                            info.crid.handle.row,
                            info.result.ucrid_info.ucrid,
                            time_str,
                            info.result.loc_info[0].duration,
                            stat);
#endif /* XPUSH_CONFIG_MILESTONE_DEBUG*/
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u, "no locators\n");
        }

    }

    if (stat==X_OK)
    {
        stat = this->table.process_crid_func (signup_list_handle,cat_handle,&info,&reject_reason);

        XPUSHUTIL_GetRejectReason(reject_reason,reject_str);

#ifdef XPUSH_CONFIG_MILESTONE_DEBUG
        MIL_LOG_5(stat,XPUSH_BOOKING_ALGORITHM_END_BOOKING__SIGNUP_ID_d_SIGNUP_ROW_d_LOCATOR_s_UCRID_d_REASON_s,
               info.crid.handle.id,
               info.crid.handle.row,
               loc_str,
               info.result.ucrid_info.ucrid,
               reject_str);
#elif defined (XPUSH_CONFIG_DEBUG_ON)
                XDEBUG_LOW_REPORT_6(0u, "XPUSH_BOOKING_ALGORITHM_END_BOOKING:%d,%d,%s,%d,%s,0x%x\n",
                info.crid.handle.id,
                info.crid.handle.row,
                loc_str,
                info.result.ucrid_info.ucrid,
                reject_str,
                stat);
#endif /* XPUSH_CONFIG_DEBUG_ON || XPUSH_CONFIG_MILESTONE_DEBUG */

    }


    XDEBUG_LOW_REPORT_3(0u, "process:[%d,%d]%x\n",info.crid.handle.id,info.crid.handle.row,stat);

    if (handle_stat==X_OK)
    {
        handle_stat=CRIDRES_ReleaseHandle (handle);
    }
    if ((handle_stat !=X_OK)&&(stat==X_OK)){
        stat=handle_stat;
    }

    XDEBUG_LOW_REPORT_3(0u, "release:[%d,%d]%x\n",info.crid.handle.id,info.crid.handle.row,stat);

    return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_CheckFlags (XSIGNUP_LIST_HANDLE signup_list_handle,XSIGNUP_HANDLE signup_handle,XBOOL *pTo_continue){
/*!<
  \Description: check signup flags to see if resolution needs to be made
  \Parameters:
      \- signup_list_handle :
      \- signup_handle :
      \- pTo_continue :
  \Returns:
\*---------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_CheckFlags)
    XSTATUS stat=X_OK;
    XBOOL is_del;                                               /*is signup going to be deleted*/
    XBOOL is_temp;                                              /*is signup temporary*/
    XBOOL is_res;

    /*if signup is deleted-no need to continue*/
    if (stat==X_OK){
        stat=XSIGNUP_IsDel (signup_list_handle,signup_handle,&is_del);
        if ((stat==X_OK)&&(is_del==XTRUE)){
            (*pTo_continue)=XFALSE;
        }
    }

    /*if signup is temporary-no need to continue*/
    if (stat==X_OK){
        stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_TEMP,&is_temp);
        if ((stat==X_OK)&&(is_temp==XTRUE)){
            (*pTo_continue)=XFALSE;
        }
    }

    /*if needs to be resolved*/
    if ((stat==X_OK)&&((*pTo_continue)==XTRUE)){
        stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_RESOLVE,&is_res);
        if ((stat==X_OK)&&(is_res==XFALSE)){
            (*pTo_continue)=XFALSE;
        }
    }


    XDEBUG_LOW_REPORT_7(0u, "[%d,%d,%d]cont:%d,[%d,%d]%x\n",is_del,is_temp,is_res,
        (*pTo_continue),signup_handle.id,signup_handle.row,stat);

    return stat;
}

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_HandleExistUcrid (_in_ XRESOLVE_INFO *info,
                                             _in_ XPUSH_CONTENT_REF *content_ref,
                                             _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                             _in_ XCATHANDLE cat_handle,
                                             _in_ XBOOL *pTo_continue){
/*!<
  \Description: check if booked ucrid should be handled
  \Parameters:
      \- info :
      \- content_ref :
      \- signup_list_handle :
      \- cat_handle :
      \- pTo_continue :
  \Returns:
\*---------------------------------------------------------------------------*/
    XSTATUS stat=X_OK;
    XSIGNUP_OBJ *this;

    this=XSIGNUP_GetThis ();
    if ((stat==X_OK)&&((*pTo_continue)==XTRUE)){
        stat=this->table.handle_exist_ucrid_func (info,content_ref,
            signup_list_handle,info->crid.handle,cat_handle,pTo_continue);
    }
    return stat;
}

#ifdef XTVSER_CONFIG_SUPPRESS_ON
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_CheckSuppress (XSIGNUP_LIST_HANDLE signup_list_handle,
                                       XSIGNUP_HANDLE signup_handle,
                                       XPUSH_CONTENT_REF *pContent_ref,
                                       XBOOL                   *is_suppressed)
/*!<
  \Description: check if the ucrid is suppressed (found in the suppression database).
  If so and the signup's policy is to check for suppression before processing the UCRID,
  then is_suppressed is XTRUE.
  \Parameters:
      \- signup_list_handle :
      \- signup_handle :
      \- pTo_continue :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_CheckSuppress)
    XSTATUS stat=X_OK;
    F_XSIGNUP_DONT_BOOK_CRITERIA_FLAGS dont_book_criteria = F_XSIGNUP_DONT_BOOK_CRITERIA_NEVER;
    XULONG temp_long=0;

    *is_suppressed = XFALSE;

    /*check suppression*/
    if (stat==X_OK)
    {
        stat = XSIGNUP_GetPropNumberInternal(signup_list_handle,signup_handle,
                            E_XSIGNUP_PROP_DONT_BOOK_CRITERIA,(XULONG*)&temp_long);
        }
    if (stat==X_OK)
    {
        dont_book_criteria = (F_XSIGNUP_DONT_BOOK_CRITERIA_FLAGS)temp_long;
        }
    if ((stat==X_OK) && (dont_book_criteria & F_XSIGNUP_DONT_BOOK_CRITERIA_IF_SUPPRESS ))
    {
        stat = SUPPRESS_Check (pContent_ref->ucrid,is_suppressed);
    }
    XDEBUG_LOW_REPORT_4(0u, "%d,[%d,%d]%x\n",(*is_suppressed)?XFALSE:XTRUE,
                    signup_handle.id,signup_handle.row,stat);
    return stat;
}
#endif /* XTVSER_CONFIG_SUPPRESS_ON*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_ApplyFilter (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                            _in_ XSIGNUP_HANDLE signup_handle,
                            _in_ XRESOLVE_INFO *info,
                            _out_ XBOOL *list_of_filtered,
                            _in_  XULONG list_size,
                            _out_ XBOOL *pTo_continue){
/*!<
  \Description:apply resolution filter
  \Parameters:
    \signup_list_handle-list of signups
    \signup_handle-this signup
    \info-resolution info
    \list_of_filtered-list of locators solved
    \to_continue-to continue resolution or not
  \Returns:
\*---------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_ApplyFilter)
    XSTATUS stat=X_OK;
    F_XBOOKING_TYPE type=F_XBOOKING_TYPE_UNDEF;
    XULONG i;               /*counter*/
    XSIGNUP_RESOLVE_FILTER_FUNC func;   /*filter func*/
    XDATA data;
    XUCHAR buf [XSIGNUP_PRIV_RAM_SIZE];
    XULONG prop_value;

    data.data=buf;
    data.length=XSIGNUP_PRIV_RAM_SIZE;
    stat=XSIGNUP_DB_GetData (signup_list_handle,E_XSIGNUP_PROP_PRIV_DATA_RAM,&data);

    /*init-all valid*/
    if (stat==X_OK){
        for (i=0;i<list_size;i++){
            list_of_filtered [i]=XTRUE;
        }
        *pTo_continue=XTRUE;
    }

    /*check type*/
    if (stat==X_OK){
        stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_TYPE,&prop_value);
        if (stat==X_OK)
            type = (F_XBOOKING_TYPE)prop_value;
    }
    /*client filter function
    NOTE: currentlly use series filter func as its the only func */
    if (stat==X_OK){
        stat=XSIGNUP_GetSeriesFilterFunc (&func);
        /*use filter func, if exist*/
        if ((stat==X_OK)&&(func !=XNULL)){
            stat=func (signup_list_handle,signup_handle,info,list_of_filtered,list_size);
        }
        /*check if there is any valid locator to continue*/
        if ((stat==X_OK)&&(func !=XNULL)){
            *pTo_continue=XFALSE;
            for (i=0;i<list_size;i++){
                if (list_of_filtered [i]==XTRUE){
                    *pTo_continue=XTRUE;
                      break;
                }/*if valid locator*/
            }/*for*/
        }/*func ain't null*/
    }/*stat-call client function*/
    XDEBUG_LOW_REPORT_4(0u, "%d[%d,%d]%x\n",(*pTo_continue),signup_handle.id,signup_handle.row,stat);

    return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_SelectBest (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                            _in_ XSIGNUP_HANDLE signup_handle,
                            _in_ XRESOLVE_INFO *info,
                            _in_ XPROGRAM_ID prog_id,
                            _in_ XBOOL *list_of_filtered,
                            _in_ XULONG list_size,
                            _out_ XULONG *pBest){
/*!<
  \Description: find best event
  \Parameters:
    \signup_list_handle-list of signups
    \signup_handle-this signup
    \info-resolution info
    \prog_id-program id of appearance in ucrid
    \list_of_filtered-list of locators solved
    \list size-size of list
    \pBest- best event index
  \Returns:
\*---------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_SelectBest)
    XSTATUS stat=X_OK;
    XSIGNUP_OBJ *this;                                          /*object*/
    XSIGNUP_BEST_EVENT_FUNC func;   /*best event func func*/

    *pBest=0;

    this=XSIGNUP_GetThis ();
    func=this->table.best_func;

    if (func==XNULL){
        /*if psc prog exist-thats the best*/
        if (prog_id ==XPROGRAM_ID_ILLEGAL){
            *pBest=0;
        }
        else {
            *pBest=BEST_EVENT_IS_PROGRAM_ID;
        }
        XDEBUG_LOW_REPORT_1(0u, "no best event func:%d\n",(*pBest));

    }
    else {
        stat=func (signup_list_handle,signup_handle,info,prog_id,list_of_filtered,list_size,pBest);
    }
    XDEBUG_LOW_REPORT_3(0u, "old:%d,best:%lu,stat=%d\n",prog_id,(*pBest),stat);
    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHBOOKER_ShouldProgramBeIgnored (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                            _in_ XSIGNUP_HANDLE signup_handle,
                                             _in_ XCATHANDLE cat_handle,
                                             _in_ XPROGHANDLE temp_handle,
                                             _out_ XBOOL *pIsIgnored){
/*!<
  \Description: should program be ignored when looking for best
  \Parameters:
      \- signup_list_handle :
      \- signup_handle :
      \- cat_handle :
      \- temp_handle :
      \- pIsIgnored :
  \Returns:
\*---------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_ShouldProgramBeIgnored)
    XSTATUS stat=X_OK;
    XBOOL ignored_by_status=XFALSE;
    XEVENT_STATUS event_status;                         /*psc event status*/
    XBOOL is_cancelled=XFALSE;                          /*is event cancelled*/
    F_XSIGNUP_BOOKING_DELETION_CRITERIA del_criteria;   /*signup deletion critria*/
    XULONG prop_value=0;                                 /*temp long to read properties*/
    XSIGNUP_OBJ *this;                              /*this object*/

    this=XSIGNUP_GetThis ();

    *pIsIgnored=XFALSE;
    del_criteria=(F_XSIGNUP_BOOKING_DELETION_CRITERIA) F_XSIGNUP_BOOKING_DELETION_CRITERIA_NONE;

    /*ignore cancelled events*/
    if (stat==X_OK){
        stat=XCATALOG_GetPropBool (cat_handle,temp_handle,E_XCATALOG_PROP_CANCELLED ,&is_cancelled);
    }
    /*ignore failed or partial based on policy*/
    if (stat==X_OK){
        stat=XCATALOG_GetPropNumber (cat_handle,temp_handle,E_XCATALOG_PROP_EVENT_STATUS,&prop_value);
        if (stat==X_OK)
            event_status = (XEVENT_STATUS)prop_value;
    }
    if (stat==X_OK){
        stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_DELETION_CRITERIA,&prop_value);
        if (stat==X_OK){
            del_criteria=(F_XSIGNUP_BOOKING_DELETION_CRITERIA) prop_value;
        }
    }
    /*check if event needs to be ignored by its status,i.e.:
    1-if failed,    2-if partial , and signup policy is delete partial
    */
    if (stat==X_OK){
        ignored_by_status=XFALSE;
        switch (event_status){
            /*incase of failed, even if not deleted, book again*/
            case E_XEVENT_STAT_FAILED_RECORDING:
                #ifdef XTVSER_FEATURE_KEEP_FAILED_EVENTS_IN_SERIES_UNTIL_REBOOK
                stat=this->table.del_prog_by_reason_func (cat_handle,temp_handle,E_XSIGNUP_DELETION_REASON_DEL_CRITERIA);
                XDEBUG_LOW_REPORT_2(0u, "%d, handle removed from catalog ev_stat:%d\n",temp_handle,stat);
                #endif
                ignored_by_status=XTRUE;
                XDEBUG_HIGH_REPORT_1(0u, "%d ignored-failed\n",temp_handle);

            break;
            case E_XEVENT_STAT_RECORDING:
            case E_XEVENT_STAT_PARTIAL_RECORDING:
            case E_XEVENT_STAT_RECORDED:
            case E_XEVENT_STAT_PARTIAL_RECORDED:
                if ((del_criteria & F_XSIGNUP_BOOKING_DELETION_CRITERIA_PARTIAL) &&
                (this->table.is_program_partial_func (signup_list_handle,signup_handle,cat_handle,temp_handle))){
                    ignored_by_status=XTRUE;
                    XDEBUG_LOW_REPORT_2(0u, "%d,ev_stat:%d ignored-partial\n",temp_handle,event_status);
                }
            break;
            default:
                ignored_by_status=XFALSE;
            break;
        }
    }/*event status*/

    *pIsIgnored=XFALSE;
    if (is_cancelled==XTRUE){
        *pIsIgnored=XTRUE;
    }
    else if (ignored_by_status==XTRUE){
        *pIsIgnored=XTRUE;
    }
    return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_FindSignupUcrid (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                _in_ XSIGNUP_HANDLE signup_handle,
                                _in_ XPUSH_UCRID ucrid,
                                _in_ XCATHANDLE cat_handle,
                                _out_ XPROGHANDLE *old_prog_handle)
                                            /*!<
  \Description: return a program handle of this ucrid if booked for this signup
  \Parameters:
  \signup_list_handle-list to signup db
  \signup_handle-handle for signup
  \ucrid-ucrid to check
  \cat_handle-catalog handle
  \old_prog_handle-old handle of program booked with this ucrid
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_FindSignupUcrid)
    XSTATUS stat=X_OK;
    XULONG num;                                     /*amount of programs in psc*/
    XLONG i;                                            /*counter*/
    XPROGHANDLE temp_handle;                            /*temp program handle*/
    XPUSH_UCRID temp_ucrid;                             /*temp handle ucrid*/
    XSIGNUP_HANDLE temp_signup_handle;                  /*temp program signup handle*/
    XBOOL ignored_by_status=XFALSE;                     /*should program be ignored by its status*/
    XPROGRAM_ID  prog_id;                                   /*for debug*/


    *old_prog_handle=XPROGHANDLE_ILLEGAL;

    stat=XCATALOG_GetNumItems (cat_handle,&num);
    if (stat==X_OK){
        i=(XLONG) num-1;
        XDEBUG_LOW_REPORT_1(0u, "loop from %d to 0\n",i);
    }
    if (stat==X_OK){
#ifdef XTVSER_FEATURE_BDL
    XULONG signup_type = 0;
    XULONG bdl_last_transmission_time_ce = 0;
    XULONG event_status = 0;
    XTIME current_time = {0,0};                 /*current time*/
    XBOOL is_strategy_bdl = XFALSE;
#endif
        for (i=(XLONG) num-1;i>=0;i--){
            stat=XCATALOG_GetItem (cat_handle,&temp_handle,(XULONG)i);
            if (stat==X_OK){
                stat=XSIGNUP_GetCatalogUcrid (cat_handle,temp_handle,&temp_ucrid);
            }
            //XDEBUG_LOW_REPORT_3(0u, "new [%d] old[%d]handle:%d\n",ucrid,temp_ucrid,temp_handle);
            /*if same ucrid , check about signup*/
            if ( (stat==X_OK)&& (XPUSHUTIL_UcridIsEqual (temp_ucrid,ucrid)== XTRUE) ){/* [SY@NDS, 30/06/05] Added for SkyLA */
                XDEBUG_LOW_REPORT_2(0u, "<%d>is already booked:handle[%d]\n",ucrid,temp_handle);

                /*get program id*/
                if (stat==X_OK){
                    stat=XCATALOG_GetPropNumber (cat_handle,temp_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);
                }

                /*get signup handle*/
                if (stat==X_OK){
                    stat=XSIGNUP_GetCatalogSignupHandle (cat_handle,temp_handle,&temp_signup_handle);
                }

#ifdef XTVSER_FEATURE_BDL
                stat = XCATALOG_GetPropBool(cat_handle, temp_handle,E_XCATALOG_PROP_STRATEGY_BDL,&is_strategy_bdl);
                if( is_strategy_bdl == XFALSE )/* Is NOT a BDL booking*/
                {
#endif
                    if (stat==X_OK){
                        stat=XPUSHBOOKER_ShouldProgramBeIgnored (signup_list_handle,temp_signup_handle,cat_handle,temp_handle,&ignored_by_status);
                    }
                    /*debug*/
                    if ((stat==X_OK)&&(XSIGNUP_HandleCmp (temp_signup_handle,signup_handle)==0)&&(ignored_by_status==XTRUE)){
                        XDEBUG_LOW_REPORT_5(0u, "%d,%d,ucrid:<%d>[%d,%d]ignored by status\n",temp_handle,prog_id,temp_ucrid,temp_signup_handle.id,temp_signup_handle.row);
                    }
                    /*end debug*/
                    /*we will use old booking only if:
                    1-old isn't failed
                    2-old isn't partial & policy is to delete partial
                    3-old isn't cancelled*/
                    if ((stat==X_OK)
                        &&(XSIGNUP_HandleCmp (temp_signup_handle,signup_handle)==0)
                        &&(ignored_by_status==XFALSE)){
                        *old_prog_handle=temp_handle;
                        XDEBUG_LOW_REPORT_5(0u, "%d,%d,ucrid:<%d>[%d,%d]\n",
                            temp_handle,prog_id,temp_ucrid,temp_signup_handle.id,temp_signup_handle.row);
                        break;
                    }   /*equal temp*/
#ifdef XTVSER_FEATURE_BDL
                }
                else
                { /* is_strategy_bdl == XTRUE */
                    if(XSIGNUP_HandleCmp (temp_signup_handle,signup_handle)==0)
                    {
                      if (stat==X_OK)
                      {
                        stat=XCATALOG_GetPropNumber (cat_handle,temp_handle,E_XCATALOG_PROP_EVENT_STATUS,&event_status);
                      }

                        if(( stat==X_OK) &&(   ( event_status == E_XEVENT_STAT_SUSPENDED_RECORDING)
                                            || ( event_status == E_XEVENT_STAT_RECORDING)
                                            || ( event_status == E_XEVENT_STAT_RECORD)
                                            || ( event_status == E_XEVENT_STAT_RECORDED)
                                            || ( event_status == E_XEVENT_STAT_PARTIAL_RECORDING)

                          ))
                        {
                            /* assuming this ucird maps to a different xlocator(start time),
                              the case of same locator will be handles in XPUSHBOOKER_HandleBookedLocatorBySignup
                              */
                            *old_prog_handle=temp_handle;
                             XDEBUG_LOW_REPORT_3(0u, "UCRID <%d>is already booked:handle[%d] Event status[%d] \n",ucrid,temp_handle,event_status);
                             break ;
                        }
                        else{
                            *old_prog_handle=XPROGHANDLE_ILLEGAL;
                            /* the event status is not in suspended/recording/record/recorded state*/
                        }
                    }
                    else
                    {
                     /* the program handle belongs to another signup */
                    }

                } /* is_strategy_bdl == XTRUE*/
#endif
            }   /*same ucrid*/
        }   /*loop*/

    } /*stat*/
    return stat;
}


/*---------------------------------------------------------------------------*/

PKGFUNC XSTATUS XPUSHBOOKER_DeleteDisappearedUcrid(_in_ XCATHANDLE  cat_handle,
                                                  _in_ XPUSH_UCRID ucrid)
/*Description: Goes over whole catalog and checks if have catalog entry with same ucrid
               but which is marked as disappeared. If so delete it.Implements YES CQ 125790
  \Parameters:
    \cat_handle:   - cat_handle
    \ucrid:   - ucrid to check if is disappeared.

 \Returns:
    X_OK if command was successfully processed, otherwise error.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_DeleteDisappearedUcrid)

    XSTATUS stat = X_OK;
    int i;                                 /*counter*/
    XULONG        size;                    /*amount of programs in psc*/
    XPROGHANDLE   temp_handle;             /*temp program handle*/
    XPUSH_UCRID   temp_ucrid;              /*temp handle ucrid*/
    XBOOL         is_disappeared = XFALSE;
    XEVENT_STATUS event_status;            /*psc event status*/
    XBOOL         is_cancelled=XFALSE;     /*is event canceled*/
    XSIGNUP_OBJ   *this;                   /*this obj*/
    XCLIENT_ID    client_id;               /*client id of program */
    XULONG prop_value;


    this = XSIGNUP_GetThis ();

    stat=XCATALOG_GetNumItems (cat_handle,&size);
    if (stat==X_OK){
        i = (int)(size - 1);
        while ((stat == X_OK) && (i >= 0)) {
            stat=XCATALOG_GetItem (cat_handle,&temp_handle,i);

            if (stat==X_OK){
                stat=XSIGNUP_GetCatalogUcrid (cat_handle,temp_handle,&temp_ucrid);
            }
            /*if same ucrid , check if disappeared */
            if ( (stat==X_OK) && (XPUSHUTIL_UcridIsEqual(temp_ucrid,ucrid)== XTRUE) ) {

                stat = XCATALOG_GetPropBool(cat_handle,temp_handle,E_XCATALOG_PROP_DISAPPEARED,&is_disappeared);
                if ((stat == X_OK) && (is_disappeared == XTRUE)) {
                    if (stat==X_OK){
                        stat=XCATALOG_GetPropNumber (cat_handle,temp_handle,E_XCATALOG_PROP_EVENT_STATUS,&prop_value);
                        if (stat==X_OK)
                            event_status = (XEVENT_STATUS)prop_value;
                    }
                    if (stat==X_OK){
                        stat=XCATALOG_GetPropBool (cat_handle,temp_handle,E_XCATALOG_PROP_CANCELLED ,&is_cancelled);
                    }
                    if (stat == X_OK) {
                        stat = XCATALOG_GetPropNumber(cat_handle, temp_handle, E_XCATALOG_PROP_BOOKING_CLIENT_ID, &client_id);
                    }
                    if ((stat == X_OK) &&
                        (is_cancelled == XFALSE) && (client_id == this->pvr_client_id) &&
                        ((event_status == E_XEVENT_STAT_RECORD) || (event_status == E_XEVENT_STAT_REMIND)))
                    {
                        stat = this->table.del_prog_by_reason_func(cat_handle,temp_handle,E_XSIGNUP_DELETION_REASON_DISAPPEARED_UCRID);

                        XDEBUG_LOW_REPORT_2(0u, "Deleting event with prog_handle %d that also has ucrid %d\n",
                                        temp_handle,ucrid);
                    }
                }  /* is disappeared event */
            } /* same ucrids */
            i--;
        } /* for loop */
    } /* stat==X_OK from XCATALOG_GetNumItems */
    return stat;
}


/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_CreateEventInfo (XRESOLVE_INFO *info, int best, XPUSH_EVENT_DATA *event_data ){
/*!<
  \Description:
  \Parameters:
      \- info : cridres info
      \- best : index of best event
      \- event_data : event data
  \Returns:
\*---------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_CreateEventInfo)
    XSTATUS stat=X_OK;
    XSIGNUP_OBJ *this;              /*this object*/

    this=XSIGNUP_GetThis ();

    /*mika added 23/12/04 set visiability date*/
    if (stat==X_OK){
        stat=this->table.create_event_info_func (info,best,event_data);
    }
    return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_SetDefInfo (XCATHANDLE cat_handle,XPROGHANDLE prog_handle){
/*!<
  \Description: set default properties for booking
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/

    XSTATUS stat=X_OK;
    XSIGNUP_OBJ *this;              /*this object*/


    this=XSIGNUP_GetThis ();
    if (stat==X_OK){
        stat=this->table.set_def_info_func (cat_handle,prog_handle);
    }
    return stat;
}

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_CopyInfo (XPUSH_CONTENT_REF *content_ref,XPUSH_EVENT_DATA *event_data,XCATHANDLE cat_handle,XPROGHANDLE prog_handle){
/*!<
  \Description:
  \Parameters:
      \- content_ref :
      \- event_data :
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_CopyInfo)    XSTATUS stat=X_OK;
    XSIGNUP_OBJ *this;              /*this object*/
#ifdef XTVSER_DAI_BDL_DELIVERY
    XSTATUS bdl_stat=X_OK;
    XUCHAR event_name[MW_MAX_EVENT_NAME] = {0};
    XPUSH_UCRID ucrid = 0;
    XBOOL is_strategy_bdl = XFALSE;
    XBOOL is_name_initialized = XFALSE;
#endif

    this=XSIGNUP_GetThis ();
    /* set content_ref */
    if (stat==X_OK){
        stat=XPUSHBOOKER_SetCatalogContentRef (cat_handle,prog_handle,content_ref); /* [SY@NDS, 30/06/05] SkyLA customization */
    }
    /*mika added 23/12/04 set visiability date*/
    if (stat==X_OK){
        stat=this->table.copy_info_func (content_ref,event_data,cat_handle,prog_handle);
    }

#ifdef XTVSER_DAI_BDL_DELIVERY
    /* Event name is not avaialble for BDL ad assets so setting ucrid as event name */
    bdl_stat = XCATALOG_IsPropInitialized(cat_handle, prog_handle,
        E_XCATALOG_PROP_EVENT_NAME, &is_name_initialized);
    bdl_stat |= XCATALOG_GetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_BDL,&is_strategy_bdl);
    if((bdl_stat==X_OK) && (is_strategy_bdl == XTRUE) && (is_name_initialized == XFALSE))
    {
        bdl_stat = XSIGNUP_GetCatalogUcrid(cat_handle, prog_handle, &ucrid);
        if (bdl_stat==X_OK)
        {
            sprintf(event_name, "%u", ucrid);
            bdl_stat = XCATALOG_SetPropString (cat_handle, prog_handle , E_XCATALOG_PROP_EVENT_NAME ,event_name);
            if (bdl_stat !=X_OK)
            {
                XDEBUG_ERROR_0(0u, "Setting UCRID as event name failed\n");
            }
        }
    }
#endif

    return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_CopyProps           (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                _in_ XSIGNUP_HANDLE signup_handle,
                                _in_ XCATHANDLE cat_handle,
                                _in_ XPROGHANDLE prog_handle)
                                            /*!<
  \Description: copy signup proprs to event
  \Parameters:
  \signup_list_handle-list to signup db
  \signup_handle-handle for signup
  \cat_handle-catalog handle
  \prog_handle-handle of program
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_CopyProps)
    XSTATUS stat=X_OK;                                              /*function status*/
    XSIGNUP_OBJ *this;              /*this object*/
    F_XBOOKING_TYPE type=F_XBOOKING_TYPE_UNDEF;                     /*content type*/
    XULONG prop_value;

    this=XSIGNUP_GetThis ();

    if (stat==X_OK){
        stat=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_BOOKING_CLIENT_ID,this->pvr_client_id);
    }
    /*set signup handle*/
    if (stat==X_OK){
        stat=XSIGNUP_SetCatalogSignupHandle (cat_handle,prog_handle,signup_handle);
    }
    XDEBUG_LOW_REPORT_2(0u, "-1-booking client %d 0x%x\n",this->pvr_client_id,stat);

    /*set type*/
    if (stat==X_OK){
        stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,
            E_XSIGNUP_PROP_TYPE,&prop_value);
    }
    if (stat==X_OK){
        type = (F_XBOOKING_TYPE)prop_value;
        stat=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_BOOKING_TYPE,type);
    }
    XDEBUG_LOW_REPORT_2(0u, "-2-type[0x%x] 0x%x\n",type,stat);

    if (stat==X_OK){
        stat=this->table.copy_props_func (signup_list_handle,signup_handle,cat_handle,prog_handle);
    }


    return stat;
}

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_HandleBookedLocator (_in_  XCATHANDLE cat_handle,
                                                 _in_  XPROGHANDLE prog_handle,
                                                 _out_ E_XSIGNUP_REJECTION_REASON *reject_reason)
/*!<
  \Description: handle special cases of booked locator
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XSTATUS stat=X_OK;
    XSIGNUP_OBJ *this;              /*this object*/

    this=XSIGNUP_GetThis ();
    if (stat==X_OK){
        stat=this->table.handle_booked_locator_func (cat_handle,prog_handle,reject_reason);
    }
    return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_HandleNewLocator (_in_ XCATHANDLE cat_handle,
                                              _in_ XPROGHANDLE prog_handle,
                                              _out_ E_XSIGNUP_REJECTION_REASON *reject_reason)
/*!<
  \Description: handle special cases of new booking
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{


    XSTATUS stat=X_OK;
    XSIGNUP_OBJ *this;              /*this object*/


    this=XSIGNUP_GetThis ();
    if (stat==X_OK){
        stat=this->table.handle_new_locator_func (cat_handle,prog_handle,reject_reason);
    }
    return stat;
}

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_BookEvent (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                _in_ XSIGNUP_HANDLE signup_handle,
                                       _in_ XPUSH_CONTENT_REF   *cref,
                                _in_ XPUSH_EVENT_DATA *event_data,
                                _in_ XCATHANDLE cat_handle,
                                _in_ XBOOL handle_content_conflict,
                                #ifdef XTVSER_FEATURE_XADS
                                _in_ XPUSH_DAM_AD_ID  *ad_id,
                                #endif
                                _out_ E_XSIGNUP_REJECTION_REASON *reject_reason)
/*!<
  \Description: book new event
  \Parameters:
  \signup_list_handle-list to signup db
  \signup_handle-handle for signup
  \locator-locator of event
  \time-time of event
  \cat_handle-catalog handle
  \handle_contnent_conflict-should content conflict be handled
  \-reject_reason indicating the reason for the event not to be booked.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_BookEvent)
    XSTATUS stat=X_OK;
    XPROGHANDLE locator_prog_handle=XPROGHANDLE_ILLEGAL;        /*old prog handle of that locator*/
    XPROGHANDLE new_prog_handle=XPROGHANDLE_ILLEGAL;            /*new prog handle*/
    XBOOL is_conf=XFALSE;                                       /*is there a conflict*/
    XBOOL to_be_del=XFALSE;                                     /*is program to be deleted by criteria*/
    XBOOL             valid_event_id      = XFALSE;              /* is event valid, when converting locator */
    XBOOKING_STRATEGY strategy            = 0;                   /* strategy            */
    XULONG            prop_value          = 0;                   /* read properties     */
    F_XBOOKING_TYPE   type;                                      /* signup booking type */
    XLOCATOR_EVENT    loc_ev;                                    /* locator event       */
    MW_EVENT_REF      mw_ev;                                     /* middleware event ref*/
#ifdef XPUSH_CONFIG_DEBUG_ON
    XTIME             current_time = {0,0};                                      /* for debug purposes  */
    XUCHAR            time_str[TIME_STR_SIZE];                   /* for debug purposes  */
#endif
    XDURATION         duration;                                  /* event's duration    */
    XSIGNUP_OBJ *this;                                          /*this object*/
    #ifdef XTVSER_FEATURE_XADS
    XPROGRAM_ID       prog_id = XPROGRAM_ID_ILLEGAL;
    #endif
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    F_XBOOKING_TYPE event_booking_type = F_XBOOKING_TYPE_UNDEF;
    F_XBOOKING_TYPE signup_type = F_XBOOKING_TYPE_UNDEF;
    XULONG PlannerFlag = 0;
    XULONG signup_PlannerFlag = 0;
#endif

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
#if defined(XTVSER_FEATURE_EMD_SUPPORT) && defined(XTVSER_FEATURE_SERIES_TRANSCODE_SUPPORT)
    XULONG trans_signup_count = 0;
    XSIGNUP_ID trans_signup_id = XSIGNUP_ILLEGAL_ID;
    XCATALOG_TRANSCODE_EVENT_PROPERTIES trans_event_prop  = {0};
    XULONG trans_signup_flags = 0;
#else
    XULONG exst_transcode_profiles[MAX_TRANSCODE_PROFILES];
    XDATA data;
#endif
    XBOOL  is_transcode = XFALSE;
    XPROGRAM_ID  src_prog_id = XPROGRAM_ID_ILLEGAL;
    XUSHORT i=0;
    XPROGHANDLE trans_prog_handle = XPROGHANDLE_ILLEGAL;
#endif

#ifdef XTVSER_FEATURE_EMD_SUPPORT
    /*Get the program id from ppvr db*/
    /*Add the entry to ppvr db*/
    XPROGRAM_ID ppvrProgID;
#ifdef XTVSER_FEATURE_SERIES_TRANSCODE_SUPPORT
    XPROGRAM_ID ppvrTransProgID;
#endif
    XULONG noOfEntriesAdded = 1;
#endif
    this=XSIGNUP_GetThis ();

#ifdef XPUSH_CONFIG_DEBUG_ON
    stat=TDATE_GetCurrent (&current_time);

    if (stat==X_OK){
        stat=TYPE2STR_Xtime (current_time,(XUCHAR *)time_str);
    }

    if (stat==X_OK){
        XDEBUG_LOW_REPORT_1(0u, "[%32s]\n",time_str);
    }
#endif/*XPUSH_CONFIG_DEBUG_ON*/

    /*get event locator*/
    if (stat==X_OK){
        memset (&mw_ev,0,sizeof (MW_EVENT_REF));
        stat = XMW_LOCATOR_ReadEvent(&(cref->locator),
                                  &valid_event_id,
                                   &mw_ev);
    }


    /*make locator*/
    if (stat==X_OK){
        stat=XMW_LOCATOR_EVENT_Make (valid_event_id,mw_ev,&loc_ev);
    }



    /*mika added 16/12/04 before booking-check if ucrid was already booked and cancelled,
    if so delete it*/
    if (stat==X_OK){
        stat = XCATALOG_FindByRef(cat_handle,&locator_prog_handle,&loc_ev,&(event_data->start_time));

        if (stat==X_OK){
            XDEBUG_LOW_REPORT_1(0u, "Locator was booked:0x%x\n",stat);

            if (stat==X_OK){
                stat=XPUSHBOOKER_HandleBookedLocator (cat_handle,locator_prog_handle,reject_reason);
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
                if(*reject_reason == E_XSIGNUP_REJECTION_REASON_CSER_EVENT){
                    XSIGNUP_GetPropNumberInternal(signup_list_handle,signup_handle,E_XSIGNUP_PROP_TYPE,&signup_type);
                    XDEBUG_LOW_REPORT_1(0u, "\n Bookevent: signup type : %x\n",signup_type);
                    stat = XCATALOG_GetPropNumber(cat_handle,locator_prog_handle,E_XCATALOG_PROP_BOOKING_TYPE,&event_booking_type);
                    XDEBUG_LOW_REPORT_1(0u, "\n Bookevent: event Booking type : %x\n",event_booking_type);
                    if (stat==X_OK){
                        event_booking_type = event_booking_type | signup_type ;
                        stat = XCATALOG_SetPropNumber(cat_handle,locator_prog_handle,E_XCATALOG_PROP_BOOKING_TYPE,event_booking_type);
                    }
                    if (stat==X_OK){
                        stat = XCATALOG_GetPropNumber(cat_handle,locator_prog_handle,E_XCATALOG_PROP_PLANNER_FLAGS,&PlannerFlag);
                    }
                    if (stat==X_OK){
                        stat = XSIGNUP_GetPropNumberInternal(signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS,&signup_PlannerFlag);
                    }
                    if (stat==X_OK){
                        XDEBUG_LOW_REPORT_1(0u, "\n Bookevent :PlannerFlag of signup %x\n",signup_PlannerFlag);
                        PlannerFlag = PlannerFlag | signup_PlannerFlag;
                        stat = XCATALOG_SetPropNumber(cat_handle,locator_prog_handle,E_XCATALOG_PROP_PLANNER_FLAGS,PlannerFlag);
                    }

                    /*set signup handle*/
                    if (stat==X_OK){
                        stat=XSIGNUP_SetCatalogSignupHandle (cat_handle,locator_prog_handle,signup_handle);
                    }
                    if (stat==X_OK){
                        stat=XCATALOG_SetPropNumber (cat_handle,locator_prog_handle,E_XCATALOG_PROP_BOOKING_CLIENT_ID,this->pvr_client_id);
                    }

                    XDEBUG_LOW_REPORT_2(0u, "-1-booking client %d 0x%x\n",this->pvr_client_id,stat);
                    if (stat==X_OK){
                        stat=this->table.copy_props_func (signup_list_handle,signup_handle,cat_handle,locator_prog_handle);
                    }
                }
#endif
            }
        }
        /*if locator not found stat should be ok*/
        else if (stat==XCATALOG_WARN_DIDNT_FIND_BY_REF) {
            stat=X_OK;
        }
    }
    /*end of mika added 16/12/04*/
    /*get strategy*/
    if ((stat==X_OK) && (*reject_reason == E_XSIGNUP_REJECTION_REASON_NONE))
    {
        if (stat==X_OK) {
            stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_STRATEGY,&prop_value);
            if (stat==X_OK){
                strategy=(XBOOKING_STRATEGY) prop_value;
            }
        }

        /*add the item to the catalog */
        if (stat==X_OK) {

            /* patch: convert the duration to required units as it is not done by CRID Resolver
             * in DirecTV and MOR */
            duration = (event_data->duration);
#ifdef XPUSH_CONFIG_DIRECTTV_FAMILY
            duration =duration * MILI_PER_SEC;
#elif defined XPUSH_CONFIG_MOR_FAMILY
            /* Crid resolver from MOR is giving duration in millisec . So commenting the below stmt*/
           /*  duration =duration * MILI_PER_SEC; */
#endif

#ifdef XTVSER_FEATURE_EMD_SUPPORT
            /*Get the program id from ppvr db*/
            /*Add the entry to ppvr db*/


            /*Get the program id from ppvr db*/
            /*Add the entry to ppvr db*/
            if (stat == X_OK)
            {
                stat = DBP_GetPlannerProgramID(&ppvrProgID);
            }


            if (stat == X_OK)
                stat=DBP_AddProgram(PVRDB_DB_TYPE_PLANNER,noOfEntriesAdded,&ppvrProgID);


            /*add item*/
            if (stat == X_OK)
            {
                stat = XCATALOG_AddItemEx(cat_handle,ppvrProgID,&new_prog_handle,&loc_ev,
                        &(event_data->start_time),
                        duration,
                        strategy);
            }

#else
            stat = XCATALOG_AddItem(cat_handle,&new_prog_handle,&loc_ev,&(event_data->start_time),duration,strategy);
            XDEBUG_LOW_REPORT_3(0u, "0-:%d,duration:%d,stat:0x%x\n",new_prog_handle,duration,stat);
#endif

        }

        if (stat==X_OK) {
            stat = XPUSHBOOKER_HandleNewLocator (cat_handle,new_prog_handle,reject_reason);
        }
    } /* (*reject_reason == E_XSIGNUP_REJECTION_REASON_NONE) */

    if ((stat==X_OK) && (*reject_reason == E_XSIGNUP_REJECTION_REASON_NONE))
    {
        XDEBUG_LOW_REPORT_2(0u, "1-:%d,stat:0x%x\n",new_prog_handle,stat);

        if (stat==X_OK) {
            stat=XPUSHBOOKER_SetDefInfo (cat_handle,new_prog_handle);
        }
        XDEBUG_LOW_REPORT_2(0u, "2-:%d,stat:0x%x\n",new_prog_handle,stat);

        if (stat==X_OK) {
            stat = XPUSHBOOKER_CopyInfo(cref,event_data,cat_handle,new_prog_handle);
        }
        XDEBUG_LOW_REPORT_2(0u, "3-:%d,stat:0x%x\n",new_prog_handle,stat);

        /*set properties*/
        if (stat==X_OK) {
            stat=XPUSHBOOKER_CopyProps (signup_list_handle,signup_handle,cat_handle,new_prog_handle);
        }
        XDEBUG_LOW_REPORT_2(0u, "4-:%d,stat:0x%x\n",new_prog_handle,stat);

        /*get type*/
        if (stat==X_OK) {
            stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,
                E_XSIGNUP_PROP_TYPE,&prop_value);
            if (stat==X_OK)
                type = (F_XBOOKING_TYPE)prop_value;
        }
        XDEBUG_LOW_REPORT_3(0u, "5-:%d,type:%d,stat:0x%x\n",new_prog_handle,type,stat);

        /*if needed , check if there is a content conflict*/
        if (stat==X_OK) {
            if (handle_content_conflict==XTRUE){
                stat = XPUSHBOOKER_CheckContentConflictEx(signup_list_handle,cat_handle,new_prog_handle,cref,&is_conf);
            }
            else {
                is_conf=XFALSE;
            }
        }
        XDEBUG_LOW_REPORT_2(0u, "6-:%d,stat:0x%x\n",new_prog_handle,stat);

        if (stat==X_OK) {
            stat=XPUSHBOOKER_ToBeDelByCriteria (signup_list_handle,signup_handle,cat_handle,new_prog_handle,&to_be_del);
        }

        if (stat==X_OK) {
            if ((is_conf==XFALSE)&&(to_be_del==XFALSE)){
                stat=XCATALOG_FinishProcess (cat_handle,new_prog_handle,XTRUE);
                XDEBUG_LOW_REPORT_4(0u, "%d: Content conflict=%d, to be del=%d, stat:0x%x\n",new_prog_handle,is_conf,to_be_del,stat);
                /*NA@NDS move the check"(check_conf==XTRUE)" for CQ59940 8.6.2005*/
                if (stat==X_OK){
                    stat = XPUSHBOOKER_DelContentConflictEx(cat_handle,new_prog_handle,cref);/*NA@NDS change ESPN series support 8/8/2005*/
                }
                if (stat==X_OK){
                    stat=this->table.booking_finished_func();
                    #ifdef XTVSER_FEATURE_XADS
                    /*Support for XAD*/
                    if(event_data->project.is_xad == XTRUE){
                        /*get program id*/
                        if (stat==X_OK){
                            stat=XCATALOG_GetPropNumber (cat_handle,new_prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);
                        }
                        if ( (stat==X_OK)&&(this->end_of_booking_cb != XNULL) ){
                            this->end_of_booking_cb(prog_id,cref->ucrid,ad_id,&(event_data->project.ad_info));
                        }
                        }
                    #endif
                }

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
#if defined(XTVSER_FEATURE_EMD_SUPPORT) && defined(XTVSER_FEATURE_SERIES_TRANSCODE_SUPPORT)
                if (stat==X_OK)
                {
                    stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_TRANSCODE,&is_transcode);
                }
                if((stat == X_OK) && (XTRUE == is_transcode))
                {
                    /* Get the number of transcode signups available for the source signup */
                    if(stat == X_OK)
                    {
                        stat = TRANSSIGNUP_GetTranscodeSignupCountForSourceSignup(signup_handle.id,&trans_signup_count);
                        XDEBUG_LOW_REPORT_2(0u, "TRANSSIGNUP_GetTranscodeSignupCountForSourceSignup returned stat:%d, trans_signup_count:%lu\n",stat,trans_signup_count);
                    }
                    if(stat == X_OK)
                    {
                        stat=XCATALOG_GetPropNumber (cat_handle,new_prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&src_prog_id);
                    }
                    /* Book the new event for transcoding for all transcode signups */
                    if(stat == X_OK)
                    {
                        for(i=0;i<trans_signup_count;i++)
                        {
                            XDEBUG_LOW_REPORT_1(0u, "i = %d\n",i);
                            stat = TRANSSIGNUP_GetTranscodeSignupFromSourceSignup(signup_handle.id,i,&trans_signup_id);
                            XDEBUG_LOW_REPORT_2(0u, "trans_signup_id = %lu stat = %d\n",trans_signup_id,stat);
                            if((stat == X_OK) && (trans_signup_id != XSIGNUP_ILLEGAL_ID))
                            {
                                if (stat == X_OK)
                                {
                                    stat = TRANSSIGNUP_GetPropNumInternal(trans_signup_id,
                                            EMD_TRANS_SIGNUP_PROP_FLAGS,
                                            (&trans_signup_flags));
                                    XDEBUG_LOW_REPORT_2(0u, "trans_signup_flags = %lu stat = %d\n",trans_signup_flags,stat);
                                    /* If the transcode signup is marked for deletion, dont book the new event for transcode for this trans-signup */
                                    if((trans_signup_flags & DBP_SERIES_TRANSCODE_FLAGS_PRO_DELETE) || (trans_signup_flags & DBP_SERIES_TRANSCODE_FLAGS_TEMP_DEL))
                                    {
                                        continue;
                                    }
                                }
                                if (stat == X_OK)
                                {
                                    stat = TRANSSIGNUP_GetTranscodePropInternal(trans_signup_id,&(trans_event_prop.transcode_props));
                                }
                                /*Get the program id from ppvr db*/
                                /*Add the entry to ppvr db*/
                                if (stat == X_OK)
                                {
                                    stat = DBP_GetTranscodeTransID(&ppvrTransProgID);
                                }

                                if (stat == X_OK)
                                {
                                    stat=DBP_AddProgram(PVRDB_DB_TYPE_TRANSCODE,noOfEntriesAdded,&ppvrTransProgID);
                                }

                                XDEBUG_LOW_REPORT_1(0u, "DBP_AddProgram returned stat = %d\n",stat);
                                if(stat == X_OK)
                                {
                                    trans_event_prop.source_progid = src_prog_id;
                                    trans_event_prop.trans_progid = ppvrTransProgID;
                                    XDEBUG_LOW_REPORT_7(0u, "source_progid = %lu, trans_progid=%lu, transcode_profile_id = %lu, trans_signup_id = %lu, audio = %s, subtitle = %s, series_id = %lu\n",\
                                        trans_event_prop.source_progid,\
                                        trans_event_prop.trans_progid,\
                                        trans_event_prop.transcode_props.transcode_profile_id,\
                                        trans_event_prop.transcode_props.trans_signup_id,\
                                        trans_event_prop.transcode_props.audio,\
                                        trans_event_prop.transcode_props.subtitle,\
                                        trans_event_prop.transcode_props.series_id);

                                    stat = XCATALOG_AddTranscodeItemEx(this->pvr_xpush_client_handle,
                                               trans_event_prop,
                                               &trans_prog_handle);

                                    XDEBUG_LOW_REPORT_4(0u, "Added Transcode Item for src_progId:%d transcodeProgId:%d trans_prog_handle:%d,stat:0x%x\n",\
                                        src_prog_id,ppvrTransProgID,trans_prog_handle,stat);

                                }
                            }
                        }
                    }
                }

#else
                if (stat==X_OK)
                {
                    stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_TRANSCODE,&is_transcode);
                }

                if((stat==X_OK) && (XTRUE == is_transcode))
                {
                    data.data = (XUCHAR*)exst_transcode_profiles;
                    data.length = MAX_TRANSCODE_PROFILES * sizeof(XULONG);
                    stat=XSIGNUP_GetPropDataInternal(signup_list_handle,signup_handle,E_XSIGNUP_PACK_PROP_TRANSCODE_PROFILES,&data);

                    if (stat==X_OK)
                    {
                        stat=XCATALOG_GetPropNumber (cat_handle,new_prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&src_prog_id);

                        for(i=0;(stat==X_OK) && (i<MAX_TRANSCODE_PROFILES);i++)
                        {
                            if(TRANSCODE_PROFILE_ILLEGAL == exst_transcode_profiles[i])
                                continue;

                            stat = XCATALOG_AddTranscodeItem(this->pvr_xpush_client_handle,src_prog_id,exst_transcode_profiles[i],&trans_prog_handle);
                            XDEBUG_LOW_REPORT_4(0u, "Added Transcode Item for src_progId:%d and profile:%d and trans_prog_handle:%d,stat:0x%x\n",src_prog_id,exst_transcode_profiles[i],trans_prog_handle,stat);
                        }
                    }
                }
#endif
#endif
            }
            else if (is_conf==XTRUE){
                XDEBUG_LOW_REPORT_2(0u, "Delete due to conf:%d,stat:0x%x\n",new_prog_handle,stat);
                stat = this->table.del_prog_by_reason_func(cat_handle,new_prog_handle,E_XSIGNUP_DELETION_REASON_NEW_IS_LOWER);
            }
            else if (to_be_del==XTRUE){
                XDEBUG_LOW_REPORT_2(0u, "Delete due del criteria:%d,stat:0x%x\n",new_prog_handle,stat);
                stat = this->table.del_prog_by_reason_func(cat_handle,new_prog_handle,E_XSIGNUP_DELETION_REASON_TO_DEL_BY_CRITERIA);
            }
        }
        XDEBUG_LOW_REPORT_2(0u, "7-:%d,stat:0x%x\n",new_prog_handle,stat);

    } /* (*reject_reason == E_XSIGNUP_REJECTION_REASON_NONE) */


    return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_ToBeDelByCriteria (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                       _in_ XSIGNUP_HANDLE signup_handle,
                                       _in_ XCATHANDLE cat_handle,
                                        _in_ XPROGHANDLE prog_handle,
                                        _out_ XBOOL *to_be_del){
/*!<
  \Description: check if program will be deleted by criteria
  \Parameters:
      \- signup_list_handle : signup view
      \- signup_handle : signup
      \- cat_handle : catalog view
      \- prog_handle : program
      \- to_be_del : will program be deleted by deletion criteria (if will be partial)
  \Returns:
\*---------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_ToBeDelByCriteria)
    XSTATUS stat=X_OK;                                  /*function status*/
    XBOOL to_be_part=XFALSE;                            /*will program be partial*/
    XULONG temp_long=0;                                 /*read prop*/
    F_XSIGNUP_BOOKING_DELETION_CRITERIA del_criteria;   /*signup deltion criteria*/
    XTIME   current_time = {0,0};                       /* FOR PSC:current time     */
    XTIME   prog_time    = {0,0};                       /* FOR PSC:program time     */
    XLONG diff;                                         /*FOR PSC:diff of times*/
    XULONG rec_ext = 0;                                     /*FOR PSC:record extention*/
    XUCHAR time_str [TIME_STR_SIZE];/*debug*/

    *to_be_del=XFALSE;
    to_be_part=XFALSE;

    if (stat==X_OK){
        stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_DELETION_CRITERIA ,&temp_long);
    }
    if (stat==X_OK){
        del_criteria=(F_XSIGNUP_BOOKING_DELETION_CRITERIA)temp_long;
        if (del_criteria & F_XSIGNUP_BOOKING_DELETION_CRITERIA_PARTIAL){
            /*PSC part:calculate if program will be partial*/
            if (stat==X_OK){
                stat=TDATE_GetCurrent (&current_time);
            }
            if (stat==X_OK){
                prog_time.milli=0;
                stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME,&(prog_time.time));
            }
#ifdef XPUSH_CONFIG_RECORD_EXTENSIONS
            if (stat==X_OK){
                stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME_EXTENSION,&rec_ext);
            }
#endif /*XPUSH_CONFIG_RECORD_EXTENSIONS*/
            if (stat==X_OK){
                prog_time=TDATE_Add (prog_time,(-1)*(XLONG)rec_ext);
                diff=TDATE_Diff (current_time,prog_time);
                stat=TYPE2STR_Xtime (prog_time,time_str);
                XDEBUG_HIGH_REPORT_2(0u, "[%16s]diff:%d\n",time_str,diff);

            }
            if ( (stat==X_OK) &&(diff> PSC_START_TIME_MISSED) ) {
                to_be_part=XTRUE;
            }
            /*end of PSC part*/
            if ((stat==X_OK)&&(to_be_part==XTRUE)){
                *to_be_del=XTRUE;
            }/*will be partial*/
        }/*if del criteria includes delete partial*/
    }
    return stat;
}


/*---------------------------------------------------------------------------*/
/*NA@NDS change in order to support ESPN series 8/8/2005*/
PKGFUNC XSTATUS XPUSHBOOKER_InContentFilter (_in_ XCATHANDLE cat_handle,
                                        _in_ XPROGHANDLE prog_handle,
                                        _in_ XPUSH_CONTENT_REF *new_content_ref,
                                        _out_ XBOOL *pIn_Filter){
/*!<
  \Description: check if program should be in content conflict
  \Parameters:
      \- cat_handle : catalog handle
      \- prog_handle : program handle
      \- new_content_ref : new ucrid to compare too
      \- pIn_Filter : is in filter or not
  \Returns:
\*---------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_InContentFilter)
    XSTATUS           stat=X_OK;
    XPUSH_CONTENT_REF content_ref;

    *pIn_Filter=XFALSE;

    if (stat == X_OK)
    {
        stat = XPUSHBOOKER_GetCatalogContentRef (cat_handle,prog_handle,&content_ref);
    }

    if ( (stat==X_OK) && (XPUSHUTIL_ContentRefIsEqual (&content_ref,new_content_ref) == XTRUE) )
    {
        *pIn_Filter=XTRUE;
    }

    /*TODO: add debug for the changes*/
    XDEBUG_HIGH_REPORT_5(0u, "prog_ucrid=%d, new_content_ref->ucrid=%d, prog_handle=%d, res=%d, stat:0x%x\n",
                      content_ref.ucrid,new_content_ref->ucrid,prog_handle,*pIn_Filter,stat);

    return stat;
}

/*---------------------------------------------------------------------------*/
/*NA@NDS added in order to support ESPN series 8/8/2005*/
PKGFUNC XSTATUS XPUSHBOOKER_CheckContentConflictEx (
                                    _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                    _in_ XCATHANDLE cat_handle,
                                    _in_ XPROGHANDLE new_prog_handle,
                                    _in_ XPUSH_CONTENT_REF *new_content_ref,
                                    _out_ XBOOL *is_conf)
{
    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_CheckContentConflictEx)
    XSTATUS stat=X_OK;              /*function status*/
    XSTATUS cat_lock_stat=X_ERROR;  /*catalog lock status*/
    XPROGHANDLE temp_handle;        /*loop temp handle*/
    XULONG new_priority;            /*new program priority*/
    XULONG priority;                /*current program priority*/
#ifdef XPUSH_CONFIG_SUPPORT_XPUSH_PRIORITY
    XULONG new_signup_priority;     /*new signup priority*/
    XULONG signup_priority;         /*current signup priority*/
#endif
    XULONG num=0;                   /*num of ityems in catalog*/
    XLONG i=0;                      /*counter*/
    XPROGRAM_ID new_id;             /*new program id*/
    XPROGRAM_ID temp_id;            /*temp program id*/
    XBOOL in_filter=XFALSE;         /*should program be in filter*/
    XEVENT_STATUS ev_status;        /*event status*/
    F_XBOOKING_TYPE new_type;       /*type of new program*/
    XSIGNUP_HANDLE signup_handle;   /*program signup handle*/
    F_XSIGNUP_BOOKING_DELETION_CRITERIA del_criteria = F_XSIGNUP_BOOKING_DELETION_CRITERIA_PARTIAL_AND_FAILED; /*signup deletion criteria*/
    XULONG temp_long;               /*to read props*/
#ifdef XPUSH_CONFIG_RESTORE_UCRIDS
    XPUSH_UCRID ctlg_ucrid;
    XPUSH_UCRID ctlg_prev_ucrid;
    XPUSH_UCRID new_content_ref_prev_ucrid;
#endif
    XBOOL is_xpush_prog=XFALSE;     /*is program checked is an xpush program or not*/
    XBOOL is_cancelled = XFALSE;    /* CANCELLED events will NOT be taken under account in
                                     * content conflict */
    XSIGNUP_OBJ* this;                      /*this object*/
    XULONG prop_value;

    *is_conf=XFALSE;
    this=XSIGNUP_GetThis ();
    /*lock*/
    if (stat==X_OK){
        cat_lock_stat=XCATALOG_Lock (cat_handle);
    }
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
        stat=cat_lock_stat;
    }
    /*get new program id*/
    if (stat==X_OK){
        stat=XCATALOG_GetPropNumber (cat_handle,new_prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&new_id);
    }
    /*get new prog priority*/
    if (stat==X_OK){
        stat=XCATALOG_GetPropNumber (cat_handle,new_prog_handle,E_XCATALOG_PROP_PRIORITY,&new_priority);
    }
#ifdef XPUSH_CONFIG_SUPPORT_XPUSH_PRIORITY
    /*get new signup priority*/
    if (stat==X_OK){
        stat=XCATALOG_GetPropNumber (cat_handle,new_prog_handle,E_XCATALOG_PROP_XPUSH_PRIORITY,&new_signup_priority);
    }
#endif
    /*get new prog priority*/
    if (stat==X_OK){
        stat=XCATALOG_GetPropNumber (cat_handle,new_prog_handle,E_XCATALOG_PROP_BOOKING_TYPE, (XULONG *)&new_type);
    }
    /*loop to find all related entries*/
    if (stat==X_OK){
        stat=XCATALOG_GetNumItems (cat_handle,&num);
    }
    if (stat==X_OK){
        i=(XLONG) num-1;
        XDEBUG_LOW_REPORT_1(0u, "loop from %d to 0\n",i);
    }
#ifdef XPUSH_CONFIG_RESTORE_UCRIDS
    /* [SY@NDS, 30/06/05] Added for SkyLA */

    /* store the new content ref's ucrid in order to determine wheather to update. Update may
     * take place in cases where the same LOCATOR was found in the catalog, as new content ref
     * contained a NO_UCRID value. */
    new_content_ref_prev_ucrid = new_content_ref->ucrid;

    /* -- End of change -- */
#endif /*XPUSH_CONFIG_RESTORE_UCRIDS*/
    /*loop*/
    while ((stat==X_OK)&&(i>=0)){
        stat=XCATALOG_GetItem (cat_handle,&temp_handle,(XULONG)i);
        if (stat==X_OK){
            stat=XCATALOG_GetPropNumber (cat_handle,temp_handle,E_XCATALOG_PROP_PROGRAM_ID,&temp_id);
        }
        if (stat==X_OK){
            stat=XPUSHBOOKER_InContentFilter (cat_handle,temp_handle,new_content_ref,&in_filter);
        }
        if (stat==X_OK){
            stat=XCATALOG_GetPropBool (cat_handle,temp_handle,E_XCATALOG_PROP_CANCELLED ,&is_cancelled);
        }
        /*if same ucrid (but not same entry), check about priority*/
        if ( (stat==X_OK)&&
             (in_filter==XTRUE) &&
             (is_cancelled == XFALSE) ) {
#ifdef XPUSH_CONFIG_RESTORE_UCRIDS
            /* [SY@NDS, 30/06/05] Added for SkyLA */

            /* At this point, we must decide which program will prevail. As Ucrids are not
             * necessarily available, we must regard cases where a 'NO_UCRID' event will
             * take over an event with a valid ucrid, and as a result miss the information
             * regarding the ucrid. In order to avoid this scenario, we override this information
             * for the 'NO_UCRID' event. */

            stat = XSIGNUP_GetCatalogUcrid (cat_handle, temp_handle, &ctlg_ucrid);
            if (stat == X_OK){
                /* store ucrid values prior to update */
                ctlg_prev_ucrid = ctlg_ucrid;
                stat = XPUSHUTIL_RestoreUCRID (&ctlg_ucrid,&(new_content_ref->ucrid));
            }
            if ( (stat == X_OK) && (ctlg_prev_ucrid == XPUSH_NO_UCRID) && (ctlg_ucrid != XPUSH_NO_UCRID)) {/* After restoring */
                stat = XSIGNUP_SetCatalogUcrid(cat_handle,temp_handle,ctlg_ucrid);
            }
#endif /*XPUSH_CONFIG_RESTORE_UCRIDS*/
            if (new_id !=temp_id){
                /*if same ucrid (but not same entry), check about priority*/
                stat=XCATALOG_GetPropNumber (cat_handle,temp_handle,E_XCATALOG_PROP_PRIORITY,&priority);
#ifdef XPUSH_CONFIG_SUPPORT_XPUSH_PRIORITY
                if (stat==X_OK){
                    stat=XCATALOG_GetPropNumber (cat_handle,temp_handle,E_XCATALOG_PROP_XPUSH_PRIORITY,&signup_priority);
                }
#endif
                if (stat==X_OK){
                    stat=XCATALOG_GetPropNumber (cat_handle,temp_handle,E_XCATALOG_PROP_EVENT_STATUS,&prop_value);
                    if (stat==X_OK)
                        ev_status = (XEVENT_STATUS)prop_value;
                }
                /*get signup handle of program*/
                if (stat==X_OK){
                    stat=XSIGNUP_GetCatalogSignupHandle (cat_handle,temp_handle,&signup_handle);
                }
                /*get del criteria*/
                if (stat==X_OK){
                    stat=XSIGNUP_DB_CheckHandle (signup_handle);
                    if (stat==X_OK){
                        is_xpush_prog=XTRUE;
                        stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_DELETION_CRITERIA,&temp_long);
                        if (stat==X_OK){
                            del_criteria=(F_XSIGNUP_BOOKING_DELETION_CRITERIA) temp_long;
                        }
                    }
                    else {
                        is_xpush_prog=XFALSE;
                        XDEBUG_HIGH_REPORT_1(0u, "not xpush:%d\n",temp_handle);
                        stat=X_OK;
                    }
                }
                /*if same future program-higher priority wins
                if same past- if new is pull new win,else past win
                if same partial-check if its gone be deleted*/
                if (stat==X_OK){
                    switch (ev_status){
                    //if there is a future with higher priority it wins
                    case E_XEVENT_STAT_RECORD:
                    case E_XEVENT_STAT_REMIND:
                        if (priority>new_priority){
                            *is_conf=XTRUE;
                        }
#ifdef XPUSH_CONFIG_SUPPORT_XPUSH_PRIORITY
                       else if (priority==new_priority){
                                if (signup_priority>new_signup_priority){
                                    *is_conf=XTRUE;
                                }
                        }
#endif
                        XDEBUG_HIGH_REPORT_3(0u, "RECORD/REMIND priority=0x%X, new_priority=0x%X, is_conf=0x%X\n",priority,new_priority,*is_conf);
                    break;
                    case E_XEVENT_STAT_RECORDING:
                    case E_XEVENT_STAT_PARTIAL_RECORDING:
                    case E_XEVENT_STAT_RECORDED:
                    case E_XEVENT_STAT_PARTIAL_RECORDED:
                        *is_conf=XTRUE;
                        if ((is_xpush_prog==XTRUE)&&
                            (del_criteria & F_XSIGNUP_BOOKING_DELETION_CRITERIA_PARTIAL) &&
                            (this->table.is_program_partial_func (signup_list_handle,signup_handle,cat_handle,temp_handle))){
                            *is_conf=XFALSE;
                            XDEBUG_HIGH_REPORT_1(0u, "partial-no conf\n",temp_handle);
                        }
#ifdef XPUSH_CONFIG_PULL_CONFLICT_RULES
                        else if (new_type & F_XBOOKING_TYPE_PULL){
                            *is_conf=XFALSE;
                        }
                        XDEBUG_HIGH_REPORT_2(0u, "new_type=%d, is_conf=%d\n",new_type,*is_conf);
#endif /*XPUSH_CONFIG_PULL_CONFLICT_RULES*/
                        XDEBUG_HIGH_REPORT_6(0u, "%d,ev_stat:%d,del_criteria=%d,[%d,%d],is_conf=%d\n",temp_handle,ev_status,del_criteria,signup_handle.id,signup_handle.row,*is_conf);
                    break;
                    default:
                    break;
                    }
                }
                //if there is a conflict -stop
                if ((stat==X_OK)&&(*is_conf==XTRUE)){
                    XDEBUG_LOW_REPORT_2(0u, "id:%d,handle:%d\n",temp_id,temp_handle);
                    break;
                }
            }
        }/*if same ucrid*/
        i--;
    }/*end of loop*/

#ifdef XPUSH_CONFIG_RESTORE_UCRIDS
    /* [SY@NDS, 30/06/05] Added for SkyLA */

    if ( (stat == X_OK) && (new_content_ref_prev_ucrid == XPUSH_NO_UCRID)
                        && (new_content_ref->ucrid     != XPUSH_NO_UCRID) )
    {
        stat = XSIGNUP_SetCatalogUcrid(cat_handle,new_prog_handle,new_content_ref->ucrid);
    }

    /* -- End of change -- */
#endif /*XPUSH_CONFIG_RESTORE_UCRIDS*/
    /*unlock*/
    if (cat_lock_stat==X_OK){
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    }
    return stat;
}


/*---------------------------------------------------------------------------*/
/*NA@NDS added in order to support ESPN series 8/8/2005*/
PKGFUNC XSTATUS XPUSHBOOKER_DelContentConflictEx (
                                    _in_ XCATHANDLE cat_handle,
                                    _in_ XPROGHANDLE new_prog_handle,
                                    _in_ XPUSH_CONTENT_REF *new_content_ref)
{
    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_DelContentConflictEx)

    XSTATUS stat=X_OK;              /*function status*/
    XSTATUS cat_lock_stat=X_ERROR;  /*catalog lock status*/
    XPROGHANDLE temp_handle;        /*loop temp handle*/
    XULONG new_priority;            /*new program priority*/
    XULONG priority;                /*current program priority*/
#ifdef XPUSH_CONFIG_SUPPORT_XPUSH_PRIORITY
    XULONG new_signup_priority;     /*new signup priority*/
    XULONG signup_priority;         /*current signup priority*/
#endif
    XULONG num=0;                   /*num of ityems in catalog*/
    XLONG i=0;
    XPROGRAM_ID new_id;             /*new program id*/
    XPROGRAM_ID temp_id;            /*temp program id*/
    XCLIENT_ID  client_id;          /*client id of program */
    XEVENT_STATUS ev_status;        /*event status*/
    XBOOL in_filter=XFALSE;
    XSIGNUP_OBJ *this;              /*this object*/
    XBOOL is_cancelled = XFALSE;    /* CANCELLED events will NOT be taken under account in
                                     * content conflict */
    XULONG prop_value;

    this=XSIGNUP_GetThis ();

/*lock*/
    if (stat==X_OK){
        cat_lock_stat=XCATALOG_Lock (cat_handle);
    }
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
        stat=cat_lock_stat;
    }
    if (stat==X_OK){
        stat=XCATALOG_GetPropNumber (cat_handle,new_prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&new_id);
    }
    if (stat==X_OK){
        stat=XCATALOG_GetPropNumber (cat_handle,new_prog_handle,E_XCATALOG_PROP_PRIORITY,&new_priority);
    }
#ifdef XPUSH_CONFIG_SUPPORT_XPUSH_PRIORITY
    if (stat==X_OK){
        stat=XCATALOG_GetPropNumber (cat_handle,new_prog_handle,E_XCATALOG_PROP_XPUSH_PRIORITY,&new_signup_priority);
    }
#endif
    /*loop to find all related entries*/
    if (stat==X_OK){
        stat=XCATALOG_GetNumItems (cat_handle,&num);
        if (stat==X_OK){
            i=(XLONG) num-1;
            XDEBUG_LOW_REPORT_1(0u, "loop from %d to 0\n",i);
        }
    }
    /*loop from end to begin*/
    while ((stat==X_OK)&&(i>=0)){
        stat=XCATALOG_GetItem (cat_handle,&temp_handle,(XULONG) i);
        if (stat==X_OK){
            stat=XCATALOG_GetPropNumber (cat_handle,temp_handle,E_XCATALOG_PROP_PROGRAM_ID,&temp_id);
        }
        if (stat==X_OK){
            stat=XPUSHBOOKER_InContentFilter (cat_handle,temp_handle,new_content_ref,&in_filter);
        }
        if (stat==X_OK){
            stat=XCATALOG_GetPropBool (cat_handle,temp_handle,E_XCATALOG_PROP_CANCELLED ,&is_cancelled);
        }
        /*if same ucrid (but not same entry), check about priority*/
        if ((stat==X_OK)&&
            (in_filter==XTRUE)&&
            (is_cancelled == XFALSE) &&
            (new_id !=temp_id)){

                /* [SY@NDS, 30/06/05] Added for SkyLA */

                /* Only programs that were booked by XPUSH might be deleted.
                 * Since explicit bookings might have different priorities, we shall avoid deleting
                 * any booking of this kind. The implication is that the same ucrid may be booked twice. */
                if (stat == X_OK) {
                    stat = XCATALOG_GetPropNumber(cat_handle,temp_handle, E_XCATALOG_PROP_BOOKING_CLIENT_ID, &client_id);
                }
                /* do NOT delete a program if it was not booked by XPUSH */
                if (client_id == this->pvr_client_id){
                    stat=XCATALOG_GetPropNumber (cat_handle,temp_handle,E_XCATALOG_PROP_PRIORITY,&priority);
#ifdef XPUSH_CONFIG_SUPPORT_XPUSH_PRIORITY
                    if (stat==X_OK){
                        stat=XCATALOG_GetPropNumber (cat_handle,temp_handle,E_XCATALOG_PROP_XPUSH_PRIORITY,&signup_priority);
                    }
#endif
                    if (stat==X_OK){
                        stat=XCATALOG_GetPropNumber (cat_handle,temp_handle,E_XCATALOG_PROP_EVENT_STATUS,&prop_value);
                        if (stat==X_OK)
                            ev_status = (XEVENT_STATUS)prop_value;
                    }
                    XDEBUG_LOW_REPORT_3(0u, "priority=0x%X, new_priority=0x%X, ev_status=%d\n",priority,new_priority,ev_status);
                    /* if newer program has higher priority-we need to delete the old one. */
                    if ((priority <= new_priority) && ( (ev_status==E_XEVENT_STAT_RECORD)
                                                     ||(ev_status==E_XEVENT_STAT_REMIND) )) {
                        if (priority < new_priority){
                           XDEBUG_LOW_REPORT_3(0u, "old deleted due to conflict[%d,%d]0x%x\n",temp_id,temp_handle,stat);
                            stat=this->table.del_prog_by_reason_func (cat_handle,temp_handle,E_XSIGNUP_DELETION_REASON_CONTENT_CONF);
                        }
#ifdef XPUSH_CONFIG_SUPPORT_XPUSH_PRIORITY
                        else if (signup_priority < new_signup_priority){
                                XDEBUG_LOW_REPORT_3(0u, "old deleted due to conflict[%d,%d]0x%x\n",temp_id,temp_handle,stat);
                            stat=this->table.del_prog_by_reason_func (cat_handle,temp_handle ,E_XSIGNUP_DELETION_REASON_CONTENT_CONF);
                        }
#endif
                    }/*(priority <= new_priority) && (ev_status==E_XEVENT_STAT_RECORD or REMIND)*/
                }/*(client_id == this->pvr_client_id)*/
        }/*if same ucrid*/
        i--;
    }/*end of loop*/

    /*unlock*/
    if (cat_lock_stat==X_OK){
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    }
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
        stat=cat_lock_stat;
    }
    return stat;
}


/*---------------------------------------------------------------------------*/
/* [SY@NDS, 30/06/05] Added for SkyLA */
PRVFUNC XSTATUS XPUSHBOOKER_SetCatalogContentRef (_in_ XCATHANDLE cat_handle,
                                              _in_ XPROGHANDLE prog_handle,
                                              _in_ XPUSH_CONTENT_REF *content_ref)
/*!<
\Description:
\Parameters:
    \- cat_handle :
    \- prog_handle :
    \- content_ref :
\Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_SetCatalogContentRef)
    XSTATUS stat = X_OK;

    /* Set ucrid */
    stat = XSIGNUP_SetCatalogUcrid (cat_handle,prog_handle,content_ref->ucrid);
#ifdef XPUSH_CONFIG_UCRIDS_EXPIRATION_ON
    if (stat == X_OK)
    {
        stat = XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_UCRID_EXPIRY_DATE,content_ref->ucrid_exp.time);
    }

#endif /*XPUSH_CONFIG_UCRIDS_EXPIRATION_ON*/
    return stat;
}

/*---------------------------------------------------------------------------*/

/* [SY@NDS, 30/06/05] Added for SkyLA */
PRVFUNC XSTATUS XPUSHBOOKER_GetCatalogContentRef (_in_ XCATHANDLE cat_handle,
                                              _in_ XPROGHANDLE prog_handle,
                                              _out_ XPUSH_CONTENT_REF *content_ref )

/*!<
\Description:
\Parameters:
    \- cat_handle :
    \- prog_handle :
    \- content_ref :
\Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_GetCatalogContentRef)    XSTATUS        stat = X_OK;
    XLOCATOR_EVENT event_ref;
    XDATA          xdata;
    XPUSH_UCRID    ucrid;
    XLOCATOR       xlocator;
    XTIME          ucrid_exp   = {0,0};
    XTIME          locator_exp = {0,0};

#ifdef XPUSH_CONFIG_UCRIDS_EXPIRATION_ON
    XTIME          xstart_time = {0,0};
    XDURATION      xduration;
#endif /* XPUSH_CONFIG_UCRIDS_EXPIRATION_ON */
    /* Initialize the expiration dates of the content ref structure */
    XPUSHUTIL_GetMaxTimeValue(&locator_exp);
    XPUSHUTIL_GetMaxTimeValue(&ucrid_exp);

    /* Get ucrid */
    stat = XSIGNUP_GetCatalogUcrid (cat_handle,prog_handle,&ucrid);

    /* Get ucrid's locator */
    if (stat == X_OK)
    {
        xdata.data   =(XUCHAR*)&event_ref;
        xdata.length = sizeof(event_ref);
        stat = XCATALOG_GetPropData (cat_handle,prog_handle,E_XCATALOG_PROP_LOCATOR_EVENT,&xdata);
    }
    /* Make Locator */
    if (stat == X_OK)
    {
        XMW_LOCATOR_MakeFromLocatorEvent(&event_ref,&xlocator);
    }

    /* In DirecTV the expiration fields has no influence, and thus are set to infinite */
#ifdef XPUSH_CONFIG_UCRIDS_EXPIRATION_ON
    /* Get the ucrid's locator expiration date */
    if (stat == X_OK)
    {
        stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME,&(xstart_time.time));
    }
    if (stat == X_OK)
    {
        stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_DURATION,(XULONG*)(&xduration));
    }

    if (stat == X_OK)
    {
        locator_exp = TDATE_Add(xstart_time,xduration+XPUSH_LOCATOR_EXPIRATION_RANGE);
    }

    /* Get ucrid's expiration */
    if (stat == X_OK)
    {
        stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_UCRID_EXPIRY_DATE,&(ucrid_exp.time));
    }
#endif /* XPUSH_CONFIG_UCRIDS_EXPIRATION_ON */

    /*could be that there is no value in psc*/
    if (stat==XSTATUS_NOT_INITIALIZED){
        stat=X_OK;
    }

    /* build the content_ref structure */
    if (stat == X_OK)
    {
        stat = XSIGNUP_MakeContentRef(ucrid,&ucrid_exp,&xlocator,&locator_exp,content_ref);
    }

    return stat;
}
/* -- End of change -- */


/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_IsLocatorBookedBySignup(_in_ XCATHANDLE      cat_handle,
                                                 _in_  XSIGNUP_HANDLE      signup_handle,
                                                 _in_ XLOCATOR_INFO  *locator_info,
                                                 _in_out_ XPROGHANDLE    *prog_handle,
                                                 _out_ XBOOL         *is_booked)
 /*Description: checks if the locator was booked by this signup. If so, set is_booked
                flag to XTRUE.
    \Parameters:
    \cat_handle:   - cat_handle
    \signup_handle - handle for signup
    \locator_info  - contains the 'best' locator to be resolved
    \prog_handle   - the program handle of the resolved locator
    \is_booked     - XTRUE if locator was booked by this signup, XFALSE otherwise
    \Returns: X_OK if command was successfully processed, otherwise error.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_IsLocatorBookedBySignup)
    XSTATUS        stat        = X_OK;
    XLOCATOR_EVENT locator_event;
    MW_EVENT_REF   mw_event;
    XSIGNUP_HANDLE temp_signup_handle;
    XBOOL          valid_event_id = XFALSE;
#ifdef XPUSH_CONFIG_DEBUG_ON
    XUCHAR         event_ref_str[XPUSH_MAX_LOCATOR_STRING_LEN];
#endif /*XPUSH_CONFIG_DEBUG_ON*/


    /*get event locator*/
    memset (&mw_event,0,sizeof (MW_EVENT_REF));
    stat = XMW_LOCATOR_ReadEvent(&(locator_info->locator),
                                &valid_event_id,
                                &mw_event);

    XDEBUG_ASSERT(valid_event_id == XTRUE);
    if ((stat == X_OK) && (valid_event_id == XTRUE))
    {
            /*make locator*/
            stat = XMW_LOCATOR_EVENT_Make(valid_event_id,mw_event,&locator_event);
            /* check if locator is booked in the catalog */
            if (stat == X_OK)
            {
                    stat = XCATALOG_FindByRef (cat_handle,
                                            prog_handle,
                                            &locator_event,
                                            &(locator_info->start_time));
            }

            /* if locator was NOT booked then continue */
            if (stat == XCATALOG_WARN_DIDNT_FIND_BY_REF)
            {
                stat = X_OK;

#ifdef XPUSH_CONFIG_DEBUG_ON
                TYPE2STR_Xlocator (&(locator_info->locator), event_ref_str);
                XDEBUG_LOW_REPORT_3(0u, "received locator was NOT booked: [%d,%d]<%15s>\n",
                                signup_handle.id,signup_handle.row,event_ref_str);
#endif /*XPUSH_CONFIG_DEBUG_ON*/
            }
            else
            {
                    /*Get locator's signup handle*/
                    if (stat == X_OK)
                    {
                         stat = XSIGNUP_GetCatalogSignupHandle(cat_handle,(*prog_handle),&temp_signup_handle);
                    }
                    if ( (stat == X_OK) && (XSIGNUP_HandleCmp (temp_signup_handle,signup_handle) == 0) )
                    {
                        (*is_booked) = XTRUE;
#ifdef XPUSH_CONFIG_DEBUG_ON

                TYPE2STR_Xlocator (&(locator_info->locator), event_ref_str);
                        XDEBUG_LOW_REPORT_3(0u, "received locator was already booked: [%d,%d]<%15s>\n",
                                        signup_handle.id,signup_handle.row,event_ref_str);
#endif /*XPUSH_CONFIG_DEBUG_ON*/
                    }
            } /* locator was booked in the catalog */
        } /* valid_event_id */
        return (stat);
}
/*---------------------------------------------------------------------------*/

PKGFUNC XSTATUS XPUSHBOOKER_HandleBookedLocatorBySignup(_in_ XCATHANDLE cat_handle,
                                                    _in_ XSIGNUP_HANDLE signup_handle,
                                                    _in_ XPUSH_CONTENT_REF *cref,
                                                    _in_ XLOCATOR_INFO *locator_info,
                                                    _out_ XBOOL *to_continue)

/*!<
\Description: handle special cases of booked locator
\Parameters:
\- cat_handle :
\- prog_handle :
\Returns:
\*---------------------------------------------------------------------------*/

{
    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_HandleBookedLocatorBySignup)
    XSTATUS stat = X_OK;
    XSIGNUP_OBJ *this; /*this object*/
    this = XSIGNUP_GetThis();

    if (stat == X_OK)
    {
        stat = this->table.handle_booked_locator_by_signup_func(cat_handle,signup_handle,cref,locator_info,to_continue);
    }
    XDEBUG_LOW_REPORT_4(0u, "handle booked locator:%d[%d,%d]%x\n",
                    *to_continue,signup_handle.id,signup_handle.row,stat);

    return stat;
}


#ifdef XPUSH_CONFIG_LIMIT_FUTURE_BOOKINGS

/*===========================================================================*/
#ifdef XPUSH_CONFIG_SCHEDDEPTH_SUPPORT
PKGFUNC XSTATUS XPUSHBOOKER_UpdateScheduleDepthThreshold(_in_ XBOOL brute_force)
{

    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_UpdateScheduleDepthThreshold)
    XSTATUS     stat = X_OK;
    XSTATUS     cat_lock_stat = X_ERROR;
    XCATHANDLE  cat_handle;
    XCLIENT_ID  client_id   = XCLIENT_ILLEGAL_ID;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL ;
    XULONG      num_items   = 0;    /*number of items in the to-do list */
    XTIME       new_schedule_depth_threshold = XTIME_NULL; /* used in this function and will
                                                           * update the global threshold if not equal*/
    XBOOL       found = XFALSE;
    int         i = 0;

    XSIGNUP_OBJ *this;
    this = XSIGNUP_GetThis ();

    cat_handle = this->pvr_cat_todo_handle;

    /*lock psc*/
    if (stat == X_OK)
    {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    }
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
    {
        stat = cat_lock_stat;
    }

    /*check if todo list is full and update scheudle_depth_threshold accordingly */
    if (stat == X_OK)
    {
        stat = XCATALOG_GetNumItems (cat_handle,&num_items);
        XDEBUG_LOW_REPORT_2(0u, "num of items in todo list %d, 0x%x\n",num_items,stat);
    }
    if (stat == X_OK)
    {
       /*if we have more entries then xpush is allowed to book, we set the treshold to
        *the last xpush booking. NOTE: it could be that the list contains more xpush
        *then allowed, in which case we may get redudent results from Crid Resolver,
        *however we need the to-do list to get the best results it can*/
        if (num_items >= XPUSH_MAX_BACKGROUND_TODO_PROGRAMS )
        {
            /* traverse over the catalog in reverse order so that we get the latest events first */
            for (i = (int)(num_items-1); ((i >= 0) && (!found) && (stat == X_OK)) ;i--)
            {
                stat = XCATALOG_GetItem (cat_handle,&prog_handle,i);
                if (stat == X_OK)
                {
                    stat = XCATALOG_GetPropNumber(cat_handle,
                        prog_handle, E_XCATALOG_PROP_BOOKING_CLIENT_ID, &client_id);
                }
                if (stat == X_OK)
                {
                    /* break if this is an XPUSH booked program */
                    if (client_id == this->pvr_client_id)
                    {
                        found = XTRUE; /* break from loop */
                    }
                }
            }

            /* set the threshold to the latest xpush item in todo list. Beyond this
            * start time, there is no need to search for resolutions as these will
            * be deleted anyway. If there are no xpush bookings in the todo list,
            * set the threshold to current time. CRID resolver will search only
            * the next hour in this case. NOTE: maybe we shall ask the CRID Resolver
            * implementation that in such case, all resolutions (apart from push) will
            * be suspended
            */
            if (stat == X_OK)
            {
                if (found)
                {
                    stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,
                        E_XCATALOG_PROP_START_TIME,&(new_schedule_depth_threshold.time));
                }
                else /* no xpush programs in todo list */
                {
                    stat = TDATE_GetCurrent(&new_schedule_depth_threshold);
                    XDEBUG_LOW_REPORT_0(0u, "no xpush bookings in todo list. update according to current time");
                }
            }
        } /*num_items >= XPUSH_MAX_BACKGROUND_TODO_PROGRAMS*/

        else {} /* new_schedule_depth_threshold is set to the maximum */

    } /* stat == X_OK*/

    if (stat == X_OK)
    {
        stat = XPUSHBOOKER_SetScheduleDepthThreshold (new_schedule_depth_threshold,brute_force);
    }

    /*unlock psc*/
    if (cat_lock_stat == X_OK)
    {
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    }
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
    {
        stat = cat_lock_stat;
    }

    return (stat);
}


/*===========================================================================*/
PRVFUNC XSTATUS XPUSHBOOKER_SetScheduleDepthThreshold(
                                _in_ XTIME new_schedule_depth_threshold,
                                _in_ XBOOL brute_force)
    /*!<
    \Description: Set the schedule depth threshold only if it needs to be updated.
    \Parameters:
    \- new_schedule_depth_threshold - schedule depth to set
    \- brute_force - update the threshold regardless if the updated value is the
    same as the existing threshold. This is done as a defensive code for possible
    race conditions.
    \Returns:
    \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_SetScheduleDepthThreshold)
    XSTATUS stat         = X_OK;
    XSTATUS cridres_stat = X_OK;
#ifdef XPUSH_CONFIG_DEBUG_ON
    XCHAR   schedule_depth_threshold_str [TIME_STR_SIZE];
#endif /*XPUSH_CONFIG_DEBUG_ON*/

    if (!brute_force)
    {
        if (TDATE_Compare(schedule_depth_threshold,new_schedule_depth_threshold) != 0)
        {
            schedule_depth_threshold = new_schedule_depth_threshold;
            cridres_stat = CRIDRES_SetScheduleDepthThreshold(schedule_depth_threshold);
            stat = X_OK; /* ignore errors as we have nothing to do*/
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u, "no need to update schedule depth threshold...\n");
        }
    }
    else
    {
        schedule_depth_threshold = new_schedule_depth_threshold;
        cridres_stat = CRIDRES_SetScheduleDepthThreshold(schedule_depth_threshold);
        stat = X_OK; /* ignore errors as we have nothing to do*/
    }

#ifdef XPUSH_CONFIG_DEBUG_ON
    TYPE2STR_Xtime (schedule_depth_threshold,schedule_depth_threshold_str);
    XDEBUG_LOW_REPORT_2(0u, "schedule depth threshold: [%s] 0x%x\n",schedule_depth_threshold_str,cridres_stat);
#endif /*XPUSH_CONFIG_DEBUG_ON*/
    return stat;
}
#endif /*XPUSH_CONFIG_SCHEDDEPTH_SUPPORT*/

/*===========================================================================*/
PKGFUNC XSTATUS XPUSHBOOKER_MakeSpaceinToDo(_in_ XULONG max_todo_size)
{
    XSTATUS stat=X_OK;
    XSIGNUP_OBJ* this;
    XSTATUS cat_lock_stat=X_ERROR;
    XCATHANDLE cat_handle;
    XSTATUS signup_lock_stat=X_ERROR;
    XSIGNUP_LIST_HANDLE signup_list_handle;

    this=XSIGNUP_GetThis ();
    cat_handle=this->pvr_cat_todo_handle;
    signup_list_handle = this->internal_signup_handle;

    /* lock signup */
    if (stat==X_OK){
        signup_lock_stat=XSIGNUP_WriteLock (signup_list_handle);
    }
    if ((signup_lock_stat != X_OK)&&(stat==X_OK)){
        stat=signup_lock_stat;
    }
    /*lock psc*/
    if (stat==X_OK){
        cat_lock_stat=XCATALOG_Lock (cat_handle);
    }
    if ((cat_lock_stat !=X_OK)&&(stat==X_OK)){
        stat=cat_lock_stat;
    }

    /* Shlomo sanders @NDS added originally this function.
     * Here we check we have enough space in to-do list. Since this is called for manual
     * recording only, we don't need to check that sems has enough space, so we don't need
     * to call limit push too. In future it is probably better to have limit check one function
     * which will include limit push too*/

    /* do the work */
    if (stat == X_OK) {
        stat=XPUSHBOOKER_LimitCheck (signup_list_handle,max_todo_size);
    }

    /*unlock psc*/
    if (cat_lock_stat==X_OK){
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    }
    if ((cat_lock_stat !=X_OK)&&(stat==X_OK)){
        stat=cat_lock_stat;
    }
    /*unlock signup*/
    if (signup_lock_stat==X_OK){
        signup_lock_stat=XSIGNUP_WriteUnlock (signup_list_handle);
    }
    if ((signup_lock_stat !=X_OK)&&(stat==X_OK)){
        stat=signup_lock_stat;
    }
    return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHBOOKER_LimitPush (XSIGNUP_LIST_HANDLE signup_list_handle){
/*!<
  \Description: limit amount of xpush future PUSH programs
  \Parameters:
  \signup_list_handle-signup view
  \Returns:
\*---------------------------------------------------------------------------*/



    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_LimitPush)
    XSTATUS stat=X_OK;


    XCATHANDLE cat_handle;          /*catalog handle*/
    XPROGHANDLE prog_handle;        /*program handle*/
    XULONG i;                       /*loop counter*/
    XULONG num=0;                   /*amount of programs in psc view*/
    int counter=0;                  /*counter for limit*/
    XBOOL is_future;                /*is future event*/
    XBOOL is_push;                  /*if it is a PUSH event, it does not count in the TODO list */
    F_XBOOKING_TYPE  booking_type;  /*booking type */
    XEVENT_STATUS ev_status;        /*event status*/
    XSIGNUP_HANDLE signup_handle;   /*signup handle of program to be deleted*/
    XLOCATOR_EVENT event_ref;       /*deleted event locator*/
    XTIME       start_time = {0,0}; /*deleted event starts time*/
    XPUSH_UCRID ucrid;              /*deleted event ucrid*/
    XDATA data;                     /*to get locator*/
    XSIGNUP_OBJ *this;              /*this object*/
    XULONG prop_value;
#ifdef XTVSER_DAI_BDL_DELIVERY
    XBOOL is_strategy_bdl  = XFALSE;
#endif

    this=XSIGNUP_GetThis ();
    /*since we want just xpush programs to be counted*/
    cat_handle=this->pvr_xpush_client_handle;

    /*count how many programs*/
    stat=XCATALOG_GetNumItems (cat_handle,&num);

    if (stat==X_OK){
        /*loop from end to begin !!!!MUST DELETE OR CHANGE*/
        for (i=0;i<num;i++){
            is_future=XFALSE;
            is_push=XFALSE;
            booking_type=0;
            stat=XCATALOG_GetItem (cat_handle,&prog_handle,i);
            /*get event status*/
            if (stat==X_OK){
                stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,&prop_value);
                if(stat==X_OK)
                    ev_status = (XEVENT_STATUS)prop_value;
            }
            if (stat==X_OK){
                if  (((ev_status==E_XEVENT_STAT_RECORD)||(ev_status==E_XEVENT_STAT_REMIND))){
                    is_future=XTRUE;
                }
                else {
                    is_future=XFALSE;
                }
            }
            /*get signup handle*/
            if (stat==X_OK){
                stat=XSIGNUP_GetCatalogSignupHandle (cat_handle,prog_handle,&signup_handle);
            }
            if (stat==X_OK){
                stat=XSIGNUP_DB_CheckHandle (signup_handle);
            }
            if (stat == X_OK) {
                stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,E_XCATALOG_PROP_BOOKING_TYPE, &prop_value);
                if(stat==X_OK) {
                    booking_type = (F_XBOOKING_TYPE)prop_value;
#ifdef XTVSER_DAI_BDL_DELIVERY
                    stat = XCATALOG_GetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_BDL,&is_strategy_bdl);
#endif
                }
            }
            /*if in sems increase counter-if future and push*/
#ifdef XTVSER_DAI_BDL_DELIVERY
            if ((stat==X_OK)&&(is_future==XTRUE)&&(booking_type & F_XBOOKING_TYPE_PUSH)&&(is_strategy_bdl == XFALSE)){ /*excluding the BDL events*/
#else
            if ((stat==X_OK)&&(is_future==XTRUE)&&(booking_type & F_XBOOKING_TYPE_PUSH)){
#endif
                counter++;
                /*if beyond max,notify cridres and delete*/
                if (counter> XPUSH_MAX_PUSH_PROGRAMS){
                    data.data=(XUCHAR*)&event_ref;
                    data.length=sizeof(event_ref);
                    stat=XCATALOG_GetPropData (cat_handle,prog_handle,E_XCATALOG_PROP_LOCATOR_EVENT,&data);
                    if(stat==X_OK){
                        start_time.milli=0;
                        stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME,&(start_time.time));
                    }
                    if(stat==X_OK){
                        stat=XSIGNUP_GetCatalogUcrid (cat_handle,prog_handle,&ucrid);
                    }
                    /*[YS@NDS, 20/03/06] Call locatorCancelled for NO_UCRID events as well. In this
                    * case Crid Reslover shall flush only the root_id in the given time slot. */
                    if (stat == X_OK)
                    {
                        stat=CRIDRES_LocatorDelete (signup_handle,ucrid,&event_ref,&start_time );
                        XDEBUG_LOW_REPORT_2(0u, "Called CRIDRES_LocatorDelete for ucrid =%d,stat:0x%x\n",ucrid,stat);
                        stat = X_OK; /* ignore errors from cridres */
                    }
                    if (stat==X_OK){
                        stat=this->table.del_prog_by_reason_func (cat_handle,prog_handle,E_XSIGNUP_DELETION_REASON_OVER_LIMIT);
                    }
                    XDEBUG_LOW_REPORT_5(0u, "[%d,%d]%d,ucrid=%d,0x%x\n",signup_handle.id,signup_handle.row,prog_handle,ucrid,stat);
                }/*beyond max*/
            }/*if is future and push*/
            if (stat==E_XSIGNUP_INVALID_HANDLE){
                XDEBUG_HIGH_REPORT_1(0u, "not xpush:%d\n",prog_handle);
                stat=X_OK;
            }
        }/*loop*/
        XDEBUG_LOW_REPORT_2(0u, "%d total XPUSH items, %d push items", num, counter);
    }/*if stat*/
    return stat;
}

#ifdef XTVSER_DAI_BDL_DELIVERY
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHBOOKER_FindLargestDeletableItemFromCatalog (_in_ XCATHANDLE cat_handle, _out_ XPROGHANDLE *prog_handle_to_delete, _out_ XBOOL *item_found){
/*!<
  \Description: Finding the largest A/V content recorded with non-keep flag set for catalog removal on max bookings reached.
  \Parameters: _in_ cat_handle,  _out_ item_found, _out_ catalog_item
  \Returns: stat
\*---------------------------------------------------------------------------*/
    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_FindLargestDeletableItemFromCatalog)
    XSTATUS stat=X_OK;
    XPROGHANDLE prog_handle;        /*program handle*/
    XULONG i;                       /*loop counter*/
    XULONG num=0;                   /*amount of programs in psc view*/
    XULONG duration_real=0;
    XBOOL is_keep  = XFALSE;
    XULONG max_size=0;
    XBOOL is_strategy_bdl  = XFALSE;

    /*count how many programs*/
    stat=XCATALOG_GetNumItems (cat_handle,&num);

    /* finding the largest A/V content recorded with non-keep flag set for catalog removal on max bookings reached.*/
    if (stat==X_OK){
        for (i=0;i<num;i++){
            stat=XCATALOG_GetItem (cat_handle,&prog_handle,i);
            if (stat==X_OK){
                stat = XCATALOG_GetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_BDL,&is_strategy_bdl);
                if (stat==X_OK && is_strategy_bdl == XTRUE){
                    stat = XCATALOG_GetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_KEEP,&is_keep);
                    if (stat==X_OK && is_keep == XFALSE){
                        stat=XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_DURATION_REAL,(XULONG *)&duration_real);
                        if (stat==X_OK){
                            if (duration_real > max_size) {
                                max_size = duration_real;
                                *prog_handle_to_delete = prog_handle;
                                *item_found = XTRUE;
                            }
                        }
                    }
                }
            }
        }
    }

    return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHBOOKER_LimitBDL (XSIGNUP_LIST_HANDLE signup_list_handle){
/*!<
  \Description: limit amount of xpush future BDL programs
  \Parameters:
  \signup_list_handle-signup view
  \Returns: stat
\*---------------------------------------------------------------------------*/

    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_LimitBDL)
    XSTATUS stat=X_OK;

    XCATHANDLE cat_handle;          /*catalog handle*/
    XPROGHANDLE prog_handle;        /*program handle*/
    XULONG i;                       /*loop counter*/
    XULONG num=0;                   /*amount of programs in psc view*/
    int counter=0;                  /*counter for limit*/
    XSIGNUP_HANDLE signup_handle;   /*signup handle of program to be deleted*/
    XLOCATOR_EVENT event_ref;       /*deleted event locator*/
    XTIME       start_time = {0,0}; /*deleted event starts time*/
    XPUSH_UCRID ucrid;              /*deleted event ucrid*/
    XDATA data;                     /*to get locator*/
    XSIGNUP_OBJ *this;              /*this object*/
    XPROGHANDLE prog_handle_to_delete = 0;
    XPROGHANDLE prog_handle_with_latest_booking_time = 0;
    XBOOL is_strategy_bdl  = XFALSE;
    XBOOL item_found  = XFALSE;
    XULONG booking_time = 0;
    XULONG max_booking_time = 0;

    this=XSIGNUP_GetThis ();
    /*since we want just xpush programs to be counted*/
    cat_handle=this->pvr_xpush_client_handle;

    /*count how many programs*/
    stat=XCATALOG_GetNumItems (cat_handle,&num);
    if (stat==X_OK){
       for (i=0;i<num;i++){
            stat=XCATALOG_GetItem (cat_handle,&prog_handle,i);
            /*get signup handle*/
            if (stat==X_OK){
                stat=XSIGNUP_GetCatalogSignupHandle (cat_handle,prog_handle,&signup_handle);
            }
            if (stat==X_OK){
                stat=XSIGNUP_DB_CheckHandle (signup_handle);
            }
            if (stat == X_OK) {
                stat = XCATALOG_GetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_BDL,&is_strategy_bdl);
            }
            /* increase counter-if it is BDL */
            if ((stat==X_OK)&&(is_strategy_bdl==XTRUE)){
                counter++;
                /* to get the latest booked catalog item to delete it later if it crosses the max limit */
                stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_TIME, &booking_time);
                if (booking_time > max_booking_time) {
                    max_booking_time = booking_time;
                    prog_handle_with_latest_booking_time = prog_handle;
                }

                /*  1. if beyond max-1, then continue with booking and delete the catalog entry based on the deletion criteria.
                     2. if not able to delete from catalog because of non availability of deletable assets then mark it as booking failure on next booking.
                     3. On booking failure, avoid the booking by deleting it from catalog and notify cridres to delete it from Matching Event List
                        & update Temporary List about failed booking state*/

               if (counter > XPUSH_MAX_BDL_PROGRAMS - 1){
                    /* If the counter is XPUSH_MAX_BDL_PROGRAMS, allow booking for this and try to delete the largest deletable item from catalog*/
                    stat = XPUSHBOOKER_FindLargestDeletableItemFromCatalog (cat_handle, &prog_handle_to_delete, &item_found);
                    XDEBUG_LOW_REPORT_4(0u, "item_found = %d, cat_handle = %d, prog_handle =0x%x, stat = 0x%x\n",item_found, cat_handle, prog_handle_to_delete, stat);
                    if (item_found == XTRUE){
                        /* deleting the largest A/V content recorded with non-keep flag set */
                        stat=this->table.del_prog_by_reason_func (cat_handle, prog_handle_to_delete, E_XSIGNUP_DELETION_REASON_OVER_LIMIT);
                        XDEBUG_LOW_REPORT_4(0u, "[%d,%d]%d,0x%x\n",signup_handle.id,signup_handle.row,prog_handle_to_delete,stat);
                    }
                    else{
                        /* If a deletable item not found in catalog, then allow the XPUSH_MAX_BDL_PROGRAMS+1 entry inside this loop to Delete the booking*/
                        if (counter > XPUSH_MAX_BDL_PROGRAMS) {
                            data.data=(XUCHAR*)&event_ref;
                            data.length=sizeof(event_ref);
                            stat=XCATALOG_GetPropData (cat_handle,prog_handle_with_latest_booking_time,E_XCATALOG_PROP_LOCATOR_EVENT,&data);
                            if(stat==X_OK){
                                start_time.milli=0;
                                stat=XCATALOG_GetPropNumber (cat_handle,prog_handle_with_latest_booking_time,E_XCATALOG_PROP_START_TIME,&(start_time.time));
                            }
                            if(stat==X_OK){
                                stat=XSIGNUP_GetCatalogUcrid (cat_handle,prog_handle_with_latest_booking_time,&ucrid);
                            }
                            if (stat == X_OK){
                                /* deleting to avoid the booking of events when no. of bookings crosses XPUSH_MAX_BDL_PROGRAMS */ 
                                stat=this->table.del_prog_by_reason_func (cat_handle,prog_handle_with_latest_booking_time,E_XSIGNUP_DELETION_REASON_OVER_LIMIT);
                                XDEBUG_LOW_REPORT_5(0u, "[%d,%d]%d,ucrid=%d,0x%x\n",signup_handle.id,signup_handle.row,prog_handle_with_latest_booking_time,ucrid,stat);
                                if (stat == X_OK) {
                                    counter --;
                                    /* Notifying it to CRIDRES to delete it from Matching Event Store and mark it as booking failed in Temporary List */
                                    stat=CRIDRES_LocatorDelete (signup_handle,ucrid,&event_ref,&start_time );
                                    XDEBUG_LOW_REPORT_2(0u, "Called CRIDRES_LocatorDelete for ucrid =%d,stat:0x%x\n",ucrid,stat);
                                    stat = X_OK; /* ignore errors from cridres */
                                }
                            }
                        }
                    }
                }
            }
            if (stat==E_XSIGNUP_INVALID_HANDLE){
                XDEBUG_HIGH_REPORT_1(0u, "not xpush:%d\n",prog_handle);
                stat=X_OK;
            }
       }
    }
    XDEBUG_LOW_REPORT_2(0u, "%d total Catalog items, %d BDL items", num, counter);
    return stat;
}
#endif

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHBOOKER_LimitCheck (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                        _in_ XULONG              max_todo_size)
/*!<
  \Description: limit amount of xpush programs in TODO list
  \Parameters:
    \-signup_list_handle-signup view
    \-max_todo_size - the maximum size of the todo list after calling this function
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_LimitCheck)
    XSTATUS stat=X_OK;


    XCATHANDLE cat_handle;          /*catalog handle*/
    XPROGHANDLE prog_handle;        /*program handle*/
    long i;                         /*loop counter*/
    XULONG num=0;                   /*amount of programs in psc view*/
    XBOOL is_future=XTRUE;          /*is future event*/
    XBOOL is_manrec=XFALSE;         /*is manrec*/
    XCLIENT_ID client_id = XCLIENT_ILLEGAL_ID;           /*client id of program */
    XEVENT_STATUS ev_status;        /*event status*/
    XSIGNUP_HANDLE signup_handle;   /*signup handle of program to be deleted*/
    XLOCATOR_EVENT event_ref;       /*deleted event locator*/
    XTIME start_time = {0,0};       /*deleted event starts time*/
    XPUSH_UCRID ucrid;              /*deleted event ucrid*/
    XDATA data;                     /*to get locator*/
    XSIGNUP_OBJ *this;              /*this object*/
    int need_to_delete;             /* how many events I need to delete */
    int over_size = 0;              /* how many events I need to delete at start      */
    XSTATUS change_stat = X_ERROR;  /* for SetChangesLoop */
    XULONG prop_value;

    this=XSIGNUP_GetThis ();

    /* Look at TODO list only. Include disappeared items!! */
    cat_handle=this->pvr_cat_todo_handle;

    /* I always want to leave room in the TODO list for 1 program */
    /* first count total items in todo list. If < 100, then I am done. If >=100, decide how many items I have to delete */
    stat=XCATALOG_GetNumItems (cat_handle,&num);
    if (stat == X_OK)
    {
        if (num < XPUSH_MAX_TODO_PROGRAMS)
        {
            XDEBUG_LOW_REPORT_3(0u, "Nothing to do: stat=%d, num=%d max_todo_size=%d", stat, num, max_todo_size);
        }
        else
        {
            need_to_delete = (int)(num - max_todo_size);
            over_size = need_to_delete;
            XDEBUG_LOW_REPORT_2(0u, "need_to_delete=%d max_todo_size=%d\n", need_to_delete,max_todo_size);

            /* use SetChangesLoop because after MANREC_Resolve, we may have to delete many events */
            if (stat ==  X_OK)
                change_stat = CATALOG_SetChangesLoop (XTRUE);
            if ((change_stat != X_OK) && (stat == X_OK))
                stat = change_stat;

            if (stat==X_OK){
                /* traverse the catalog in reverse order so that we delete the latest events first */
                for (i=(long)(num - 1);need_to_delete > 0 && i>=0 ;i--){
                    is_future=XFALSE;
                    is_manrec=XFALSE;
                    stat=XCATALOG_GetItem (cat_handle,&prog_handle,i);
                    if (stat == X_OK) {
                        stat = XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_BOOKING_CLIENT_ID, &client_id);
                    }
                    /* skip if this is not an XPUSH booked program */
                    if (client_id != this->pvr_client_id)
                    {
                        continue;
                    }
                    if (stat==X_OK){
                        stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,&prop_value);
                    }
                    /*is future*/
                    if (stat==X_OK){
                        ev_status = (XEVENT_STATUS)prop_value;
                        if  ((ev_status==E_XEVENT_STAT_RECORD)||(ev_status==E_XEVENT_STAT_REMIND)){
                            is_future=XTRUE;
                        }
                        else {
                            is_future=XFALSE;
                        }
                    }
                    /*get signup handle*/
                    if (stat==X_OK){
                        stat=XSIGNUP_GetCatalogSignupHandle (cat_handle,prog_handle,&signup_handle);
                    }
                    if (stat==X_OK){
                        stat=XSIGNUP_DB_CheckHandle (signup_handle);
                    }
                    /*Did I find a candidate to delete? */
                    if ((stat==X_OK)&& (is_future==XTRUE)){
                        /* if manual recording, tell MANREC that it needs to be rebooked when space is available */
#ifdef XPUSH_CONFIG_MANREC
                        if (stat==X_OK){
                            stat=MANREC_IsManrec (signup_list_handle,signup_handle,&is_manrec);
                        }
                        if ((stat==X_OK)&&(is_manrec == XTRUE)){
                            stat = MANREC_RebookManRec (signup_list_handle, signup_handle, cat_handle, prog_handle);
                        }
#endif /*XPUSH_CONFIG_MANREC*/
                        if ((stat == X_OK) && (is_manrec == XFALSE)){
                            /* if not manual, notify cridres */
                            data.data=(XUCHAR*)&event_ref;
                            data.length=sizeof(event_ref);
                            stat=XCATALOG_GetPropData (cat_handle,prog_handle,E_XCATALOG_PROP_LOCATOR_EVENT,&data);
                            if(stat==X_OK){
                                start_time.milli=0;
                                stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME,&(start_time.time));
                            }
                            if(stat==X_OK){
                                stat=XSIGNUP_GetCatalogUcrid (cat_handle,prog_handle,&ucrid);
                            }
                            /*[YS@NDS, 20/03/06] Call locatorCancelled for NO_UCRID events as well. In this
                            * case Crid Reslover shall flush only the root_id in the given time slot. */
                            if (stat == X_OK)
                            {
                                stat=CRIDRES_LocatorDelete (signup_handle,ucrid,&event_ref,&start_time );
                                XDEBUG_LOW_REPORT_2(0u, "Called CRIDRES_LocatorDelete for ucrid =%d,stat:0x%x\n",ucrid,stat);

                                stat = X_OK; /* ignore errors from cridres */
                            }
                        }
                        /* whether manual or not, delete the event */
                        if (stat==X_OK){
                            stat=this->table.del_prog_by_reason_func (cat_handle,prog_handle,E_XSIGNUP_DELETION_REASON_OVER_LIMIT);
                        }
                        if (stat == X_OK){
                            need_to_delete--;
                        }
                        XDEBUG_LOW_REPORT_5(0u, "[%d,%d]%d,ucrid=%d,0x%x\n",signup_handle.id,signup_handle.row,prog_handle,ucrid,stat);
                    }/*if is future*/
                    if (stat==E_XSIGNUP_INVALID_HANDLE){
                        XDEBUG_HIGH_REPORT_1(0u, "not xpush:%d\n",prog_handle);
                        stat=X_OK;
                    }
                }/*loop*/
            }/*if stat*/
            if (stat == X_OK)
                stat = CATALOG_ChangeLoopCommit (cat_handle);
            if (change_stat == X_OK)
                change_stat = CATALOG_SetChangesLoop (XFALSE);
            if ((change_stat != X_OK) && (stat == X_OK))
                stat = change_stat;

                /* check about return error statuses*/
            if (stat == X_OK)
            {
                if ((need_to_delete == over_size) && (over_size>0))
                {
                stat = W_XSIGNUP_CANT_DEL;
                    XDEBUG_LOW_REPORT_0(0u, "There are no recurring bookings that can be deleted\n");
                }
                else if (need_to_delete > 0)
                {
                    stat = W_XSIGNUP_OVER_SIZE;
                    XDEBUG_LOW_REPORT_1(0u, "The list is still not at the level requested. Still need to delete = %d\n", need_to_delete);
                }

            } /*  num >= max_todo_size */
        }
#ifdef XPUSH_CONFIG_SCHEDDEPTH_SUPPORT
        /*set schedule depth threshold */
        if (stat == X_OK)
        {
            stat = XPUSHBOOKER_UpdateScheduleDepthThreshold(XFALSE /*update only if needed*/);
        }
#endif /*XPUSH_CONFIG_SCHEDDEPTH_SUPPORT*/
    } /* stat == X_OK */
    return stat;
}

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_LimitFutureBookings (XSIGNUP_LIST_HANDLE signup_list_handle)
/*!<
\Description: Limit future bookings to avoid cases where more than a MAX defined number
              of XPUSH bookings are monitored by SEMS
\Parameters:
\- signup_list_handle :
\Returns:
\*---------------------------------------------------------------------------*/
{
    XSTATUS stat = X_OK;

    /* limit future regular bookings */
    if (stat == X_OK)
    {
        stat=XPUSHBOOKER_LimitCheck (signup_list_handle,XPUSH_MAX_BACKGROUND_TODO_PROGRAMS);
        /* nothing to do if trimming ToDo list failed */
        if ((stat == W_XSIGNUP_OVER_SIZE) || (stat == W_XSIGNUP_CANT_DEL))
        {
            stat = X_OK;
        }
    }

#ifdef XTVSER_DAI_BDL_DELIVERY
    /* limit BDL future bookings */
    if (stat == X_OK)
    {
        stat = XPUSHBOOKER_LimitBDL(signup_list_handle);
    }
#endif

    /* limit PUSH future bookings */
    if (stat == X_OK)
    {
        stat = XPUSHBOOKER_LimitPush(signup_list_handle);
    }

    return stat;

}

#endif /*XPUSH_CONFIG_LIMIT_FUTURE_BOOKINGS*/
/*---------------------------------------------------------------------------*/
/* [YS@NDS, 08/01/06] Move XPUSH future booked events to history */
PKGFUNC XSTATUS XPUSHBOOKER_RemoveToHistory (_in_ XCATHANDLE cat_handle,
                                         _in_ XPROGHANDLE existing_prog_handle)
/*!<
  \Description: Remove the program to HISTORY.

  According to DI-010:
  The STB software shall persistently store event information about the 50
  user requested bookings most recently changed (i.e., History), meeting the
  following criteria: completed recordings (after end of scheduled recording
  time, whether full or partial), cancelled future bookings (including those
  cancelled by the user during conflict resolution but excluding PUSH or PULL
  bookings deleted or cancelled automatically by the STB software or due to
  over the air commands per CR 35 or CR 77, or where the signup was deleted
  by the user) failed recordings, content that is deleted.

  Currently, XPUSH events that are to be removed to history are:
  1) XPUSH content automatically deleted during disk conflict
  2) XPUSH content automatically deleted since only n recordings are stored
  3) XPUSH content deleted as it failed to record. Will appear as 'NOT RECORDED
     and are explicitly removed there by the PSC.
  4) XPUSH content with deletion policy 'delete if partial' that is partially
     recorded. Will appear as CANCELED, as currently it is not possible to
     set the status to FAILED.
  5) XPUSH content recorded/partial recorded deleted due to signup's deletion
     (implicit/explicit)
  6) XPUSH content delete during tuner conflict. These events are explicitly
     removed to HISTORY (by EPGE), and as there status is CANCELLED they
     are added automatically to the history filter.

     Note: PUSH content is NEVER removed to history.

 \Parameters:
    \- cat_handle : the catalog handle
    \- prog_handle : the program to be moved to HISTORY
 \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_RemoveToHistory)
    XSTATUS        stat          = X_OK;
    XSTATUS        cat_lock_stat = X_ERROR;
    XPROGHANDLE    history_prog_handle = XPROGHANDLE_ILLEGAL; /* program handle for history program */
    XDATA          data;                /* for retrieving the locator         */
    XTIME          start_time = {0,0};  /* removed event starts time          */
    XDURATION      duration;            /* removed event's duration           */
    XLOCATOR_EVENT event_ref;           /* removed event locator              */
    XCATALOG_COPY_PROP_OPTIONS options; /* copy properties policy             */
    XBOOKING_STRATEGY xstrategy;
    XBOOL          is_manual    = XFALSE;
    XRECORD_MAN_FREQUENCY manual_frequency = 0;
    XULONG                prop_value;                      /*read properties*/

#ifdef XTVSER_FEATURE_EMD_SUPPORT
    /*Get the program id from ppvr db*/
    /*Add the entry to ppvr db*/
    XPROGRAM_ID ppvrProgID;
    XULONG noOfEntriesAdded = 1;
#endif
    /* Lock the Catalog */
    if (stat == X_OK)
    {
        cat_lock_stat = XCATALOG_Lock(cat_handle);
    }
    if ( (cat_lock_stat != X_OK) && (stat == X_OK) )
    {
        stat = cat_lock_stat;
    }

    /*
    * Necessary parameter for XCATALOG_AddItem or XCATALOG_AddManualItem
    * Event may be Manual or Schedule
    * 1. Event Locator (XLOCATOR_EVENT).
    * 2. Event Start Time (XTIME).
    * 3. Event Duration (XDURATION).
    * 4. Event Booking Strategy (XBOOKING_STRATEGY).
    * 5. If Event is of manual type then find the frequency of booking (XRECORD_MAN_FREQUENCY).
    */

    if  (stat == X_OK)
    {
        /* 1. Event Locator (XLOCATOR_EVENT).*/
        if (stat == X_OK)
        {
            data.data=(XUCHAR*)&event_ref;
            data.length=sizeof(event_ref);
            memset(&event_ref, '\0', sizeof(XLOCATOR_EVENT));
            stat=XCATALOG_GetPropData (cat_handle,existing_prog_handle,
                E_XCATALOG_PROP_LOCATOR_EVENT,&data);
        }

        /* 2. Event Start Time (XTIME).*/
        if(stat == X_OK)
        {
            memset(&start_time, '\0', sizeof(XTIME));
            stat = XCATALOG_GetPropNumber (cat_handle,existing_prog_handle,
                E_XCATALOG_PROP_START_TIME,&(start_time.time));
        }

        /* 3. Event Duration (XDURATION). */
        if(stat == X_OK)
        {
            stat = XCATALOG_GetPropNumber (cat_handle,existing_prog_handle,
                E_XCATALOG_PROP_DURATION,(XULONG*)(&(duration)));
        }

        /* 4. Event Booking Strategy (XBOOKING_STRATEGY) */
        xstrategy = F_XBOOKING_STRATEGY_NONE;

        /* 5. If Event is of manual type then find the frequency of booking
        * (XRECORD_MAN_FREQUENCY).*/
        if(stat == XSTATUS_OK)
        {
            is_manual = XFALSE;
            stat = XCATALOG_GetPropBool(cat_handle, existing_prog_handle, E_XCATALOG_PROP_MANUAL_RECORD, &is_manual);
            if( (stat == X_OK) && (is_manual == XTRUE) )
            {
                stat = XCATALOG_GetPropNumber(cat_handle, existing_prog_handle, E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY, &prop_value);
                if(stat==X_OK)
                    manual_frequency = (F_XBOOKING_TYPE)prop_value;
            }
        }

        /* Add the Item if everything is OK */
        if(stat == XSTATUS_OK)
        {
            if(is_manual == XFALSE)
            {
#ifdef XTVSER_FEATURE_EMD_SUPPORT
            /*Get the program id from ppvr db*/
            /*Add the entry to ppvr db*/

            if (stat == X_OK)
            {
                stat = DBP_GetPlannerProgramID(&ppvrProgID);
            }


            if (stat == X_OK)
                stat=DBP_AddProgram(PVRDB_DB_TYPE_PLANNER,noOfEntriesAdded,&ppvrProgID);


            /*add item*/
            if (stat == X_OK)
            {
                stat = XCATALOG_AddItemEx(cat_handle,ppvrProgID,&history_prog_handle,&event_ref,
                        &start_time,
                        duration,
                        xstrategy);
            }

#else
                stat = XCATALOG_AddItem(cat_handle, &history_prog_handle, &event_ref, &start_time, duration, xstrategy);
#endif
            }
            else
            {
                stat = XCATALOG_AddManualItem(cat_handle,
                    &history_prog_handle,
                    &event_ref,
                    &start_time,
                    duration,
                    xstrategy,
                    manual_frequency);
            }
        }

        /* Initiates changing process of a program. */
        if (stat == X_OK)
        {
            stat=XCATALOG_StartProcess (cat_handle,history_prog_handle);
        }
        /* Finish the process if item was added successfully */
        if (stat == X_OK)
        {
            memset (&options, 0, sizeof(XCATALOG_COPY_PROP_OPTIONS));
            options.action = E_XCATALOG_COPY_PROP_ACTION_HISTORY;
            /* Copy the details of the program into this new content-free entry */
            stat = XCATALOG_CopyProperties(cat_handle,
                existing_prog_handle,
                history_prog_handle,
                options);
        }
        /* deletes the original program from the PSC.
        * Delete appears before setting properties to the history event, as if it
        * the function fails we shall call FinishProcess(XFALSE), without setting the
        * history entry CANCELLED property  */
        if (stat == X_OK)
        {
            /* delete the entry which has content */
            stat = XCATALOG_CommitDeleteItem(cat_handle,existing_prog_handle);
        }
        /* Note, if the returned status is XSTATUS_ASYNCHRONOUS we might have the same
        * locator booked twice for a certain while in the catalog. This shall not be
        * a problem for the booking algorithm as it shall filter out DELETED events.*/
        if (stat == XSTATUS_ASYNCHRONOUS)
        {
            /* Treat an asynchronous return code as synchronous */
            stat = XSTATUS_OK;
        }
        if (stat == X_OK)
        {
            /* Mark the content-free entry as cancelled so it appears in History */
            stat = XCATALOG_SetPropBool(cat_handle, history_prog_handle,
                E_XCATALOG_PROP_CANCELLED,XTRUE);
        }
        if (stat == X_OK)
        {
            /* the EPGE uses E_XCATALOG_PROP_RECORD_REASON to determine how to display the status of cancelled events.
            * So, reset it to 0 in order that it will display 'cancelled'.
            */
            stat = XCATALOG_SetPropNumber(cat_handle, history_prog_handle,
                E_XCATALOG_PROP_RECORD_REASON, E_XREC_ERR_REASON_OK);
        }
        if (stat == X_OK)
        {
            XDEBUG_LOW_REPORT_3(0u, "program handle %d was removed to history. new handle is %d,0x%x\n",
                existing_prog_handle,history_prog_handle,stat);
            stat = XCATALOG_FinishProcess(cat_handle,history_prog_handle,XTRUE);
        }
        else
        {
            XDEBUG_LOW_REPORT_3(0u, "program handle %d was NOT removed to history. new handle is %d,0x%x\n",
                existing_prog_handle,history_prog_handle,stat);
            /* do not update stat as already (stat != X_OK) */
            stat = XCATALOG_FinishProcess (cat_handle,history_prog_handle,XFALSE);
        }
        XDEBUG_LOW_REPORT_1(0u, "FinishProcess 0x%x\n",stat);
    } /* (stat == X_OK) */

    /* Unlock the Catalog */
    if (cat_lock_stat == X_OK)
    {
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    }
    if ( (cat_lock_stat != X_OK) && (stat == X_OK) )
    {
        stat = cat_lock_stat;
    }
    return stat;
}

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
PKGFUNC XSTATUS XPUSHBOOKER_HandleCSEEvent( _in_ XSIGNUP_LIST_HANDLE signup_list_handle, _in_ XSIGNUP_HANDLE signup_handle, _in_ XCATHANDLE cat_handle, _in_ XRESOLVE_INFO *info, _out_ XBOOL *to_continue, _out_ E_XSIGNUP_REJECTION_REASON *reject_reason )
{
  XDEBUG_DEFINE_FUNC( XPUSHBOOKER_HandleCSEEvent )
  XSTATUS stat = X_OK;
  XUCHAR crid_buf[CRID_BUF_DB_SIZE];                    /*crid for debug-need to include expiury date*/

  XDEBUG_LOW_REPORT_0( 0u, "PRIME::XPUSHBOOKER_HandleCSEEvent[ENTER]: \n" );

  F_XBOOKING_TYPE type               = F_XBOOKING_TYPE_UNDEF;
  F_XBOOKING_TYPE event_booking_type = F_XBOOKING_TYPE_UNDEF;
  XULONG          PlannerFlag;
  XULONG          signup_PlannerFlag;

  if( to_continue == NULL )
  {
    XERR_RAISE( stat, XSTATUS_INVALID_PARAMS );
  }

  *to_continue = XTRUE;
  stat         = XSIGNUP_GetPropString( signup_list_handle, signup_handle, E_XSIGNUP_PROP_CRID, crid_buf );

  if( strncmp( (char *) &crid_buf[0], CRID_CSE_RECORD_PREFIX, strlen( CRID_CSE_RECORD_PREFIX ) ) != 0 )
  {
    *to_continue = XTRUE;
    return ( stat );
  }

  if( ( stat == X_OK ) && ( *to_continue == XTRUE ) )
  {
    stat = XPUSHBOOKER_CheckFlags( signup_list_handle, signup_handle, to_continue );

    if( !( *to_continue ) )
    {
      XDEBUG_LOW_REPORT_0( 0u, "PRIME:: XPUSHDEF_ProcessCrid: Failed \n" );
      *reject_reason = E_XSIGNUP_REJECTION_REASON_CRID_FLAGS;
    }
  }

  if( ( stat == X_OK ) && ( *to_continue == XTRUE ) )
  {
    XPUSH_CONTENT_REF content_ref;
    XPUSH_EVENT_DATA  event_data;                       /*event meta data*/

    stat = XPUSHUTIL_MakeContentRefFromContentInfo( &( info->result ), XPUSH_RESULT_FIRST_LOCATOR, &content_ref );

    if( stat == X_OK )
    {
      memset( &event_data, 0, sizeof( XPUSH_EVENT_DATA ) );
      stat = XPUSHBOOKER_CreateEventInfo( info, XPUSH_RESULT_FIRST_LOCATOR, &event_data );
    }

    if( stat == X_OK )
    {
      XSTATUS                       cat_lock_stat = X_ERROR;                /*lock status*/
      MW_EVENT_REF                  mw_ev;                              /*middleware event ref*/
      XBOOL                         valid_event_id = 0;                 /*is event valid, when converting locator*/
      XLOCATOR_EVENT                loc_ev;                             /*locator event*/
      XPROGHANDLE                   new_prog_handle = XPROGHANDLE_ILLEGAL; /*old prog handle*/
      XULONG                        prop_value;                      /*read properties*/
      XBOOKING_STRATEGY             strategy = 0;                   /*strategy*/
      XSIGNUP_GET_SERVICE_INFO_FUNC func;       /*callback func to get LCN and channel name*/
      XSIGNUP_SERVICE_INFO          manrec_service_info;
      XSIGNUP_OBJ *                 this;   /*XSIGNUP object*/
      XDURATION                     duration;                                                               /* event's duration  */

      if( stat == X_OK )
      {
        cat_lock_stat = XCATALOG_Lock( cat_handle );
      }

      if( ( cat_lock_stat != X_OK ) && ( stat == X_OK ) )
      {
        XDEBUG_LOW_REPORT_0( 0u, "PRIME::XPUSHBOOKER_HandleCSEEvent: Catalog lock failed\n" );
        stat = cat_lock_stat;
      }

      /*get event locator*/
      if( stat == X_OK )
      {
        memset( &mw_ev, 0, sizeof( MW_EVENT_REF ) );
        stat = XMW_LOCATOR_ReadEvent( &content_ref.locator, &valid_event_id, &mw_ev );
      }

      /*get strategy*/
      if( stat == X_OK )
      {
        stat = XSIGNUP_GetPropNumberInternal( signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_STRATEGY, &prop_value );

        if( stat == X_OK )
        {
          strategy = (XBOOKING_STRATEGY) prop_value;
        }
      }
      else
      {
        XDEBUG_LOW_REPORT_0( 0u, "PRIME::XPUSHBOOKER_HandleCSEEvent: XMW_LOCATOR_ReadEvent failed\n" );
      }

      duration = ( event_data.duration );
      // CRID resolver has converted to milliseconds , should not convert it again , so the following code commented
      // duration = duration * MILI_PER_SEC;

      if( stat == X_OK )
      {
        stat = XMW_LOCATOR_EVENT_Make( valid_event_id, mw_ev, &loc_ev );
      }

      if( stat == X_OK )
      {
          /* shlomo added - check to see if already booked. */
          stat = XCATALOG_FindByRef( cat_handle, &new_prog_handle, &loc_ev, &event_data.start_time );
      }

      if( stat == X_OK )
      {
        stat = XCATALOG_GetPropNumber( cat_handle, new_prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, &event_booking_type );

        if( stat == X_OK )
        {
          event_booking_type = event_booking_type | F_XBOOKING_TYPE_CSER;
          stat               = XCATALOG_SetPropNumber( cat_handle, new_prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, event_booking_type );
        }

        if( stat == X_OK )
        {
          stat = XCATALOG_GetPropNumber( cat_handle, new_prog_handle, E_XCATALOG_PROP_PLANNER_FLAGS, &PlannerFlag );
        }

        if( stat == X_OK )
        {
          PlannerFlag = PlannerFlag | F_XPLANNER_FLAGS_CSER;
          stat        = XCATALOG_SetPropNumber( cat_handle, new_prog_handle, E_XCATALOG_PROP_PLANNER_FLAGS, PlannerFlag );
        }

        if( stat == X_OK )
        {
          stat = XCATALOG_SetPropBool( cat_handle, new_prog_handle, E_XCATALOG_PROP_IS_ENABLE_GT_USE, XTRUE );
        }

        XDEBUG_LOW_REPORT_0( 0u, "PRIME::XPUSHBOOKER_HandleCSEEvent=> Event was already booked\n" );
      }

      if( stat == XCATALOG_WARN_DIDNT_FIND_BY_REF )
      {
        /* add item */
        stat = XCATALOG_AddItem( cat_handle, &new_prog_handle, &loc_ev, &event_data.start_time, duration, strategy );

        if( stat == X_OK )
        {
            stat = CATALOG_SetPTExpirationTime( cat_handle, new_prog_handle );
        }

        if( stat == X_OK )
        {
            stat = XCATALOG_SetPropNumber( cat_handle, new_prog_handle, E_XCATALOG_PROP_DURATION, duration );
        }

        this = XSIGNUP_GetThis();
        func = this->table.get_service_info_func;

        if( ( stat == X_OK ) && ( func != XNULL ) )
        {
          stat = func( new_prog_handle, &manrec_service_info );

          if( stat == X_OK )
          {
            /* if the service info is available then set it */
            stat = XCATALOG_SetPropNumber( cat_handle, new_prog_handle, E_XCATALOG_PROP_LOGICAL_CHANNEL, manrec_service_info.channel_number );

            if( stat == X_OK )
            {
              stat = XCATALOG_SetPropString( cat_handle, new_prog_handle, E_XCATALOG_PROP_CHANNEL_NAME, manrec_service_info.channel_name );
            }
            else
            {
              XDEBUG_LOW_REPORT_0( 0u, "PRIME::XPUSHBOOKER_HandleCSEEvent: XCATALOG_SetPropNumber logical channel failed\n" );
            }
          }
          else
          {
            XDEBUG_LOW_REPORT_0( 0u, "PRIME::XPUSHBOOKER_HandleCSEEvent: get_service_info_func failed\n" );
          }
        }
        else
        {
          XDEBUG_LOW_REPORT_0( 0u, "PRIME::XPUSHBOOKER_HandleCSEEvent: XCATALOG_SetPropNumber Duration failed\n" );
        }

        /*set properties*/
        if( stat == X_OK )
        {
          // to skip setting the singup handle in catalog event entry, this call is commented;the other properties are set here only
          // stat=XPUSHBOOKER_CopyProps (signup_list_handle,signup_handle,cat_handle,new_prog_handle);
          stat = XCATALOG_SetPropNumber( cat_handle, new_prog_handle, E_XCATALOG_PROP_BOOKING_CLIENT_ID, this->pvr_client_id );
        }

        XDEBUG_LOW_REPORT_2( 0u, "-1-booking client %d 0x%x\n", this->pvr_client_id, stat );

        /*set type*/
        if( stat == X_OK )
        {
          stat = XSIGNUP_GetPropNumberInternal( signup_list_handle, signup_handle, E_XSIGNUP_PROP_TYPE,  &prop_value );
        }

        if( stat == X_OK )
        {
          type = (F_XBOOKING_TYPE)prop_value;
          stat = XCATALOG_SetPropNumber( cat_handle, new_prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, type );
        }

        XDEBUG_LOW_REPORT_2( 0u, "-2-type[0x%x] 0x%x\n", type, stat );

        if( stat == X_OK )
        {
          stat = this->table.copy_props_func( signup_list_handle, signup_handle, cat_handle, new_prog_handle );
        }
        else
        {
          XDEBUG_LOW_REPORT_0( 0u, "PRIME::XPUSHBOOKER_HandleCSEEvent: XCATALOG_SetPropNumber channel name failed\n" );
        }

        if( stat == X_OK )
        {
          stat = XCATALOG_SetPropBool( cat_handle, new_prog_handle, E_XCATALOG_PROP_IS_ENABLE_GT_USE, XTRUE );
        }

        if( stat == X_OK )
        {
          stat = XCATALOG_FinishProcess( cat_handle, new_prog_handle, XTRUE );
        }
        else
        {
          XDEBUG_LOW_REPORT_0( 0u, "PRIME::XPUSHBOOKER_HandleCSEEvent: XPUSHBOOKER_CopyProps failed\n" );
        }

        if( stat != X_OK )
        {
          XDEBUG_LOW_REPORT_0( 0u, "PRIME::XPUSHBOOKER_HandleCSEEvent: XCATALOG_FinishProcess failed\n" );
        }
      }       // stat==XCATALOG_WARN_DIDNT_FIND_BY_REF check ends here

      if( cat_lock_stat == X_OK )
      {
        cat_lock_stat = XCATALOG_Unlock( cat_handle );
      }

      if( ( cat_lock_stat != X_OK ) && ( stat == X_OK ) )
      {
        stat = cat_lock_stat;
      }
    }

    *to_continue = XFALSE;
  }

  XDEBUG_LOW_REPORT_0( 0u, "PRIME::XPUSHBOOKER_HandleCSEEvent[EXIT]: \n" );
  XDEBUG_EXIT_POINT;

  return ( stat );
}
#endif

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHBOOKER_HandleCRIDExpiration(
                                _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                _in_ XSIGNUP_HANDLE      signup_handle,
                                _in_ XCRID_INFO          *crid_info,
                                _out_ XBOOL              *to_continue)
/*!<
\Description: check if the CRID has expired. If so, reject any further bookings
              for this CRID. If CRID has an expiration date, then override
              its previous value in the signup database.
\Parameters:
  \- signup_list_handle : a view to the signup database
  \- signup_handle : a handle to the resolved signup
  \- crid_info : the crid info containing its expiration date
  \- to_continue : XTURE if signup has not expired and we shall continue
                   the booking. otherwise, XFLASE.
\Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XPUSHBOOKER_HandleCRIDExpiration)
    XSTATUS      stat         = X_OK;
    XTIME        current_time = {0,0};
    XLONG        diff = 0;

    *to_continue = XTRUE;

    if (crid_info->exp_time.time != XPUSH_CRID_EXPIRE_DATE_NEVER)
    {
        if (stat == X_OK)
        {
            stat = TDATE_GetCurrent(&current_time);
        }
        if (stat == X_OK)
        {
            diff = TDATE_Diff(current_time,crid_info->exp_time);
            if (diff > 0) /* current_time > crid_info->exp_time */
            {
                XDEBUG_LOW_REPORT_3(0u,"PRIME:: XPUSHBOOKER_HandleCRIDExpiration > diff[%d] CurTime[%d] ExpTime[%d]\n", diff, current_time.time, crid_info->exp_time.time);
                *to_continue = XFALSE;
            }
            stat = XSIGNUP_SetPropNumberInternal (signup_list_handle,signup_handle,
                                E_XSIGNUP_PROP_EXPIRE_TIME,crid_info->exp_time.time);
        }
    } /* CRID has an expiration date */
    XDEBUG_LOW_REPORT_4(0u, "crid expiration: %d, [%d,%d],0x%x\n",
                    *to_continue,signup_handle.id,signup_handle.row,stat);
    return (stat);
}

#ifdef XTVSER_FEATURE_EMD_SUPPORT
PKGFUNC XSTATUS XPUSHBOOKER_PPVR_CheckFlags (XSIGNUP_LIST_HANDLE signup_list_handle,XSIGNUP_HANDLE signup_handle,XBOOL *pTo_continue)
{

        XSTATUS stat=X_OK;
    XULONG is_del;                                               /*is signup going to be deleted*/
    XULONG is_temp;                                              /*is signup temporary*/
    XULONG is_res;
    DBP_XTV_CONTENT_ELEMENT  content_element;
    DBP_XTV_CONTENT_PROPERTY prop_list[3];
    INIT_DBP_XTV_CONTENT_ELEMENT(content_element,prop_list,3)  ;

    DBP_ADD_PROP_TO_RETRIEVE_LIST(content_element,E_XSIGNUP_PACK_PROP_DELETED ,content_element.num_of_properties);
    DBP_ADD_PROP_TO_RETRIEVE_LIST(content_element ,E_XSIGNUP_PACK_PROP_TEMP ,content_element.num_of_properties) ;
    DBP_ADD_PROP_TO_RETRIEVE_LIST(content_element,E_XSIGNUP_PROP_RESOLVE ,content_element.num_of_properties) ;

    stat = SignupGetDataList(signup_list_handle, signup_handle.id, &content_element,NULL);

    if (stat == X_OK)
    {
        stat  = SignupGetIntPropValue( &content_element,E_XSIGNUP_PACK_PROP_DELETED,(XULONG*)&is_del);
        stat |= SignupGetIntPropValue( &content_element,E_XSIGNUP_PACK_PROP_TEMP,(XULONG*)&is_temp);
        stat |= SignupGetIntPropValue( &content_element,E_XSIGNUP_PROP_RESOLVE,(XULONG*)&is_res);
    }
    if (stat == X_OK)
        (*pTo_continue)= ((is_temp==1)||(is_del==1)||(is_res==0))?XFALSE:XTRUE;
    /* code */
    return stat;

}
#endif
/********************************** EOF **********************************************/
