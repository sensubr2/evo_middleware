/*****************************************************************************
Copyright (C) 2004  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details:
This module is responsible for power failure recovery in power up
===========================================================================
\File       : pvr_recover.c
\Created    : May 27, 2008 
===========================================================================
$History: 
*****************************************************************************/
/*==============================================================================
/ Include files
/===============================================================================*/
#include "pvr_common.h"

#include "xinfo.h"
#include "ctlg.h"
#include "event.h"
#include "pvr.h"
#include "record.h"
#include "rb.h"
#include "rb_common.h"
#include "pvr_cleanup.h"
#include "pvr_recover.h"
#include "xtvmaapi.h"
//#include "xdebug_api.h"

#ifdef	XTVSER_FEATURE_TRANSCODE_SUPPORT
#include "transcode.h"
#endif


#define MAX_RB_FILES RB_MAX_HANDLE*RB_MAX_FILES_PER_HANDLE
#define MAX_EVENTS_IN_SGT 6

XDEBUG_DEFINE_FILE("PVR_RECOVER", PVR)
/*==============================================================================
/ Global parameters
/===============================================================================*/
static RB_HANDLE    g_RB_Handle = RB_MIN_HANDLE;
static RbFileName	g_rb_file_name[MAX_RB_FILES];
static XCATHANDLE   g_pvr_cat_handle;
static XPROGHANDLE  g_last_rb_body_to_recovery = XPROGHANDLE_ILLEGAL;
static XPROGHANDLE	g_rb_sgt_recovery[MAX_EVENTS_IN_SGT];
static XPROGHANDLE	g_rb_first_sgt = XPROGHANDLE_ILLEGAL;
static XUSHORT 		g_sgt_arr_ind;
#ifdef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT 
static XULONG		  last_start_time	= 0;				/* Save max start time */		
static XULONG		  sgt_start_time =XDURATION_MAX;
#endif

#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
static XUCHAR		g_rb_ids[MAX_RB_FILES];
#endif

/*==============================================================================
/ Function prototypes
/===============================================================================*/

PRVFUNC XSTATUS PvrRecover_SetReoveryProps(_in_ XPROGHANDLE prog_handle);
PRVFUNC XSTATUS PvrRecover_SetRecoveryStatus (_in_ XPROGHANDLE   prog_handle, E_RECOVER_FAIL_REASON reason);
PRVFUNC XSTATUS PvrRecover_HandleFailedRecovery( _in_ XPROGHANDLE prog_handle, _in_  E_RECOVER_FAIL_REASON  failure_reason);
PRVFUNC XSTATUS PvrRecover_HandleSucceedRecovery(_in_ XPROGHANDLE prog_handle);
PRVFUNC XSTATUS PvrRecover_HandleRBRecordingEvents(_in_ XPROGHANDLE prog_handle, _in_ XULONG start_time, _in_ XBOOL	Is_SFRB);
#ifdef XTVSER_FEATURE_BDL
PRVFUNC XSTATUS PvrRecover_HandleBDLRecordingEvents(_in_ XPROGHANDLE prog_handle);
#endif
#ifdef XTVSER_FEATURE_TRANSCODE_SUPPORT
PRVFUNC XSTATUS PvrRecover_HandleTranscodingEvents(void);
#endif
PRVFUNC XSTATUS PvrRecover_HandleRecordingEvents(void);
PRVFUNC XSTATUS PvrRecover_FindCandidates(void);
PRVFUNC XSTATUS PvrRecover_UpdateRbStuct(XDURATION  last_cut_point, XUCHAR* drive_letter);
PRVFUNC XSTATUS PvrRecover_ClearRbStuct(void);
PRVFUNC XULONG PvrRecover_FindRbFiles(void);
PRVFUNC XSTATUS PvrRecover_SetEventStatus(_in_ XPROGHANDLE prog_handle, _out_ XBOOL *is_partial);
PRVFUNC XSTATUS PvrRecover_Lock(void);
PRVFUNC XSTATUS PvrRecover_Unlock(void);

/*==============================================================================
/ The PvrRecover_Init function Init Power failure recovery process, This Init function contains the steps below:
/ 1) Fine RB files with RB content
/ 2) Update RB struct with correct last_cut_point
/ 3) Send files to RB Cut&Save algorithm 
/ 4) Find non rb recording events and mark them as recovery candidates.
/===============================================================================*/
#ifdef XTVSER_FEATURE_POWER_FAILURE_RECOVERY
PUBFUNC XSTATUS PvrRecover_Init(_in_ XCATHANDLE pvr_cat_handle)
{
	XDEBUG_DEFINE_FUNC("PvrRecover_Init")
	XSTATUS       stat          = XSTATUS_OK;                  
	XULONG        i = 0;
	XULONG        last_cut_point = XDURATION_NULL;
	XULONG        file_idx      = 0;                 /*num. of RB files which found */ 
	XUCHAR driveletter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH] = "";
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
	XUCHAR file_name[XFILE_NAME_MAX_LEN] = "";
#endif

	g_pvr_cat_handle = pvr_cat_handle;
	g_rb_file_name->file_name[0] = '\0';
#ifdef XTVSER_FEATURE_SAFE_REMOVAL	
	g_last_rb_body_to_recovery = XPROGHANDLE_ILLEGAL;// added this 
	g_rb_first_sgt = XPROGHANDLE_ILLEGAL;//  added this 
	g_RB_Handle = RB_MIN_HANDLE;// added this 
#endif
#ifdef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT 
	   last_start_time	 = 0;			  /* Save max start time */ 	  
	   sgt_start_time =XDURATION_MAX;
#endif



   for(i=0;i<MAX_EVENTS_IN_SGT;i++)
   	g_rb_sgt_recovery[i]= XPROGHANDLE_ILLEGAL;
	g_sgt_arr_ind = 0;
	file_idx = PvrRecover_FindRbFiles();
	
    XDEBUG_LOW_REPORT_4(0u,"PvrRecover_Init files number = %d, RB files = %s,%s RB recording handle = %d\n",file_idx, g_rb_file_name[0].file_name, g_rb_file_name[1].file_name, g_last_rb_body_to_recovery);
    for(i = 0; i < file_idx; i++)
	{
		stat = XTVMA_GetRecSafeTime ((char*)g_rb_file_name[i].file_name, &last_cut_point); 
				XDEBUG_LOW_REPORT_1(0u,"Return value of XTVMA_GetRecSafeTime stat %d\n",stat);

		/*CQ454137 fix to continue further calls for too short case(file duration less than 10seconds)*/
		if(stat != XSTATUS_OK)
		{
			last_cut_point = 0;
			stat  = XSTATUS_OK;		
		}	
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
		strncpy(driveletter,g_rb_file_name[i].file_name,DRIVE_LETTER_PREFIX_LEN-1);
		driveletter[DRIVE_LETTER_PREFIX_LEN-1] = '\0';
#endif
		XERR_GO(stat == XSTATUS_OK);
		stat = PvrRecover_UpdateRbStuct(last_cut_point,driveletter);
		XERR_GO(stat == XSTATUS_OK);
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
		RbSetRecordingPvrRbHandle(g_RB_Handle, (XULONG)g_rb_ids[i]);
		RbSetPvrRbHandle(g_RB_Handle,(XULONG)g_rb_ids[i]);
#endif		
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
				strncpy(file_name,g_rb_file_name[i].file_name + DRIVE_LETTER_PREFIX_LEN, XFILE_NAME_MAX_LEN);
				stat = RB_SaveEvents(g_RB_Handle, file_name, XCONNECTION_INVALID, 0, XTRUE, XFALSE, XFALSE);
#else

				stat = RB_SaveEvents(g_RB_Handle, g_rb_file_name[i].file_name, XCONNECTION_INVALID, 0, XTRUE, XFALSE, XFALSE);
#endif
		/*
		 * Commented the following code for the CQ CSCux81838. When there is failure in previous RB cleanup 
		 * due the the following ERROR JUMP, the cleanup of default RB will never happen
		 * So next RB start will fail
		 */
		//XERR_GO(stat == XSTATUS_OK);
	}

	PvrRecover_FindCandidates();
	PvrRecover_ClearRbStuct();   

	XDEBUG_EXIT_POINT;

	return stat;
}
#endif

