#include <ctype.h>


/* project include files */
#include "xdebug_ng.h"


#include "pscser_common.h"

#include "xclient.h"

#include "transcode_db.h"
#include "transcode.h"
#include "catalog_common.h"
#include "ctlg.h"
#include "xutils.h"
#include "ctlg_wl.h"

#include "xdevman_xtv.h"
#include "x37_xdevman.h"
#include "deviceman.h"

#ifdef XTVSER_FEATURE_EMD_SUPPORT
#include "pscser_common.h"
#include"dp_xtvutil.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

//XDEBUG_DEFINE_VAR(CTLG)
XDEBUG_DEFINE_FILE("TRANS", CTLG)


#define TRANSCODE_VERSION "0.0.0"

#ifdef XTVSER_FEATURE_EMD_SUPPORT
#define XTRANS_ILLEGAL_TASK_HANDLE       (0xFFFF)
#endif


/* version string for WHAT.COM */
const char *Trans_VersionString = XTVSER_VERSION_STRING("TRANSCODE", TRANSCODE_VERSION);

#ifdef XTVSER_FEATURE_EMD_SUPPORT
static void *xTranscodeSem = XNULL;
XLONG       xNcounter = 0;
XLONG       threadId = XTRANS_ILLEGAL_TASK_HANDLE;

/*TRANSDB session handle*/
XULONG  TRANSDB_SessionHandle = DBP_INVALID_SESSION_HANDLE ;
#endif

/* the internal  client used for accessing TRANSCODE_DB DB */
#ifndef SEM_DEBUG
static TRANSCODE_DBCLIENT Trans_TransDb_Client = XNULL;
#else
TRANSCODE_DBCLIENT Trans_TransDb_Client = XNULL;
#endif

static XCATALOG_FUNC_TABLE transcode_table;

static XBOOL TransIsActive = XFALSE;

/*the prog_handle of the event which is currently adding in catalog*/
static XPROGRAM_ID current_added_prog = XPROGRAM_ID_ILLEGAL;
static TRANSCODEHANDLE Trans_internal_handle = XNULL;

#define GET_TRANSCODE_PROGRAM_HANDLE(prog_handle) prog_handle =(prog_handle & 0x0FFF)
#define SET_PROGRAM_HANDLE_FOR_CATALOG_VIEWS(prog_handle) prog_handle =(prog_handle|((XUSHORT)XDB_TRANSCODE << 12))


PRVFUNC XSTATUS TRANSCODE_notifyPropertyChanged(TRANSCODEHANDLE Trans_handle,
											  TRANSCODEPROGHANDLE prog_handle,
											  TRANSCODE_PROP prop_num,
											  XBOOL notify_clients);
PRVFUNC XSTATUS TRANSCODE_SetPropBooleanInternal(TRANSCODEHANDLE Trans_handle _in_,
											   TRANSCODEPROGHANDLE prog_handle _in_,
											   TRANSCODE_PROP prop_num _in_,
											   XBOOL val _in_,
											   XBOOL do_commit _in_);
PRVFUNC XSTATUS TRANSCODE_SetPropNumberInternal(TRANSCODEHANDLE Trans_handle _in_,
											  TRANSCODEPROGHANDLE prog_handle _in_,
											  TRANSCODE_PROP prop_num _in_,
											  XULONG val _in_,
											  XBOOL do_commit _in_);
PRVFUNC  XSTATUS TRANSCODE_SetPropDataInternal(TRANSCODEHANDLE Trans_handle,
											 TRANSCODEPROGHANDLE prog_handle,
											 TRANSCODE_PROP prop_num,
											 XCDATA *data,
											 XBOOL do_commit _in_);

PRVFUNC XSTATUS TRANSCODE_SetPropStringInternal(TRANSCODEHANDLE Trans_handle _in_,
											  TRANSCODEPROGHANDLE prog_handle _in_,
											  TRANSCODE_PROP prop_num _in_,
											  XUCHAR *str _in_,
											  XBOOL do_commit _in_);

PRVFUNC XSTATUS TRANSCODE_SetPropXI64Internal(
									 _in_ TRANSCODEHANDLE	Trans_handle,
									 _in_ TRANSCODEPROGHANDLE	prog_handle,
									 _in_ TRANSCODE_PROP prop_num,
									 _in_ XI64*	pVal,	 /* \XRPC IN */
									 _in_ XBOOL do_commit);
PRVFUNC XSTATUS TRANSCODE_SchemaChange(void);
PRVFUNC XSTATUS TranscodeMOR_SchemaChange (_in_ XUSHORT new_version,_in_ XUSHORT old_version);
PRVFUNC XSTATUS TRANSCODE_DeleteTranscodeFile(_in_  TRANSCODEHANDLE  Trans_handle,_in_ TRANSCODEPROGHANDLE prog_handle);
PUBFUNC XSTATUS TRANSCODE_GetDeleteConfirmation( TRANSCODE_PROGRAM_ID prog_id,
									XCATALOG_CONFIRM_DELETION_STATUS *confirm_deletion_stat);

PRVFUNC XSTATUS TRANSCODE_ActualDelete(_in_  TRANSCODEHANDLE  Trans_handle,_in_ TRANSCODEPROGHANDLE prog_handle,
												TRANSCODE_PROGRAM_ID prog_id);

PRVFUNC XSTATUS TRANSCODE_AddInternal(_in_	TRANSCODEHANDLE  Trans_handle, _out_ TRANSCODEPROGHANDLE *prog_handle);

PRVFUNC XBOOL TRANSCODE_IsCommitRequiredOnPropChange( _in_ TRANSCODE_PROP     prop_num);
PRVFUNC XSTATUS TRANSCODE_RefreshCatalogViews( TRANSCODEHANDLE Trans_handle,
                    TRANSCODEPROGHANDLE prog_handle,_in_ TRANSCODE_PROP     prop_num);
PRVFUNC	XSTATUS	TRANSCODE_RefreshAllCatalogViews( TRANSCODEHANDLE Trans_handle,
                    TRANSCODEPROGHANDLE prog_handle,_in_ E_COMMIT_TYPE     change);

PRVFUNC XSTATUS TRANSCODE_handlePropertyUpdate(TRANSCODEHANDLE Trans_handle,
											 TRANSCODEPROGHANDLE prog_handle,
											 TRANSCODE_PROP prop_num,
											 XULONG val,
											 XULONG old_val);

PRVFUNC XSTATUS Transode_CalculateVirtualPropertyString(TRANSCODEHANDLE Trans_handle,
									   TRANSCODEPROGHANDLE prog_handle,
									   TRANSCODE_PROP prop_num,
									   XUCHAR *str);

PRVFUNC XSTATUS	CalcFullTranscodeFilePathName(_in_  TRANSCODEHANDLE Trans_handle,
									 _in_   TRANSCODEPROGHANDLE prog_handle,
									 _out_ XUCHAR	   *str);
PRVFUNC XSTATUS	GetExternalDriveLetter(_out_ XUCHAR *drive_letter);

#ifdef XTVSER_FEATURE_EMD_SUPPORT
PUBFUNC XSTATUS TRANSCODE_PropertyUpdatePPVRDB(
                                             TRANSCODEHANDLE trans_handle,
                                             TRANSCODEPROGHANDLE prog_handle,
                                             TRANSCODE_PROP prop_num ,
                                             void* data);

PUBFUNC XSTATUS TRANSCODE_GetTransDBSessionHandle(XULONG *sessionHdl);

#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS XTRANSCODE_Init(void)
{
    XDEBUG_DEFINE_FUNC(XTRANSCODE_Init)

    XSTATUS stat = X_OK;						/*function status*/

	XDEBUG_APIENTER_0(0u, "(void)");

	/* Register the xcatalog to xdebug_ng */
    /* This flag enables run time log Enabling*/
#ifdef XDEBUG_CONFIG_RUNTIME_SUPPORT
    stat = XDEBUG_REGISTER(CTLG, XFALSE, NORMAL_DEBUG, Trans_VersionString, XDEBUG_UNIT_TEST_NONE);
#else
	stat = XDEBUG_REGISTER(CTLG, XTRUE, NORMAL_DEBUG, Trans_VersionString, XDEBUG_UNIT_TEST_NONE);
#endif
	if (stat != XSTATUS_OK)
	{
		XDEBUG_HIGH_REPORT_1(0u, "XDEBUG_REGISTER failed (status = %d)", stat);
		stat = XSTATUS_OK;
	}

	/* Initilize the live semaphore */
#ifdef XTVSER_FEATURE_EMD_SUPPORT
	stat = X_NDS_OS_CreateSemaphore ( &xTranscodeSem , 1 );
#endif
	TransIsActive  = XFALSE;

	XDEBUG_LOW_REPORT_1(0u, "TRANSCODE_Init finished stat=%d\n",(XLONG)stat);

	return  (stat);

}
/*===========================================================================*/


PUBFUNC XSTATUS XTRANSCODE_Term(void)
{
    XDEBUG_DEFINE_FUNC(XTRANSCODE_Term)

    XSTATUS stat = X_OK;

    /* Terminate debug */

	/* Add code here to close all the views opened*/
	stat = TRANSCODE_Close(Trans_internal_handle);

	if (stat == X_OK)
		Trans_internal_handle = XTRANSCODEHANDLE_ILLEGAL;

	if (stat == X_OK)
        stat = TRANSCODE_DB_Term();

	TransIsActive  = XFALSE;

    Trans_TransDb_Client = XNULL;

    return (stat);
}




PUBFUNC XSTATUS TRANSCODE_Prepare (void)
{
	 XSTATUS stat = X_OK;

	/* Initialize database */
	if (stat == X_OK)
		stat = TRANSCODE_DB_Init();


    /* initiate debug */

	/*init error is considered to be a fatal error */
	if (stat != X_OK) {
		PSC_SetFatalErrorInfo (stat, (XSTRING)"TRANSCODE_Prepare");
	}

	if(stat == X_OK){

		transcode_table.GetPropBool_func   =   (GetPropBool)TRANSCODE_GetPropBool;
		transcode_table.GetPropChar_func   =   (GetPropChar)TRANSCODE_GetPropChar;
		transcode_table.GetPropData_func   =   (GetPropData)TRANSCODE_GetPropData;
		transcode_table.GetPropLong_func   =   (GetPropLong)TRANSCODE_GetPropLong;
		transcode_table.GetPropNumber_func =   (GetPropNumber)TRANSCODE_GetPropNumber;
		transcode_table.GetPropShort_func  =   (GetPropShort)TRANSCODE_GetPropShort;
		transcode_table.GetPropString_func =   (GetPropString)TRANSCODE_GetPropString;
		transcode_table.GetPropXI64_func   =   (GetPropXI64)TRANSCODE_GetPropXI64;

		transcode_table.SetPropBool_func   =  (SetPropBool)TRANSCODE_SetPropBool;
		transcode_table.SetPropChar_func   =  (SetPropChar)TRANSCODE_SetPropChar;
		transcode_table.SetPropData_func   =  (SetPropData)TRANSCODE_SetPropData;
		transcode_table.SetPropLong_func   =  (SetPropLong)TRANSCODE_SetPropLong;
		transcode_table.SetPropNumber_func =  (SetPropNumber)TRANSCODE_SetPropNumber;
		transcode_table.SetPropShort_func  =  (SetPropShort) TRANSCODE_SetPropShort;
		transcode_table.SetPropString_func =  (SetPropString)TRANSCODE_SetPropString;
		transcode_table.SetPropXI64_func   =   (SetPropXI64)TRANSCODE_SetPropXI64;
		transcode_table.GetPropertyInfo_func = (GetPropertyInfo)TRANSCODE_GetPropertyInfo;
		transcode_table.IsPropInitialized_func = (IsPropInitialized)TRANSCODE_IsPropInitialized;
		stat = XCATALOG_SetProjectFunctions(&transcode_table,XDB_TRANSCODE);
	}

	return  (stat);
}


PUBFUNC XSTATUS XTRANSCODE_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode,
								   _in_ XSYSTEM_MODE_ACTION action,
								   _in_ XINIT_CHANGE_MODE_CALLBACK cb,
								   _in_ XULONG tag)
{
	XDEBUG_DEFINE_FUNC(XTRANSCODE_EnterMode)

	XSTATUS stat = X_OK;

	switch (mode)
	{
		case SYSTEM_MODE_LIVE_ONLY:
			if (action == E_XMODE_ACTION_RUN)
			{
				if (TransIsActive ) {
					stat = XTRANSCODE_Term();
				}
			}
			break;

		case SYSTEM_MODE_FULL_PVR:
			if(action == E_XMODE_ACTION_PREPARE)
			{
				stat = TRANSCODE_Prepare();

			}
			else if (action == E_XMODE_ACTION_RUN)
			{
				stat = TRANSCODE_Run();
			}
			break;
		default:
			XDEBUG_LOW_REPORT_1( 0u, "Unsupported mode=%d\n",mode);
			break;
	}

	XDEBUG_LOW_REPORT_1(0u, "TRANSCODE_EnterMode finished stat=%d\n",(XLONG)stat);
    return  (stat);
}

PUBFUNC XSTATUS TRANSCODE_Run(void)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_Run)

    XSTATUS stat = X_OK; /*function status*/



	XDEBUG_APIENTER_0(0u, "(void)");


	if (stat == X_OK)
	{
	   	stat = TRANSCODE_DB_ClientAdd(&Trans_TransDb_Client );

		TransIsActive  = XTRUE;
    }


	/*########################Add your code here #######################*/


	if(stat == X_OK){
		stat = TRANSCODE_Open(&Trans_internal_handle,(XUCHAR*)"TRANSCODE_INTERNAL_VIEW");
	}

	/*########################Add your code here #######################*/
	if(stat == X_OK){
		stat = TRANSCODE_SchemaChange();
	}


    /*init error is a fatal error */
    if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XSTRING)"CATALOG_Run");
    }


    return  (stat);
}
PRVFUNC XSTATUS TRANSCODE_SchemaChange()
{
		XDEBUG_DEFINE_FUNC(TRANSCODE_SchemaChange)
		XSTATUS stat = X_OK;
		XULONG	old_version  = 0;


		if(stat == X_OK)
			//stat = XSETUP_GetTranscodeVersionID(&old_version);

		XDEBUG_LOW_REPORT_2(0u,"transcode old schema version stat %d old_version %d",stat,old_version);

		XDEBUG_LOW_REPORT_3(0u, "old:%d,new:%d,0x%x\n",old_version,XTV_PROJECT_TRANSCODE_DB_SCHEMA_VERSION,stat);

		if((stat == X_OK) && (old_version!=XTV_PROJECT_TRANSCODE_DB_SCHEMA_VERSION)){
			stat = TranscodeMOR_SchemaChange(XTV_PROJECT_TRANSCODE_DB_SCHEMA_VERSION,old_version);

			if (stat == X_OK){
			//stat = XSETUP_SetTranscodeVersionID( XTV_PROJECT_TRANSCODE_DB_SCHEMA_VERSION);
			}
		}
		return stat;

}
PRVFUNC XSTATUS TranscodeMOR_SchemaChange (_in_ XUSHORT new_version,_in_ XUSHORT old_version)
{
	return X_OK;
}
PUBFUNC XSTATUS TRANSCODE_StopDeviceActivity( _in_	XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,
												_in_	XSTOP_DEVICE_REASON				reason,
												_in_	XINIT_STOP_DEVICE_CALLBACK		cb_func,
												_in_	XULONG							compTag)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_StopDeviceActivity)
	XSTATUS stat = X_OK;

	/*########################Add your code here #######################*/




	/*########################Add your code here #######################*/



	XDEBUG_LOW_REPORT_1(0u, "TRANSCODE_StopDeviceActivity finished stat=%d\n",(XLONG)stat);
	return stat;
}


