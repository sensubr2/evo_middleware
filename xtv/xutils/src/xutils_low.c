/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  \File       : xutils.c
  \Created    : March 20, 2005 11:16:25
  \Author     : L.Rosin
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  $History: $
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xutils_common.h"
#include "pscser_common.h"
#include "xsetup.h"
#include "xmwinit.h"
#include "xinfo.h"
#include "meta_def.h"
#include "ctlg.h"
#include "xsched.h"
#include "xt_t048.h"
#include "xtv1_037.h"
#include "tdate.h"
#include "type2str.h"
#include "xca.h"
#include "caconvert.h"
#include "ppvman.h"
#include "xutils.h"
#include "xporting.h"
#include "xutils.h"
#include "pvr.h"
#include "play.h"
#include "rcm.h"
#include "tv_core.h"
#include "record.h"
#include "bgtask.h"
#ifdef OPENTV
#include "ocp.h"
#endif /*OPENTV*/
#include "pvr_type2str.h"
#include "xutils_version.h"
#ifdef XTVSER_CONFIG_PDM_ON
    #include "pdmapi.h"
#endif/*XTVSER_CONFIG_PDM_ON*/
#include "xinit_int.h"
#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO
#include "deviceman.h"

#include "xsignup.h"
#include "xpush_common.h"

#endif

/*
#include "record.h"
#include "play.h"
*/
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_VAR(XUTL)
XDEBUG_DEFINE_FILE("XUTILS_LOW", XUTL)

#define UNUSED_ARG(a) { (void)(a);}


#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO
#define XUTIL_DIAGNOSTIC_BUFFER_MIN_LEN 256
#endif

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* local ( NON static ) */
const char *XUTL_VersionString = XTVSER_VERSION_STRING("XUTILS", XUTILS_VERSION);


/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* local ( static ) */
/* ready booleans*/
XDEVMAN_USER_HANDLE XutilsDeviceUser;
XBOOL Psc_time_available = XFALSE;
XBOOL Psc_stream_available = XFALSE;
XBOOL Psc_recording_available = XFALSE;

/*if fatal error occured*/
static XSTATUS Xutil_fatal_stat = X_OK;
static XSTATUS Xutil_fatal_extended_stat = X_OK;
static XUCHAR Xutil_fatal_str [XUTIL_FATAL_ERROR_STRING_MAX_LEN];
static XUCHAR Xutil_initialization_step = 0;
static XBOOL Xutil_in_critical_state = XFALSE;

/* XUTIL Semaphore */
static void* XUTIL_sem = XNULL;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/* local ( static ) */
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
PRVFUNC XSTATUS  XUTIL_Init_Pvr(void);
#endif
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_Init(void)
{
	XDEBUG_DEFINE_FUNC(XUTIL_Init)

	XSTATUS stat = X_OK;
	int res = 0;
#ifdef XDEBUG_CONFIG_RUNTIME_SUPPORT
    stat = XDEBUG_REGISTER(XUTL, XFALSE, NORMAL_DEBUG, XUTL_VersionString, 0);
#else
	stat = XDEBUG_REGISTER(XUTL, XTRUE, NORMAL_DEBUG, XUTL_VersionString, 0);
#endif
	if (stat != XSTATUS_OK) { /* in non-debug */
		stat = X_OK;
		XDEBUG_WARNING_1(0u, "XDEBUG_REGISTER failed (stat = %d)", stat);
	}

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
       if (XUTIL_sem == XNULL)
         {
#endif
#ifndef SEM_DEBUG
	res = X_NDS_OS_CreateSemaphore (&XUTIL_sem,1);
#else
	res = X_NDS_OS_CreateSemaphore (&XUTIL_sem,1,"XUTIL::XUTIL_Sem");
#endif

	if (res != X_NDS_OS_STATUS_OK){
		stat = XSTATUS_NO_SEMAPHORE;
	}
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
     }

     Psc_recording_available = XFALSE;
#endif


	XDEVMAN_AddDevicesUser((XCHAR *)"XUTILS", E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, &XutilsDeviceUser);

	return stat;
}

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
PRVFUNC XSTATUS  XUTIL_Init_Pvr(void)
{

    XDEBUG_DEFINE_FUNC(XUTIL_Init_Pvr)


    if ( Xutil_fatal_stat == XSTATUS_DISK_FAIL ){

        XDEBUG_LOW_REPORT_0(0,"Xutil init status is XSTATUS_DISK_FAIL \n");
        Xutil_fatal_stat = X_OK;
        Xutil_fatal_extended_stat = X_OK;
        Xutil_in_critical_state = XFALSE;
        memset(Xutil_fatal_str,'\0', XUTIL_FATAL_ERROR_STRING_MAX_LEN);
    }
     
    return X_OK;



}
#endif