/*==============================================================================
/ The PvrRecover_Start function handle recording event which marked in the Init step.
/===============================================================================*/
PUBFUNC XSTATUS PvrRecover_Start()
{
	XSTATUS       stat          = XSTATUS_OK;                  /*function status*/

#ifdef XTVSER_FEATURE_POWER_FAILURE_RECOVERY
    stat = PvrRecover_HandleRecordingEvents();
#endif

#ifdef XTVSER_FEATURE_TRANSCODE_SUPPORT
	if(stat == XSTATUS_OK)
		stat = PvrRecover_HandleTranscodingEvents();
#endif
	return stat;
}

/*==============================================================================
/ The function PvrRecover_UpdateRbStuct 
/ update init RB struct with correct last_cut_point
/===============================================================================*/
PRVFUNC XSTATUS PvrRecover_UpdateRbStuct( XDURATION  last_cut_point, XUCHAR* drive_letter)
{
	XSTATUS      stat           = XSTATUS_OK;                  /*function status*/

	stat = RB_UpdateRbStuctForRecovery(g_RB_Handle, last_cut_point, drive_letter);

	return stat;
}

/*==============================================================================
/ The function PvrRecover_ClearRbStuct 
/ return the RB struct to the STB init values.
/===============================================================================*/
PRVFUNC XSTATUS PvrRecover_ClearRbStuct()
{
	XDEBUG_DEFINE_FUNC("PvrRecover_ClearRbStuct")
	XSTATUS      stat           = XSTATUS_OK;                  /*function status*/

	XDEBUG_LOW_REPORT_1 (0u, "g_RB_Handle : %d", g_RB_Handle );
	
#ifdef FEATURE_ENABLE_16_TUNERS
	if (g_RB_Handle != 0)
#endif
	{
	    stat = RB_ClearRbStuct(g_RB_Handle);
	}


	return stat;
}

/*==============================================================================
/ The function PvrRecover_FindRbFiles look for existing RB files
/===============================================================================*/
PRVFUNC XULONG PvrRecover_FindRbFiles()
{
	XDEBUG_DEFINE_FUNC("PvrRecover_FindRbFiles")

	XSTATUS       stat          = XSTATUS_OK;                  /*function status*/
	XSTATUS       pvr_lock_stat = XSTATUS_OK;                  /*rb data lock status*/
	XULONG        num_of_items  = 0;                           /*num. of items in catalog*/
	XULONG        i , j;
	XPROGHANDLE   prog_handle            = XPROGHANDLE_ILLEGAL;
	ProgramProps  prog_prop;
	XBOOL         is_file_already_saved  = XFALSE;
	XULONG        file_idx      = 0;                 /*num. of RB files which found */ 
	XBOOL		  is_temp         = XFALSE;
	XUSHORT 	  file_name_length = 0;
	XUCHAR		  rb_id = XPVR_RB_HANDLE_ILLEGAL;
	pvr_lock_stat = PvrRecover_Lock();  	                         XERR_GO(pvr_lock_stat == XSTATUS_OK);	
	stat = XCATALOG_GetNumItems (g_pvr_cat_handle,&num_of_items);    XERR_GO(stat == XSTATUS_OK);	

	for (i=0 ; i < num_of_items ; i ++)
	{
    stat = XCATALOG_GetItem(g_pvr_cat_handle, &prog_handle, i);  XERR_GO(stat == XSTATUS_OK);
  
    stat = CATALOG_IsReviewBufferItem (g_pvr_cat_handle, prog_handle, &(prog_prop.IsRB));
    XERR_GO(stat == XSTATUS_OK);

    stat = CATALOG_IsSavedOrSaveingItemFromRB(g_pvr_cat_handle, prog_handle, &(prog_prop.Is_SaveRB));
    XERR_GO(stat == XSTATUS_OK);

    stat = CATALOG_IsSaveRequestFromRB(g_pvr_cat_handle, prog_handle, &(prog_prop.Is_SFRB));
    XERR_GO(stat == XSTATUS_OK);
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
	stat = RB_GetPropHandleID(g_pvr_cat_handle, prog_handle, &rb_id );
	XERR_GO(stat == XSTATUS_OK);
#endif
	#ifndef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
	stat = XCATALOG_GetPropString (g_pvr_cat_handle, prog_handle,
	E_XCATALOG_PROP_FILE_NAME, prog_prop.file_name);
	file_name_length = XFILE_NAME_MAX_LEN;
	#else
	stat = XPVR_GetFileNameProperty(g_pvr_cat_handle, prog_handle, prog_prop.file_name);	
	file_name_length = XFILE_FULL_PATH_NAME_MAX_LEN;
	if(stat == XSTATUS_CONTENT_NOT_AVAILABLE)
	{
		stat = X_OK;
		continue;
	}
	#endif 
    XERR_GO(stat == XSTATUS_OK);

    stat = XCATALOG_GetPropNumber (g_pvr_cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME, (XULONG *) &(prog_prop.startTime));
    XERR_GO(stat == XSTATUS_OK); 

stat = XCATALOG_GetPropBool(g_pvr_cat_handle, prog_handle, E_XCATALOG_PROP_TEMP, &is_temp);	     	
		if((prog_prop.file_name[0] == '\0') || (prog_prop.IsRB == XFALSE))
			
			continue;

		if(EVENT_InRecordingState (g_pvr_cat_handle, prog_handle))
		{
           stat = XTVMA_GetRecSafeTime ((char*)prog_prop.file_name, (XULONG*)(&(prog_prop.file_duration)))  ;
			
                     /*CQ454137 fix:Removing file duration checks to handle too short case*/
			PvrRecover_HandleRBRecordingEvents(prog_handle, prog_prop.startTime, prog_prop.Is_SFRB);
		}	
       
        if((prog_prop.Is_SaveRB == XFALSE) || (is_temp == XTRUE))
        	{
        		
        		XDEBUG_LOW_REPORT_1(0u,"This is nonsfrb event %d",prog_handle);
		  continue;
        	}

		is_file_already_saved = XFALSE;
		for (j = 0; (j < MAX_RB_FILES) && (is_file_already_saved==XFALSE); j ++){
			if (strncmp((const char*)(&(prog_prop.file_name[0])),(const char*)(&(g_rb_file_name[j].file_name[0])), file_name_length)== 0) 
				is_file_already_saved = XTRUE;
		}

		if((is_file_already_saved == XFALSE) && (file_idx < MAX_RB_FILES)){
			strncpy((char*)(&(g_rb_file_name[file_idx].file_name[0])),(const char*)(&(prog_prop.file_name[0])), file_name_length);
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
			g_rb_ids[file_idx] = rb_id;
#endif
			file_idx ++;
		}
		else
		   XDEBUG_ASSERT(file_idx < (MAX_RB_FILES + 1));
	}

	XDEBUG_EXIT_POINT; 

	if (pvr_lock_stat == XSTATUS_OK)
		stat = PvrRecover_Unlock();
	
	return file_idx;
}