/*===========================================================================*/

PUBFUNC XSTATUS TRANSCODE_Lock (void)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_Lock)

	XSTATUS stat = X_OK;
#ifdef XTVSER_FEATURE_EMD_SUPPORT
    XSTATUS transDbSessionStat = X_OK;
#endif

	stat = PSC_GetFatalError();
	if (stat == X_OK )
	{
#ifdef XTVSER_FEATURE_EMD_SUPPORT
        if (( threadId != X_NDS_OS_Get_Task_Handle()) || (xNcounter == 0 ))
        {
            X_NDS_OS_RequestSemaphore( xTranscodeSem);
            threadId = X_NDS_OS_Get_Task_Handle();

#endif
		stat = TRANSCODE_DB_Lock (Trans_TransDb_Client);
#ifdef XTVSER_FEATURE_EMD_SUPPORT
            transDbSessionStat = DBP_CreateSession(PVRDB_DB_TYPE_TRANSCODE,
                                        &TRANSDB_SessionHandle);
            XDEBUG_LOW_REPORT_2(0,"DBP_CreateSession for transcode status %d ,session handle =%d\n",
                transDbSessionStat,TRANSDB_SessionHandle);
            if ( X_OK != transDbSessionStat )
                TRANSDB_SessionHandle = DBP_INVALID_SESSION_HANDLE;
        }
        xNcounter++;
#endif
	}


	XDEBUG_ASSERT(stat == X_OK);

	return (stat);
}



PUBFUNC XSTATUS TRANSCODE_UnLock(void)
{

	XDEBUG_DEFINE_FUNC(TRANSCODE_Lock)

	XSTATUS stat = X_OK;
#ifdef XTVSER_FEATURE_EMD_SUPPORT
    XSTATUS transDbSessionStat = X_OK;
    XLONG t_id = XTRANS_ILLEGAL_TASK_HANDLE;
#endif

	stat = PSC_GetFatalError();

	if (stat == X_OK )
	{
#ifdef XTVSER_FEATURE_EMD_SUPPORT
        t_id = X_NDS_OS_Get_Task_Handle();
        if (threadId != t_id)
        {
            stat = X_ERROR;
        }
        else
        {
            xNcounter--;
            if (xNcounter == 0)
            {
                /*save the session handle in a local variable*/
                transDbSessionStat = DBP_CloseSession(TRANSDB_SessionHandle, XTRUE);
                /*close session return value is ignored*/
                XDEBUG_LOW_REPORT_2(0,"DBP_CloseSession for transcode status %d ,session handle =%d\n",
                                    transDbSessionStat,TRANSDB_SessionHandle);
                TRANSDB_SessionHandle = DBP_INVALID_SESSION_HANDLE ;
#endif
		stat = TRANSCODE_DB_Unlock (Trans_TransDb_Client);
#ifdef XTVSER_FEATURE_EMD_SUPPORT
                threadId = XTRANS_ILLEGAL_TASK_HANDLE;
                X_NDS_OS_ReleaseSemaphore(xTranscodeSem);
            }
        }
#endif
	}

	XDEBUG_ASSERT(stat == X_OK);

	return (stat);

}

PUBFUNC XSTATUS TRANSCODE_CursorAdd(_in_ TRANSCODEHANDLE *Trans_handle)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_DB_CursorAdd)
	XSTATUS stat = X_OK;
	stat = TRANSCODE_DB_CursorAdd(Trans_TransDb_Client, (TRANSCODE_DBCURSOR*) Trans_handle);

	return stat;
}

PRVFUNC XSTATUS TRANSCODE_SetDefaultValues(_in_ TRANSCODEHANDLE Trans_handle, _in_ TRANSCODEPROGHANDLE  prog_handle)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_SetDefaultValues)
		XSTATUS stat = X_OK;

	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
			E_XCATALOG_PROP_DURATION_REAL,0,XFALSE);
	XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
			E_XCATALOG_PROP_TRANSCODE_ERROR_REASON,0,XFALSE);
	XERR_GO(stat == X_OK);


	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle
			,E_XCATALOG_PROP_PROGRAM_SIZE_KB,0,XFALSE);
	XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
			E_XCATALOG_PROP_DISK_QUOTA_ID,(XULONG)XQUOTA_ID_USER,XFALSE);
	XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropBooleanInternal(Trans_handle,prog_handle,
			E_XCATALOG_PROP_PLAYING,XFALSE,XFALSE);
	XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
			E_XCATALOG_PROP_LAST_POSITION,(XULONG)0,XFALSE);
	XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
			E_XCATALOG_PROP_EXPIRATION_TIME,0,XTRUE);

	XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
			E_XCATALOG_PROP_BOOKING_TYPE,F_XBOOKING_TYPE_TRANSCODE,XFALSE);
	XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropBooleanInternal(Trans_handle,prog_handle,
			E_XCATALOG_PROP_IS_DELETED,XFALSE,XFALSE);
	XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
			E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,0,XFALSE);
	XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropBooleanInternal(Trans_handle,prog_handle,
			E_XCATALOG_PROP_IS_FAILED,XFALSE,XFALSE);

	XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropBooleanInternal(Trans_handle,prog_handle,
			E_XCATALOG_PROP_IS_QUOTA_RESERVED,XFALSE,XFALSE);
	XERR_GO(stat == X_OK);


	stat = TRANSCODE_SetPropStringInternal(Trans_handle,prog_handle,
			E_XCATALOG_PROP_DISK_LABEL,(XUCHAR*)"",XFALSE);

	XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropStringInternal(Trans_handle,prog_handle,
        E_XCATALOG_PROP_FILE_NAME,(XUCHAR*)"",XFALSE);
	XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropStringInternal(Trans_handle,prog_handle,
        E_XCATALOG_PROP_UNIQUE_DISK_ID,(XUCHAR*)"",XFALSE);
	XERR_GO(stat == X_OK);


	stat = TRANSCODE_SetPropBooleanInternal(Trans_handle,prog_handle,
        E_XCATALOG_PROP_IS_TO_BE_REMOVED,XFALSE,XFALSE);
	XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
			E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS,0,XFALSE);
	XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
			E_XCATALOG_PROP_MSP_LIST_POSITION,0,XFALSE);
	XERR_GO(stat == XSTATUS_OK);

	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
			E_XCATALOG_PROP_MSP_SESSION_TYPE,0,XFALSE);
	XERR_GO(stat == XSTATUS_OK);


	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
			E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON,0,XFALSE);
	XERR_GO(stat == XSTATUS_OK);

	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
			E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER,0,XFALSE);
	XERR_GO(stat == XSTATUS_OK);


	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
			E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR,0,XFALSE);
	XERR_GO(stat == XSTATUS_OK);

	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
			E_XCATALOG_PROP_MSP_SESSION_STATE,0,XFALSE);
	XERR_GO(stat == XSTATUS_OK);

	stat = TRANSCODE_SetPropBooleanInternal(Trans_handle,
			prog_handle,E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED,XFALSE,XFALSE);
	XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
			E_XCATALOG_LICENSE_EXPIRATION_TIME,0,XFALSE);


	XERR_GO(stat == XSTATUS_OK);

	stat = TRANSCODE_SetPropBooleanInternal(Trans_handle,prog_handle,
        E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_RESUMED,XFALSE,XFALSE);
	XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropBooleanInternal(Trans_handle,prog_handle,
        E_XCATALOG_PROP_STRATEGY_TRANSCODE,XTRUE,XFALSE);
	XERR_GO(stat == X_OK);


	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle
        ,E_XCATALOG_PROP_TRANSCODE_PROFILE_ID,(XULONG)0,XFALSE);
	XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
        E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,
        (XULONG)E_XTRANSCODE_BOOKING_STATUS_TO_TRANSCODE,XFALSE);
	XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropStringInternal(Trans_handle,prog_handle,
        E_XCATALOG_PROP_BOOKING_CLIENT_NAME,(XUCHAR*)"",XFALSE);
	XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
        E_XCATALOG_PROP_LICENSE_BLOB_LENGTH,0,XFALSE);
	XERR_GO(stat == X_OK);



	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
        E_XCATALOG_PROP_SUB_LICENSE_BLOB_LENGTH,0,XFALSE);
	XERR_GO(stat == X_OK);


	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
        E_XCATALOG_PROP_TOTAL_TRANSFER_COUNT,(XULONG)0,XFALSE);
	XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
			E_XCATALOG_PROP_CURRENT_TRANSFER_COUNT,(XULONG)0,XFALSE);
		XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropStringInternal(Trans_handle,prog_handle,
        E_XCATALOG_PROP_UNIQUE_DISK_ID,(XUCHAR*)"",XFALSE);
	XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropBooleanInternal(Trans_handle,prog_handle,
        E_XCATALOG_PROP_IS_BEING_TRANSFERRED ,XFALSE,XFALSE);
	XERR_GO(stat == X_OK);


	stat = TRANSCODE_SetPropStringInternal(Trans_handle,prog_handle,
			E_XCATALOG_PROP_TRANSCODE_AUDIO_LANGUAGE ,(XUCHAR*)"",XFALSE);
	XERR_GO(stat == X_OK);

        stat = TRANSCODE_SetPropStringInternal(Trans_handle,prog_handle,
            E_XCATALOG_PROP_TRANSCODE_SUBTITLE_LANGUAGE ,(XUCHAR*)"",XFALSE);
    XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropStringInternal(Trans_handle,prog_handle,
			E_XCATALOG_PROP_TRANSFERRED_TO_DEVICE,(XUCHAR*)"",XFALSE);
	XERR_GO(stat == X_OK);


	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
             E_XCATALOG_PROP_TRANSFORM_COMPLETION_TIME,(XULONG)0,XFALSE);
	XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
            E_XCATALOG_PROP_TRANSCODE_AUDIO_ENCODING_TYPE,
            (XULONG)XSTREAM_ENCODING_TYPE_UNDEF,XFALSE);
	XERR_GO(stat == X_OK);

        stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
        E_XCATALOG_PROP_TRANSCODE_SUBTITLE_ENCODING_TYPE,
        (XULONG)XSTREAM_ENCODING_TYPE_UNDEF,XFALSE);
    XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
        E_XCATALOG_PROP_MSP_SCHEDULE_REASON,(XULONG)0,XFALSE);

	XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
        E_XCATALOG_PROP_MSP_REORDER_STATUS,(XULONG)0,XFALSE);
	XERR_GO(stat == X_OK);

    stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
            E_XCATALOG_PROP_TRANSFORM_PERCENTAGE,0,XFALSE);
	XERR_GO(stat == X_OK);

	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
        E_XCATALOG_PROP_TRANSCODE_SIGNUP_ID,(XULONG)0,XFALSE);
	XERR_GO(stat == X_OK);

    stat = TRANSCODE_SetPropNumberInternal(Trans_handle,prog_handle,
        E_XCATALOG_PROP_TRANSCODE_SERIES_ID,(XULONG)0,XFALSE);
    XERR_GO(stat == X_OK);

    stat = TRANSCODE_SetPropBooleanInternal(Trans_handle, prog_handle,
            E_XCATALOG_PROP_TRANSCODE_IS_LINKED_TO_SERIES, XFALSE, XFALSE);
    XERR_GO(stat == X_OK);

    stat = TRANSCODE_SetPropBooleanInternal(Trans_handle,prog_handle,
            E_XCATALOG_PROP_TRANSCODE_RB_EVENT_TRANSCODE, XFALSE, XFALSE);
    XERR_GO(stat == X_OK);

	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,"finished: stat=%d\n", stat);
	return (stat);
}