/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_Term(void)
{
	XDEBUG_DEFINE_FUNC(XUTIL_Term)

	XSTATUS stat = X_OK;

	if(stat == X_OK){
		stat = XDEVMAN_RemoveDevicesUser(XutilsDeviceUser, E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL);
	}	

	return stat;
}

/*===========================================================================*/
PUBFUNC void XUTIL_PrintTimeStamp (XSTRING str, XBOOL start)
{  /* MULTI CLIENT */
#ifdef PSC_DEBUG_ON
    XDEBUG_DEFINE_FUNC(XUTIL_PrintTimeStamp)
    static XULONG counter = 0;
    /*need to check preformance only on box*/
    XLONG ticks = X_NDS_OS_Get_Time_In_Ticks ();
    counter++;
    XDEBUG_HIGH_REPORT_4(0u, "%d>[%s]%d [%d]\n", counter, str, start, ticks);
#endif
	UNUSED_ARG(str)
	UNUSED_ARG(start)
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_Delay(_in_ XULONG delay)
{
    XDEBUG_DEFINE_FUNC(XUTIL_Delay)

    XSTATUS	stat = X_OK;
#if 1
    XTIME	current_time = XTIME_NULL;
#endif
	XULONG	ticks_per_sec = 100;

	XDEBUG_EAPIENTER_1(0u, "delay:%u", delay);

	if( delay > 0 )
	{	/* delay shouid be in millsec units */
		ticks_per_sec = X_NDS_OS_Time_Tick_Per_Sec();
#if 1
		TDATE_GetCurrent( &current_time );
		XDEBUG_HIGH_REPORT_3(0u, "before sleep delay = %d, current_time = %d.%03d", delay, current_time.time, current_time.milli);
#endif
		X_NDS_OS_Time_Delay( ((delay * ticks_per_sec) / MILI_PER_SEC) + 1);
#if 1
		TDATE_GetCurrent( &current_time );
		XDEBUG_HIGH_REPORT_3(0u, "after sleep delay = %d, current_time = %d.%03d", delay, current_time.time, current_time.milli);
#endif
	}

	XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_SetTimeAvailable (void)
{
    XDEBUG_DEFINE_FUNC(XUTIL_SetTimeAvailable)

    XSTATUS stat = X_OK;
    Psc_time_available = XTRUE;
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_IsTimeAvailable (XBOOL *is_init)
{
    XDEBUG_DEFINE_FUNC(XUTIL_IsTimeAvailable)

    XSTATUS stat = X_OK;
    *is_init = XFALSE;
    *is_init = Psc_time_available;
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_SetTuningInfoAvailable (void)
{
    XDEBUG_DEFINE_FUNC(XUTIL_SetTuningInfoAvailable)

    XSTATUS stat = X_OK;
    Psc_stream_available = XTRUE;
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_IsTuningInfoAvailable (XBOOL *is_init)
{
    XDEBUG_DEFINE_FUNC(XUTIL_IsTuningInfoAvailable)

    XSTATUS stat = X_OK;
/*  *is_init = XFALSE; */
    *is_init = Psc_stream_available;
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_SetRecordingAvailable (void)
{
    XDEBUG_DEFINE_FUNC(XUTIL_SetRecordingAvailable)

    XSTATUS stat = X_OK;
    Psc_recording_available = XTRUE;
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_IsRecordingAvailable (XBOOL *is_init)
{
    XDEBUG_DEFINE_FUNC(XUTIL_IsRecordingAvailable)

    XSTATUS stat = X_OK;
    *is_init = XFALSE;
    *is_init = Psc_recording_available;
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_Restart(void)
{
    XDEBUG_DEFINE_FUNC(XUTIL_Restart)

	XSTATUS stat = XSTATUS_OK;

	XDEBUG_EAPIENTER_0(0u, "");
	
	XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_Lock(void)
{
	XDEBUG_DEFINE_FUNC(XUTIL_Lock)

	int res = 0;

	res = X_NDS_OS_RequestSemaphore (XUTIL_sem);

	if (XDEBUG_CHECK_ABORT(res == X_NDS_OS_STATUS_OK))
	{
		return X_OK;
	}
	else
	{
		return X_ERROR;
	}
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_UnLock(void)
{
	XDEBUG_DEFINE_FUNC(XUTIL_UnLock)

	int res = 0;

	res = X_NDS_OS_ReleaseSemaphore (XUTIL_sem);

	if (XDEBUG_CHECK_ABORT(res == X_NDS_OS_STATUS_OK))
	{
		return X_OK;
	}
	else
	{
		return X_ERROR;
	}
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_SetInCriticalState(XBOOL is_critical) // take "critical state" back to xutils
{
	XDEBUG_DEFINE_FUNC(XUTIL_SetInCriticalState)

	Xutil_in_critical_state = is_critical;
	XDEBUG_LOW_REPORT_1(0u, "Critical state is changed to %d",is_critical);

	return X_OK;
}

/*===========================================================================*/
PUBFUNC XBOOL XUTIL_IsInCriticalState(void)
{
	XDEBUG_DEFINE_FUNC(XUTIL_IsInCriticalState)

	return Xutil_in_critical_state;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_SetFatalErrorInfo (XSTATUS status, XSTRING str)
{
    XDEBUG_DEFINE_FUNC(XUTIL_SetFatalErrorInfo)

    XSTATUS stat = X_OK;
    /*same state*/
    if (Xutil_fatal_stat == status)
        return stat;
    /*another fatal error*/
    if ((Xutil_fatal_stat != X_OK) && (status != X_OK)) {
        XDEBUG_ERROR_2(0u, "MORE-FATAL-ERROR:%s [0x%x]\n", str, status);
		
		/*[AG]CQ:783138 The Engine does not understand XTVFS seek error etc but understand XSTATUS_DISK_FAIL 
				hence we overide the older error if we get a DISK FAIL ERROR when XINIT goes to REVERT_LIVE State*/
				if ((status == XSTATUS_DISK_FAIL)&&(Xutil_fatal_stat != status))
					{
					Xutil_fatal_stat = status;
					Xutil_fatal_extended_stat = X_OK;	/* resetting the extended status error everytime fatal error is overwritten */
					if (str != XNULL)
						strncpy ((char*)Xutil_fatal_str, (char*)str, XUTIL_FATAL_ERROR_STRING_MAX_LEN);
						XDEBUG_ERROR_2(0u,"QC:FATAL-ERROR overiding error due to CRITICAL DISK error:%s [0x%x]\n", str, status); 		
					}
        return stat;
    }

    if (status != X_OK) {
        Xutil_fatal_stat = status;
		Xutil_fatal_extended_stat = X_OK;	/* resetting the extended status error everytime fatal error is overwritten */
        if (str != XNULL)
            strncpy ((char*)Xutil_fatal_str, (char*)str, XUTIL_FATAL_ERROR_STRING_MAX_LEN);
        XDEBUG_HIGH_REPORT_2(0u, "QC:FATAL-ERROR:%s [0x%x]\n", str, status);
    }
    else {
        Xutil_fatal_stat = X_OK;
		Xutil_fatal_extended_stat = X_OK;	/* resetting the extended status error everytime fatal error is overwritten */
        if (str != XNULL)
            strncpy ((char*)Xutil_fatal_str, (char*)str, XUTIL_FATAL_ERROR_STRING_MAX_LEN);
        XDEBUG_ERROR_2(0u, "FATAL-SOLVED:%s [%d]\n", str, status);
    }
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_SetFatalErrorExtendedInfo (XSTATUS status, XSTATUS extended_status, XSTRING str)

{
    XDEBUG_DEFINE_FUNC(XUTIL_SetFatalErrorExtendedInfo)

    XSTATUS stat = X_OK;

	
    /*same state*/
    if ((Xutil_fatal_stat == status) && (Xutil_fatal_extended_stat == extended_status) )
        return stat;
    /*another fatal error*/
    if ((Xutil_fatal_stat != X_OK) && (status != X_OK)) {
        XDEBUG_ERROR_3(0u, "MORE-FATAL-ERROR:%s [0x%x] [0x%x] \n", str, status,extended_status );
		
		/*override old error if the new one is DISK_FAIL,copied from implementation of XUTIL_SetFatalErrorInfo */
				if ((status == XSTATUS_DISK_FAIL)&&(Xutil_fatal_stat != status))
					{
					Xutil_fatal_stat = status;
					Xutil_fatal_extended_stat = extended_status;
					if (str != XNULL)
						strncpy ((char*)Xutil_fatal_str, (char*)str, XUTIL_FATAL_ERROR_STRING_MAX_LEN);
						XDEBUG_ERROR_3(0u,"QC:FATAL-ERROR overiding error due to CRITICAL DISK error:%s [0x%x][0x%x] \n", str, status,extended_status); 		
					}
        return stat;
    }

    if (status != X_OK) {
        Xutil_fatal_stat = status;
		Xutil_fatal_extended_stat = extended_status;
        if (str != XNULL)
            strncpy ((char*)Xutil_fatal_str, (char*)str, XUTIL_FATAL_ERROR_STRING_MAX_LEN);
        XDEBUG_HIGH_REPORT_3(0u, "QC:FATAL-ERROR:%s [0x%x][0x%x]\n", str, status,extended_status);
    }
    else {
        Xutil_fatal_stat = X_OK;
		Xutil_fatal_extended_stat = X_OK;
        if (str != XNULL)
            strncpy ((char*)Xutil_fatal_str, (char*)str, XUTIL_FATAL_ERROR_STRING_MAX_LEN);
        XDEBUG_ERROR_2(0u, "FATAL-SOLVED:%s [%d]\n", str, status);
    }
    return stat;
}



/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_GetFatalErrorInfo (XSTATUS *pStatus, XSTRING str)
{
    XDEBUG_DEFINE_FUNC(XUTIL_GetFatalErrorInfo)

    XSTATUS stat = X_OK;
    *pStatus = Xutil_fatal_stat;
    strncpy ((char*)str, (char*)Xutil_fatal_str, XUTIL_FATAL_ERROR_STRING_MAX_LEN);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_GetFatalError (void)
{
    XDEBUG_DEFINE_FUNC(XUTIL_GetFatalError)

    if (Xutil_fatal_stat != X_OK) {
        XDEBUG_ERROR_3(0u, "XTV IN FATAL ERROR:%s [%d=0x%x]\n", Xutil_fatal_str,
			Xutil_fatal_stat, Xutil_fatal_stat);
    }
    return Xutil_fatal_stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_GetFatalExtendedError (void)
{
    XDEBUG_DEFINE_FUNC(XUTIL_GetFatalExtendedError)

    if (Xutil_fatal_extended_stat != X_OK) {
        XDEBUG_ERROR_5(0u, "XTV IN FATAL ERROR:%s [%d=0x%x] EXTENDED ERR [%d=0x%x] \n", Xutil_fatal_str,
			Xutil_fatal_stat, Xutil_fatal_stat,Xutil_fatal_extended_stat,Xutil_fatal_extended_stat);
    }
    return Xutil_fatal_extended_stat;
}
/*===========================================================================*/

PUBFUNC XSTATUS XUTIL_GetFatalErrorStatus (_in_out_ XDATA* pFatal_error_status)
{
	XDEBUG_DEFINE_FUNC(XUTIL_GetFatalErrorStatus)
	
	XSTATUS fatal_error = X_OK;
	XUSHORT offset = 0;

	XDEBUG_EAPIENTER_1(0u, "fatal_error_status length:%u", pFatal_error_status->length);

	if((pFatal_error_status == XNULL) || 
		(pFatal_error_status->length < XUTIL_MAX_FATAL_ERROR_STATUS) ||
		(XUTIL_MAX_FATAL_ERROR_STATUS < sizeof(fatal_error)+sizeof(Xutil_initialization_step)))
	{
		XDEBUG_EAPIEXIT_1(0u, "status:%d", X_ERROR);
		return X_ERROR;
	}

	memset(pFatal_error_status->data,0,XUTIL_MAX_FATAL_ERROR_STATUS);

	fatal_error = XUTIL_GetFatalError();

	memcpy(pFatal_error_status->data+offset, &fatal_error,sizeof(fatal_error));
	offset = offset + sizeof(fatal_error);
	memcpy(pFatal_error_status->data+offset, &Xutil_initialization_step, sizeof(Xutil_initialization_step));
	offset = offset + sizeof(Xutil_initialization_step);
	
	pFatal_error_status->length = offset;

	XDEBUG_EAPIEXIT_2(0u, "status:%d, fatal_error_status length:%u", X_OK,  pFatal_error_status->length);
	XDEBUG_EAPIEXIT_10(0u, "fatal_error_status (first 10) --->" "%02x %02x %02x %02x %02x %02x %02x %02x %02x %02x...", 
			pFatal_error_status->data[0],pFatal_error_status->data[1],pFatal_error_status->data[2],pFatal_error_status->data[3],pFatal_error_status->data[4],
			pFatal_error_status->data[5],pFatal_error_status->data[6],pFatal_error_status->data[7],pFatal_error_status->data[8],pFatal_error_status->data[9]); 

	return X_OK;
}
/*===========================================================================*/

PUBFUNC XSTATUS XUTIL_SetInitStep(XLONG init_step)
{
	XDEBUG_DEFINE_FUNC(XUTIL_SetInitStep)

	if(XUTIL_GetFatalError() == X_OK)
	{
		Xutil_initialization_step = init_step;
		XDEBUG_LOW_REPORT_1(0u, "PSC step = 0x%x",init_step);
	}

	return X_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, 
									_in_ XSYSTEM_MODE_ACTION action, 
									_in_ XINIT_CHANGE_MODE_CALLBACK cb, 
									_in_ XULONG tag)
{

	XDEBUG_DEFINE_FUNC(XUTIL_EnterMode)

	XSTATUS stat = X_OK;
	/*Does nothing. Dummy function*/
	/*Should add functionalities here for mode specific init/uninit*/
	switch(mode)
	{
		case SYSTEM_MODE_LIVE_ONLY:
			if (action == E_XMODE_ACTION_PREPARE)
				stat  = XUTIL_Init();
                break;
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
        /* reinitialisation of disk status error set in complete reversion.is this right?*/
        case SYSTEM_MODE_FULL_PVR:
            if (action == E_XMODE_ACTION_PREPARE)
			stat  = XUTIL_Init_Pvr();
			break;
#endif
	}
	return stat ;

}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_StopDeviceActivity( _in_	XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,
												_in_	XSTOP_DEVICE_REASON				reason,
												_in_	XINIT_STOP_DEVICE_CALLBACK		cb_func,
												_in_	XULONG							compTag)
{
	XDEBUG_DEFINE_FUNC(XUTIL_StopDeviceActivity)
	XSTATUS stat = X_OK;

	/* currently, do nothing. The closure is done in EnterMode function, 
	when moving from PVR mode to LIVE mode. */

	XDEBUG_HIGH_REPORT_1(0u, "XUTIL_StopDeviceActivity finished stat=%d\n",(XLONG)stat);
	return stat;
}

#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO
PRVFUNC XSTATUS XUTIL_CatalogFunc(XULONG *num)
{
	XCATHANDLE cat_handle=0;
	XSTATUS stat = X_OK;
    
	*num=0;	
	stat = CATALOG_GetInternalHandle (&cat_handle);
	if((stat == X_OK)&&( cat_handle !=0))
	{
	  stat = XCATALOG_GetNumItems(cat_handle,num);
	  if(stat != X_OK)
	  {
	    *num=0;
	  }
	}

   return(stat);
	
}
PRVFUNC XSTATUS XUTIL_SignupFunc(XULONG *Totalnum,XULONG *ActiveSignups)
{
	XSIGNUP_OBJ *this;
	XSTATUS stat = X_OK;
    XSTATUS lock_stat=X_ERROR;
	XBOOL 	IsDel=XTRUE;
    XBOOL 	IsLast=XFALSE ;
	XSIGNUP_HANDLE new_handle;				/*for iteration*/
	XSIGNUP_HANDLE old_handle;				/*for iteration*/
    XTIME signup_exp_time={0,0};
	XTIME current_time={0,0};
	XLONG timediff=0;

	(*ActiveSignups)=0;
	this = XSIGNUP_GetThis();
	if(this->internal_signup_handle != 0)
	{
	
	  stat = XSIGNUP_GetNumItems(this->internal_signup_handle,Totalnum);
      
      if (stat==X_OK){
		stat=XSIGNUP_FindFirst(this->internal_signup_handle,&new_handle);
       }
	
		  while((stat==X_OK)&&(IsLast==XFALSE)){
				/*lock on every iteration*/
				if (stat==X_OK){
					lock_stat=XSIGNUP_ReadLock(this->internal_signup_handle);
				}
				if ((lock_stat!=X_OK)&&(stat==X_OK)){
					stat=lock_stat;
				}
				if (stat==X_OK){
					stat=XSIGNUP_DB_SetHandle (this->internal_signup_handle,new_handle);
				}
				
				/*find next*/
				if (stat==X_OK){
					old_handle=new_handle;
					stat=XSIGNUP_FindNextInternal (this->internal_signup_handle,old_handle,&new_handle);
				}
				
				if ((stat==X_OK)|| (stat==W_XSIGNUP_NO_ITEM)){
                    if (stat == W_XSIGNUP_NO_ITEM)
					{
					 IsLast=XTRUE; 
                     stat = X_OK ;
                    }
				  stat=XSIGNUP_IsDel (this->internal_signup_handle,old_handle,&IsDel);
			      if((stat==X_OK)&& (IsDel== XFALSE))
			      { 
			        if (stat == X_OK)
					{
    					stat = TDATE_GetCurrent(&current_time);
					}
					if (stat == X_OK)
					{
			stat = XSIGNUP_GetPropNumberInternal(this->internal_signup_handle,old_handle,E_XSIGNUP_PROP_EXPIRE_TIME,&(signup_exp_time.time));
					   if (stat == X_OK)
					   {
					    /* The default value set during signup add is zero(0)*/    
		    				timediff = TDATE_Diff(current_time,signup_exp_time);
							if(timediff > 0) /* current_time > signup_exp_time */
							{
							  /* Expired & non-deleted signup*/
							}
							else
							{
							  (*ActiveSignups)++;
							}
					    }	
					}	
					
				  }
				} 
				
				/*unlock before loop iteration*/
				if (lock_stat==X_OK){
					lock_stat=XSIGNUP_ReadUnlock (this->internal_signup_handle);
				}
				if ((lock_stat!=X_OK)&&(stat==X_OK)){
					stat=lock_stat;
				}
			}
	}  

 return (stat);

}
PUBFUNC XSTATUS XUTIL_DiagnosticInfo( _in_ XUTILS_DIAGNOSTIC_FEATURE_ID feature_id,_in_ _out_ XDATA diag_info)
{
    XDEBUG_DEFINE_FUNC(XUTIL_DiagnosticInfo)
	XTIME disk_spindown_time ={0,0};	
	XTIME disk_format_time ={0,0};
	XSTATUS stat =X_OK;
	XSTATUS stat_ctlg=X_OK; 
	XSTATUS stat_signup=X_OK;
	XULONG num_of_ctlg_entries =0;
	XULONG total_signup_entries =0;
	XULONG active_signup_entries =0;
	XUSHORT bytes_written=0;
	XINIT_STATE	pState;
	XUCHAR spindownTime_str [TIME_STR_SIZE];		/*string to display spindown Time time*/
	XUCHAR formatTime_str [TIME_STR_SIZE];		/*string to display format Time */
	
	XINIT_GetState(&pState);
	
	if((pState == E_XINIT_STATE_PVR_MODE) || (pState == E_XINIT_STATE_PVR_INITIALIZED))
	{
	
	    if((diag_info.data == NULL)||(diag_info.length < XUTIL_DIAGNOSTIC_BUFFER_MIN_LEN))
	    {
		     stat=XSTATUS_PARAM_ERROR;
			 XDEBUG_LOW_REPORT_1(0u, "Error Invalid  parameter stat=%d\n",stat);
			 return(stat);
	    }

		switch(feature_id)
		{
		 case DIAGNOSTIC_FEATURE_DISK_INFO :
		 	spindownTime_str[0] = '\0' ; 
			formatTime_str[0] = '\0' ;
			stat = DEVICEMAN_GetLastDiskSpinDownTime(E_DEVICEMAN_DEVICE_DISK1,&disk_spindown_time );
		    XDEBUG_LOW_REPORT_2(0u,"Last Disk Spin Down Time in UTC =<%lu> stat=%d\n",disk_spindown_time.time,stat);
			if(stat == X_OK )
			{
                stat=TYPE2STR_Xtime (disk_spindown_time,(XUCHAR*)spindownTime_str);
				XDEBUG_LOW_REPORT_2(0u,"Last Disk Spin Down Time <%s> stat=%d\n",spindownTime_str,stat);
	      	 	stat = DEVICEMAN_GetLastHDDFormatTime(E_DEVICEMAN_DEVICE_DISK1,&disk_format_time );
				XDEBUG_LOW_REPORT_2(0u,"Last Disk FORMAT Time in UTC =<%lu> stat=%d\n",disk_format_time.time,stat);
			   	if(stat == X_OK)
				{
					stat=TYPE2STR_Xtime (disk_format_time,(XUCHAR*)formatTime_str);
				    /* The user buffer passed is minimum 256 so sprintf should not print longer than 256 chars for memory 
					     corruption safety */
		 			bytes_written=sprintf(diag_info.data,"Last Disk<SpinDownTime:<%s> ",spindownTime_str);
		            bytes_written+=sprintf(diag_info.data+bytes_written,"\nFormatTime:<%s>\n",formatTime_str); 				
				}
				else
				{
			   	    bytes_written+= sprintf(diag_info.data+bytes_written,"Last Disk<SpinDownTime:<%s> FormatTime:INVALID>",spindownTime_str);  
			 		
				}
			}
			else
			{
				  stat = DEVICEMAN_GetLastHDDFormatTime(E_DEVICEMAN_DEVICE_DISK1,&disk_format_time);
				  if(stat == X_OK)
				  {
					    stat=TYPE2STR_Xtime (disk_format_time,(XUCHAR*)formatTime_str);
					    bytes_written+= sprintf(diag_info.data+bytes_written,"Last Disk<SpinDownTime:INVALID FormatTime:<%s> ",formatTime_str);
		 			
				  }
				  else
				  {
			   		    bytes_written+=sprintf(diag_info.data+bytes_written,"Last Disk<SpinDownTime:INVALID FormatTime:INVALID>");  
		 			
				  }
			   
			}
			XDEBUG_LOW_REPORT_2(0u,"diag_info.data is %s Bytes <%d>\n", diag_info.data,bytes_written);
		 break;
		 case DIAGNOSTIC_FEATURE_BOOKING_INFO :
		 	stat_ctlg = XUTIL_CatalogFunc(&num_of_ctlg_entries);
	        
			bytes_written = sprintf(diag_info.data,"Catalog Total Entries<0x%x> ",num_of_ctlg_entries); 
	        
			stat_signup = XUTIL_SignupFunc(&total_signup_entries,&active_signup_entries);	
			sprintf((diag_info.data+bytes_written),"Signup Total<0x%x> Active<0x%x>",total_signup_entries,active_signup_entries); 
			/*TO DO : Suppression DB info as total entries 1000 so will do next as bigger linear buffer required to put the information */
					
		 break;
		case DIAGNOSTIC_FEATURE_SIGNUP_INFO:
			bytes_written = sprintf(diag_info.data,"**************** SIGNUPDB DIAGNOSTICS INFO START ***************\n");
			bytes_written+= sprintf((diag_info.data+bytes_written),"\t[Series Name, Bookings, Recordings, Expiry]\n");
			XPUSHUTIL_PushEventsInfo(diag_info.data,&bytes_written,F_XBOOKING_TYPE_SERIES,75);
			
			bytes_written+= sprintf((diag_info.data+bytes_written),"\t[Xpush Series Name, Bookings, Recordings, Expiry]\n");
			XPUSHUTIL_PushEventsInfo(diag_info.data,&bytes_written,F_XBOOKING_TYPE_PUSH,25);
			bytes_written+= sprintf((diag_info.data+bytes_written),"**************** SIGNUPDB DIAGNOSTICS INFO END ***************\n");
			// For 25 push and 75 series needs 11K buffer

			/*
			Sample output with 2 series and 0 push entries
			[Series Name,Bookings,Recordings,Expiry]
			[Ice Age 4 48 20140521.07.50,36,1,22/5/2014 7:59:59]
			[304_56798_Event_7,3,1,29/5/2014 7:59:59]
			[Xpush Series Name,Bookings,Recordings,Expiry]
			*/
		
		break;
		case DIAGNOSTIC_FEATURE_SUPPRESS_INFO:
			XPUSHUTIL_SuppressEventsInfo(diag_info.data,250);//250 event details as discussed with Santosh. Needs 11K buffer
			/*Sample output:
			[Suppression UCRID,Expiry]
			[646680,16/6/2014 21:47:25]
			[646683,16/6/2014 21:51:52]
			*/
			
		break;

		 default:
		 	XDEBUG_LOW_REPORT_1(0u, "XUTIL_DiagnosticInfo invalid  feature_id=%d\n",feature_id);
		 break;
		 
		}
	}
	else
	{
		stat = XSTATUS_ERROR;
	}
 return(stat);
}


#endif

/* EOF */