/*==============================================================================
/ The function PvrRecover_FindCandidates - 
/ find non rb recording events and mark them as recovery candidates.
/===============================================================================*/
PRVFUNC XSTATUS PvrRecover_FindCandidates()
{  
	XDEBUG_DEFINE_FUNC("PvrRecover_FindCandidates")

	XSTATUS       stat          = XSTATUS_OK;                  /*function status*/
	XSTATUS       pvr_lock_stat = XSTATUS_OK;                  /*pvr data lock status*/
	XULONG        num_of_items  = 0;                           /*num. of items in catalog*/
	XBOOL         is_recording  = XFALSE;                      /*is program currently recording*/
	XULONG        i ;
	XPROGHANDLE   prog_handle = XPROGHANDLE_ILLEGAL;  
	XBOOL is_RB = XFALSE;
    XUCHAR full_file_name [XFILE_FULL_PATH_NAME_MAX_LEN]="";
    XUCHAR				old_event_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
    XUCHAR				new_event_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
	#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
	XUCHAR				old_event_full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
    XUCHAR				new_event_full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
	#endif
    XPROGRAM_ID         prog_id = XPROGRAM_ID_ILLEGAL;
#ifdef XTVSER_FEATURE_BDL
	XBOOL			strategy_bdl=XFALSE;
#endif

	pvr_lock_stat = PvrRecover_Lock();                               XERR_GO(pvr_lock_stat == XSTATUS_OK);
	stat = XCATALOG_GetNumItems (g_pvr_cat_handle,&num_of_items);    XERR_GO(stat == XSTATUS_OK);
	XDEBUG_LOW_REPORT_1(0u,"number of items %d",num_of_items);

	for (i=0 ; (i < num_of_items); i ++)
	{	
		memset (old_event_file_name, 0x00, XFILE_FULL_PATH_NAME_MAX_LEN);
		memset (new_event_file_name, 0x00, XFILE_FULL_PATH_NAME_MAX_LEN );
		memset (full_file_name, 0x00, XFILE_FULL_PATH_NAME_MAX_LEN );
		
		
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
		memset (old_event_full_file_name, 0x00, XFILE_FULL_PATH_NAME_MAX_LEN );
		memset (new_event_full_file_name, 0x00, XFILE_FULL_PATH_NAME_MAX_LEN );
#endif
	
		stat = XCATALOG_GetItem(g_pvr_cat_handle, &prog_handle, i);  XERR_GO(stat == XSTATUS_OK);
	/* CQ83491: When loading the box with the External disk disconnected */
		/* Try to get E_XCATALOG_PROP_FULL_FILE_PATH property. If it fails, so this is recording
		on an external disk, that is disconnected, so ignore it */
		stat=XPVR_GetFileNameProperty(g_pvr_cat_handle, prog_handle, full_file_name);
		if (stat==XSTATUS_OK) 
		{
	    	stat = CATALOG_IsReviewBufferItem (g_pvr_cat_handle, prog_handle, &is_RB);
	    	XERR_GO(stat == XSTATUS_OK);
		
			is_recording = EVENT_InRecordingState (g_pvr_cat_handle, prog_handle); 
					
	    if ((is_RB != XTRUE)&& (is_recording == XTRUE))
			{
#ifdef XTVSER_FEATURE_BDL /* if it is bdl recording, it will be handled by PvrRecover_HandleBDLRecordingEvents. */
				stat = XCATALOG_GetPropBool(g_pvr_cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_BDL, &strategy_bdl);
				if(strategy_bdl==XTRUE)
					continue;
#endif
				stat = PvrRecover_SetReoveryProps(prog_handle);		
				XERR_GO(stat == XSTATUS_OK);
				/* CQ286166 In some scenarios the background recording also continuesin RB file,and during reboot got deleted
				   since saved in RB.playback the same leads to black screen since file is deleted*/

				/* Update the file name */
				if (stat == X_OK)
					stat=CATALOG_GetProgramFileName(g_pvr_cat_handle, prog_handle, old_event_file_name);

				XDEBUG_HIGH_REPORT_1(0u," Old event name %s\n", old_event_file_name);

				if (stat==X_OK) 
				{
					/*get program id*/
					if (stat==X_OK)
						stat=XCATALOG_GetPropNumber (g_pvr_cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);
					if(stat==X_OK)	
						stat = CATALOG_ConvertProgramIdToFileName (prog_id, new_event_file_name);
						XDEBUG_HIGH_REPORT_1(0u," global event name %s\n", new_event_file_name);

					/* Update the file name */
					if (stat == X_OK)
						stat=CATALOG_SetPropStringInternal (g_pvr_cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, new_event_file_name, XTRUE);
					/*Rename the file to the normal recording file*/
					if (stat == X_OK)
					{
					#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
						stat = XPVR_AddDriveLetterFromFullFileName(old_event_file_name,full_file_name,old_event_full_file_name);
					if(stat == X_OK)
						stat = XPVR_AddDriveLetterFromFullFileName(new_event_file_name,full_file_name,new_event_full_file_name);
					if(stat == X_OK)
						stat = PANEL_RenameFile(old_event_full_file_name, new_event_full_file_name);
					#else
						stat = PANEL_RenameFile(old_event_file_name, new_event_file_name);
					#endif
					}
					XDEBUG_HIGH_REPORT_2(0u," AFTER Rename of RB file %s to file %s\n", old_event_file_name, new_event_file_name);

				}
            }
            if ((is_RB != XTRUE)&& (is_recording == XFALSE))
            {
                if (stat == X_OK)
                    stat=CATALOG_GetProgramFileName(g_pvr_cat_handle, prog_handle, old_event_file_name);

                XDEBUG_HIGH_REPORT_1(0u," Old event name %s\n", old_event_file_name);

                if (stat == X_OK && (strncmp(old_event_file_name, "RBS", 3) == 0))
                {
                    /*get program id*/
                    if (stat == X_OK)
                        stat = XCATALOG_GetPropNumber (g_pvr_cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);

                    if(stat == X_OK)  
                        stat = CATALOG_ConvertProgramIdToFileName (prog_id, new_event_file_name);

                    XDEBUG_HIGH_REPORT_1(0u," global event name %s\n", new_event_file_name);

                    /* Update the file name */
                    if (stat == X_OK)
                        stat = CATALOG_SetPropStringInternal (g_pvr_cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, new_event_file_name, XTRUE);

                    /*Rename the file to the normal recording file*/
                    if (stat == X_OK)
                    {
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
                        stat = XPVR_AddDriveLetterFromFullFileName(old_event_file_name,full_file_name,old_event_full_file_name);
                        if(stat == X_OK)
                            stat = XPVR_AddDriveLetterFromFullFileName(new_event_file_name,full_file_name,new_event_full_file_name);
                        if(stat == X_OK)
                            stat = PANEL_RenameFile(old_event_full_file_name, new_event_full_file_name);
#else
                        stat = PANEL_RenameFile(old_event_file_name, new_event_file_name);
#endif
                    }
                    XDEBUG_HIGH_REPORT_2(0u," AFTER Rename of RB file %s to file %s\n", old_event_file_name, new_event_file_name);
                }
            }
		}
        else
		{
			XDEBUG_HIGH_REPORT_1(0u,"prog handle=%d fails to get E_XCATALOG_PROP_FULL_FILE_PATH. Will not recover it.\n",
				prog_handle);
			stat = XSTATUS_OK;	
		}
	}

	/* Handle  RB event in the file */
	for(i=0;i<MAX_EVENTS_IN_SGT;i++)
		{
			if(g_rb_sgt_recovery[i]!= XPROGHANDLE_ILLEGAL)
				{
					stat = PvrRecover_SetReoveryProps(g_rb_sgt_recovery[i]);
					stat = CATALOG_SetIsReviewBuffer(g_pvr_cat_handle,g_rb_sgt_recovery[i],XPVR_RB_HANDLE_ILLEGAL,XFALSE);
					stat = CATALOG_SetSaveRequestFromRB(g_pvr_cat_handle,g_rb_sgt_recovery[i], XFALSE);
					/* Since recording will be starting on a new file reset values */
                    stat = CATALOG_SetPropNumberInternal (g_pvr_cat_handle,g_rb_sgt_recovery[i],E_XCATALOG_PROP_RB_RECORD_START_POSITION,0,XTRUE);
					if((g_rb_sgt_recovery[i]!= g_rb_first_sgt) || g_last_rb_body_to_recovery != XPROGHANDLE_ILLEGAL)
						{
					stat = CATALOG_SetPropNumberInternal (g_pvr_cat_handle,g_rb_sgt_recovery[i], E_XCATALOG_PROP_RECORD_TIME, (XULONG)0, XTRUE);
					stat = CATALOG_SetPropNumberInternal (g_pvr_cat_handle,g_rb_sgt_recovery[i],E_XCATALOG_PROP_RECORD_START_GT_OFFSET,XDURATION_MAX,XTRUE);					

						XDEBUG_LOW_REPORT_1(0u,"events for which record state made to zero %d",prog_handle);
					}
									
						 XDEBUG_LOW_REPORT_1(0u," Event in SGT recovered %d \n", g_rb_sgt_recovery[i]);
				}
		}

	if (g_last_rb_body_to_recovery != XPROGHANDLE_ILLEGAL)
	{
	  stat = PvrRecover_SetReoveryProps(g_last_rb_body_to_recovery);
	  XDEBUG_HIGH_REPORT_1(0u," Event in last recovered %d \n", g_last_rb_body_to_recovery);
	  stat = CATALOG_SetIsReviewBuffer(g_pvr_cat_handle,g_last_rb_body_to_recovery,XPVR_RB_HANDLE_ILLEGAL,XFALSE);
	  stat = CATALOG_SetSaveRequestFromRB(g_pvr_cat_handle,g_last_rb_body_to_recovery, XFALSE);
	  /* Since recording will be starting on a new file reset values */
	  stat = CATALOG_SetPropNumberInternal (g_pvr_cat_handle,g_last_rb_body_to_recovery,E_XCATALOG_PROP_RB_RECORD_START_POSITION,0,XTRUE);
	 
	}

#ifdef PSC_DEBUG_ON
	stat=CATALOG_DisplayInternal(g_pvr_cat_handle, XFALSE);
#endif /*PSC_DEBUG_ON*/

	XDEBUG_EXIT_POINT; 

	if (pvr_lock_stat == XSTATUS_OK)
		stat = PvrRecover_Unlock();
	else  stat = pvr_lock_stat;

	return stat;
}
/*==============================================================================
// Reset the recording statuses/reason for events stopped due to power failure (at boot time still in recording state),
/ / at this point ignoring review buffer items.  The new statuses/reason will later identify them as recovery candidates 
/===============================================================================*/
PRVFUNC XSTATUS PvrRecover_SetReoveryProps(_in_ XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC("PvrRecover_SetReoveryProps")
	XSTATUS stat       = XSTATUS_OK;
   
	if (prog_handle  == XPROGHANDLE_ILLEGAL) 
		stat  = XSTATUS_ERROR;

	XERR_GO(stat == XSTATUS_OK); 

	stat = CATALOG_SetPropNumberInternal (g_pvr_cat_handle,         /* set internal rec status to none so don't try to do resume recording immediately on reboot */
										  prog_handle,
										  E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,
										  (XULONG)E_INTERNAL_REC_NONE,
										  XTRUE);            XERR_GO(stat == XSTATUS_OK);        

	stat = CATALOG_SetPropNumberInternal (g_pvr_cat_handle,         /*  should be set to new value - suspend */
										  prog_handle,
										  E_XCATALOG_PROP_EVENT_STATUS,
										  (XULONG) E_XEVENT_STAT_SUSPENDED_RECORDING,
										  XTRUE);           XERR_GO(stat == XSTATUS_OK);

	stat = CATALOG_UpdateRecReason	     (g_pvr_cat_handle,
										  prog_handle,
										  E_XREC_ERR_REASON_RECORD_NEVER_ENDED,
										  E_XREC_REASON_POLICY_DEFAULT,
										  XTRUE);

	 XDEBUG_LOW_REPORT_2(0u,"Set prog handle=%d, stat=%d as PFR candidate\n",	prog_handle, stat);

	XDEBUG_EXIT_POINT; 

	return stat;
}