#ifdef XTVSER_FEATURE_EMD_SUPPORT
PUBFUNC XSTATUS TRANSCODE_AddEx(_in_  TRANSCODEHANDLE  Trans_handle, _in_ XCATALOG_TRANSCODE_EVENT_PROPERTIES trans_event_prop, _out_ TRANSCODEPROGHANDLE *prog_handle)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_Add)
    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    XTIME	current_time = XTIME_NULL;
    TRANSCODEPROGHANDLE temp_prog_handle = XPROGHANDLE_ILLEGAL;
    XPROGRAM_ID prog_id;
    XCLIENT_ID bookingClientID;
    XPROGHANDLE srcPrgHandle= XPROGHANDLE_ILLEGAL;
    XULONG num = 0;

    lock_stat = TRANSCODE_Lock ();
    stat =  lock_stat;

    if(stat == X_OK){
        stat = TRANSCODE_GetNumItems (Trans_internal_handle,&num);

        if ((stat == X_OK) && (num >= TRANSCODE_DB_MAX_RECORDS)) {
            stat = XCATALOG_ERR_DB_FULL;
        }
    }
    if(stat == X_OK)
    {
        stat = TRANSCODE_AddInternal(Trans_handle, &temp_prog_handle);

    }

    *prog_handle = temp_prog_handle;

    if(stat == X_OK)
    {
        stat = TRANSCODE_SetPropNumberInternal(Trans_handle,*prog_handle,
                E_XCATALOG_PROP_PROGRAM_ID,trans_event_prop.trans_progid,XFALSE);
    }

    if (stat == X_OK) {
        stat = TRANSCODE_GetProgramId(Trans_handle, *prog_handle, &prog_id);

        /*need to verify if the program id returned here is same as the trans program id passed*/
        /*otherwise assert here*/
        XDEBUG_ASSERT(prog_id == trans_event_prop.trans_progid);
        current_added_prog = prog_id;
    }

    if (stat == X_OK) {
        stat = TRANSCODE_SetDefaultValues (Trans_handle, *prog_handle);
    }

    /*Set the booking client id*/
    /*Get the booking client id from catalog*/
    if(stat == X_OK){
    stat = XCATALOG_GetClient((XCATHANDLE) Trans_handle,&bookingClientID);
    }
    if(stat == X_OK)
    {

    stat = TRANSCODE_SetPropNumberInternal(Trans_handle,*prog_handle,E_XCATALOG_PROP_BOOKING_CLIENT_ID,bookingClientID,XFALSE);

    }
    if(stat == X_OK)
    {
        stat = TRANSCODE_SetPropNumberInternal(Trans_handle,*prog_handle,E_XCATALOG_PROP_SOURCE_PROG_ID,trans_event_prop.source_progid,XFALSE);
    }
    if(stat == X_OK)
    {
        stat = TRANSCODE_SetPropNumberInternal(Trans_handle,*prog_handle,E_XCATALOG_PROP_TRANSCODE_PROFILE_ID,trans_event_prop.transcode_props.transcode_profile_id,XFALSE);
    }

    if(stat == X_OK){
        stat = XCATALOG_FindById((XCATHANDLE)Trans_handle,&srcPrgHandle,trans_event_prop.source_progid);
    }


    if(stat == X_OK)
    {
        stat = TRANSCODE_SetPropNumberInternal(Trans_handle,*prog_handle,E_XCATALOG_PROP_SOURCE_PROG_HANDLE,srcPrgHandle,XFALSE);

    }

    if(stat == X_OK)
    {
        stat = TDATE_GetCurrent(&current_time);

        if(stat == X_OK)
        {
            stat = TRANSCODE_SetPropNumber(Trans_handle,*prog_handle,E_XCATALOG_PROP_BOOKING_TIME,current_time.time);
        }
        if(stat == XSTATUS_NOT_AVAILABLE) {
            stat = X_OK;
        }
    }

    if((stat == X_OK) && (trans_event_prop.transcode_props.audio != NULL))
    {
        stat = TRANSCODE_SetPropStringInternal(Trans_handle,*prog_handle,E_XCATALOG_PROP_TRANSCODE_AUDIO_LANGUAGE,trans_event_prop.transcode_props.audio,XFALSE);

    }

    if((stat == X_OK) && (trans_event_prop.transcode_props.subtitle != NULL))
    {
        stat = TRANSCODE_SetPropStringInternal(Trans_handle,*prog_handle,E_XCATALOG_PROP_TRANSCODE_SUBTITLE_LANGUAGE,trans_event_prop.transcode_props.subtitle,XFALSE);

    }

     /* Check and set if we are getting proper trans_signup_id. (Trans_signup_id will always start from 0xc0000001)
      * Set E_XCATALOG_PROP_TRANSCODE_IS_LINKED_TO_SERIES to XTRUE as transcode is booked as a part of transcode signup.
      */
    if((stat == X_OK) && (trans_event_prop.transcode_props.trans_signup_id > 0xc0000000))
    {
        stat = TRANSCODE_SetPropNumberInternal(Trans_handle,*prog_handle,E_XCATALOG_PROP_TRANSCODE_SIGNUP_ID,trans_event_prop.transcode_props.trans_signup_id,XFALSE);
        if(stat == X_OK)
        {
            XDEBUG_LOW_REPORT_2(XDEBUG_LABU_MSG_FLAG," Setting E_XCATALOG_PROP_TRANSCODE_IS_LINKED_TO_SERIES for prog_id = 0x%x. \
                    trans_signup_id = 0x%x\n",prog_id,trans_event_prop.transcode_props.trans_signup_id);
            stat = TRANSCODE_SetPropBooleanInternal(Trans_handle,*prog_handle,
                E_XCATALOG_PROP_TRANSCODE_IS_LINKED_TO_SERIES,XTRUE,XFALSE);
        }
    }

    if((stat == X_OK) && (trans_event_prop.transcode_props.series_id != 0))
    {
        stat = TRANSCODE_SetPropNumberInternal(Trans_handle,*prog_handle,E_XCATALOG_PROP_TRANSCODE_SERIES_ID,trans_event_prop.transcode_props.series_id,XFALSE);
    }


    if(stat == X_OK){
        *prog_handle = *prog_handle|((XUSHORT)XDB_TRANSCODE << 12);

    }

    if (lock_stat == X_OK)
        lock_stat = TRANSCODE_UnLock ();


    if (stat == X_OK)
        stat = TRANSCODE_CommitItem (Trans_handle,*prog_handle);

    /*Transcode new entry added*/
    /*Force a refresh on the catalog indexes*/
    if (stat == X_OK){
        stat = TRANSCODE_RefreshAllCatalogViews(Trans_handle,*prog_handle,E_COMMIT_ADD );
    }
    current_added_prog = XPROGRAM_ID_ILLEGAL;

    /* Send event added notification. */
    if (stat == X_OK)
    {
       stat = XCLIENT_NotifyEvent (E_XCATALOG_NOTIFY_PROGRAM_ADDED, prog_id, 0, bookingClientID);
    }


    if ((lock_stat != X_OK) && (stat == X_OK))
        stat = lock_stat;

    /*call refresh function*/

    XDEBUG_LOW_REPORT_3(XDEBUG_LABU_MSG_FLAG," TRANSCODE_Add finished proghandle =%d ,progid =%d stat=%d\n",
    *prog_handle,prog_id, stat);
    return stat;
}
#endif

/* This function has to be moved under #else of XTVSER_FEATURE_EMD_SUPPORT after
transcoding changes is handled in xpush folder*/
PUBFUNC	XSTATUS TRANSCODE_Add(_in_  TRANSCODEHANDLE  Trans_handle, _in_ XULONG source_progid,
									_in_ XULONG transcode_profile_id , _out_ TRANSCODEPROGHANDLE *prog_handle)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_Add)
	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XTIME	current_time = XTIME_NULL;
    TRANSCODEPROGHANDLE temp_prog_handle = XPROGHANDLE_ILLEGAL;
	XPROGRAM_ID prog_id;
	XCLIENT_ID bookingClientID;
    XPROGHANDLE srcPrgHandle= XPROGHANDLE_ILLEGAL;
	XULONG num = 0;

	lock_stat = TRANSCODE_Lock ();
	stat =  lock_stat;

	if(stat == X_OK){
		stat = TRANSCODE_GetNumItems (Trans_internal_handle,&num);

		if ((stat == X_OK) && (num >= TRANSCODE_DB_MAX_RECORDS)) {
			stat = XCATALOG_ERR_DB_FULL;
		}
	}
	if(stat == X_OK)
    {
		stat = TRANSCODE_AddInternal(Trans_handle, &temp_prog_handle);

	}

    *prog_handle = temp_prog_handle;



	if (stat == X_OK) {
		stat = TRANSCODE_GetProgramId(Trans_handle, *prog_handle, &prog_id);
		current_added_prog = prog_id;
	}

	if (stat == X_OK) {
		stat = TRANSCODE_SetDefaultValues (Trans_handle, *prog_handle);
	}

	/*Set the booking client id*/
	/*Get the booking client id from catalog*/
	if(stat == X_OK){
	stat = XCATALOG_GetClient((XCATHANDLE) Trans_handle,&bookingClientID);
	}
	if(stat == X_OK)
	{

	stat = TRANSCODE_SetPropNumberInternal(Trans_handle,*prog_handle,E_XCATALOG_PROP_BOOKING_CLIENT_ID,bookingClientID,XFALSE);

	}
	if(stat == X_OK)
	{
		stat = TRANSCODE_SetPropNumberInternal(Trans_handle,*prog_handle,E_XCATALOG_PROP_SOURCE_PROG_ID,source_progid,XFALSE);
	}
	if(stat == X_OK)
	{
		stat = TRANSCODE_SetPropNumberInternal(Trans_handle,*prog_handle,E_XCATALOG_PROP_TRANSCODE_PROFILE_ID,transcode_profile_id,XFALSE);
	}

	if(stat == X_OK){
    	stat = XCATALOG_FindById((XCATHANDLE)Trans_handle,&srcPrgHandle,source_progid);
	}


    if(stat == X_OK)
    {
		stat = TRANSCODE_SetPropNumberInternal(Trans_handle,*prog_handle,E_XCATALOG_PROP_SOURCE_PROG_HANDLE,srcPrgHandle,XFALSE);

    }

	if(stat == X_OK)
	{
		stat = TDATE_GetCurrent(&current_time);

		if(stat == X_OK)
		{
			stat = TRANSCODE_SetPropNumber(Trans_handle,*prog_handle,E_XCATALOG_PROP_BOOKING_TIME,current_time.time);
		}
		if(stat == XSTATUS_NOT_AVAILABLE) {
			stat = X_OK;
		}
	}


	if(stat == X_OK){
    	*prog_handle = *prog_handle|((XUSHORT)XDB_TRANSCODE << 12);

	}

	if (lock_stat == X_OK)
		lock_stat = TRANSCODE_UnLock ();


    if (stat == X_OK)
    	stat = TRANSCODE_CommitItem (Trans_handle,*prog_handle);

	/*Transcode new entry added*/
	/*Force a refresh on the catalog indexes*/
    if (stat == X_OK){
		stat = TRANSCODE_RefreshAllCatalogViews(Trans_handle,*prog_handle,E_COMMIT_ADD );
    }
	current_added_prog = XPROGRAM_ID_ILLEGAL;

	/* Send event added notification. */
	if (stat == X_OK)
	{
	   stat = XCLIENT_NotifyEvent (E_XCATALOG_NOTIFY_PROGRAM_ADDED, prog_id, 0, bookingClientID);
	}


	if ((lock_stat != X_OK) && (stat == X_OK))
		stat = lock_stat;

	/*call refresh function*/

	XDEBUG_LOW_REPORT_3(XDEBUG_LABU_MSG_FLAG," TRANSCODE_Add finished proghandle =%d ,progid =%d stat=%d\n",
	*prog_handle,prog_id, stat);
	return stat;
}

PUBFUNC XSTATUS TRANSCODE_CheckIfMaxBookingsPerRecordReached(_in_  TRANSCODEHANDLE  Trans_handle, _in_ XPROGHANDLE srcPrgHandle)
{
    XDATA src_data_id;
    XSTATUS stat = X_OK;
    XTRANSCODE_PROFILE_ID_LIST src_profile_id = {{0,}};
    XUSHORT idx = 0;

    src_data_id.data = (XUCHAR*)&src_profile_id;
    src_data_id.length = sizeof(src_profile_id);

    stat = XCATALOG_GetPropData((XCATHANDLE)Trans_handle,srcPrgHandle,E_XCATALOG_PROP_TRANSCODE_BOOKING_PROFILES,&src_data_id);
    if (stat == X_OK)
    {
        for (idx=0; idx < XCATALOG_MAX_TRANS_PROFILE_IDS; idx++)
        {
            if (src_profile_id.TransProfileId[idx] == XPROFILE_ID_ILLEGAL)
            {
                /* Free slot found */
                break;
            }
        }
        /* It has reached the max limit of number of transcode bookings */
        if (idx == XCATALOG_MAX_TRANS_PROFILE_IDS)
        {
            stat = XCATALOG_WARN_MAX_LIMIT_REACHED;
        }
    }
    return stat;
}

PUBFUNC XSTATUS TRANSCODE_CheckDuplicateBooking(_in_  TRANSCODEHANDLE  Trans_handle, _in_ XPROGHANDLE srcPrgHandle,
                                    _in_ XULONG transcode_profile_id ,_in_ XUCHAR *audio_lang,_in_ XUCHAR *subt_lang, XPROGHANDLE *prog_handle)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_CheckDuplicateBooking)

    XTRANSCODE_PROFILE_ID_LIST src_profile_id = {{0,}};
    XTRANSCODE_PROGRAM_ID_LIST  transcode_prog_id = {{0}};
    XDATA src_data_id;
    XUSHORT i =0;
    XSTATUS stat = X_OK;

    /*Get the src program handle by using XCATALOG find by id
    Find the profile  and transcode program ids from the list*/
    XDEBUG_LOW_REPORT_2 (0u, "srcProgHandle:%d profile_id:%d", srcPrgHandle, transcode_profile_id);

    /*check if the source is already booked for the profile id, If so, return already booked status*/
    for (i =0 ;i<XCATALOG_MAX_TRANS_PROFILE_IDS;i++){
        src_profile_id.TransProfileId[i] = XPROFILE_ID_ILLEGAL;
        transcode_prog_id.TransProgramId[i]= XPROGRAM_ID_ILLEGAL;
    }
    src_data_id.data = (XUCHAR*)&src_profile_id;
    src_data_id.length = sizeof(src_profile_id);

     if(stat == X_OK)
         stat = XCATALOG_GetPropData((XCATHANDLE)Trans_handle,srcPrgHandle,E_XCATALOG_PROP_TRANSCODE_BOOKING_PROFILES,&src_data_id);

    XDEBUG_LOW_REPORT_2(0u, "stat:%d profile_ids of prog(prog_handle):%d ", stat, srcPrgHandle );

    for(i=0;i<XCATALOG_MAX_TRANS_PROFILE_IDS;i++)
    {
        XDEBUG_LOW_REPORT_2(0u, "%d) %u", i, src_profile_id.TransProfileId[i] );
        XDEBUG_LOW_REPORT_3(0u, "audio_lang:'%.*s' size:%d", sizeof(src_profile_id.audio_lang[i]),
            src_profile_id.audio_lang[i], sizeof(src_profile_id.audio_lang[i]));
        XDEBUG_LOW_REPORT_3(0u, "subt_lang:'%.*s' size:%d", sizeof(src_profile_id.subt_lang[i]),
            src_profile_id.subt_lang[i], sizeof(src_profile_id.subt_lang[i]));
    }

    if (stat == X_OK)
    {
        for(i =0;i<XCATALOG_MAX_TRANS_PROFILE_IDS ;i++)
        {
            /*
             * Audio language must for all transcode events if
             * transcoding based on language else option to support legacy.
             * - Not existing in PMT audio lang is not validated
             * - Setting audio for partial events or vice versa NOT supported(RollFw/Bk)
             */
            if ((src_profile_id.TransProfileId[i] == transcode_profile_id) &&
                    ((audio_lang == NULL) ||
                    (0 == strncmp((char *)audio_lang, (char *)&src_profile_id.audio_lang[i], sizeof(src_profile_id.audio_lang[i])))) &&
                    ((subt_lang == NULL) ||
                    (0 == strncmp((char *)subt_lang, (char *)&src_profile_id.subt_lang[i], sizeof(src_profile_id.subt_lang[i])))))
            {
                src_data_id.data = (XUCHAR*)&transcode_prog_id;
                src_data_id.length = sizeof(transcode_prog_id);

                if(stat == X_OK)
                    stat = XCATALOG_GetPropData((XCATHANDLE)Trans_handle,srcPrgHandle,E_XCATALOG_PROP_TRANSCODE_PROG_IDS,&src_data_id);

                XDEBUG_LOW_REPORT_2 (0u, "Profile ID match found. corresponding program id is :%d stat:%d", transcode_prog_id.TransProgramId[i], stat );
                if(stat == X_OK)
                {
                    stat = XCATALOG_FindById(Trans_internal_handle,prog_handle,transcode_prog_id.TransProgramId[i]);

                    XDEBUG_LOW_REPORT_2 (0u, "stat:%d prog_handle:%d", stat, *prog_handle );

                    if(stat==XINFO_WARN_NO_MATCH)
                    {
                        stat = X_OK;
                        src_profile_id.TransProfileId[i]=XPROFILE_ID_ILLEGAL;
                        memset(&src_profile_id.audio_lang[i], '\0', sizeof(src_profile_id.audio_lang[i]));
                        memset(&src_profile_id.subt_lang[i], '\0', sizeof(src_profile_id.subt_lang[i]));

                        src_data_id.data = (XUCHAR*)&src_profile_id;
                        src_data_id.length = sizeof(src_profile_id);

                         if(stat == X_OK)
                            stat = XCATALOG_SetPropData((XCATHANDLE)Trans_handle,srcPrgHandle,E_XCATALOG_PROP_TRANSCODE_BOOKING_PROFILES,(XCDATA*)&src_data_id);

                        XDEBUG_LOW_REPORT_1 (0u, "After reseting profile id. stat:%d", stat );

                        transcode_prog_id.TransProgramId[i]=XPROGRAM_ID_ILLEGAL;

                        src_data_id.data = (XUCHAR*)&transcode_prog_id;
                        src_data_id.length = sizeof(transcode_prog_id);

                        if(stat == X_OK)
                            stat = XCATALOG_SetPropData((XCATHANDLE)Trans_handle,srcPrgHandle,E_XCATALOG_PROP_TRANSCODE_PROG_IDS,(XCDATA*)&src_data_id);

                        XDEBUG_LOW_REPORT_1 (0u, "After reseting program id. stat", stat );

                    }
                }
                break;
            }
        }
    }

    XDEBUG_LOW_REPORT_2 (0u, "stat :%d prog_handle:%d", stat, *prog_handle);
    return stat;
}