/*==============================================================================
/The function PvrRecover_HandleRBRecordingEvents handles RB recording event and mark 
/ the last event in the file to RESUM.
/===============================================================================*/
PRVFUNC XSTATUS PvrRecover_HandleRBRecordingEvents(_in_ XPROGHANDLE prog_handle, _in_ XULONG start_time, _in_ XBOOL	is_SFRB)
{
	XDEBUG_DEFINE_FUNC("PvrRecover_HandleRBRecordingEvents")

	XSTATUS               stat              = XSTATUS_OK;       /*function status*/
#ifndef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT 
	static XULONG         last_start_time   = 0;                /* Save max start time */       
	static XULONG		  sgt_start_time =XDURATION_MAX;
#endif
	XUCHAR record_state = E_RECORD_STATE_UNDEF; /* record state for recover */	
  	
	stat = XCATALOG_SetPropNumber(g_pvr_cat_handle,   /*Set event status to recorded for cut and save */ 
								  prog_handle,
								  E_XCATALOG_PROP_EVENT_STATUS,
								  E_XEVENT_STAT_RECORDED);        XERR_GO(stat == XSTATUS_OK);


	stat = XCATALOG_SetPropNumber(g_pvr_cat_handle,   /*Set event internal status to recorded for cut and save */ 
								  prog_handle,
								  E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,
								  E_INTERNAL_REC_RECORDED);       XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_GetPropU8(g_pvr_cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_STATE, & record_state);
		XERR_GO(stat == XSTATUS_OK);



	/* call refresh program for processing the required updates */
	if (stat == X_OK) {
		stat=CATALOG_RefreshProgram(g_pvr_cat_handle, prog_handle);
	}
		
	XERR_GO(stat == XSTATUS_OK);

	XDEBUG_LOW_REPORT_3(0u,"Is_SFRB %d ProgHandle %d record status %d\n",is_SFRB ,prog_handle, record_state);

	if( is_SFRB == XTRUE)
	{
		if( start_time > last_start_time && record_state != E_RECORD_STATE_SGT)                 /* check if this is last recording event */
		{
			last_start_time = start_time;
			g_last_rb_body_to_recovery = prog_handle;
		}
		if(record_state==E_RECORD_STATE_SGT && (g_sgt_arr_ind < MAX_EVENTS_IN_SGT))
			{
					if(sgt_start_time > start_time)
						{
							sgt_start_time = start_time;
							g_rb_first_sgt = prog_handle;
						}
					g_rb_sgt_recovery[g_sgt_arr_ind]= prog_handle;
					XDEBUG_LOW_REPORT_2(0u,"Array index = %d, Program handle = %d",g_sgt_arr_ind,g_rb_sgt_recovery[g_sgt_arr_ind]);
					g_sgt_arr_ind++;
		}
	}

	XDEBUG_EXIT_POINT; 
	return stat;

}