PRVFUNC XSTATUS TRANSCODE_AddInternal(_in_	TRANSCODEHANDLE  Trans_handle, _out_ TRANSCODEPROGHANDLE *prog_handle)
{


	XSTATUS stat = X_OK;
	stat = TRANSCODE_DB_New_Program((TRANSCODE_DBCURSOR)Trans_internal_handle,  (TRANSCODE_DBPROGHANDLE *)prog_handle);


	if (stat != X_OK)
		*prog_handle = XPROGHANDLE_ILLEGAL;

	return stat;

}
PUBFUNC XSTATUS TRANSCODE_Delete(_in_  TRANSCODEHANDLE  Trans_handle,_in_ TRANSCODEPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_Delete)
	XSTATUS stat = X_OK;
	TRANSCODE_PROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
	XCATALOG_CONFIRM_DELETION_STATUS confirm_deletion_stat = E_XCATALOG_CONFIRM_DELETION_STATUS_ILLEGAL;
	XBOOL is_transfering = XFALSE;

	GET_TRANSCODE_PROGRAM_HANDLE(prog_handle);

	stat = TRANSCODE_GetProgramId (Trans_handle,prog_handle,&prog_id);

	if(stat == X_OK)
	    stat = TRANSCODE_SetPropBool(Trans_handle, prog_handle, E_XCATALOG_PROP_IS_DELETED, XTRUE);
	if(stat == X_OK)
		stat = TRANSCODE_GetPropBool(Trans_handle, prog_handle,E_XCATALOG_PROP_IS_BEING_TRANSFERRED,&is_transfering);
	if((stat == X_OK)&&(is_transfering == XTRUE)){
		stat = XSTATUS_ASYNCHRONOUS;
	}
	if (stat == X_OK ){
		stat = TRANSCODE_GetDeleteConfirmation(prog_id, &confirm_deletion_stat);
	}
	XDEBUG_LOW_REPORT_2 (0u, "stat:%d confirm_deletion_stat:%d", stat, confirm_deletion_stat);

	if (stat == X_OK )
	{
		if (confirm_deletion_stat == E_XCATALOG_CONFIRM_DELETION_STATUS_WAIT)
		{
			stat = XSTATUS_ASYNCHRONOUS;

		}
		else
		{
			stat = TRANSCODE_ActualDelete(Trans_handle, prog_handle,prog_id);

		}

	}

	/*debugging*/
	XDEBUG_LOW_REPORT_4(XDEBUG_LABU_MSG_FLAG , "cat_handle0x%x,prog_handle:%d,prog_id:%d stat:0x%x\n",
		Trans_handle, prog_handle, prog_id, stat);
	return stat;
}
PRVFUNC XSTATUS TRANSCODE_ActualDelete(_in_  TRANSCODEHANDLE  Trans_handle,_in_ TRANSCODEPROGHANDLE prog_handle,
												TRANSCODE_PROGRAM_ID prog_id)

{
	XDEBUG_DEFINE_FUNC(TRANSCODE_ActualDelete)

	XSTATUS stat = X_OK;
    XCLIENT_ID clientID = XCLIENT_ILLEGAL_ID;
	XPROGHANDLE	src_prog_handle;
	XCATHANDLE	internal_cat_handle;
	XDATA src_data_id;
	XTRANSCODE_PROGRAM_ID_LIST transcode_program_ids = {{0}};
	XTRANSCODE_PROFILE_ID_LIST profile_id = {{0,}};
	XUSHORT i=0;

	GET_TRANSCODE_PROGRAM_HANDLE(prog_handle);

	XDEBUG_LOW_REPORT_3 (0u, "Trans_handle:%d prog_handle:%d prog_id:%d", Trans_handle, prog_handle, prog_id );

	stat = CATALOG_GetInternalHandle(&internal_cat_handle);

	if(stat == X_OK){
		stat = TRANSCODE_GetPropShort(Trans_handle, prog_handle,
                E_XCATALOG_PROP_SOURCE_PROG_HANDLE,&src_prog_handle);
	}
    if (stat == X_OK) {
        stat = TRANSCODE_GetPropNumber (Trans_handle, prog_handle,
                 E_XCATALOG_PROP_BOOKING_CLIENT_ID, &clientID);
    }
	if(stat == X_OK){
		stat = XCLIENT_NotifyEvent(E_XCATALOG_NOTIFY_PROGRAM_DELETED, prog_id, XFALSE, clientID);
	}

   if (stat == X_OK){
		stat = TRANSCODE_DeleteTranscodeFile(Trans_handle,prog_handle);
   	}
	if (stat == X_OK){
		stat = TRANSCODE_DB_Delete(Trans_internal_handle,prog_handle);
	}

#ifdef XTVSER_FEATURE_EMD_SUPPORT
    if ((stat == X_OK) && (CATALOG_IsSignUPDelInProgress() == XFALSE)) {
        stat = DBP_DeleteProgram (PVRDB_DB_TYPE_TRANSCODE, 1, &prog_id);
    }
#endif

	if(stat == X_OK){
		src_data_id.data = (XUCHAR*)&transcode_program_ids;
        src_data_id.length = sizeof(transcode_program_ids);

		stat = XCATALOG_GetPropData(internal_cat_handle,src_prog_handle,E_XCATALOG_PROP_TRANSCODE_PROG_IDS,&src_data_id);
	}

	if(stat == X_OK){
        src_data_id.data = (XUCHAR*)&profile_id;
        src_data_id.length = sizeof(profile_id);

        stat = XCATALOG_GetPropData(internal_cat_handle,src_prog_handle,E_XCATALOG_PROP_TRANSCODE_BOOKING_PROFILES,&src_data_id);
    }

	XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

	for(i=0;i<XCATALOG_MAX_TRANS_PROFILE_IDS;i++)
    {
        {
            XDEBUG_LOW_REPORT_2(0u, "%d) %u", i, profile_id.TransProfileId[i] );
            XDEBUG_LOW_REPORT_3(0u, "audio_lang:'%.*s' size:%d", sizeof(profile_id.audio_lang[i]),
                profile_id.audio_lang[i], sizeof(profile_id.audio_lang[i]));
            XDEBUG_LOW_REPORT_3(0u, "subt_lang:'%.*s' size:%d", sizeof(profile_id.subt_lang[i]),
                profile_id.subt_lang[i], sizeof(profile_id.subt_lang[i]));
        }

    	XDEBUG_LOW_REPORT_2 (0u, "prog_id:%d profile_id(not initialized):%d", transcode_program_ids.TransProgramId[i], profile_id.TransProfileId[i]);

		if((transcode_program_ids.TransProgramId[i] == prog_id))
       	{
         	profile_id.TransProfileId[i] = XPROFILE_ID_ILLEGAL;
            memset(&profile_id.audio_lang[i],0,sizeof(profile_id.audio_lang[i]));
            memset(&profile_id.subt_lang[i],0,sizeof(profile_id.subt_lang[i]));
            src_data_id.data = (XUCHAR*)&profile_id;
            src_data_id.length = sizeof(profile_id);
            stat = XCATALOG_SetPropData(internal_cat_handle,src_prog_handle,E_XCATALOG_PROP_TRANSCODE_BOOKING_PROFILES,(XCDATA*)&src_data_id);

			XDEBUG_LOW_REPORT_1(0u, "stat:%d reseting profile id", stat );

            transcode_program_ids.TransProgramId[i] = XPROGRAM_ID_ILLEGAL;
            src_data_id.data = (XUCHAR*)&transcode_program_ids;
            src_data_id.length = sizeof(transcode_program_ids);
            stat = XCATALOG_SetPropData(internal_cat_handle,src_prog_handle,E_XCATALOG_PROP_TRANSCODE_PROG_IDS,(XCDATA*)&src_data_id);

			XDEBUG_LOW_REPORT_1(0u, "stat:%d reseting profile id", stat );

            break;
      	}
    }

	if (stat == X_OK){
		stat = TRANSCODE_RefreshAllCatalogViews(Trans_handle,prog_handle, E_COMMIT_DEL);
	}

	if (stat == X_OK)
		stat = TRANSCODE_CommitItem(Trans_handle,prog_handle);

	if(stat == X_OK)
        stat = XCLIENT_NotifyEvent(E_XCATALOG_NOTIFY_PROGRAM_DELETED, prog_id, XTRUE, clientID);

    return stat;

}




PRVFUNC XSTATUS TRANSCODE_DeleteTranscodeFile(_in_  TRANSCODEHANDLE  Trans_handle,_in_ TRANSCODEPROGHANDLE prog_handle)
{

	XDEBUG_DEFINE_FUNC(TRANSCODE_DeleteTranscodeFile)
	XSTATUS stat = X_OK;
	XUCHAR		file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
    XCATHANDLE  cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE src_prog_handle = XPROGHANDLE_ILLEGAL;
    XULONG total_size_kb = 0;
    XULONG  trans_size_kb = 0;
    XBOOL   is_quota_reserved = XFALSE;


#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
     stat = TRANSCODE_GetPropString(Trans_handle, prog_handle, E_XCATALOG_PROP_FULL_FILE_PATH, file_name);
#else
    stat = TRANSCODE_GetPropString(Trans_handle,prog_handle,E_XCATALOG_PROP_FILE_NAME,file_name);
#endif

    if ((stat == X_OK) && (!strcmp((char *)file_name, ""))) {
        stat = XCATALOG_ERR_FILE_DOESNT_EXIST;
    }

	if(stat == X_OK)
		stat = CTLG_WL_DeleteFile(file_name);

    if(stat == X_OK){

        stat = TRANSCODE_GetPropShort(Trans_handle,prog_handle,E_XCATALOG_PROP_SOURCE_PROG_HANDLE,&src_prog_handle);

		if(stat == X_OK)
                stat = TRANSCODE_GetPropBool(Trans_handle,prog_handle,E_XCATALOG_PROP_IS_QUOTA_RESERVED,&is_quota_reserved);

            if(stat == X_OK)
		{
            stat = CATALOG_GetInternalHandle(&cat_handle);

            if((stat == X_OK)&&(is_quota_reserved == XTRUE))
			{

            stat = XCATALOG_GetPropNumber(cat_handle,src_prog_handle,E_XCATALOG_PROP_TOTAL_TRANSCODE_SIZE_KB,&total_size_kb);

            if(stat == X_OK)
            stat = TRANSCODE_GetPropNumber(Trans_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_SIZE_KB,&trans_size_kb);

            total_size_kb = total_size_kb - trans_size_kb;

            if(stat == X_OK)
            stat = XCATALOG_SetPropNumber(cat_handle,src_prog_handle,E_XCATALOG_PROP_TOTAL_TRANSCODE_SIZE_KB,total_size_kb);

            }
        }
    }



	return X_OK;
	/*todo*/

}
PUBFUNC  XSTATUS TRANSCODE_GetDeleteConfirmation( TRANSCODE_PROGRAM_ID prog_id,
									XCATALOG_CONFIRM_DELETION_STATUS *confirm_deletion_stat)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_GetDeleteConfirmation)

    XSTATUS stat =X_OK;

	stat = CATALOG_GetDeleteConfirmation((XPROGRAM_ID)prog_id,confirm_deletion_stat);



	return stat;

}

PUBFUNC XSTATUS TRANSCODE_ContinueDeletion(_in_ TRANSCODEHANDLE  Trans_handle,
							              _in_ XPROGHANDLE prog_handle)
{


	XDEBUG_DEFINE_FUNC(TRANSCODE_ContinueDeletion)

	XSTATUS stat = X_OK;
	XBOOL is_to_del = XFALSE;


	stat = TRANSCODE_GetPropBool(Trans_handle,prog_handle, E_XCATALOG_PROP_IS_DELETED,
									  &is_to_del);
	if((stat == X_OK) && (is_to_del == XFALSE))
	{
		XDEBUG_WARNING_1(0u,"Trying to continue deletion of prog_handle:%d which was not set to be deleted", prog_handle);
		stat = XCATALOG_ERR_INVALID_PARAMS;
	}

	/* Continue deletion process */
	if ((stat == X_OK) && (is_to_del == XTRUE))
	{
		stat = TRANSCODE_Delete(Trans_handle, prog_handle);
	}

	return stat;


}


/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_GetPropChar(
									 _in_  TRANSCODEHANDLE     Trans_handle,
									 _in_  TRANSCODEPROGHANDLE prog_handle,
									 _in_  TRANSCODE_PROP prop_num,
									 _out_ XUCHAR         *pVal /* \XRPC OUT */ )
{
	/*TBD- rewrite this function:
		- Check property size is UCHAR.
		- Navigate all XUCHAR properties from XCATALOG_GetPropNumber to this function */

	return TRANSCODE_GetPropNumber(Trans_handle, prog_handle,prop_num,(XULONG*)pVal);
}
/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_GetPropShort(
									  _in_  TRANSCODEHANDLE     Trans_handle,
									  _in_  TRANSCODEPROGHANDLE prog_handle,
									  _in_  TRANSCODE_PROP prop_num,
									  _out_ XUSHORT         *pVal /* \XRPC OUT */ )
{
	XULONG temp_value =0;
	XSTATUS status;

	status =  TRANSCODE_GetPropNumber(Trans_handle, prog_handle,prop_num,&temp_value);
	*pVal = (XUSHORT)temp_value;

	return status;
}
/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_GetPropLong(
									 _in_  TRANSCODEHANDLE		Trans_handle,
									 _in_  TRANSCODEPROGHANDLE		prog_handle,
									 _in_  TRANSCODE_PROP	prop_num,
									 _out_ XULONG			*pVal /* \XRPC OUT */ )
{

	/*TBD- rewrite this function:
	- Check property size is ULONG.
	- Navigate all XULONG properties from XCATALOG_GetPropNumber to this function */

	return TRANSCODE_GetPropNumber(Trans_handle, prog_handle,prop_num,pVal);

}


PUBFUNC XSTATUS TRANSCODE_GetPropBool(TRANSCODEHANDLE Trans_handle,
									 TRANSCODEPROGHANDLE prog_handle,
									 TRANSCODE_PROP prop_num,
									 XBOOL *val)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_GetPropBool)

	XSTATUS stat = X_OK;    /* function return status */
	XSTATUS Trans_lock_stat = X_ERROR; /*catalog lock status*/

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (Trans_handle == XTRANSCODEHANDLE_ILLEGAL)) {
		stat = E_TRANSCODE_NULL_POINTER;
	}

	/*lock catalog*/
	if (stat == X_OK)
	{
		Trans_lock_stat = TRANSCODE_Lock ();
		stat = Trans_lock_stat;
	}

	GET_TRANSCODE_PROGRAM_HANDLE(prog_handle);

	if (stat == X_OK) {
		stat = TRANSCODE_DB_Read_Prop_Bool(Trans_internal_handle, prog_handle,
				prop_num, val);

	}



	/*unlock catalog*/
	if (Trans_lock_stat == X_OK)
		Trans_lock_stat = TRANSCODE_UnLock ();
	if ((Trans_lock_stat != X_OK) && (stat == X_OK))
		stat = Trans_lock_stat;



	return stat;
}


/***###############Property Read Functions  End ################*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_GetPropNumber(TRANSCODEHANDLE Trans_handle,
									   TRANSCODEPROGHANDLE prog_handle,
									   TRANSCODE_PROP prop_num,
									   XULONG *val)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_GetPropNumber)

		XSTATUS stat = X_OK;    /* function return status */
	XSTATUS Trans_lock_stat = X_ERROR; /*catalog lock status*/


	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (Trans_handle == XTRANSCODEHANDLE_ILLEGAL)) {
		stat = E_TRANSCODE_NULL_POINTER;;
	}

	/*lock catalog*/
	if (stat == X_OK) {
		Trans_lock_stat = TRANSCODE_Lock ();
		stat = Trans_lock_stat;
	}
	GET_TRANSCODE_PROGRAM_HANDLE(prog_handle);


	if (stat == X_OK) {

		stat = TRANSCODE_DB_Read_Prop_Num(Trans_internal_handle, prog_handle,
				prop_num, val);
	}

	/*unlock catalog*/

	if (Trans_lock_stat == X_OK)
		Trans_lock_stat = TRANSCODE_UnLock ();
	if ((Trans_lock_stat != X_OK) && (stat == X_OK))
		stat = Trans_lock_stat;

	return (stat);
}


/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_GetPropXI64 (
									  _in_ TRANSCODEHANDLE Trans_handle,
									  _in_ TRANSCODEPROGHANDLE prog_handle,
									  _in_ TRANSCODE_PROP prop_num,
									  _out_ XI64 *pVal		/* \XRPC OUT */)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_GetPropXI64)

	XSTATUS stat = X_OK;
	XSTATUS Trans_lock_stat = X_ERROR; /*catalog lock status*/

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (Trans_handle == XTRANSCODEHANDLE_ILLEGAL)) {
		stat = E_TRANSCODE_NULL_POINTER;
	}

	if (stat == X_OK) {
		Trans_lock_stat = TRANSCODE_Lock ();
		stat = Trans_lock_stat;
	}

	GET_TRANSCODE_PROGRAM_HANDLE(prog_handle);

	/* Read directly from DB */
	if (stat == X_OK) {
		stat = TRANSCODE_DB_Read_Prop_XI64(Trans_internal_handle, prog_handle, prop_num, pVal);
	}


	/*unlock catalog*/
	if (Trans_lock_stat == X_OK)
		Trans_lock_stat = TRANSCODE_UnLock ();
	if ((Trans_lock_stat != X_OK) && (stat == X_OK))
		stat = Trans_lock_stat;

	return  (stat);

}


PUBFUNC XSTATUS TRANSCODE_GetPropData(TRANSCODEHANDLE Trans_handle,
									 TRANSCODEPROGHANDLE prog_handle,
									 TRANSCODE_PROP prop_num,
									 XDATA *data)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_GetPropData)

		XSTATUS stat = X_OK;
	XSTATUS Trans_lock_stat = X_ERROR; /*catalog lock status*/

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (Trans_handle == XTRANSCODEHANDLE_ILLEGAL)) {
		stat = E_TRANSCODE_NULL_POINTER;
	}

	/*lock catalog*/
	if (stat == X_OK) {
		Trans_lock_stat = TRANSCODE_Lock ();
		stat = Trans_lock_stat;
	}

	GET_TRANSCODE_PROGRAM_HANDLE(prog_handle);

	if (stat == X_OK) {

        switch(prop_num)
        {
           case E_XCATALOG_PROP_LICENSE_BLOB:

                    stat = TRANSCODE_GetPropShort(Trans_internal_handle,
                     prog_handle,E_XCATALOG_PROP_LICENSE_BLOB_LENGTH,&data->length);
                    break;

            case E_XCATALOG_PROP_SUB_LICENSE_BLOB:
                    stat = TRANSCODE_GetPropShort(Trans_internal_handle,
                     prog_handle,E_XCATALOG_PROP_SUB_LICENSE_BLOB_LENGTH,&data->length);
                    break;

        }


        if (stat == X_OK)
		stat = TRANSCODE_DB_Read_Prop_Data(Trans_internal_handle, prog_handle, prop_num, data);

	}


	/*unlock catalog*/
	if (Trans_lock_stat == X_OK)
		Trans_lock_stat = TRANSCODE_UnLock ();
	if ((Trans_lock_stat != X_OK) && (stat == X_OK))
		stat = Trans_lock_stat;

	return  (stat);
}


/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_GetPropString(TRANSCODEHANDLE Trans_handle,
									   TRANSCODEPROGHANDLE prog_handle,
									   TRANSCODE_PROP prop_num,
									   XUCHAR *str)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_GetPropString)

	XSTATUS stat = X_OK;
	XSTATUS Trans_lock_stat = X_ERROR; /*catalog lock status*/

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (Trans_handle == XTRANSCODEHANDLE_ILLEGAL)) {
		stat = E_TRANSCODE_NULL_POINTER;
	}

	/*lock catalog*/
	if (stat == X_OK) {
		Trans_lock_stat = TRANSCODE_Lock ();
		stat = Trans_lock_stat;
	}
	GET_TRANSCODE_PROGRAM_HANDLE(prog_handle);
	if((stat == X_OK)&&(CATALOG_IsVirtual(prop_num))){

		stat = Transode_CalculateVirtualPropertyString(Trans_internal_handle,prog_handle,prop_num,str);
	}
	else if (stat == X_OK) {

	stat = TRANSCODE_DB_Read_Prop_Str(Trans_internal_handle, prog_handle,
				prop_num, str);

	}



	/*unlock catalog*/
	if (Trans_lock_stat == X_OK)
		Trans_lock_stat = TRANSCODE_UnLock ();
	if ((Trans_lock_stat != X_OK) && (stat == X_OK))
		stat = Trans_lock_stat;

	return  (stat);
}

PRVFUNC XSTATUS Transode_CalculateVirtualPropertyString(TRANSCODEHANDLE Trans_handle,
									   TRANSCODEPROGHANDLE prog_handle,
									   TRANSCODE_PROP prop_num,
									   XUCHAR *str)
{

	XDEBUG_DEFINE_FUNC(Transode_CalculateVirtualPropertyString)
	XSTATUS stat = X_OK;
	XSTATUS Trans_lock_stat = X_ERROR; /*catalog lock status*/

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (Trans_handle == XTRANSCODEHANDLE_ILLEGAL)) {
		stat = E_TRANSCODE_NULL_POINTER;
}

/*lock catalog*/
	if (stat == X_OK) {
		Trans_lock_stat = TRANSCODE_Lock ();
		stat = Trans_lock_stat;
	}
	if((stat == X_OK)&&(prop_num == E_XCATALOG_PROP_FULL_FILE_PATH)){
		stat = CalcFullTranscodeFilePathName(Trans_handle,prog_handle,str);

	}

	if (Trans_lock_stat == X_OK)
		Trans_lock_stat = TRANSCODE_UnLock ();
	if ((Trans_lock_stat != X_OK) && (stat == X_OK))
		stat = Trans_lock_stat;

	return	(stat);

}
PRVFUNC XSTATUS	CalcFullTranscodeFilePathName(_in_  TRANSCODEHANDLE Trans_handle,
									 _in_   TRANSCODEPROGHANDLE prog_handle,
									 _out_ XUCHAR	   *str)
/*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CalcFullTranscodeFilePathName)
	XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO	device_search_info;
	XDEVMAN_LOGICAL_DEVICE_HANDLE		device_handle;
	XDEVMAN_LOGICAL_DEVICE_INFO			device_info;
	int		len;
	XSTATUS status;
	XUCHAR		file_name[XFILE_NAME_MAX_LEN] = "";
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
        XDEVMAN_LOGICAL_DEVICE_PROP device_prop;
        XUCHAR  disk_id[XDEVMAN_MAX_UNIQUE_DISK_ID_LEN];
        XDATA   value;
#endif


#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT

        status = TRANSCODE_GetPropString(Trans_handle, prog_handle, E_XCATALOG_PROP_UNIQUE_DISK_ID, disk_id);
        XERR_GO(status == XSTATUS_OK);
        XDEBUG_LOW_REPORT_1(0u,"Unique disk id [%s]",disk_id);
        value.data = disk_id;
        value.length = strlen((char *)value.data);

        device_prop = XDEVMAN_LOGICAL_DEVICE_PROP_DISK_UNIQUE_ID;
        status = XDEVMAN_FindLogicalDeviceHandleEx(device_prop, &value,&device_handle); XERR_GO(status == XSTATUS_OK);
        value.length = XDEVMAN_MAX_DRIVE_LETTER_LENGTH;
        status = XDEVMAN_GetLogicalDeviceProp(device_handle,XDEVMAN_LOGICAL_DEVICE_PROP_DRIVE_LETTER,&value);                   XERR_GO(status == XSTATUS_OK);
        XDEBUG_LOW_REPORT_2(0u," Drive letter %s status %d",value.data,status);
        strncpy((char *)str, (char *)value.data, XDEVMAN_MAX_DRIVE_LETTER_LENGTH/*???*/);

#else



	device_search_info.key = E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_LABEL;
	status = TRANSCODE_GetPropString(Trans_handle, prog_handle,
									E_XCATALOG_PROP_DISK_LABEL, device_search_info.value.diskLabel);
	XERR_GO(status == XSTATUS_OK);
    if(strcmp((char*)(device_search_info.value.diskLabel), "")==0){
    status = GetExternalDriveLetter(str);
    XERR_GO(status == XSTATUS_OK);
    }

	else{
    status = XDEVMAN_FindLogicalDeviceHandle(&device_search_info, &device_handle);	XERR_GO(status == XSTATUS_OK);
	status = XDEVMAN_GetDeviceInfo(device_handle, &device_info);					XERR_GO(status == XSTATUS_OK);

	strncpy(str, device_info.deviceSpec.diskInfo.driveLetter, XDEVMAN_MAX_DRIVE_LETTER_LENGTH/*???*/);
    }
#endif
	len = strlen((char *)str);
#ifndef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
	status = (len != (XDEVMAN_MAX_DRIVE_LETTER_LENGTH/*???*/-1)) ? XCATALOG_ERR_INVALID_PARAMS : status;
	XERR_GO(status == XSTATUS_OK);
#endif

	str[len] = '\\';

	status = TRANSCODE_GetPropString(Trans_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, file_name);
	XERR_GO(status == XSTATUS_OK);
		if (!strcmp((char *)file_name, "")) {
       	 str[0] = '\0';
    }
	else{
		strncpy((char *)&str[len+1],(char *)file_name,XFILE_NAME_MAX_LEN);
	}
	XDEBUG_EXIT_POINT;

	str[0] = (status != XSTATUS_OK) ? '\0' : str[0];
//	status = (status != XSTATUS_OK) ? XCATALOG_ERR_INVALID_PARAMS : status;
	return (status);
}

PRVFUNC XSTATUS	GetExternalDriveLetter(_out_ XUCHAR *drive_letter)
/*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetExternalDriveLetter)
	XDEVMAN_LOGICAL_DEVICE_INFO		devices_info;
	XDEVMAN_LOGICAL_DEVICE_HANDLE	devices_handle[XDEVMAN_MAX_DEVICES];
	XUSHORT	devices_num;
	XSTATUS status;

	status = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION, devices_handle,&devices_num);
	XERR_GO(status == XSTATUS_OK);
	if (devices_num <= 0)
	{
		status = XSTATUS_ERROR;
		XERR_AB(status == XSTATUS_OK);
	}

	status = XDEVMAN_GetDeviceInfo(devices_handle[0], &devices_info);
	XERR_GO(status == XSTATUS_OK);
    strncpy((char *)drive_letter, (char *)devices_info.deviceSpec.diskInfo.driveLetter, XDEVMAN_MAX_DRIVE_LETTER_LENGTH);
	XDEBUG_EXIT_POINT;
	return(status);
}


/***###############Property Read Functions End  ################*/