#ifdef XTVSER_FEATURE_BDL

/*==============================================================================
/ The function PvrRecover_HandleBDLRecordingEvents - 
/ handle PFR for BDL recording events. 
/===============================================================================*/
PRVFUNC XSTATUS PvrRecover_HandleBDLRecordingEvents(_in_ XPROGHANDLE prog_handle)
{  
	XDEBUG_DEFINE_FUNC("PvrRecover_HandleBDLRecordingEvents")

	XSTATUS       	stat          = XSTATUS_OK;                  /*function status*/
	XBOOL         	is_recording  = XFALSE;                      /*is program currently recording*/

	XDEBUG_LOW_REPORT_0(0u,"handle PFR for BDL recording events.");

	if (prog_handle  == XPROGHANDLE_ILLEGAL) 
		stat  = XSTATUS_ERROR;
	
	XERR_GO(stat == XSTATUS_OK); 

	is_recording = EVENT_InRecordingState (g_pvr_cat_handle, prog_handle); 						
	if (is_recording == XTRUE)
	{
		stat = CATALOG_SetPropNumberInternal (g_pvr_cat_handle, 		/*	should be set to new value - suspend */
											  prog_handle,
											  E_XCATALOG_PROP_EVENT_STATUS,
											  (XULONG) E_XEVENT_STAT_SUSPENDED_RECORDING, 
											  XTRUE);			XERR_GO(stat == XSTATUS_OK);
		
		stat = CATALOG_SetPropNumberInternal  (g_pvr_cat_handle,
											prog_handle,
											E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,
											(XULONG)E_INTERNAL_REC_TO_RECORD,
											XTRUE);				 XERR_GO(stat == XSTATUS_OK);
		
		stat = XCATALOG_SetPropBool     (g_pvr_cat_handle,
											prog_handle,
											E_XCATALOG_PROP_STRATEGY_RESUME,
											XTRUE);				 XERR_GO(stat == XSTATUS_OK);
		stat = CATALOG_UpdateRecReason  (g_pvr_cat_handle,
											prog_handle,
											E_XREC_ERR_REASON_PFR_SUCCESS,
											E_XREC_REASON_POLICY_DEFAULT,
											XTRUE);            	 XERR_GO(stat == XSTATUS_OK);
		
		XDEBUG_LOW_REPORT_2(0u,"Statuses set successful recovery for BDL recording prog handle=%d, stat = %d", prog_handle,stat);
	}
	XDEBUG_EXIT_POINT; 

	return stat;
}

#endif

#ifdef	XTVSER_FEATURE_TRANSCODE_SUPPORT
/*==============================================================================
/
/===============================================================================*/
PRVFUNC XSTATUS PvrRecover_HandleTranscodingEvents()
{
	XDEBUG_DEFINE_FUNC("PvrRecover_HandleTranscodingEvents")

	XSTATUS               stat = XSTATUS_OK;                    /*function status*/
	XSTATUS               xtvmastat = XSTATUS_OK;
	XSTATUS               pvr_lock_stat = XSTATUS_OK;           /*pvr data lock status*/
	XULONG                num_of_items = 0;                     /*num of items in catalog*/
	XULONG                i = 0;
	XPROGHANDLE           prog_handle = XPROGHANDLE_ILLEGAL;
	XDURATION             file_duration = 0;
	XDURATION             actual_file_duration = 0;
	XTRANSCODE_BOOKING_STATUS event_status = E_XTRANSCODE_BOOKING_STATUS_ILLEGAL;
	XUCHAR	file_name[XFILE_FULL_PATH_NAME_MAX_LEN] = "";
	XCATHANDLE 			  cat_handle = XCATHANDLE_ILLEGAL;

	stat = CATALOG_GetTranscodeHandle(&cat_handle);
  	XERR_GO(stat == XSTATUS_OK);

	pvr_lock_stat = XCATALOG_Lock(cat_handle);
	stat = pvr_lock_stat;										     
  	XERR_GO(stat == XSTATUS_OK);
	
	stat = XCATALOG_GetNumItems (cat_handle,&num_of_items);    
  	XERR_GO(stat == XSTATUS_OK);

	for (i = 0 ; (i < num_of_items); i++)
	{
	    stat = XCATALOG_GetItem(cat_handle, &prog_handle, i);  
	    XERR_GO(stat == XSTATUS_OK);
		
	    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS, (XULONG *)&event_status);
		XERR_GO(stat == XSTATUS_OK); 
	

		if ((event_status == E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE) || (event_status == E_XTRANSCODE_BOOKING_STATUS_TRANSCODING) || (event_status == E_XTRANSCODE_BOOKING_STATUS_ENDING_TRANSCODE)) 
		{
			stat = XPVR_GetFileNameProperty(cat_handle, prog_handle, file_name);	
		    XERR_GO(stat == XSTATUS_OK);
			
		    stat = XTVMA_GetRecSafeTime ((char*)file_name, (XULONG*)&file_duration);

			/*
			 * When the box is rebooted immediately after transcoding is started, the file will be empty or file may not exist
			 */
			if(stat==XTVFS_E_NOENT)
		 	{
		 		stat = XSTATUS_OK;
				file_duration = 0;
		 	}
			
			XERR_GO(stat == XSTATUS_OK);
			
	 		XDEBUG_LOW_REPORT_4(0u,"PFR Candidate: prog handle %d  event_status %d,  file_name %s, file_duration %d \n", 
	 			prog_handle, event_status, file_name, file_duration);
			
			if(file_duration != 0)
			{
				xtvmastat  = XTVMA_TruncateRec ((char*)file_name, file_duration,(XULONG*)&actual_file_duration);  /* Perform actual truncation */
		 		XDEBUG_LOW_REPORT_3(0u,"XTVMA_TruncateRec for prog handle %d, returned actual_file_duration =%d, stat=%d\n",prog_handle, actual_file_duration, stat);
				if (xtvmastat != XSTATUS_OK)
				{
					actual_file_duration = 0;
				}
                stat = CATALOG_SetPropNumberInternal(\
                                            cat_handle, \
                                            prog_handle, \
                                            E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, \
                                            E_XCONTENT_STATUS_PARTIAL, \
                                            XTRUE );
				XERR_GO(stat == XSTATUS_OK);
			}
			else
			{
				actual_file_duration = 0;
                stat = CATALOG_SetPropNumberInternal(\
                                            cat_handle, \
                                            prog_handle, \
                                            E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, \
                                            E_XCONTENT_STATUS_NO_CONTENT, \
                                            XTRUE );
				XERR_GO(stat == XSTATUS_OK);
			}
            stat = CATALOG_SetPropNumberInternal(\
                                        cat_handle, \
                                        prog_handle, \
                                        E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS, \
                                        E_XTRANSCODE_BOOKING_STATUS_SUSPENDED, \
                                        XTRUE );
			XERR_GO(stat == XSTATUS_OK);

			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_DURATION_REAL,actual_file_duration, XTRUE);
			XERR_GO(stat == XSTATUS_OK);
		}
		else 
			continue;
	}

	XDEBUG_EXIT_POINT; 

	if (pvr_lock_stat == XSTATUS_OK)
	{
		pvr_lock_stat = XCATALOG_Unlock(cat_handle);
	}

	return stat;
}
#endif