/***###############Property Set Functions Start  ################*/
PUBFUNC XSTATUS TRANSCODE_SetPropData(
            _in_ TRANSCODEHANDLE     Trans_handle,
            _in_ TRANSCODEPROGHANDLE prog_handle,
            _in_ TRANSCODE_PROP     prop_num,
            _in_ XCDATA         *pData)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_SetPropData)

	XSTATUS stat = X_OK;


	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (Trans_handle == XTRANSCODEHANDLE_ILLEGAL)) {
		stat = E_TRANSCODE_NULL_POINTER;
	}
    /*Change the program handle to make it transode db specific*/
	GET_TRANSCODE_PROGRAM_HANDLE(prog_handle);


	if (stat == X_OK) {
        stat = TRANSCODE_SetPropDataInternal (Trans_handle, prog_handle, prop_num, pData, XTRUE);
	}
    if ((stat == X_OK) && (TRANSCODE_IsCommitRequiredOnPropChange(prop_num)==XTRUE)){

        stat = TRANSCODE_CommitItem (Trans_handle,prog_handle);
    }
    if (stat == X_OK)

     stat =  TRANSCODE_RefreshCatalogViews(Trans_handle,prog_handle,prop_num);

	if (stat == X_OK)
	{
		stat = TRANSCODE_notifyPropertyChanged(Trans_handle, prog_handle, prop_num, XTRUE);

	}

    return  (stat);
}

/*===========================================================================*/
PRVFUNC  XSTATUS TRANSCODE_SetPropDataInternal(TRANSCODEHANDLE Trans_handle,
											 TRANSCODEPROGHANDLE prog_handle,
											 TRANSCODE_PROP prop_num,
											 XCDATA *data,
											 _in_ XBOOL do_commit)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_SetPropDataInternal)

		XSTATUS stat = X_OK; /*function status*/
	XSTATUS Trans_lock_stat = X_ERROR; /*catalog lock status*/

	/*lock catalog*/
	if (stat == X_OK) {
		Trans_lock_stat = TRANSCODE_Lock ();
		stat = Trans_lock_stat;
	}
	GET_TRANSCODE_PROGRAM_HANDLE(prog_handle);

    /*Internally write the length of the properties*/


    switch(prop_num)
    {

        case E_XCATALOG_PROP_LICENSE_BLOB:

                stat = TRANSCODE_DB_Write_Prop_Num(Trans_internal_handle,
                 prog_handle,E_XCATALOG_PROP_LICENSE_BLOB_LENGTH,data->length);
                break;

        case E_XCATALOG_PROP_SUB_LICENSE_BLOB:
                stat = TRANSCODE_DB_Write_Prop_Num(Trans_internal_handle,
                 prog_handle,E_XCATALOG_PROP_SUB_LICENSE_BLOB_LENGTH,data->length);
                break;

    }

    if (stat == X_OK)

	stat = TRANSCODE_DB_Write_Prop_Data(Trans_internal_handle, prog_handle, prop_num, (XDATA *) data);


	/*unlock catalog*/
	if (Trans_lock_stat == X_OK)
		Trans_lock_stat = TRANSCODE_UnLock ();
	if ((Trans_lock_stat != X_OK) && (stat == X_OK))
		stat = Trans_lock_stat;

	return (stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_SetPropString(
            _in_ TRANSCODEHANDLE     Trans_handle,
            _in_ TRANSCODEPROGHANDLE prog_handle,
            _in_ TRANSCODE_PROP     prop_num,
            _in_ XUCHAR         *str)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_SetPropString)

	XSTATUS stat = X_OK;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (Trans_handle == XTRANSCODEHANDLE_ILLEGAL)) {
		stat = E_TRANSCODE_NULL_POINTER;
	}
	GET_TRANSCODE_PROGRAM_HANDLE(prog_handle);

	if (stat == X_OK) {
        stat = TRANSCODE_SetPropStringInternal (Trans_handle, prog_handle, prop_num, str, XTRUE);
	}

    if ((stat == X_OK) && (TRANSCODE_IsCommitRequiredOnPropChange(prop_num)==XTRUE)){

        stat = TRANSCODE_CommitItem (Trans_handle,prog_handle);
    }
    if (stat == X_OK)
    {

        stat =  TRANSCODE_RefreshCatalogViews(Trans_handle,prog_handle,prop_num);

    }
	if (stat == X_OK)
	{
		stat = TRANSCODE_notifyPropertyChanged(Trans_handle, prog_handle, prop_num, XTRUE);

	}


    return  (stat);
}

/*===========================================================================*/
PRVFUNC XSTATUS TRANSCODE_SetPropStringInternal(TRANSCODEHANDLE Trans_handle _in_,
											  _in_ TRANSCODEPROGHANDLE prog_handle,
											  _in_ TRANSCODE_PROP prop_num ,
											  _in_ XUCHAR *str,
											  _in_ XBOOL do_commit)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_SetPropStringInternal)

		XSTATUS stat = X_OK; /*function status*/
	XSTATUS Trans_lock_stat = X_ERROR; /*catalog lock status*/


	/*lock catalog*/
	if (stat == X_OK) {
		Trans_lock_stat = TRANSCODE_Lock ();
		stat = Trans_lock_stat;
	}
	GET_TRANSCODE_PROGRAM_HANDLE(prog_handle);

	if (stat == X_OK) {
		stat = TRANSCODE_DB_Write_Prop_Str(Trans_internal_handle, prog_handle,
				prop_num, str);
#ifdef XTVSER_FEATURE_EMD_SUPPORT
        if (stat == X_OK)
            TRANSCODE_PropertyUpdatePPVRDB(Trans_handle,prog_handle,prop_num, str);
#endif

	}
	/*unlock catalog*/
	if (Trans_lock_stat == X_OK)
		Trans_lock_stat = TRANSCODE_UnLock ();
	if ((Trans_lock_stat != X_OK) && (stat == X_OK))
		stat = Trans_lock_stat;

	return  (stat);
}


/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_SetPropNumber(
        _in_ TRANSCODEHANDLE     Trans_handle,
        _in_ TRANSCODEPROGHANDLE prog_handle,
        _in_ TRANSCODE_PROP     prop_num,
        _in_ XULONG         val)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_SetPropNumber)

		XSTATUS stat = X_OK;
	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (Trans_handle == XTRANSCODEHANDLE_ILLEGAL)) {
		stat = E_TRANSCODE_NULL_POINTER;
	}
	GET_TRANSCODE_PROGRAM_HANDLE(prog_handle);


	/*lock catalog*/

	if (stat == X_OK) {
		stat = TRANSCODE_SetPropNumberInternal (Trans_handle, prog_handle, prop_num, val, XTRUE);
	}

    if ((stat == X_OK) && (TRANSCODE_IsCommitRequiredOnPropChange(prop_num)==XTRUE))
    {

        stat = TRANSCODE_CommitItem (Trans_handle,prog_handle);
    }
    if (stat == X_OK)
    {

        stat =  TRANSCODE_RefreshCatalogViews(Trans_handle,prog_handle,prop_num);
    }

	if (stat == X_OK)
	{
		stat = TRANSCODE_notifyPropertyChanged(Trans_handle, prog_handle, prop_num, XTRUE);

	}



	if (stat != X_OK)
		XDEBUG_HIGH_REPORT_2(0u,"error setting prop no %d to val %d", prop_num, val);

	/* unlock catalog */


	return  (stat);
}
PRVFUNC XSTATUS TRANSCODE_SetPropNumberInternal(_in_ TRANSCODEHANDLE Trans_handle,
											  _in_ TRANSCODEPROGHANDLE prog_handle,
											  _in_ TRANSCODE_PROP prop_num,
											  _in_ XULONG val,
											  _in_ XBOOL do_commit)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_SetPropNumberInternal)
		XSTATUS stat = X_OK;
	XSTATUS Trans_lock_stat = X_ERROR;	/*catalog lock status*/
	XULONG old_val = 0;


	GET_TRANSCODE_PROGRAM_HANDLE(prog_handle);

	if (stat == X_OK) {
		Trans_lock_stat = TRANSCODE_Lock ();
		stat = Trans_lock_stat;
	}
	if(stat == X_OK)
		stat = TRANSCODE_GetPropNumber( Trans_handle, prog_handle, prop_num,(XULONG*)&old_val);

	if (stat == X_OK) {
		stat = TRANSCODE_DB_Write_Prop_Num (Trans_internal_handle, prog_handle, prop_num, val);
#ifdef XTVSER_FEATURE_EMD_SUPPORT
        if ((stat == X_OK) && (old_val != val))
            TRANSCODE_PropertyUpdatePPVRDB(Trans_handle,prog_handle,prop_num, &val);
#endif
	}

	if(prop_num == E_XCATALOG_PROP_CURRENT_TRANSFER_COUNT)
		stat = TRANSCODE_handlePropertyUpdate(Trans_handle,prog_handle,prop_num,val,old_val);

	if (Trans_lock_stat == X_OK)
		Trans_lock_stat = TRANSCODE_UnLock ();
	if ((Trans_lock_stat != X_OK) && (stat == X_OK))
		stat = Trans_lock_stat;

	return  (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_SetPropBool(_in_ TRANSCODEHANDLE     Trans_handle,
									 _in_ TRANSCODEPROGHANDLE prog_handle,
									 _in_ TRANSCODE_PROP     prop_num,
									 _in_ XBOOL         val)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_SetPropBool)

	XSTATUS stat = X_OK;


	stat = PSC_GetFatalError();

	/*lock catalog*/


	if ((stat == X_OK) && (Trans_handle == XTRANSCODEHANDLE_ILLEGAL)) {
		stat = E_TRANSCODE_NULL_POINTER;
	}

	GET_TRANSCODE_PROGRAM_HANDLE(prog_handle);
	if (stat == X_OK) {
			stat = TRANSCODE_SetPropBooleanInternal (Trans_handle, prog_handle, prop_num, val, XTRUE);
	}

    if (stat != X_OK)
            XDEBUG_HIGH_REPORT_2(0u,"error setting prop bool %d to val %d", prop_num, val);
    /* unlock catalog */
    if ((stat == X_OK) && (TRANSCODE_IsCommitRequiredOnPropChange(prop_num)==XTRUE)){

        stat = TRANSCODE_CommitItem (Trans_handle,prog_handle);
    }
    if (stat == X_OK)
	{
		stat =  TRANSCODE_RefreshCatalogViews(Trans_handle,prog_handle,prop_num);
    }
	if (stat == X_OK)
	{
		stat = TRANSCODE_notifyPropertyChanged(Trans_handle, prog_handle, prop_num, XTRUE);

	}




	return  (stat);
}


/*===========================================================================*/
PRVFUNC XSTATUS TRANSCODE_SetPropBooleanInternal(_in_ TRANSCODEHANDLE Trans_handle,
											   _in_ TRANSCODEPROGHANDLE prog_handle ,
											   _in_ TRANSCODE_PROP prop_num ,
											   _in_ XBOOL val ,
											   _in_ XBOOL do_commit )
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_SetPropBooleanInternal)

	XSTATUS stat = X_OK;
	XULONG old_val = 0;
	XSTATUS Trans_lock_stat = X_ERROR;	/*catalog lock status*/
	/* change value in DB */

	GET_TRANSCODE_PROGRAM_HANDLE(prog_handle);

	if (stat == X_OK) {
		Trans_lock_stat = TRANSCODE_Lock ();
		stat = Trans_lock_stat;
	}
	if(stat == X_OK)
		stat = TRANSCODE_GetPropBool( Trans_handle, prog_handle, prop_num,(XBOOL *)&old_val);

	if(stat == X_OK)
	{

		stat = TRANSCODE_DB_Write_Prop_Bool (Trans_internal_handle, prog_handle, prop_num, val);
#ifdef XTVSER_FEATURE_EMD_SUPPORT
        if ((stat == X_OK) && (old_val != val))
            TRANSCODE_PropertyUpdatePPVRDB(Trans_handle,prog_handle,prop_num, &val);
#endif
	}
	XERR_GO(stat == X_OK);

	if(prop_num == E_XCATALOG_PROP_IS_BEING_TRANSFERRED)
		stat = TRANSCODE_handlePropertyUpdate(Trans_handle,prog_handle,prop_num,(XULONG)val,old_val);
	XDEBUG_EXIT_POINT;

	if (Trans_lock_stat == X_OK)
		Trans_lock_stat = TRANSCODE_UnLock ();
	if ((Trans_lock_stat != X_OK) && (stat == X_OK))
		stat = Trans_lock_stat;

    return  (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_SetPropChar(
									 _in_ TRANSCODEHANDLE     Trans_handle,
									 _in_   TRANSCODEPROGHANDLE prog_handle,
									 _in_ TRANSCODE_PROP prop_num,
									 _in_ XUCHAR         val)
{
	/*TBD- rewrite this function:
	- Check property size is UCHAR.
	- Navigate all XUCHAR properties from TRANSCODE_GetPropNumber to this function */

	return TRANSCODE_SetPropNumber (Trans_handle,
		prog_handle, prop_num, (XULONG) val);
}
/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_SetPropShort(
									  _in_ TRANSCODEHANDLE     Trans_handle,
									  _in_ TRANSCODEPROGHANDLE prog_handle,
									  _in_ TRANSCODE_PROP prop_num,
									  _in_ XUSHORT         val)
{
	/*TBD- rewrite this function:
	- Check property size is USHORT.
	- Navigate all XUSHORT properties from TRANSCODE_GetPropNumber to this function */

	return TRANSCODE_SetPropNumber (Trans_handle,
		prog_handle, prop_num, (XULONG) val);

}
/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_SetPropLong(
									 _in_ TRANSCODEHANDLE     Trans_handle,
									 _in_ TRANSCODEPROGHANDLE prog_handle,
									 _in_ TRANSCODE_PROP prop_num,
									 _in_ XULONG         val)
{
	/*TBD- rewrite this function:
	- Check property size is ULONG.
	- Navigate all XULONG properties from TRANSCODE_GetPropNumber to this function */

	return TRANSCODE_SetPropNumber (Trans_handle,
		prog_handle, prop_num, val);

}
/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_SetPropXI64(
									 _in_ TRANSCODEHANDLE	Trans_handle,
									 _in_ TRANSCODEPROGHANDLE	prog_handle,
									 _in_ TRANSCODE_PROP prop_num,
									 _in_ XI64*	pVal	 /* \XRPC IN */)
{
	XSTATUS stat = X_OK;


	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (Trans_handle == XTRANSCODEHANDLE_ILLEGAL)) {
		stat = E_TRANSCODE_NULL_POINTER;
	}
	GET_TRANSCODE_PROGRAM_HANDLE(prog_handle);

	if (stat == X_OK) {
		stat = TRANSCODE_SetPropXI64Internal (Trans_handle, prog_handle, prop_num, pVal, XTRUE);
	}

    if ((stat == X_OK) && (TRANSCODE_IsCommitRequiredOnPropChange(prop_num)==XTRUE)){

        stat = TRANSCODE_CommitItem (Trans_handle,prog_handle);
    }
    if (stat == X_OK)
	{
		stat =  TRANSCODE_RefreshCatalogViews(Trans_handle,prog_handle,prop_num);
    }
	if (stat == X_OK)
	{
		stat = TRANSCODE_notifyPropertyChanged(Trans_handle, prog_handle, prop_num, XTRUE);

	}


	return  (stat);
}
/*===========================================================================*/
PRVFUNC XSTATUS TRANSCODE_SetPropXI64Internal(
									 _in_ TRANSCODEHANDLE	Trans_handle,
									 _in_ TRANSCODEPROGHANDLE	prog_handle,
									 _in_ TRANSCODE_PROP prop_num,
									 _in_ XI64*	pVal,	 /* \XRPC IN */
									 _in_ XBOOL do_commit)
{
	//TBD- use a generic function to deal with all properties, in order to avoid duplication of code.
	XDEBUG_DEFINE_FUNC(TRANSCODE_SetPropXI64Internal)

	XSTATUS stat = X_OK; /*function status*/
	XSTATUS Trans_lock_stat = X_ERROR; /*catalog lock status*/



	/*lock catalog*/
	if (stat == X_OK) {
		Trans_lock_stat = TRANSCODE_Lock ();
		stat = Trans_lock_stat;
	}
	GET_TRANSCODE_PROGRAM_HANDLE(prog_handle);
	/* Write property in db */
	if (stat == X_OK)
		stat = TRANSCODE_DB_Write_Prop_XI64(Trans_internal_handle, prog_handle,
		prop_num, pVal);
#ifdef XTVSER_FEATURE_EMD_SUPPORT
        if (stat == X_OK)
            TRANSCODE_PropertyUpdatePPVRDB(Trans_handle,prog_handle,prop_num, pVal);
#endif

	/*unlock catalog*/
	if (Trans_lock_stat == X_OK)
		Trans_lock_stat = TRANSCODE_UnLock ();
	if ((Trans_lock_stat != X_OK) && (stat == X_OK))
		stat = Trans_lock_stat;

	return  (stat);
}
/*=================================*/

/***###############Property Set Functions End  ################*/

PRVFUNC XSTATUS TRANSCODE_notifyPropertyChanged(TRANSCODEHANDLE Trans_handle,
											  TRANSCODEPROGHANDLE prog_handle,
											  TRANSCODE_PROP prop_num,
											  XBOOL notify_clients)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_notifyPropertyChanged)
		XSTATUS stat = X_OK;
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;

	PSC_EVENT_DATA event_data; /* the data related to the internal notification */

	/*name of booking client of that program*/
	XCLIENT_ID clientID = XCLIENT_ILLEGAL_ID;

	GET_TRANSCODE_PROGRAM_HANDLE(prog_handle);

	stat = TRANSCODE_GetProgramId(Trans_handle, prog_handle, &prog_id);

	if(prog_id == current_added_prog) //disable notify from catalog to clients to increase performance
		return stat;


	/* send internal notification to other psc modules */
	if (stat == X_OK) {
		event_data.catalog_data.prog_id = prog_id;
		event_data.catalog_data.prop_num = prop_num;
		stat = XTV_Notify (E_PSC_EVENT_CATALOG_PROP_CHANGED, &event_data);
	}

	if ((stat == X_OK) && (notify_clients == XTRUE)) {
		stat = TRANSCODE_GetPropNumber (Trans_handle, prog_handle,
				E_XCATALOG_PROP_BOOKING_CLIENT_ID, &clientID);

		if (stat == X_OK)
			stat = XCLIENT_NotifyEvent (E_XCATALOG_NOTIFY_PROGRAM_UPDATED,
					prog_id, prop_num, clientID);
	}


	/*########################Add your code here #######################*/
	return stat;

}

PUBFUNC XSTATUS TRANSCODE_GetPropertyInfo (_in_ TRANSCODEHANDLE Trans_handle,
                                          _in_ TRANSCODE_PROP prop_num,
                                          _out_ XUSHORT *prop_size,
                                          _out_ XPROP_TYPE *prop_type)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_GetPropertyInfo)

	XSTATUS stat = X_OK; /*function status*/
	XSTATUS Trans_lock_stat = X_ERROR; /*catalog lock status*/


	/*lock catalog*/
	if (stat == X_OK) {
		Trans_lock_stat = TRANSCODE_Lock ();
		stat = Trans_lock_stat;
	}
	if(stat == X_OK)
		stat = TRANSCODE_DB_GetPropInfo(Trans_internal_handle,prop_num,prop_size,prop_type);

	if (Trans_lock_stat == X_OK)
		Trans_lock_stat = TRANSCODE_UnLock ();
	if ((Trans_lock_stat != X_OK) && (stat == X_OK))
		stat = Trans_lock_stat;

	return  (stat);

}

PUBFUNC XSTATUS TRANSCODE_DeleteAllItems(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle)
{

	XDEBUG_DEFINE_FUNC(TRANSCODE_DeleteAllItems)

	XDATA  pData;
	XTRANSCODE_PROGRAM_ID_LIST transcode_program_ids;
	XPROGHANDLE transProg_handle = XPROGHANDLE_ILLEGAL;
	XUSHORT i=0;
	XSTATUS	stat = X_OK;

	pData.data = (XUCHAR*)&transcode_program_ids;
	pData.length = sizeof(XTRANSCODE_PROGRAM_ID_LIST);

	stat = XCATALOG_GetPropData(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_PROG_IDS,&pData);

	/*chk the loop return always X_OK */
	for(i=0;i<XCATALOG_MAX_TRANS_PROFILE_IDS;i++)
	{
		if ((stat == X_OK) && (transcode_program_ids.TransProgramId[i]!= XPROGRAM_ID_ILLEGAL))
		{
			XDEBUG_LOW_REPORT_1(0u,"Transcode Entry with progid %d to be deleted  ",transcode_program_ids.TransProgramId[i]);
			stat =  XCATALOG_FindById(Trans_internal_handle,&transProg_handle,transcode_program_ids.TransProgramId[i]);
			if (stat == X_OK)
			{
				stat = TRANSCODE_Delete((TRANSCODEHANDLE)  cat_handle, transProg_handle);
				if(stat == XSTATUS_ASYNCHRONOUS)
					stat = X_OK;
			}
		}
	}
	return stat;

}

PUBFUNC XSTATUS TRANSCODE_DeletionInProcess( _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE src_prog_handle, _out_ XBOOL *in_progress)
{


	XDEBUG_DEFINE_FUNC(TRANSCODE_DeletionInProcess)
		XDATA  pData;
	XTRANSCODE_PROGRAM_ID_LIST transcode_program_ids;
	XUSHORT i=0;
	XSTATUS	stat = X_OK;

	pData.data = (XUCHAR*)&transcode_program_ids;
	pData.length = sizeof(XTRANSCODE_PROGRAM_ID_LIST);

	stat = XCATALOG_GetPropData(cat_handle,src_prog_handle,E_XCATALOG_PROP_TRANSCODE_PROG_IDS,&pData);

	for(i=0;i<XCATALOG_MAX_TRANS_PROFILE_IDS;i++)
	{
		if ((stat == X_OK) && (transcode_program_ids.TransProgramId[i]!= XPROGRAM_ID_ILLEGAL))
		{
			*in_progress = XTRUE;

			XDEBUG_LOW_REPORT_1(0u,"Deletion is in progress for  %d ",transcode_program_ids.TransProgramId[i]);
			break;
		}
	}


	return stat;

}
PUBFUNC XSTATUS  Transcode_CleanupInitializedProps(void)
{
	XDEBUG_DEFINE_FUNC(Transcode_CleanupInitializedProps)
	XULONG                num_of_items = 0;                     /*num of items in catalog*/
	XULONG                i = 0;
	XPROGHANDLE           prog_handle = XPROGHANDLE_ILLEGAL;
	XCATHANDLE 			  cat_handle = XCATHANDLE_ILLEGAL;
	XUSHORT				temp_short = 0;
	XSTATUS               pvr_lock_stat = XSTATUS_OK;
	XSTATUS				stat = X_OK;
	XULONG                reorder_status = 0;

	stat = CATALOG_GetTranscodeHandle(&cat_handle);
  	XERR_GO(stat == XSTATUS_OK);

	pvr_lock_stat = XCATALOG_Lock(cat_handle);
	stat = pvr_lock_stat;
  	XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_GetNumItems (cat_handle,&num_of_items);
  	XERR_GO(stat == XSTATUS_OK);
	for (i = 0 ; ((i < num_of_items)&&(stat == X_OK)); i++){
		stat = XCATALOG_GetItem(cat_handle, &prog_handle, i);
	    XERR_GO(stat == XSTATUS_OK);
		 stat = XCATALOG_GetPropShort (cat_handle, prog_handle, E_XCATALOG_PROP_CURRENT_TRANSFER_COUNT, &temp_short);
		XERR_GO(stat == XSTATUS_OK);
			if(temp_short!=0){
			stat = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_CURRENT_TRANSFER_COUNT,0);
			XERR_GO(stat == XSTATUS_OK);
			}

        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_MSP_REORDER_STATUS,&reorder_status);
        XERR_GO(stat == XSTATUS_OK);

        if (reorder_status !=0 ){
            stat = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_MSP_REORDER_STATUS,0);
            XERR_GO(stat == XSTATUS_OK);
		}

    }

	XDEBUG_EXIT_POINT;
	if (pvr_lock_stat == XSTATUS_OK)
	{
		pvr_lock_stat = XCATALOG_Unlock(cat_handle);
	}

	return stat;
}
PUBFUNC XSTATUS TRANSCODE_IsPropInitialized(TRANSCODEHANDLE Trans_handle,
										    TRANSCODEPROGHANDLE prog_handle,
										   TRANSCODE_PROP prop_num,
										   XBOOL *val)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_IsPropInitialized)

	XSTATUS stat = X_OK;
	XSTATUS Trans_lock_stat = X_ERROR; /*catalog lock status*/


	/*lock catalog*/
	if (stat == X_OK) {
		Trans_lock_stat = TRANSCODE_Lock ();
		stat = Trans_lock_stat;
	}
	GET_TRANSCODE_PROGRAM_HANDLE(prog_handle);
	if(stat == X_OK)
		stat = TRANSCODE_DB_Is_Initialized(Trans_internal_handle,prog_handle,prop_num,val);

	if (Trans_lock_stat == X_OK)
		Trans_lock_stat = TRANSCODE_UnLock ();
	if ((Trans_lock_stat != X_OK) && (stat == X_OK))
		stat = Trans_lock_stat;

	return stat;
}

PUBFUNC XSTATUS TRANSCODE_CommitItem (TRANSCODEHANDLE Trans_handle,
                                    TRANSCODEPROGHANDLE prog_handle)
{

	XDEBUG_DEFINE_FUNC(TRANSCODE_CommitItem)

		XSTATUS stat = X_OK;
	XSTATUS Trans_lock_stat = X_ERROR; /*catalog lock*/

	XDEBUG_APIENTER_2(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d)", Trans_handle, prog_handle);

	GET_TRANSCODE_PROGRAM_HANDLE(prog_handle);
	/*lock catalog*/
	if (stat == X_OK) {
		Trans_lock_stat = TRANSCODE_Lock ();
		stat = Trans_lock_stat;
	}

	if (stat == X_OK) {
		stat = TRANSCODE_DB_Clever_Refresh (Trans_internal_handle, prog_handle);
	}

	XDEBUG_HIGH_REPORT_2(0u,"###################  (clever refresh):cat_handle:[0x%x], stat[0x%x]\n",
			Trans_handle, stat);

	if (Trans_lock_stat == X_OK)
		Trans_lock_stat = TRANSCODE_UnLock ();
	if ((Trans_lock_stat != X_OK) && (stat == X_OK))
		stat = Trans_lock_stat;

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);

	return (stat);


}
PUBFUNC XSTATUS TRANSCODE_GetProgramId (TRANSCODEHANDLE Trans_handle,
                                       TRANSCODEPROGHANDLE prog_handle,
                                       TRANSCODE_PROGRAM_ID *prog_id)
{

	XDEBUG_DEFINE_FUNC(TRANSCODE_GetProgramId)

		XSTATUS stat = X_OK; /*function status*/

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (Trans_handle == XTRANSCODEHANDLE_ILLEGAL)) {
		stat = E_TRANSCODE_NULL_POINTER;
	}

	if (stat == X_OK)
	{

		stat = TRANSCODE_GetPropNumber (Trans_handle,
				prog_handle, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) prog_id);
	}


	return  (stat);
}



PUBFUNC XSTATUS  TRANSCODE_Display (void)
{

	/*Display using the internal trans handle*/

	XULONG num = 0;
	XSTATUS stat = X_OK;
	int i =0;

	TRANSCODEPROGHANDLE prog_handle;

	stat = TRANSCODE_GetNumItems (Trans_internal_handle,&num);

	for (i=0;i<num;i++)
	{

		stat = TRANSCODE_GetItem(Trans_internal_handle,
				&prog_handle,
				i);

	    if(stat == X_OK)
	    {
			stat = TRANSCODE_Display_Info(Trans_internal_handle,prog_handle);
	   	}


	}
    return X_OK;

}


PUBFUNC XSTATUS TRANSCODE_Display_Info(TRANSCODEHANDLE Trans_handle,
                                   TRANSCODEPROGHANDLE prog_handle)