/*==============================================================================
/
/===============================================================================*/
#ifdef XTVSER_FEATURE_POWER_FAILURE_RECOVERY
PRVFUNC XSTATUS PvrRecover_HandleRecordingEvents()
{
	XDEBUG_DEFINE_FUNC("PvrRecover_HandleRecordingEvents")

	XSTATUS               stat = XSTATUS_OK;                    /*function status*/
	XSTATUS               xtvmastat = XSTATUS_OK;
	XSTATUS               pvr_lock_stat = XSTATUS_OK;           /*pvr data lock status*/
	XULONG                num_of_items = 0;                     /*num of items in catalog*/
	XULONG                i ;
	XPROGHANDLE           prog_handle = XPROGHANDLE_ILLEGAL;
	ProgramProps          prog_prop;
	XDURATION             actual_file_duration;
	XUSHORT     pvr_min_file_duration=0;
#ifdef XTVSER_FEATURE_BDL
	XBOOL strategy_bdl=XFALSE;
#endif
	
	pvr_lock_stat = PvrRecover_Lock ();
	stat = pvr_lock_stat;										     
  
  XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_GetNumItems (g_pvr_cat_handle,&num_of_items);    
  XERR_GO(stat == XSTATUS_OK);

	for (i = 0 ; (i < num_of_items); i ++)
	{
    stat = XCATALOG_GetItem(g_pvr_cat_handle, &prog_handle, i);  
    XERR_GO(stat == XSTATUS_OK);
    stat = XCATALOG_GetPropNumber (g_pvr_cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&(prog_prop.event_status));
	  XERR_GO(stat == XSTATUS_OK); 
	
		/* Handle PFR candidate event (as set in PVR_FindRecoveryCandidates) - Currently this is not RB event*/
#ifdef XTVSER_FEATURE_BDL	/* for BDL recording have been handled by PvrRecover_HandleBDLRecordingEvents, not need to handle at here. */
		stat = XCATALOG_GetPropBool(g_pvr_cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_BDL, &strategy_bdl);
		if (strategy_bdl == XTRUE) 
		{
			//if (prog_prop.event_status != E_XEVENT_STAT_SUSPENDED_RECORDING)
				{
					stat = PvrRecover_HandleBDLRecordingEvents( prog_handle);	
					XERR_GO(stat == XSTATUS_OK);
				}
			continue;
		}	
#endif	

		if ((prog_prop.event_status != E_XEVENT_STAT_SUSPENDED_RECORDING)) 
			continue;
		#ifndef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
		stat = XCATALOG_GetPropString (g_pvr_cat_handle, prog_handle,
		E_XCATALOG_PROP_FILE_NAME, prog_prop.file_name);
		#else
		stat = XPVR_GetFileNameProperty(g_pvr_cat_handle, prog_handle, prog_prop.file_name);	
		#endif

	    if(stat == XSTATUS_OK)
	        stat = XTVMA_GetRecSafeTime ((char*)prog_prop.file_name, (XULONG*)(&(prog_prop.file_duration)))  ;
	    
		if(stat == XSTATUS_OK) 
		   stat = XCATALOG_GetPropNumber (g_pvr_cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_REASON, (XULONG *)&(prog_prop.reason));
		
		if(stat == XSTATUS_OK) 
			stat = XCATALOG_GetPropNumber(g_pvr_cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG *)&(prog_prop.rec_stat));
		
/*CQ454137 fix for E_DURATION_TOO_SHORT case*/	
		if (stat != XSTATUS_OK)
		{
			prog_prop.file_duration = 0;
		}

		pvr_min_file_duration = PVR_MIN_FILE_DURATION;
 		XDEBUG_LOW_REPORT_6(0u,"PFR Candidate: prog handle %d  event_status %d  reason =%d, rec_stat %d, file_name %s, file_duration =%d \n", 
 			prog_handle, prog_prop.event_status, prog_prop.reason, prog_prop.rec_stat, prog_prop.file_name, prog_prop.file_duration);

		if (prog_prop.file_duration <= pvr_min_file_duration){
			PvrRecover_SetRecoveryStatus(prog_handle,E_DURATION_TOO_SHORT);
			continue;
		}
    prog_prop.file_duration -= XDURATION_NULL;             /* may change value in future */

		xtvmastat  = XTVMA_TruncateRec ((char*)(prog_prop.file_name), prog_prop.file_duration,
			(XULONG*)&actual_file_duration);                            /* Perform actual truncation to recording */
 		XDEBUG_LOW_REPORT_3(0u,"XTVMA_TruncateRec for prog handle %d, returned actual_file_duration =%d, stat=%d\n",prog_handle, actual_file_duration, stat);
		if (xtvmastat != XSTATUS_OK)
		{
			PvrRecover_SetRecoveryStatus(prog_handle,E_RECOVER_PROCESS_FAIL);
			continue;
		}

		if ( actual_file_duration <=  pvr_min_file_duration )  /* actual file duration, after truncate is too short */
		{  
			PvrRecover_SetRecoveryStatus(prog_handle,E_DURATION_TOO_SHORT);
			continue;
		}

		stat = CATALOG_SetPropNumberInternal(g_pvr_cat_handle,prog_handle,E_XCATALOG_PROP_DURATION_REAL,
			actual_file_duration, XFALSE);
		stat = PvrRecover_SetRecoveryStatus(prog_handle,E_RECOVERY_OK); /* update event statuses/record reason */
	}

	XDEBUG_EXIT_POINT; 


	if (pvr_lock_stat == XSTATUS_OK)
	{
		pvr_lock_stat = PvrRecover_Unlock();
	}

	return stat;
}
#endif

/*==============================================================================
/ 
/===============================================================================*/
PRVFUNC XSTATUS PvrRecover_SetRecoveryStatus (_in_  XPROGHANDLE prog_handle, E_RECOVER_FAIL_REASON reason)
{
	XDEBUG_DEFINE_FUNC("PvrRecover_SetRecoveryStatus")

	XSTATUS  stat = XSTATUS_OK;                          /*function status*/
    
	#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
	XUCHAR		event_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
	#else
	XUCHAR		event_file_name[XFILE_NAME_MAX_LEN]="";
	#endif

#ifdef XTVSER_FEATURE_KAROKE_ZERO_TOLERANCE
	XULONG service_type = E_XSERVICE_ALL_TYPES;
#endif

	
#ifdef XTVSER_FEATURE_KAROKE_ZERO_TOLERANCE	
	stat = XCATALOG_GetPropNumber (g_pvr_cat_handle, prog_handle,E_XCATALOG_PROP_SERVICE_TYPE,(XULONG*)&service_type);
	XDEBUG_LOW_REPORT_2(0u,"Service type %d for prog handle %d",service_type,prog_handle);
	
	if((stat == X_OK)&&(service_type == E_XSERVICE_RECORDABLE_INTERACTIVE))
	{
		XDEBUG_HIGH_REPORT_0(0u,"SEtting the event as faild for karaoke events ");
		PvrRecover_HandleFailedRecovery (prog_handle, E_RECOVER_PROCESS_FAIL);	
		return stat;
	}
#endif
   
	if (reason == E_RECOVERY_OK)
	{
		XDEBUG_HIGH_REPORT_0(0u," Inside E_RECOVERY_OK \n");
        PvrRecover_HandleSucceedRecovery(prog_handle);
	}
	else if( reason  == E_DURATION_TOO_SHORT )
	{
		XDEBUG_HIGH_REPORT_0(0u," Inside Short duration \n");
		#ifndef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
		stat=CATALOG_GetProgramFileName(g_pvr_cat_handle, prog_handle, event_file_name);
		#else
		stat = XPVR_GetFileNameProperty(g_pvr_cat_handle, prog_handle, event_file_name);
		#endif

		/* Delete the file, Only the remaining part should continue recording*/
		if(stat == XSTATUS_OK)
		stat = PANEL_DeleteFile((XCHAR *)event_file_name);

		
		if(stat == XSTATUS_OK)
		stat = CATALOG_SetPropNumberInternal  (g_pvr_cat_handle,
											prog_handle,
											E_XCATALOG_PROP_EVENT_STATUS,
											(XULONG) E_XEVENT_STAT_RECORD,
											XTRUE);       
		XERR_GO(stat == XSTATUS_OK); 
		/* The power cut happened in the begining of the recording, so only the remaining should be recorded not the first part*/

		if(stat == XSTATUS_OK)
		stat = CATALOG_UpdateRecReason        (g_pvr_cat_handle,
											prog_handle,
											E_XREC_ERR_REASON_PFR_SUCCESS,
											E_XREC_REASON_POLICY_DEFAULT,
											XTRUE);            
		XERR_GO(stat == XSTATUS_OK);
	}
	else /* Failed power cut recovery */	
	{
		XDEBUG_HIGH_REPORT_0(0u," Inside Failed recovery  \n");
		PvrRecover_HandleFailedRecovery (prog_handle, reason);	
		/* CQ492102 In case of failed events no need to set the resume bit, only set 
		    internal rec status - DBSSDPVR rollfwd issue fix*/
		stat = CATALOG_SetPropNumberInternal  (g_pvr_cat_handle,
											prog_handle,
											E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,
											(XULONG)E_INTERNAL_REC_TO_RECORD,
											XTRUE);				 XERR_GO(stat == XSTATUS_OK);
		return stat;
	}
	
	stat = CATALOG_SetPropNumberInternal  (g_pvr_cat_handle,
											prog_handle,
											E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,
											(XULONG)E_INTERNAL_REC_TO_RECORD,
											XTRUE);				 XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_SetPropBool           (g_pvr_cat_handle,
											prog_handle,
											E_XCATALOG_PROP_STRATEGY_RESUME,
											XTRUE);


#ifdef PSC_DEBUG_ON
	stat=CATALOG_DisplayInternal(g_pvr_cat_handle, XFALSE);
#endif/*PSC_DEBUG_ON*/

	
	XDEBUG_EXIT_POINT; 

	return stat;
}

/*==============================================================================
/ 
/===============================================================================*/
PRVFUNC XSTATUS PvrRecover_HandleSucceedRecovery(_in_ XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC("PvrRecover_HandleSucceedRecovery")
	XULONG 			actual_duration;
	XULONG 			size;
	XSTATUS               stat = XSTATUS_OK;                    /*function status*/
	 XBOOL				is_part_end = XFALSE; 

	 stat = XCATALOG_GetPropNumber(g_pvr_cat_handle,prog_handle,E_XCATALOG_PROP_DURATION_REAL, &actual_duration);

	 /*ashokj 08/06/09 -CQ452311*/
	 if ((actual_duration != 0)&&(stat == XSTATUS_OK))
	 {
	 	CATALOG_GetProgramSizeInKB(g_pvr_cat_handle, prog_handle, &size) ;
      	 stat =CATALOG_SetPropNumberInternal (g_pvr_cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_SIZE_KB, size,XTRUE);
	      XDEBUG_HIGH_REPORT_2(0u,"Status return for set PROGRAM_SIZE_KB for prog handle=%d, stat = %d", prog_handle,stat);
	}
	  /*ashokj 08/06/09 -End*/
      

	  stat = PvrRecover_SetEventStatus(prog_handle,&is_part_end);
	  if(stat==XSTATUS_OK)
	  	{
	  		if(is_part_end)
	  			{
				stat = CATALOG_SetPropNumberInternal  (g_pvr_cat_handle,
											prog_handle,
											E_XCATALOG_PROP_EVENT_STATUS,
											(XULONG) E_XEVENT_STAT_PARTIAL_RECORDED,
											XTRUE);             XERR_GO(stat == XSTATUS_OK); 
	  			}
			else
				{
				stat = CATALOG_SetPropNumberInternal  (g_pvr_cat_handle,
											prog_handle,
											E_XCATALOG_PROP_EVENT_STATUS,
											(XULONG) E_XEVENT_STAT_RECORDED,
											XTRUE);             XERR_GO(stat == XSTATUS_OK); 
				}
				
	  	}
	  
	 
	 stat = CATALOG_UpdateRecReason        (g_pvr_cat_handle,
											prog_handle,
											E_XREC_ERR_REASON_PFR_SUCCESS,
											E_XREC_REASON_POLICY_DEFAULT,
											XTRUE);              
  XERR_GO(stat == XSTATUS_OK);

  XDEBUG_LOW_REPORT_2(0u,"Statuses set successful recovery for prog handle=%d, stat = %d", prog_handle,stat);

  XDEBUG_EXIT_POINT; 

  return stat;
}