{

	XDEBUG_DEFINE_FUNC(TRANSCODE_Display_Info)

		XULONG prog_id= 0;
	XULONG src_prog_id= 0;
	XULONG trans_signup_id= 0;
	XULONG series_id= 0;
	XBOOL strategy;
	XUCHAR booking_client_name[TRANSCODE_MAX_CLIENT_NAME];
	XSTATUS stat = X_OK;
	XULONG reason= 0;
	XULONG program_size;
	XULONG lastPosition = 0;
	XULONG transferCount= 0;
    XUCHAR filename[XFILE_NAME_MAX_LEN];
    XUCHAR disklabel[XCATALOG_DISK_LABEL_LEN];
    XUCHAR audiolang [TRANSCODE_MAX_LANG_SIZE];
    XUCHAR subtlang [TRANSCODE_MAX_LANG_SIZE];
      XULONG quota_id =0;

      XBOOL is_playing =0;

    memset(filename,'\0',XFILE_NAME_MAX_LEN);
    memset(disklabel,'\0',XCATALOG_DISK_LABEL_LEN);
    memset(audiolang,'\0',TRANSCODE_MAX_LANG_SIZE);
    memset(subtlang, '\0',TRANSCODE_MAX_LANG_SIZE);
    memset(booking_client_name,'\0',TRANSCODE_MAX_CLIENT_NAME);

	stat = TRANSCODE_GetPropNumber( Trans_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);
	XERR_GO(stat == XSTATUS_OK);

	stat = TRANSCODE_GetPropNumber( Trans_handle,prog_handle,E_XCATALOG_PROP_SOURCE_PROG_ID,&src_prog_id);
	XERR_GO(stat == XSTATUS_OK);

	stat = TRANSCODE_GetPropBool(Trans_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_TRANSCODE,&strategy);
	XERR_GO(stat == XSTATUS_OK);

	stat = TRANSCODE_GetPropString(Trans_handle,prog_handle,E_XCATALOG_PROP_BOOKING_CLIENT_NAME,booking_client_name);
	XERR_GO(stat == XSTATUS_OK);

	stat = TRANSCODE_GetPropNumber(Trans_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_ERROR_REASON,&reason);
	XERR_GO(stat == XSTATUS_OK);

	stat = TRANSCODE_GetPropNumber(Trans_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_SIZE_KB,&program_size);
	XERR_GO(stat == XSTATUS_OK);

	stat = TRANSCODE_GetPropNumber(Trans_handle,prog_handle,E_XCATALOG_PROP_LAST_POSITION,&lastPosition);
	XERR_GO(stat == XSTATUS_OK);


     stat = TRANSCODE_GetPropString(Trans_handle,prog_handle,E_XCATALOG_PROP_FILE_NAME,filename);
     XDEBUG_ASSERT(stat == XSTATUS_OK);


	stat = TRANSCODE_GetPropString(Trans_handle,prog_handle,E_XCATALOG_PROP_DISK_LABEL,disklabel);
	XERR_GO(stat == XSTATUS_OK);

	stat = TRANSCODE_GetPropNumber(Trans_handle, prog_handle, E_XCATALOG_PROP_DISK_QUOTA_ID,  &quota_id);
	XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_GetPropBool (Trans_handle, prog_handle, E_XCATALOG_PROP_PLAYING,  &is_playing);
	XERR_GO(stat == XSTATUS_OK);

	stat = TRANSCODE_GetPropString(Trans_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_AUDIO_LANGUAGE,audiolang);
	XERR_GO(stat == XSTATUS_OK);

	stat = TRANSCODE_GetPropString(Trans_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_SUBTITLE_LANGUAGE,subtlang);
	XERR_GO(stat == XSTATUS_OK);

	stat = TRANSCODE_GetPropNumber( Trans_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_SIGNUP_ID,&trans_signup_id);
	XERR_GO(stat == XSTATUS_OK);

	stat = TRANSCODE_GetPropNumber( Trans_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_SERIES_ID,&series_id);
	XERR_GO(stat == XSTATUS_OK);

	/*print debug*/
	XDEBUG_LOW_REPORT_6(0u,
			"QC:id:%lu,prog:[%d],src_prgid :[%d] ,strategy:[%d],booking_client:[%s],reason:[%d]",
			prog_id, prog_handle, src_prog_id,strategy, booking_client_name, reason);

	XDEBUG_LOW_REPORT_5(0u,
			"program_size:[%d],lastPosition:[%d],activeTransfercount:[%d],filename:[%s],disklabel:[%s]",
			program_size, lastPosition, transferCount,filename,disklabel);


        XDEBUG_LOW_REPORT_6(0u,
                "quota_id :[%d] is_playing[%d]audiolang[%s] subtlang[%s] trans_signup_id[%lu] series_id[%lu]",
                quota_id,is_playing,audiolang, subtlang, trans_signup_id, series_id);

	XDEBUG_EXIT_POINT;
		return (stat);

}

PUBFUNC XSTATUS TRANSCODE_GetItem (TRANSCODEHANDLE Trans_handle,
                                  	TRANSCODEPROGHANDLE* prog_handle,
                                  XULONG item_index)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_GetItem)

		XSTATUS stat = X_OK;
	XSTATUS Trans_lock_stat = X_ERROR; /*catalog lock*/
	TRANSCODEPROGHANDLE temp_handle;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (Trans_handle == XTRANSCODEHANDLE_ILLEGAL)) {
		stat = E_TRANSCODE_NULL_POINTER;
	}
	*prog_handle = XPROGHANDLE_ILLEGAL;

	/*lock catalog*/
	if (stat == X_OK) {
		Trans_lock_stat = TRANSCODE_Lock ();
		stat = Trans_lock_stat;
	}


	/*get handle*/
	if (stat == X_OK)
		stat = TRANSCODE_DB_Get_Item((TRANSCODE_DBCURSOR)Trans_handle,(TRANSCODE_DBPROGHANDLE *) prog_handle, item_index);

	/* fix program handle in case of error. */
	if (stat != X_OK) {
		*prog_handle = XPROGHANDLE_ILLEGAL;
	}
	else
	{
		temp_handle = XDB_TRANSCODE << 12;
		*prog_handle = *prog_handle|temp_handle;

	}

	/*unlock catalog*/
	if (Trans_lock_stat == X_OK)
		Trans_lock_stat = TRANSCODE_UnLock ();
	if ((Trans_lock_stat != X_OK) && (stat == X_OK))
		stat = Trans_lock_stat;
	XDEBUG_HIGH_REPORT_3(0u, "Trans_handle%x, prog_handle:%d, index:%d\n", Trans_handle, prog_handle, item_index);

	return CATALOG_DEBUG_RETURN (stat);
}


PRVFUNC XBOOL TRANSCODE_IsCommitRequiredOnPropChange( _in_ TRANSCODE_PROP     prop_num)
{

    /*Today there is no filter or sort written for direct views of transcode*/
    /*So this function always returns FALSE*/
    /*When  a new filter or sort is introduced, add code here*/
    return XFALSE;

}

PRVFUNC XSTATUS TRANSCODE_RefreshCatalogViews( TRANSCODEHANDLE Trans_handle,
    TRANSCODEPROGHANDLE prog_handle,_in_ TRANSCODE_PROP     prop_num)
{

   XSTATUS stat=X_OK;



   if((CATALOG_IsCommitFilter(prop_num))||(CATALOG_IsCommitSort(prop_num))) {

   SET_PROGRAM_HANDLE_FOR_CATALOG_VIEWS(prog_handle);
   stat = CATALOG_CommitItem (Trans_handle, prog_handle, E_COMMIT_CHANGE_SORT);

    }

    return stat;

}

PRVFUNC	XSTATUS	TRANSCODE_RefreshAllCatalogViews( TRANSCODEHANDLE Trans_handle,
                    TRANSCODEPROGHANDLE prog_handle,_in_ E_COMMIT_TYPE     change)
{
	XSTATUS stat=X_OK;

    SET_PROGRAM_HANDLE_FOR_CATALOG_VIEWS(prog_handle);
    stat = CATALOG_CommitItem (Trans_handle, prog_handle, change);
    return stat;

}

PRVFUNC XSTATUS TRANSCODE_handlePropertyUpdate(TRANSCODEHANDLE Trans_handle,
											 TRANSCODEPROGHANDLE prog_handle,
											 TRANSCODE_PROP prop_num,
											 XULONG val,
											 XULONG old_val)
{
	XSTATUS stat = X_OK;
	XBOOL is_marked_deletion = XFALSE;
	XBOOL is_src_marked_deletion = XFALSE;
	XCATHANDLE	internal_cat_handle;
	XPROGHANDLE	src_prog_handle;

    SET_PROGRAM_HANDLE_FOR_CATALOG_VIEWS(prog_handle);
	switch(prop_num){
		case E_XCATALOG_PROP_CURRENT_TRANSFER_COUNT:
			if((old_val == 0)&&(val == 1))
				stat = TRANSCODE_SetPropBool(Trans_handle,prog_handle,E_XCATALOG_PROP_IS_BEING_TRANSFERRED,XTRUE);
			else if(val == 0)
				stat = TRANSCODE_SetPropBool(Trans_handle,prog_handle,E_XCATALOG_PROP_IS_BEING_TRANSFERRED,XFALSE);
		break;

		case E_XCATALOG_PROP_IS_BEING_TRANSFERRED:
			if((old_val == XTRUE)&&(val == XFALSE)){
				stat = CATALOG_GetInternalHandle(&internal_cat_handle);
				if(stat == X_OK){
					stat = TRANSCODE_GetPropShort(Trans_handle, prog_handle,
               						 E_XCATALOG_PROP_SOURCE_PROG_HANDLE,&src_prog_handle);
				}
				if(stat == X_OK)
					stat = XCATALOG_GetPropBool(internal_cat_handle, src_prog_handle,E_XCATALOG_PROP_IS_DELETED,&is_src_marked_deletion);
				if((stat == X_OK)&&(is_src_marked_deletion == XFALSE)){
					stat = TRANSCODE_GetPropBool(Trans_handle,prog_handle,E_XCATALOG_PROP_IS_DELETED,&is_marked_deletion);
					if((stat == X_OK)&&(is_marked_deletion == XTRUE)){
					stat = TRANSCODE_Delete(Trans_handle,prog_handle);
					}
				}
			}
		break;
		default:
			break;
	}
	return stat;
}

#ifdef XTVSER_FEATURE_EMD_SUPPORT
PUBFUNC XSTATUS TRANSCODE_GetTransDBSessionHandle(XULONG *sessionHdl)
{
    XDEBUG_DEFINE_FUNC(TRANSCODE_GetTransDBSessionHandle)
    *sessionHdl = TRANSDB_SessionHandle;
    XDEBUG_LOW_REPORT_1(0,"Session handle received is  %x \n",*sessionHdl);

    return X_OK;
}

PUBFUNC XSTATUS TRANSCODE_PropertyUpdatePPVRDB(
                                             TRANSCODEHANDLE trans_handle,
                                             TRANSCODEPROGHANDLE prog_handle,
                                             TRANSCODE_PROP prop_num ,
                                             void* data)
{
    /*get  the session handle*/
    /*is this property part of ppvr db properties*/
    /*If the session handle is valid and the property update need to be sent to ppvrdb*/
    XDEBUG_DEFINE_FUNC(TRANSCODE_PropertyUpdatePPVRDB);
    XULONG sessionHdl = DBP_INVALID_SESSION_HANDLE;
    XSTATUS stat=X_OK;
    DBP_XTV_CONTENT_PROPERTY prop_list;
    DBP_XTV_CONTENT_ELEMENT property_content;
    XPROGRAM_ID trans_prog_id = XPROGRAM_ID_ILLEGAL;

    /*to get the property type and length to parse the inupt data parameter*/
    XUSHORT prop_max_len=0;
    XPROP_TYPE prop_type= E_XPROP_TYPE_UNDEF;

    XULONG  val_array[2]={0,0}; /*array to get the 2 XI64 longs from DB */

    XDEBUG_LOW_REPORT_1(0,"TRANSCODE_PropertyUpdatePPVRDB : XINFO_Commit_Update_To_DP for prop[%u] ",prop_num);
    XINFO_Commit_Update_To_DP(Trans_internal_handle, prog_handle);

    /* Do not update to DP for dp->xtv synchronisation */
    if( CATALOG_IsDPSyncInProgress())
        return stat;

    /* Do not update when signup deletion is in progress */
    if( CATALOG_IsSignUPDelInProgress())
        return stat;

    /*Get the program id*/
    if (stat == X_OK)
        stat = TRANSCODE_GetProgramId(trans_handle,prog_handle,&trans_prog_id);

    XDEBUG_LOW_REPORT_1(0,"TRANSCODE_PropertyUpdatePPVRDB : Trans Program ID is %x \n",trans_prog_id);

    /*get the property type from xdb and fillup the right structure variable*/
    if (stat == X_OK)
        stat = TRANSCODE_GetPropertyInfo(trans_handle,prop_num,&prop_max_len,&prop_type);

    if (stat == X_OK)
    {
        XDEBUG_LOW_REPORT_2(0,"PROPERTY type and length to be notified to ppvr %d,length =%d \n",
                prop_type,prop_max_len);

        switch(prop_type)
        {

            case E_XPROP_TYPE_ULONG    :
            case E_XPROP_TYPE_LONG     :
                /*check the length of the property*/
                if (prop_max_len <= 1)
                {
                    /*this is a single long/ulong property*/
                    /* code */
                    prop_list.property_value.integer_value =*((XULONG*)data);
                    XDEBUG_LOW_REPORT_1(0,"prop_list.property_value.integer_value %d \n",
                            prop_list.property_value.integer_value);
                }
                else
                {
                    if (prop_max_len == 2)
                    {
                        /*this is a 64 bit value*/
                        XI64GetLong(data, (XLONG*)&val_array[0], &val_array[1]);
                        prop_list.property_value.dbp_xi64.val[0] =val_array[0];
                        prop_list.property_value.dbp_xi64.val[1] =val_array[1];
                    }
                    else
                    {
                        XDEBUG_ASSERT_ZERO("Invalid data type:ULONG/LONG type, with length greater than 2");
                    }
                }

                break;
            case E_XPROP_TYPE_USHORT   :
            case E_XPROP_TYPE_SHORT    :
                /*check the length of the property*/
                if (prop_max_len <= 1) {
                    /*this is a single long/ulong property*/
                    /* code */
                    prop_list.property_value.integer_value =*((XUSHORT*)data);
                    XDEBUG_LOW_REPORT_1(0,"prop_list.property_value.integer_value %d \n",
                            prop_list.property_value.integer_value);
                }
                else
                        XDEBUG_ASSERT_ZERO("Invalid data type: USHORT type, with length greater than 1");
                break;
            case E_XPROP_TYPE_UCHAR    :
            case E_XPROP_TYPE_CHAR     :
                if (prop_max_len <= 1) {
                    prop_list.property_value.integer_value = *((XULONG*)data);
                    XDEBUG_LOW_REPORT_1(0,"prop_list.property_value.integer_value %d \n",
                            prop_list.property_value.integer_value);
                }
                else
                {
                    /*this is a data property*/
                    prop_list.property_value.priv_value.priv_value =
                                        (void *)((XCDATA*)data)->data;
                    prop_list.property_value.priv_value.size =
                                        (XULONG)((XCDATA*)data)->length;
                }
                break;
            case E_XPROP_TYPE_STRING   :
                prop_list.property_value.char_value.char_value = (XUCHAR*)data;
                break;


            case E_XPROP_TYPE_BOOLEAN:
                prop_list.property_value.integer_value =*((XULONG*)data);
                XDEBUG_LOW_REPORT_1(0,"prop_list.property_value.integer_value %d \n",
                        prop_list.property_value.integer_value);
                break;

            default:
                XDEBUG_ASSERT_ZERO("Invalid data type");
                stat = X_ERROR;
                break;
        }

        if (stat == X_OK) {
            /*check if the session handle is valid*/
            stat = TRANSCODE_GetTransDBSessionHandle(&sessionHdl);
            if (DBP_INVALID_SESSION_HANDLE  != sessionHdl)
            {
                /* fill up the property list */
                prop_list.pvr_property_id =prop_num;
                property_content.num_of_properties = 1;
                property_content.content_property = &prop_list;
                DBP_UpdatePropertyInSession(sessionHdl,trans_prog_id,&property_content);
            }
        }
    }
    return X_OK;
}
#endif