/*==============================================================================
/ 
/===============================================================================*/
PRVFUNC XSTATUS PvrRecover_HandleFailedRecovery( _in_  XPROGHANDLE prog_handle, _in_  E_RECOVER_FAIL_REASON  failure_reason)
{
	XDEBUG_DEFINE_FUNC("PvrRecover_HandleFailedRecovery")
	XSTATUS         stat =XSTATUS_OK;                          /*function status*/
	XRECORD_REASON  reason = E_XREC_ERR_REASON_PFR_SUCCESS;


	if (failure_reason == E_RECOVER_PROCESS_FAIL)
		reason = E_XREC_ERR_REASON_PFR_FAILURE;
	
	/* Set event as failed */
	stat = CATALOG_SetFailedEvent       (g_pvr_cat_handle,
										 prog_handle,
										 reason,
										 E_XREC_REASON_POLICY_DEFAULT);  
	
	if (stat != XSTATUS_OK)             /* failed to delete the event - set it as corrupted */
	{

	    /* event should not be re booked by the scheduler */
		stat = CATALOG_SetPropNumberInternal (g_pvr_cat_handle,
											  prog_handle,
											  E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,
											  (XULONG)E_INTERNAL_REC_NONE,
											  XTRUE);

		 /* set the event status to be corrupted */
		 stat = CATALOG_SetPropNumberInternal(g_pvr_cat_handle,
											  prog_handle,
											  E_XCATALOG_PROP_EVENT_STATUS,
											  (XULONG) E_XEVENT_STAT_FAILED_RECORDING_CORRUPTED,
											  XTRUE);
	
	XDEBUG_LOW_REPORT_3(0u,"Statuses set for failed recovery, prog_handle =%d, failure_reason = %d, stat = %d\n",
		prog_handle, failure_reason, stat);
     }

	return stat;
}


PRVFUNC XSTATUS PvrRecover_SetEventStatus(_in_ XPROGHANDLE prog_handle, _out_ XBOOL *is_partial)
{
	XDEBUG_DEFINE_FUNC("PvrRecover_SetEventStatus")
	XSTATUS stat = XSTATUS_OK;
	XDURATION latency = XDURATION_NULL;		/* permitted latency at end of recording */
	XDURATION duration = XDURATION_NULL; 	/* durarion of the event */
	XDURATION skevt_start_offset = XDURATION_MAX;
	XDURATION skevt_end_offset = XDURATION_MAX;
	XDURATION file_duration = XDURATION_MAX;
    XTIME event_end_time = XTIME_NULL;      
	XTIME event_start_time = XTIME_NULL;
	XTIME record_start_time =XTIME_NULL;
	XTIME record_end_time = XTIME_NULL;     /* nominal end time */
	XDURATION actDurationAdjusted;
	XLONG timeDiff;

	if (stat==X_OK) {
        stat=XSETUP_GetAllowedLatency (&latency);
    } 
	if(stat==X_OK)
		stat = XCATALOG_GetPropNumber (g_pvr_cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME,&(event_start_time.time));
	if(stat==X_OK)
		stat = XCATALOG_GetPropNumber (g_pvr_cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_TIME,&(record_start_time.time));
	if(stat == X_OK)
		stat = XCATALOG_GetPropNumber (g_pvr_cat_handle, prog_handle, E_XCATALOG_PROP_DURATION, (XULONG *)&duration);
	if(stat == X_OK)
		 stat = XCATALOG_GetPropNumber(g_pvr_cat_handle,prog_handle,E_XCATALOG_PROP_DURATION_REAL, (XULONG *)&actDurationAdjusted);
	if(stat == X_OK)
		 stat = XCATALOG_GetPropNumber(g_pvr_cat_handle,prog_handle,E_XCATALOG_PROP_SCHEDULED_START_OFFSET, (XULONG*)&skevt_start_offset);
	if(stat == X_OK)
		 stat = XCATALOG_GetPropNumber(g_pvr_cat_handle,prog_handle,E_XCATALOG_PROP_SCHEDULED_END_OFFSET, (XULONG*)&skevt_end_offset);
	
	XDEBUG_HIGH_REPORT_1(0u,"first actual duration %d",actDurationAdjusted);
	if(stat == X_OK)
		{		
		event_end_time = TDATE_Add(event_start_time,duration);
		record_end_time = TDATE_Add(record_start_time,actDurationAdjusted);
		file_duration = actDurationAdjusted;
		}
	if(stat!=X_OK || (TDATE_Diff(record_start_time,event_start_time)>latency)|| (TDATE_Diff(event_end_time,record_end_time)>latency))
		{
		  	*is_partial = XTRUE;
			XDEBUG_LOW_REPORT_0(0u,"Inside partial");
		}

#ifdef XTVSER_CONFIG_NCU_PART_REC_STATUS_POLICY_PATCH
	else{
			if(skevt_start_offset!=XDURATION_MAX)
				{
					actDurationAdjusted -= skevt_start_offset;
					XDEBUG_LOW_REPORT_2(0u,"skevt start offset is set %d actual duration %d",skevt_start_offset,actDurationAdjusted);
				}
			else
				{
			timeDiff = TDATE_Diff(event_start_time,record_start_time);
			actDurationAdjusted -= timeDiff;
			XDEBUG_LOW_REPORT_1(0u,"second actual duration %d",actDurationAdjusted);
				}
			if(skevt_end_offset!=XDURATION_MAX)
				{
					actDurationAdjusted-=(file_duration - skevt_end_offset);
					XDEBUG_LOW_REPORT_2(0u,"skevt end offset is set %d actual duration %d",skevt_end_offset,actDurationAdjusted);
				}
			else
				{
			timeDiff = TDATE_Diff(record_end_time,event_end_time);
			actDurationAdjusted -= timeDiff;
			XDEBUG_LOW_REPORT_1(0u,"third actual duration %d",actDurationAdjusted);
				}
			if((duration - actDurationAdjusted)>XTVSER_CONFIG_NCU_PART_REC_ALLOWED_MISS_TOTAL_NONRB)
			{
				*is_partial = XTRUE;
			}
			else
				*is_partial = XFALSE;
		}
#else 
	else
		{
			  *is_partial=XFALSE;
			
		}
#endif
	XDEBUG_LOW_REPORT_5(0u,"Event status event_start_time %d record_start_time %d event_end_time %d record_end_time %d is partial %d",event_start_time.time,record_start_time.time,event_end_time.time,record_end_time.time, *is_partial);
	return stat;	

}


/*==============================================================================
/
/===============================================================================*/
PRVFUNC XSTATUS PvrRecover_Lock(void)
{
	XSTATUS stat       = XSTATUS_OK;

	stat = XCATALOG_Lock(g_pvr_cat_handle);
	return stat;
}

/*==============================================================================
/
/===============================================================================*/
PRVFUNC XSTATUS PvrRecover_Unlock(void)
{
	XSTATUS stat       = XSTATUS_OK;
	stat = XCATALOG_Unlock(g_pvr_cat_handle);

	return stat;
}
