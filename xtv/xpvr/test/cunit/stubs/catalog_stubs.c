/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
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
#include "rcm.h"
#include "xdb.h"
#include "xinfo.h"
#include "ctlg.h"
#include "xinfo.h"
#include "xpvr_test_catalog_simulation.h"
#include "pvr.h"
#include "rb.h"
#include "sqlite3.h"
#include "sqlite_xcatalog_sim_test_support.h"

// typedef XULONG XULONG; /* bit mask of the values below */

struct NEW_XLOCATOR_EVENT_
{
    XUCHAR  tag;
    XUCHAR  event_id[2];
    XUCHAR  service_id[2];
    XUCHAR  transport_stream_id[2];
    XUCHAR  original_network_id[2];
};
typedef struct NEW_XLOCATOR_EVENT_		NEW_XLOCATOR_EVENT;

typedef struct _EVENT_INFO
{
	NEW_XLOCATOR_EVENT	event;
	XULONG				skevt_start_time;
	XULONG				scheduled_st_offset;
	XDURATION			evt_duration;
	XDURATION			st_offset_in_ms;

} EVENT_INFO;

filterFUNC			apfunc_filters[4];	

static int auto_prog_id = 1;
static EVENT_INFO *evt_info;
static int event_count;
static int evt_index;

extern int startRecord;

extern XPROGHANDLE g_prog_handle;

XSTATUS PVR_TESTS_SetCatalogScenario ( EVENT_INFO *ps_event_info, int no_of_events )
{
	event_count = no_of_events;
	evt_info = ps_event_info;
	auto_prog_id = 1;
	evt_index = 0;
	printf(" evt_list[indx].skevt_start_time %d",ps_event_info->skevt_start_time);
}

XSTATUS XCATALOG_GetItem(XCATHANDLE cat_handle,XPROGHANDLE* pProg_handle,XULONG index)
{
	int temp_index=0;
	int temp_index_1=0;
	XPROGHANDLE *db;
	XSTATUS stat;
	stat = SQLITE_XCATALOG_SIM_GetOpenedCatalogHandle(&db);

	if((cat_handle==1)||(cat_handle==2))
	{
		switch ((int)cat_handle)
		{
			case 1:
			{			
				for( temp_index=0; 
					 temp_index<evt_index;
					 ++temp_index )
				{
					if(apfunc_filters[0](db, temp_index+1))
					{
						if(index==temp_index_1)
						{
							*pProg_handle = (temp_index+1);
							break;
						}
						temp_index_1++;
					}
				}

				return 0;
			}
			break;

			case 2:
			{
				
			}
			break;

			default:
			{
				return auto_prog_id;
			}
		}
	}

	*pProg_handle =  g_prog_handle; ;

	printf("SQLITE  XCATALOG_GetItem prog_handle %d \n",g_prog_handle);

	
	return 0;

}
PUBFUNC XSTATUS XCATALOG_GetNumItems( \
							_in_  XCATHANDLE cat_handle,
                            _out_ XULONG     *pNumEntries )
{
	int temp_index;

	*pNumEntries = 0;

	printf("SQLITE  XCATALOG_GetNumItems SQLITE cat_handle %d  g_prog_handle %d \n ",cat_handle,g_prog_handle);

	if( cat_handle!=1 && cat_handle!=2 )
	{
		*pNumEntries = 1;
		return 0;
	}
	else
	{
		switch ( (int)cat_handle )
		{
			case 1:
			{			
				for(temp_index=0; 
						temp_index<evt_index;
						temp_index++)
				{
					if(apfunc_filters[0](cat_handle, temp_index+1))
					{
						*pNumEntries+=1;
					}
				}

			printf("SQLITE case 1 NUM %d  \n ",*pNumEntries);			
				
			}
			break;

			case 2:
			{
				
			}
			break;

			default:
			{
				return auto_prog_id;
			}
		}
	}
	
	return 0;
}
PUBFUNC XSTATUS CATALOG_OpenPSCCatalog (XCATHANDLE *cat_handle,
										filterFUNC filter,
										sortFUNC sort,
										XUCHAR *cat_name)
{	
	if(strcmp(cat_name, "RB_Items_Handle")==0)
	{
		*(int*)cat_handle = 1;
		
		apfunc_filters [ 0 ] = filter;
	}
	else if(strcmp(cat_name, "RB_Handle")==0)
	{
		*(int*)cat_handle = 2;
		apfunc_filters [ 1 ] = filter;
	}
	else
	{
		CATALOG_GetHandle(cat_handle);
	}
	return 0;
}
PUBFUNC  XSTATUS CATALOG_FilterSort(XCATHANDLE cat_handle,
									filterFUNC filter,
									sortFUNC sort)
{
	if(((cat_handle==1)||(cat_handle==2))&&(filter!=XNULL))
	{
		switch ((int)cat_handle)
		{
			case 1:
			{
				apfunc_filters [ 0 ] = filter;
			}
			break;

			case 2:
			{
				apfunc_filters [ 1 ] = filter;
			}
			break;
		}
	}
	return X_OK;
}

PRVFUNC XSTATUS CATALOG_actualAddItem ( XCATHANDLE cat_handle,
                                        XPROGHANDLE *prog_handle,
                                        XLOCATOR_EVENT *event_ref,
                                        XTIME *c_time,
                                        XDURATION duration,
                                        XBOOKING_STRATEGY strategy)
{
	CTLG_RECORDING_ENTRY RecEntry;
	XSTATUS	stat;
	
	RecEntry .channel_id = 0;
	RecEntry .record_state = E_RECORD_STATE_PRE_TUNE;
	RecEntry .duration = evt_info[evt_index].evt_duration;
	printf("\n  event duration is %d index %d start time %d",evt_info[evt_index].evt_duration, evt_index,evt_info[evt_index].skevt_start_time);
	RecEntry.Skevt_start_time = evt_info[evt_index].skevt_start_time;
	printf("\n  start time %d record start time %d \n",c_time->time, RecEntry.start_time);
	RecEntry .prog_id = auto_prog_id;
	RecEntry .prog_handle = auto_prog_id;
	auto_prog_id += 1;

	stat = SQLITE_XCATALOG_SIM_SetRecordingEntry(&RecEntry);
	++evt_index;
	*prog_handle = RecEntry .prog_id;
	
	return stat;
}

PUBFUNC XSTATUS CATALOG_IsReviewBufferItem (XCATHANDLE cat_handle _in_,
											XPROGHANDLE prog_handle _in_,
											XBOOL *b_ReviewBuffer _out_)
{

	XSTATUS stat = X_OK;				//function status

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

	*b_ReviewBuffer = XFALSE;


	if (stat == X_OK)
		*b_ReviewBuffer = CATALOG_IsReviewBuffer (cat_handle,
			prog_handle);

	return stat;
}

PUBFUNC XSTATUS APPFUNC_GetSortByType(XSORT_FUNC_TYPE sort_type,
									  sortFUNC *sort)
{
	return 0;
}

PUBFUNC XBOOL APPFUNC_filterReviewBufferOnly(
								_in_ XCATHANDLE cat_handle,
								_in_ XPROGHANDLE prog_handle)
{
	return CATALOG_IsReviewBuffer(cat_handle,prog_handle);
}


PUBFUNC XBOOL APPFUNC_filterReviewBufferAndFG(_in_ XCATHANDLE  cat_handle,
											  _in_ XPROGHANDLE prog_handle)
{
	return CATALOG_IsReviewBuffer(cat_handle,prog_handle);
}



PUBFUNC XSTATUS APPFUNC_GetFilterByType(XFILTER_FUNC_TYPE filter_type,
										filterFUNC *filter)
{
	switch (filter_type)
	{
		case E_XFILTER_REVIEW_BUFFER:
		{
			*filter = APPFUNC_filterReviewBufferOnly;
		}
		break;
	}
	return X_OK;
}

PUBFUNC XSTATUS CATALOG_GetFirstDestIDOfClient(
        _in_   	XCATHANDLE  clientCatHandle,
    	_out_ 	XULONG  *pClientDestId);

/** @brief Closes a catalog .
    @param[in] cat_handle       The handle for the catalog. {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_Open()
*/
//PUBFUNC XSTATUS XCATALOG_Close ( _in_ XCATHANDLE cat_handle)
//{
//	return 0;
//}

/** @brief Add linked event (from EIT info)
    @param[in] cat_handle	The handle for the catalog.  {HANDLE} 
    @param[in] prog_handle	Program handle of head of linked event
    @param[in] info
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC XSTATUS CATALOG_AddLinkedEvent (XCATHANDLE cat_handle,
										XPROGHANDLE prog_handle,
										CATALOG_LINKED_INFO *info)
{
	return 0;
}
/** @brief Adds linked manual record event to the PSC.
    @param[in]	cat_handle	The Catalog handle {HANDLE}
    @param[in]	prog_handle	The manual record program to add a linked event to.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC XSTATUS CATALOG_AddManualLinkedEvent (_in_ XCATHANDLE cat_handle,
                                              _in_ XPROGHANDLE prog_handle){
	return 0;
}


/** @brief Commit changes done in change loop
				When we have a loop that changes many events in the catalog,
				in order to avoid multiple updates during the loop,
				we turn this flag on, and do the changes, only after
				the update has finished.
				Do all the things that should be done after a change loop.
    @param[in] cat_handle	The handle for the catalog.  {HANDLE} 
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC XSTATUS CATALOG_ChangeLoopCommit (XCATHANDLE cat_handle _in_)
{
	return 0;
}
/** @brief  Really delete a program from the PSC. If program is currently
				during record or playback, function will return
				W_CATALOG_WAIT_STOP_RECORD / W_CATALOG_WAIT_STOP_PLAY.
		  \NOTE The caller of this function must be aware of the fact that the
		        actual deletion of the event may only occur at a later point in
				time (for example, if the event is a RB event and the RB is
				still running); and until that occurs, the event could be 
				rebooked. Therefore, the record should be left in a consistent
				state, even though it is "being deleted".
    @param[in]	cat_handle	The handle for the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of the item to be deleted.  
    @param[in]	delete_strategy	Strategy of deletion. 
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC  XSTATUS CATALOG_CommitDeleteItemInternal(XCATHANDLE cat_handle,
												  XPROGHANDLE prog_handle,
												  XULONG delete_strategy){
	return 0;
}
/** @brief Commit changes in catalog for one program
    @param[in] cat_handle	The handle for the catalog.  {HANDLE} 
    @param[in] prog_handle	
    @param[in] type	
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC XSTATUS  CATALOG_CommitItem (XCATHANDLE cat_handle,
									 XPROGHANDLE prog_handle,
									 E_COMMIT_TYPE type){
	return 0;
}

/** @brief Compute estimations how much bitrate does a program
				of this kind takes.

				NOTE:

				this function can be implemented by adding this attribute
				to the catalog propertiies, or by doing somekind
				of computation (may be by using applictaion function)
				for example based on janers.
				Current implementation will be constant values.
    @param[in] cat_handle	The handle for the catalog.  {HANDLE} 
    @param[in] prog_handle	The handle of the program.	
    @param[out] max_bitrate 
    @param[out] ave_bitrate 
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC XSTATUS CATALOG_ComputeBitrates (XCATHANDLE cat_handle,
											XPROGHANDLE prog_handle,
											XULONG *max_bitrate,
											XULONG *ave_bitrate){
	XSTATUS stat = X_OK; /*function status*/
	XULONG streamDefinitionType = XSTREAM_DEFINITION_TYPE_UNDEF;
	
	*max_bitrate = *ave_bitrate = 0;
	
	if (stat == X_OK)
	    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
		E_XCATALOG_PROP_STREAM_DEFINITION_TYPE, (XULONG*) &streamDefinitionType);
	
	if (stat == X_OK) {
	    switch (streamDefinitionType) {
		case XSTREAM_DEFINITION_TYPE_VIDEO_HD:
		    *max_bitrate = *ave_bitrate = (XULONG) (11 * BYTE_PER_MEGA); // 11 Mbits/Sec
		    break;
	
		case XSTREAM_DEFINITION_TYPE_VIDEO_SD:
		    *max_bitrate = *ave_bitrate = (XULONG) (5.5 * BYTE_PER_MEGA); // 5.5 Mbits/Sec
		    break;
	
		default:
		    *ave_bitrate = 0;
		    *max_bitrate = 0;
		    break;
	    }
	}
	
	return stat;

}

/** @brief Converts program id to file name
    @param[in]	prog_id		program id to be converted
    @param[out]	file_name	   File name matching the program.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PKGFUNC XSTATUS CATALOG_ConvertProgramIdToFileName (_in_  XPROGRAM_ID prog_id,
                                                    _out_ XSTRING file_name){
	#define PROGRAM_ID_FORMAT "%X"
	XSTATUS stat=X_OK;

	sprintf ((char *)file_name,PROGRAM_ID_FORMAT,prog_id);

    return stat;
}




/** @brief Get Event refrence 
    @param[in]	cat_handle	catalog handle {HANDLE}
    @param[in]	prog_handle program handle
    @param[out] event_ref	event ref of program
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
//PUBFUNC XSTATUS CATALOG_GetEventRef (XCATHANDLE cat_handle,
//									 XPROGHANDLE prog_handle,
//									 XLOCATOR_EVENT *event_ref){
//	return 0;
//}
/** @brief Return the global, catalog handle, filterd by E_XFILTER_BROADCAST filter
    @param[out] cat_handle	The handle of the catalog.  {HANDLE} 
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
//PUBFUNC XSTATUS CATALOG_GetHandle (XCATHANDLE *cat_handle){
//	return 0;
//}

/** @brief Get booking client for that item.
    @param[in]	prog_id		program id.
    @param[out] client_id id of booking client of that program.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC XSTATUS CATALOG_GetItemBookingClient(XPROGRAM_ID prog_id,
											 XCLIENT_ID *client_id){
	return 0;
}

/** @brief Get the automatic guard time settings for a program
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of the program.
    @param[out]	is_auto_end_guard_time Whether auto end guard time should be used for the given program
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC XSTATUS CATALOG_GetProgEndAutoGuardTime(
    _in_ XCATHANDLE cat_handle,
	_in_ XPROGHANDLE prog_handle,
    _out_ XBOOL* is_auto_end_guard_time){
	
	XSTATUS stat = X_OK;
	XBOOL isEnableGtUse = XFALSE;

	*is_auto_end_guard_time = XFALSE;

	stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
		E_XCATALOG_PROP_IS_ENABLE_GT_USE, &isEnableGtUse);

	if (stat == X_OK) {
		if (isEnableGtUse == XTRUE) {
			stat = XSETUP_GetEndAutoRecordGuardTime(is_auto_end_guard_time);
		}
		else {
			stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
				E_XCATALOG_PROP_IS_ENFORCE_GT_AUTO_MODE, is_auto_end_guard_time);
		}
	}

	return stat;
}

/** @brief Get the automatic guard time settings for a program
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of the program.
    @param[out]	is_auto_start_guard_time Whether auto start guard time should be used for the given program
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC XSTATUS CATALOG_GetProgStartAutoGuardTime(
	_in_  XCATHANDLE cat_handle,
	_in_  XPROGHANDLE prog_handle,
    _out_ XBOOL* is_auto_start_guard_time){
	
		XSTATUS stat = X_OK;
	XBOOL isEnableGtUse = XFALSE;

	*is_auto_start_guard_time = XFALSE;

	stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
		E_XCATALOG_PROP_IS_ENABLE_GT_USE, &isEnableGtUse);

	if (stat == X_OK) {
		if (isEnableGtUse == XTRUE) {
			stat = XSETUP_GetStartAutoRecordGuardTime(is_auto_start_guard_time);
		}
		else {
			stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
				E_XCATALOG_PROP_IS_ENFORCE_GT_AUTO_MODE, is_auto_start_guard_time);
		}
	}

	return stat;
}

/** @brief
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of the program.
    @param[out]	start_guard_time 
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC XSTATUS CATALOG_GetProgStartGuardTime (XCATHANDLE cat_handle,
											   XPROGHANDLE prog_handle,
											   XDURATION* start_guard_time){


	XSTATUS stat = X_OK;
	XBOOL isEnableGtUse = XFALSE;

	*start_guard_time = 0;

	if (CATALOG_IsManualRecordItem(cat_handle, prog_handle))
		return stat;

	stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
		E_XCATALOG_PROP_IS_ENABLE_GT_USE, &isEnableGtUse);

	if ((stat == X_OK) && (isEnableGtUse == XTRUE)){
		stat = XSETUP_GetStartRecordGuardTime(start_guard_time);
		if (stat != X_OK)
			*start_guard_time = 0;
	}

	return stat;
	
}

/** @brief
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of the program.
    @param[out]	stop_guard_time 
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC XSTATUS CATALOG_GetProgStopGuardTime (XCATHANDLE cat_handle,
											  XPROGHANDLE prog_handle,
											  XDURATION* stop_guard_time){

	XSTATUS stat = X_OK;
	XBOOL isEnableGtUse = XFALSE;

#ifdef XTVSER_FEATURE_EGT_EXTENSION  
    XULONG end_guard_time_ext = 0;
#endif /* XTVSER_FEATURE_EGT_EXTENSION  */

	*stop_guard_time = 0;

	if (CATALOG_IsManualRecordItem(cat_handle, prog_handle))
		return stat;

	stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
		E_XCATALOG_PROP_IS_ENABLE_GT_USE, &isEnableGtUse);

	if ((stat == X_OK) && (isEnableGtUse == XTRUE))
	{
#ifdef XTVSER_FEATURE_EGT_EXTENSION  
		/* EGTE, if not 0, overrides XSETUP settings */
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, 
			E_XCATALOG_PROP_END_GUARD_TIME_EXTENSION, &end_guard_time_ext);
		
		if ((stat == X_OK) && (end_guard_time_ext != 0))
		{
			*stop_guard_time = end_guard_time_ext;
		}
		else /* if egt is zero - use xsetup EGT value */
		{
#endif /* XTVSER_FEATURE_EGT_EXTENSION  */

			stat = XSETUP_GetEndRecordGuardTime(stop_guard_time);
			if (stat != X_OK)
				*stop_guard_time = 0;
			}
#ifdef XTVSER_FEATURE_EGT_EXTENSION 
		} 
#endif /* XTVSER_FEATURE_EGT_EXTENSION  */

	return stat;
}

/** @brief Get program file name
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of the program.
    @param[out]	file_name	The program file name. {SIZENULL SIZECONST(XFILE_NAME_MAX_LEN)}
    @return #XSTATUS_OK             Upon successful completion.
    @return #XCATALOG_ERR_FILE_DOESNT_EXIST If file not exist
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
//PUBFUNC XSTATUS CATALOG_GetProgramFileName(XCATHANDLE cat_handle,
//										   XPROGHANDLE prog_handle,
//										   XUCHAR *file_name){
//	return 0;
//}

/** @brief Size of program in kilobytes. 
  				This function returns the actual size of the file on disk.
				This means that it does not include any estimate of the 
				remaining recording time; for RB events, the size returned
				is actually that of all events in the file, not only of the
				specific program.
	 @param[in] cat_handle		The handle of the catalog. {HANDLE}
	 @param[in] prog_handle		The handle of the program
	 @param[out] size			Program size in kilobytes
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
*/
PKGFUNC XSTATUS CATALOG_GetProgramSizeInKB (XCATHANDLE cat_handle,
											XPROGHANDLE prog_handle,
											XULONG *size){
	XUCHAR		file_name[XFILE_NAME_MAX_LEN];
	XSTATUS		status;

	status = CATALOG_GetProgramFileName(cat_handle, prog_handle, file_name);	
    
	if(status == X_OK)
		status = PANEL_GetFileSize (file_name, size);

	return status;
}

/** @brief Check whether a program is marked as deleted
	 @param[in] cat_handle		The handle of the catalog. {HANDLE}
	 @param[in] prog_handle		The handle of the program
	 @param[out] pIsDeleted		XTRUE if the item is marked as deleted
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC  XSTATUS CATALOG_IsDeletedItem (
							    XCATHANDLE cat_handle,
							    XPROGHANDLE prog_handle,
							  XBOOL *pIsDeleted){
	return 0;
}

/** @brief Checks if the filename exists in a Catalog Entry 
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_id
    @param[in]	FileName	Filename to search in the catalog {SIZENULL SIZECONST(XFILE_NAME_MAX_LEN)}
    @param[out]	b_isFileInUse	Boolean to indicate whether the filename is found or not
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC XSTATUS CATALOG_IsFileNameInCatalog(_in_ XCATHANDLE cat_handle,
                                            _in_ XPROGRAM_ID prog_id,
                                            _in_ XUCHAR * FileName,
                                            _out_ XBOOL * b_isFileInUse){
	return 0;
}

/** @brief Checks if the filename exists in a Viewed Catalog Entry
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_id
    @param[in]	FileName	Filename to search in the catalog {SIZENULL SIZECONST(XFILE_NAME_MAX_LEN)}
    @param[out]	b_isFileInUse	Boolean to indicate whether the filename is found or not
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC XSTATUS CATALOG_IsFileNameInViewedCatalog(_in_ XCATHANDLE cat_handle,
                                                  _in_ XPROGRAM_ID prog_id,
                                                  _in_ XUCHAR * FileName,
                                                  _out_ XBOOL * b_isFileInUse){
	return 0;
}


/** @brief Is program hidden (shouldn't be seen by application).
    @param[in] cat_handle	The handle for the catalog.  {HANDLE} 
    @param[in] prog_handle	
    @param[out]	ishidden	is program hidden
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC  XSTATUS CATALOG_IsHiddenItem  (XCATHANDLE cat_handle,
										XPROGHANDLE prog_handle,
										XBOOL *is_hidden){
	
    XBOOL is_shown = XTRUE;
    XSTATUS stat = X_OK;

    *is_hidden = XTRUE;

    stat = XCATALOG_GetPropNumber (cat_handle,
		prog_handle, E_XCATALOG_PROP_SHOW_ITEM, (XULONG *) & is_shown);

    /*if program show flag is true we want to include it in filter*/
    if (stat == X_OK) {
        if (is_shown == XFALSE)
            *is_hidden = XTRUE;
        else
            *is_hidden = XFALSE;
    }
    return stat;
}

/** @brief Has FinishProcess() been called on this item since AddItem
	 @param[in] cat_handle  The handle of the catalog. {HANDLE}
	 @param[in] prog_handle The handle of the program
     @return #XTRUE If the item is manual recording
     @return #XFALSE otherwise
*/
PUBFUNC XBOOL CATALOG_IsManualRecordItem (
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle){


    XSTATUS stat = X_OK;
    XBOOL b_ManualRec = XFALSE;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
}

    if (stat == X_OK)
        stat = CATALOG_IsManualRecordingItem (cat_handle, prog_handle, & b_ManualRec);

    return b_ManualRec;
}

PUBFUNC XSTATUS CATALOG_IsManualRecordingItem (_in_ XCATHANDLE cat_handle,
                                               _in_ XPROGHANDLE prog_handle,
                                               _out_ XBOOL *b_ManualRec)
{
    XULONG	ext_flags = NULL;
    XSTATUS stat = X_OK;

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    *b_ManualRec = XFALSE;

    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
		E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG *) & ext_flags);

    if (stat == X_OK)
		*b_ManualRec = (XBOOL)EXT_FLAGS_IS_MANUAL_REC(ext_flags);

    return stat;
}



/** @brief 
    @param[in]	prog_id
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/

#define	X_IS_BIT_SET(val,off)   (((val)&(1U<<(off)))!=0)  /*!< @brief Check bit at offset within a bitmask value. */
#define	X_SET_BIT(val, off)		{(val)|=(1U<<(off));}

#define EXT_FLAGS_IS_REVIEW_BUFFER(val)		X_IS_BIT_SET(val,2) /*NEW_RB*/
#define	EXT_FLAGS_SET_IS_REVIEW_BUFFER(val)	X_SET_BIT(val,2)

PUBFUNC  XBOOL CATALOG_IsReviewBufferItemByProgId (XPROGRAM_ID prog_id _in_){
	XULONG	ext_flags = 0;
	XSTATUS stat;
	XBOOL   b_ReviewBuffer;
	XCATHANDLE cat_handle;
	XPROGHANDLE prog_handle;
	
	stat = CATALOG_GetHandle ( &cat_handle );
	
	//CU_ASSERT(stat == XSTATUS_OK);
	
	stat = XCATALOG_FindById (cat_handle,
		&prog_handle, prog_id);
	
	//CU_ASSERT(stat == XSTATUS_OK);
	stat = XCATALOG_GetPropNumber (cat_handle,
			 prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG *) & ext_flags);
	//CU_ASSERT(stat == XSTATUS_OK);

	b_ReviewBuffer = (XBOOL)EXT_FLAGS_IS_REVIEW_BUFFER(ext_flags);

	return b_ReviewBuffer;
}

/** @brief
    @param[in]	hCatalog	The handle of the catalog. {HANDLE}
    @param[in]	hProgram	The handle of the program.
    @param[out]	pbRecordRequested 
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC  XSTATUS CATALOG_IsSaveRequestFromRB (_in_ XCATHANDLE hCatalog ,
											  _in_ XPROGHANDLE hProgram ,
											  _out_ XBOOL *pbRecordRequested ){
	//*pbRecordRequested = XTRUE;
	//return 0;
	XSTATUS stat = X_OK;

	stat = CATALOG_IsSaveRequestFromRBInternal(hCatalog, hProgram, pbRecordRequested);
	
	return stat;
}

//TBD-remove this function and get E_XCATALOG_PROP_SAVE_FROM_RB directly instead.
/*===========================================================================*/
/** @brief 
    @param[in] hCatalog    The handle for the catalog.  {HANDLE} 
    @param[in] hProgram
    @param[out] pbRecordRequested  
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC XSTATUS CATALOG_IsSaveRequestFromRBInternal (_in_ XCATHANDLE    hCatalog ,
													 _in_ XPROGHANDLE hProgram ,
													 _out_ XBOOL	*pbRecordRequested){
	//return 0;
	
    XULONG	ext_flags = NULL;	/* program strategy */
    XSTATUS xsStatus = X_OK ;

    if (xsStatus == X_OK)

        xsStatus = XCATALOG_GetPropNumber (hCatalog,
			hProgram, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG *) & ext_flags);

    if (xsStatus == X_OK)
        *pbRecordRequested = (XBOOL)EXT_FLAGS_IS_REC_RB_REQ(ext_flags);

    return xsStatus;
}
/** @brief 
    @param[in]	hCatalog	The handle of the catalog. {HANDLE}
    @param[in]	hProgram	The handle of program to be set as failed
    @param[out]	pbRecordRequested
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC XSTATUS CATALOG_IsSavedOrSaveingItemFromRB (_in_ XCATHANDLE         hCatalog ,
													_in_ XPROGHANDLE		hProgram ,
													_out_ XBOOL				*pbRecordRequested ){
	//*pbRecordRequested = XTRUE;
	XSTATUS		stat = X_OK;
	XULONG	ext_flags = NULL;	/* program strategy */
	XDURATION	FileDuration = 0;

	if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (hCatalog, hProgram,E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG *)&ext_flags);
	if (stat == X_OK)
        *pbRecordRequested = (XBOOL)EXT_FLAGS_IS_REC_RB_REQ(ext_flags);

	if (*pbRecordRequested == XFALSE){
        stat = XCATALOG_GetPropNumber (hCatalog, hProgram,E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT, (XULONG *)&FileDuration);	/* RB_SAVE */

		if (stat==X_OK && FileDuration > 0)
	*pbRecordRequested = XTRUE;
	}


    return stat;
	//return 0;
}

/** @brief Has FinishProcess() been called on this item since AddItem
	 @param[in] cat_handle  The handle of the catalog. {HANDLE}
	 @param[in] prog_handle The handle of the program
	 @param[out] pIs_temp	XTRUE if the item is temp
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS CATALOG_IsTempItem ( _in_  XCATHANDLE     cat_handle,
                                     _in_  XPROGHANDLE prog_handle,
                                     _out_ XBOOL          *pIs_temp){
	//return 0;

    XULONG updates = UPDATE_DEFAULT;	/*program updates*/
    XSTATUS stat = X_OK;				/*function status*/

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    *pIs_temp = XTRUE;
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber(cat_handle,
			prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, (XULONG *) & updates);
        if (stat == X_OK) {
            *pIs_temp = (XBOOL)UPDATE_IS_TEMP(updates);
        }
    }
    return stat;
}

/** @brief (NEW_RB) 
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of the program.
    @param[out]	TempPlayedRb
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC  XSTATUS CATALOG_IsTempPlayedRbItem (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle,
											 XBOOL * TempPlayedRb){
	//return 0;
    XULONG	ext_flags = NULL;	/*program strategy*/
    XSTATUS stat = X_OK;				/*function status*/

    if (stat == X_OK)

        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG *) & ext_flags);

    if (stat == X_OK)
        *TempPlayedRb = (XBOOL)EXT_FLAGS_IS_TEMP_PLAYED_RB(ext_flags);

    return stat;
}

/** @brief 
    @param[in] cat_handle    The handle for the catalog.  {HANDLE} 
    @param[in] prog_handle
    @param[out] b_TempSaveReviewBuffer
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC  XSTATUS CATALOG_IsTempSRBInternal (XCATHANDLE cat_handle,
											XPROGHANDLE prog_handle,
											XBOOL *b_TempSaveReviewBuffer){
	//return 0;
    XSTATUS stat = X_OK;				/*function status*/
    XULONG ext_flags;

    /* Check if program is RB */
    if (stat == X_OK) {
        stat = PSC_GetFatalError ();
        if (stat == X_OK)

            stat = XCATALOG_GetPropNumber (cat_handle,
				prog_handle, E_XCATALOG_PROP_CONFLICT_BITS_TEMPORARY, (XULONG *) & ext_flags);

        if (stat == X_OK)
            *b_TempSaveReviewBuffer = (XBOOL)CONFLICT_FLAGS_IS_TEMP_SRB(ext_flags);
    }

    return stat;
}

/** @brief Is program going to be deleted soon (because its currentlly recording,playing) 
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[out] is_to_del	Is program going to be deleted soon
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC  XSTATUS CATALOG_IsToBeDeletedItem(XCATHANDLE cat_handle,
										   XPROGHANDLE prog_handle,
										   XBOOL *is_to_del){
	//return 0;
    XULONG updates = UPDATE_DEFAULT;	/*program updates*/
    XSTATUS stat = X_OK;		/*function status*/

    *is_to_del = XTRUE;
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber(cat_handle,
			prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, (XULONG *) & updates);
        if (stat == X_OK) {
            *is_to_del = (XBOOL)UPDATE_IS_DEL(updates);
        }
}
    return stat;
}


/** @brief This func refresh the scheduler, sems, and expiry moudles
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of program.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC XSTATUS CATALOG_RefreshProgram(
        _in_  XCATHANDLE  cat_handle,
        _in_  XPROGHANDLE prog_handle)
{
	return 0;
}
/** @brief Set changes in a loop to on or off
    @param[in] is_loop
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC XSTATUS CATALOG_SetChangesLoop (XBOOL is_loop _in_){
	return 0;
}

/** @brief Set default BG strategy of a program.
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of the program.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC XSTATUS CATALOG_SetDefaultBGStrategy (_in_ XCATHANDLE		cat_handle,
										   _in_ XPROGHANDLE		prog_handle  ){
	//return 0;
    XSTATUS			stat = X_OK;
    XBOOKING_STRATEGY default_strategy = 0; /* default system strategy */

	/* set E_XCATALOG_PROP_FG_DEST_ID to illegal val in case of working when default is BG */
	if (stat == X_OK)  {
		stat = CATALOG_getDefaultFG (&default_strategy);
	}
    if ((stat == X_OK) && (STRATEGY_IS_BACKGROUND_RECORDING(default_strategy) == XTRUE)) {
        stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_FG_DEST_ID , XPVR_DEST_ID_ILLEGAL,XTRUE);
	}

    return stat;
}

/** @brief Handles setting event status to Failed including change status and send message.
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of program to be set as failed
    @param[in]	reason		The failure reason.
    @param[in]	policy		The record reason updating policy
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PKGFUNC XSTATUS CATALOG_SetFailedEvent(_in_ XCATHANDLE cat_handle ,
                                       _in_ XPROGHANDLE prog_handle,
                                       _in_ XRECORD_REASON reason,
									   _in_	XREC_REASON_POLICY	policy){
	return 0;
}

/** @brief 
    @param[out] 
    @param[in] 
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC XSTATUS CATALOG_SetLinkedNetworkIDs (XCATHANDLE cat_handle _in_,
											 XPROGHANDLE prog_handle _in_,
											 XPROGHANDLE next_prog_handle _in_){
	return 0;
}


/** @brief Sets a null-terminated string property for the specified program handle.
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[in] prog_handle   The handle for the item to be updated.
    @param[in] prop_num      The property to set.
    @param[in] str	The new data for that property.
	@param[in] do_commit	If to commit the change.	 
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 	XCATALOG_GetPropString(), XCATALOG_SetPropBool(),XCATALOG_SetPropData(),
  		XCATALOG_SetPropNumber()
*/
PUBFUNC XSTATUS CATALOG_SetPropStringInternal(XCATHANDLE cat_handle,
											  XPROGHANDLE prog_handle,
											  XCATALOG_PROP prop_num,
											  XUCHAR *str,
											  XBOOL do_commit){
	return 0;
}

/** @brief
    @param[in]	hCatalog	The handle of the catalog. {HANDLE}
    @param[in]	hProgram	The handle of the program.
    @param[in]	bRecordRequested
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC XSTATUS CATALOG_SetSaveRequestFromRB (_in_ XCATHANDLE hCatalog ,
											  _in_ XPROGHANDLE hProgram ,
											  _in_ XBOOL bRecordRequested ){


    XULONG ext_flags = NULL;	/* program strategy */
    XSTATUS xsStatus = X_OK;
    XLOCATOR		RbDestLocator;
    XPVR_DEST_ID	destID = XPVR_DEST_ID_ILLEGAL;
    XPVR_DEST_ID	oldDestID = XPVR_DEST_ID_ILLEGAL;
    XUCHAR		rbId = RB_ID_ILLEGAL;
    XPVR_RB_HANDLE	pvrRbHandle = XPVR_RB_HANDLE_ILLEGAL;
    RB_HANDLE		rbHandle = RB_HANDLE_ILLEGAL;

		/* This Order of setting the properties E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY  */
		/* and E_XCATALOG_PROP_FG_DEST_ID is necessary for RCM */
		/* RELEASE: must release the tuner first and then remove the FG property */
		/* ASSIGN: must set the FG property and then assign the tuner */
		/* DANT INT13: When releasing, the FG property must be kept !!! */
	
	if (xsStatus == X_OK)
	
		xsStatus = XCATALOG_GetPropNumber (hCatalog,
				hProgram, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG *) & ext_flags);
	
	    if (xsStatus == X_OK) {
		if ( bRecordRequested ) {
		    EXT_FLAGS_SET_REC_RB_REQ(ext_flags);
		}
		else {
		    EXT_FLAGS_CLR_REC_RB_REQ(ext_flags);
		}
	
	    }
		if (xsStatus == X_OK) {
			if ( bRecordRequested ) {
				/* Set of the FG ID Dest as the RB Dest */
				/* The set of revelant dest id must be already done before */

	
				xsStatus = XCATALOG_GetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_FG_DEST_ID, &oldDestID);
				if (oldDestID == XPVR_DEST_ID_ILLEGAL) {
					xsStatus = RB_GetPropHandleID(hCatalog, hProgram, &rbId);
					if (xsStatus == X_OK)
						xsStatus = RB_GetPvrRbHandleByRbId(rbId, &pvrRbHandle);
				if (xsStatus == X_OK)
						xsStatus = RB_GetHandleByPvrRbHandle(pvrRbHandle, &rbHandle);
					if (xsStatus == X_OK)
						xsStatus = RB_GetDestination(rbHandle, &RbDestLocator);
					if (xsStatus == X_OK)
						xsStatus = XCATALOG_ConvertDestLocatorToDestId(&RbDestLocator, &destID);
					if (xsStatus == X_OK)
					xsStatus = CATALOG_SetPropNumberInternal(hCatalog, hProgram, E_XCATALOG_PROP_FG_DEST_ID, destID, XTRUE);
}

				if (xsStatus == X_OK)
					xsStatus = CATALOG_SetPropNumberInternal (hCatalog,
						hProgram, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG)ext_flags, XTRUE);
			}
			else {
	
				xsStatus = CATALOG_SetPropNumberInternal (hCatalog,
					hProgram, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG)ext_flags, XTRUE);
	
			}
}

	
	    return xsStatus;
	    
}

PUBFUNC XSTATUS XCATALOG_ConvertDestLocatorToDestId(_in_ XLOCATOR *pFgDestLocator,
													_out_ XULONG  *pFgDestId){
	*pFgDestId = 1;
	
	return X_OK;
}
/** @brief (NEW_RB)
    @param[in] 
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC  XSTATUS CATALOG_SetTempPlayedRbItem (XCATHANDLE cat_handle _in_,
											  XPROGHANDLE prog_handle _in_,
											  XBOOL	TempPlayedRb _in_){
	//return 0;
    XULONG	ext_flags = NULL;	/*program strategy*/
    XSTATUS	stat = X_OK;	/*function status*/
    XSTATUS	cat_lock_stat = X_ERROR;

    if (stat == X_OK)

        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG *) & ext_flags);

    if (stat == X_OK) {
        if (TempPlayedRb) {
            EXT_FLAGS_SET_TEMP_PLAYED_RB(ext_flags);
        }
        else {
            EXT_FLAGS_CLR_TEMP_PLAYED_RB(ext_flags);
        }
    }

    if (stat == X_OK)

        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG)ext_flags, XTRUE);

    return stat;
}

/** @brief 
    @param[in] cat_handle    The handle for the catalog.  {HANDLE} 
    @param[in] prog_handle
    @param[in] bTempSRB
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC XSTATUS CATALOG_SetTempSRBInternal (XCATHANDLE cat_handle _in_,
											XPROGHANDLE prog_handle _in_,
											_in_ XBOOL bTempSRB ){
	//return 0;
    XSTATUS stat = X_OK;
    XULONG ext_flags = 0;

    stat = XCATALOG_GetPropNumber (cat_handle,
		prog_handle, E_XCATALOG_PROP_CONFLICT_BITS_TEMPORARY, (XULONG *) & ext_flags);


    if (bTempSRB == XTRUE) {
        CONFLICT_FLAGS_SET_TEMP_SRB(ext_flags);
    }
    else {
        CONFLICT_FLAGS_CLR_TEMP_SRB(ext_flags);
    }

    if (stat == X_OK)

        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_CONFLICT_BITS_TEMPORARY, ext_flags, XTRUE);

    return stat;
}

/** @brief Updates a programs record_reason in the catalog according to
	the default policy, or the given policy.
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of program.
    @param[in]	new_reason	The new record reason
    @param[in]	policy		The record reason updating policy
    @param[in]	do_commit	TRUE if need to commit the record reason.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC XSTATUS CATALOG_UpdateRecReason(_in_	XCATHANDLE			cat_handle,
										_in_	XPROGHANDLE			prog_handle,
										_in_	XRECORD_REASON		new_reason,
										_in_	XREC_REASON_POLICY	policy,
										_in_	XBOOL				do_commit){
	return 0;
}

/** @brief Delete record file using catalog
    @param[in] cat_handle	The handle for the catalog.  {HANDLE} 
    @param[in] prog_handle	Program handle 
    @param[in] ignoreRB
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC XSTATUS CATALOG_deleteRecordFile (XCATHANDLE cat_handle _in_ ,
										  XPROGHANDLE prog_handle _in_,
										  XBOOL			ignoreRB){
	  return 0;
}

/** @brief Get the default strategy of the project (set the required bit on the input param)
	 @param[in,out] bookingStrategy	default booking strategy.
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS CATALOG_getDefaultFG(_in_out_  XBOOKING_STRATEGY    *bookingStrategy)
{
	//return 0;
	XSTATUS stat = X_OK;

#ifdef XTVSER_CONFIG_SYSTEM_TYPE_DUAL_DECODE
	/* set the strategy to be BG by default in DD */
	STRATEGY_SET_BACKGROUND_RECORDING(*bookingStrategy);
#else
	/* set the strategy to be FG by default in 2SR */
	STRATEGY_SET_FOREGROUND_RECORDING(*bookingStrategy);
#endif

	return stat;
}

/** @brief Deletes a program from XTV Services. This function
 			removes the catalog entry and deletes the video file.
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[in] prog_handle   The handle for the item to be deleted.
    @return #XSTATUS_OK             Upon successful completion.
    @return #XSTATUS_ASYNCHRONOUS   In case the program is in the midst of a process (e.g. recording) that cannot
  								be stopped immediately,
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_DeleteAll(), #E_XCATALOG_NOTIFY_PROGRAM_DELETED notification

    @note The deletion process may take 2 -3 seconds if the file is very large.
    @note After calling this function, the item in XTV Services stays with a "deleted" status for a very
  		short interval, until it is fully removed.
	@note In case the program is part of an active Review Buffer (RB event), the event and its content remain a part of
 			the review buffer (if required according to the review buffer rules), but it is no longer considered as booked by the user.

*/
PUBFUNC XSTATUS XCATALOG_CommitDeleteItem(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle)
{
	return 0;
}
/** @brief Returns the handle associated with the ProgramID specified.
    @param[in] cat_handle     The handle for the catalog. {HANDLE}
    @param[out] pProg_handle  Pointer to the handle for the item specified.
    @param[in] id             The ProgramID to find.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XCATALOG_WARN_DIDNT_FIND_BY_ID	if program id not found in the catalog.
    @return Other #XSTATUS value if an error occurred.
*/
//PUBFUNC XSTATUS XCATALOG_FindById ( _in_  XCATHANDLE     cat_handle,
//                                   _out_ XPROGHANDLE *pProg_handle               /* \XRPC OUT */ ,
//                                   _in_  XPROGRAM_ID    id)
//{
//	return 0;
//}
/** @brief Retrieves an array of program handles whose event reference matches the event locator given.
	 @param[in] cat_handle   The handle for the catalog. {HANDLE}
	 @param[in] pEvent_ref  Pointer to the event reference to find.
     @param[in] pTime       Pointer to the approximate broadcast time for the event.
	 @param[out] pNum_items_found Number of handles found, which shall not exceed #XCATALOG_MAX_SAME_REF_ITEMS.
	 @param[out] pProg_handle   Pointer to the search results array, which contains program handles of events that matches the criteria. {SIZEPARAM(pNum_items_found) SIZECONST(XCATALOG_MAX_SAME_REF_ITEMS)}
								@note The array is allocated by the caller, and its size must be at least #XCATALOG_MAX_SAME_REF_ITEMS.
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
     @see  XCATALOG_FindByRef()

     @note The #XTIME* parameter is used as an extra event identifier in case
          the event described by the #XLOCATOR_EVENT is a past event.
*/
PUBFUNC XSTATUS XCATALOG_FindByRefAll(
        _in_  XCATHANDLE     cat_handle,
        _in_  XLOCATOR_EVENT *pEvent_ref                                          /* \XRPC IN */ ,
        _in_  XTIME          *pTime                                               /* \XRPC IN */ ,
        _out_ int            *pNum_items_found                                    /* \XRPC OUT */ ,
        _out_ XPROGHANDLE    *pProg_handle                                        /* \XRPC OUT */  )
{
	return 0;
}
/** @brief Finishes processing the changes that have been made to a program since XCATALOG_StartProcess() has been called.
    @param[in] cat_handle       The handle for the catalog. {HANDLE}
    @param[in] prog_handle      The handle for the item that was added or changed.
    @param[in] do_commit        Whether changes should be committed (for add - event added) or undone (for add - event removed).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_StartProcess(), XCATALOG_FinishProcessAll()

 	This function should be called after an item has been added or after XCATALOG_StartProcess() has been called.
	If an event with the same event reference or IP program reference is already booked, for the same destination,
	then the function will fail.
*/
PUBFUNC XSTATUS XCATALOG_FinishProcess (_in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE prog_handle,
                                        _in_ XBOOL do_commit)
{
	return 0;
}
/** @brief Frees a program handle.
    @param[in] cat_handle       The handle for the catalog.  {HANDLE}
    @param[in] prog_handle      The handle to free.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

 	This function should be called when finishing working with the current program handle.
*/
PUBFUNC XSTATUS XCATALOG_FreeProgramHandle (
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle )
{
	return 0;
}
/** @brief Retrieves the index of a given item within the catalog.
    @param[in] cat_handle       The handle for the catalog in which the index is requested. {HANDLE}
    @param[in] prog_handle      The handle for the item at the 'index'.
    @param[out] pIndex          The index of the item in this catalog handle.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 	XCATALOG_GetItem()
*/
PUBFUNC XSTATUS XCATALOG_GetIndex( _in_  XCATHANDLE     cat_handle,
                                  _in_  XPROGHANDLE prog_handle,
                                  _out_ XULONG         *pIndex                  /* \XRPC OUT */ )
{
	*pIndex = 1;
	return 0;
}

/** @brief Get the program ID of a given program handle.
          NOTE: Same as get property of E_XCATALOG_PROP_PROGRAM_ID
	 @param[in] cat_handle  The handle of the catalog. {HANDLE}
	 @param[in] prog_handle The handle of the program
	 @param[out]	pProg_id	Program ID of the given program.
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
*/
//XSTATUS XCATALOG_GetProgramId (
//            _in_  XCATHANDLE     cat_handle,
//            _in_  XPROGHANDLE prog_handle,
//            _out_ XPROGRAM_ID    *pProg_id)
//{
//	return 0;
//}
/** @brief Retrieves the amount of disk space used by the given program.
    @param[in] cat_handle    The handle for the catalog  {HANDLE}
    @param[in] prog_handle   The handle for the program.
    @param[out] pSize        The size of the program (in KB).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see   XCATALOG_GetProgramSizeInPercentage(), XCATALOG_GetRealDuration(), #E_XCATALOG_PROP_PROGRAM_SIZE_KB

    @note For programs that were actually recorded, the size returned is accurate.
 			For currently recording and booked programs, an estimated size is returned.
	@note In case the program is part of an active Review Buffer (RB event), the size returned is an estimation of the content
 			size after the cut and save operation. Estimation is based on event duration, without including  EITs, guard timse,
 			or the priorites of back-to-back events.
*/
PUBFUNC XSTATUS XCATALOG_GetProgramSize (_in_  XCATHANDLE     cat_handle,
                                        _in_  XPROGHANDLE prog_handle,
                                        _out_ XULONG         *pSize               /* \XRPC OUT */ )
{
	return 0;
}
/** @brief Retrieves a Boolean property for the specified program.
    @param[in] cat_handle    The handle for the catalog  {HANDLE}
    @param[in] prog_handle   The handle for the program
    @param[in] prop_num      The property to get.
    @param[out] pVal         The value of the given property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XCATALOG_SetPropBool(), XCATALOG_GetPropData(), XCATALOG_GetPropNumber(),
	XCATALOG_GetPropString(),,XCATALOG_GetPropLong(),
	XCATALOG_GetPropShort(),XCATALOG_GetPropChar(),
	XCATALOG_GetPropXI64()
*/
//XSTATUS XCATALOG_GetPropBool (
//		_in_  XCATHANDLE     cat_handle,
//		_in_  XPROGHANDLE prog_handle,
//		_in_  XCATALOG_PROP prop_num,
//		_out_ XBOOL          *pVal                                          /* \XRPC OUT */ )
//{
//	return 0;
//}
/** @brief Retrieves a numeric property for the specified program.
    @param[in] cat_handle    The handle for the catalog. {HANDLE}
    @param[in] prog_handle   The handle for the program.
    @param[in] prop_num      The property to get.
    @param[out] pVal         The value of the given property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  	XCATALOG_SetPropNumber(), XCATALOG_GetPropBool(),XCATALOG_GetPropData(),
	XCATALOG_GetPropString(),,XCATALOG_GetPropLong(),
	XCATALOG_GetPropShort(),XCATALOG_GetPropChar(),
	XCATALOG_GetPropXI64()

    @note The size of the memory referred to by *pVal should be the same as the actual size of the property. For example, if the property
  	is of size #XUSHORT, then the pVal should actually point to an #XUSHORT variable and not to an #XULONG variable.
*/
//PUBFUNC XSTATUS XCATALOG_GetPropNumber(
//            _in_  XCATHANDLE     cat_handle,
//            _in_  XPROGHANDLE prog_handle,
//            _in_  XCATALOG_PROP prop_num,
//            _out_ XULONG         *pVal                                       /* \XRPC OUT */ )
//{
//	return 0;
//}
/** @brief Retrieves a null-terminated string property for the specified program.
    @param[in] cat_handle    The handle for the catalog  {HANDLE}
    @param[in] prog_handle   The handle for the program
    @param[in] prop_num      The property to get.
    @param[in] str           The string contained in the property (max length depends on the property) {SIZENULL SIZECONST(XCLIENT_APP_DATA_EXTENDED_LEN)}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XCATALOG_SetPropString(), XCATALOG_GetPropBool(),XCATALOG_GetPropData(),
  		XCATALOG_GetPropNumber(),XCATALOG_GetPropLong(),
		XCATALOG_GetPropShort(),XCATALOG_GetPropChar(),
		XCATALOG_GetPropXI64()
*/
//PUBFUNC XSTATUS XCATALOG_GetPropString(
//            _in_ XCATHANDLE     cat_handle,
//            _in_ XPROGHANDLE prog_handle,
//            _in_ XCATALOG_PROP prop_num,
//            _out_ XUCHAR         *str                                          /* \XRPC OUT SIZENULL SIZECONST(XCLIENT_APP_DATA_EXTENDED_LEN) */ )
//{
//	return 0;
//}
/** @brief Retrieves the real time recording duration during the recording process.
    @param[in] cat_handle       The handle for the catalog.  {HANDLE}
    @param[in] prog_handle      The handle for the program.
    @param[out] pReal_duration  The real duration of the program.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see   XCATALOG_GetProgramSizeInPercentage(), XCATALOG_GetProgramSize(), #E_XCATALOG_PROP_DURATION_REAL

    @note The #E_XCATALOG_PROP_DURATION_REAL property is updated only at
                the end of a recording. Therefore this function is
                the only means for obtaining this information while a recording is in progress.
 	@note In case the event is a part of a file that contains multiple events (e.g. review buffer)
				the total duration of the file that contains the event is returned. The total duration is
				calculated from the time the file started recording.
*/
PUBFUNC XSTATUS XCATALOG_GetRealDuration(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XDURATION      *pReal_duration                                 /* \XRPC OUT */)
{
	return 0;
}
/** @brief Locks the entire catalog, preventing other tasks from accessing the catalog.
    @param[in] cat_handle      The handle for the catalog. {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_Unlock()
*/
//PUBFUNC XSTATUS XCATALOG_Lock ( _in_ XCATHANDLE cat_handle)
//{
//	return 0;
//}
/** @brief Set the cached MW data for the program handle given.
    @param[in]	cat_handle	The handle for the catalog {HANDLE}
    @param[in]	prog_handle	The handle of the item to be updated 
    @param[in]	pData		The new mw cached data for that program.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XSTATUS_PARAM_ERROR    If one of the parameters was incorrect.		       
    @return Other #XSTATUS value otherwise.
    @see 
*/
PUBFUNC XSTATUS XCATALOG_SetCachedData(_in_ XCATHANDLE cat_handle,
                                       _in_ XPROGHANDLE prog_handle,
                                       _in_ const MW_CACHED_PRIVATE_DATA *pData)
{
	return 0;
}

/** @brief Set the extended MW data for the program handle given.
    @param[in]	cat_handle	The handle for the catalog {HANDLE}
    @param[in]	prog_handle	The handle of the item to be updated 
    @param[in]	pData		The new mw extended data for that program.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XSTATUS_PARAM_ERROR    If one of the parameters was incorrect.		       
    @return Other #XSTATUS value otherwise.
    @see 
*/
PUBFUNC XSTATUS XCATALOG_SetExtendedData(_in_ XCATHANDLE cat_handle,
                                         _in_ XPROGHANDLE prog_handle,
                                         _in_ const MW_EXTENDED_PRIVATE_DATA *pData)
{
	return 0;
}
/** @brief Sets extra data to which filtering will be applied.
    @param[in] cat_handle   The handle for the catalog.  {HANDLE}
    @param[in] data      The extra data to use for filtering.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XCATALOG_GetFilterData(), XCATALOG_FilterSortType()

	Filter is refreshed automatically after changing the data.
*/
PUBFUNC XSTATUS XCATALOG_SetFilterData ( _in_ XCATHANDLE cat_handle,
                                      _in_ XULONG data)
{
	return 0;
}
/** @brief Sets a Boolean property for the program handle specified.
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[in] prog_handle   The handle for the item to be updated.
    @param[in] prop_num      The property to set.
    @param[in] val           The new data for that property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  	XCATALOG_GetPropBool(), XCATALOG_SetPropData(),XCATALOG_SetPropNumber(),
	XCATALOG_SetPropString(),XCATALOG_SetPropLong(),
	XCATALOG_SetPropShort(),XCATALOG_SetPropChar(),XCATALOG_SetPropXI64()
*/
//XSTATUS XCATALOG_SetPropBool (
//	   		_in_  XCATHANDLE     cat_handle,
//			_in_  XPROGHANDLE prog_handle,
//			_in_  XCATALOG_PROP prop_num,
//   			_in_  XBOOL          val)
//{
//	return 0;
//}
/** @brief Sets a data property for the specified program handle.
    @param[in] cat_handle    The handle for the catalog.   {HANDLE}
    @param[in] prog_handle   The handle for the item to be updated.
    @param[in] prop_num      The property to set.
    @param[in,out] pData     The new data for that property.
         				The length field of the XDATA* parameter that is passed in is the length of pData -> data,
 						it should not exceed maximum length of the property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  	XCATALOG_GetPropData(), XCATALOG_SetPropBool(),XCATALOG_SetPropNumber(),
  		XCATALOG_SetPropString()
*/
PUBFUNC XSTATUS XCATALOG_SetPropData(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP prop_num,
            _in_out_ XCDATA         *pData                                            /* \XRPC IN */ )
{
	return 0;
}

/** @brief Sets a null-terminated string property for the specified program handle.
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[in] prog_handle   The handle for the item to be updated.
    @param[in] prop_num      The property to set.
    @param[in] str           The new data for that property (the maximum length  depends on the property). {SIZENULL SIZECONST(256)}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 	XCATALOG_GetPropString(), XCATALOG_SetPropBool(),XCATALOG_SetPropData(),
  		XCATALOG_SetPropNumber(),XCATALOG_SetPropLong(),
		XCATALOG_SetPropShort(),XCATALOG_SetPropChar(),XCATALOG_SetPropXI64()
*/
PUBFUNC XSTATUS XCATALOG_SetPropString(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP  prop_num,
            _in_ XUCHAR         *str                                             /* \XRPC IN SIZENULL SIZECONST(256) */ ){
	return 0;
}

/** @brief Initiates a process of changing a program.
    @param[in] cat_handle       The handle for the catalog.  {HANDLE}
    @param[in] prog_handle      The handle for the item that is about to be changed.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_FinishProcess(), XCATALOG_FinishProcessAll()

 	Some of the changes made to the program after this function has been called do not affect the
 	XTV Services internal processing until XCATALOG_FinishProcess() is called for the program. See @ref change_process
*/
PUBFUNC XSTATUS XCATALOG_StartProcess ( _in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE prog_handle){
	return 0;
}

/** @brief Unlocks the entire catalog, allowing other tasks to access the catalog.
    @param[in] cat_handle      The handle for the catalog  {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_Lock()
*/
//PUBFUNC XSTATUS XCATALOG_Unlock (_in_ XCATHANDLE cat_handle){
//	return 0;
//}

// not needed simulated in sqlite_xcatalog_sim.c
//PUBFUNC XSTATUS XCATALOG_OpenInternal ( XCATHANDLE *cat_handle _out_,
//									  	filterFUNC filter _in_,
//									  	sortFUNC sort _in_,
//										const XUCHAR *cat_name _in_)
//{
//	XSTATUS stat = X_OK;
//	stat = PVR_TESTS_CAT_OpenInternal(cat_handle,filter,sort,cat_name);
//
//    return stat;
//}



PUBFUNC XSTATUS XCATALOG_GetClient(_in_ XCATHANDLE catHandle                            ,
                                   _out_ XCLIENT_ID *pClientId                           )
{
	*pClientId = 1;
	return 0;
}

PUBFUNC XSTATUS CATALOG_DisplayInternal (XCATHANDLE cat_handle,
										 XBOOL is_full)
{
    /* Stubbed function, because other components call it
    TBD - remove from all components*/
    return X_OK;
}

/*======================================= REVIEW BUFFER SPECIFIC IMPLEMENTATION============================================ */
PRVFUNC XSTATUS CATALOG_GetFirstDestOfClient(
        _in_   XCATHANDLE  clientCatHandle,
        _out_  XLOCATOR    *clientDestLocator)
{

    XSTATUS stat = X_OK;


    XCLIENT_ID clientID = XCLIENT_ILLEGAL_ID;
    int numOfDest = 0;
    XLOCATOR clientDestArray[XCATALOG_MAX_SAME_REF_ITEMS];

    stat = XCATALOG_GetClient(clientCatHandle, &clientID);
    if (stat != X_OK || clientID == XCLIENT_ILLEGAL_ID) {
        if (stat==X_OK)
            stat = XCATALOG_ERR_INVALID_PARAMS;
    }
    if (stat==X_OK) {
        stat = XPVR_GetClientDestinations(clientID, &numOfDest, clientDestArray);
    
        if (numOfDest < 1) {
            stat = W_CATALOG_DIDNT_FIND_FIRST;
        }
    }

    (*clientDestLocator) = clientDestArray[0];
    return stat;
}

PUBFUNC XSTATUS XCATALOG_AddItemFromRB (
		_in_ XCATHANDLE cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_out_ XPROGHANDLE *pNew_prog_handle){


	XSTATUS stat=X_OK;
	XBOOL	isExistInRB=XFALSE;



	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

	if (stat == X_OK)
		stat = RB_isEventInReviewBuffer (cat_handle,prog_handle,&isExistInRB);

	if (stat == X_OK && isExistInRB==XTRUE){
		stat = RB_SetSaveItemFromRBInternal (cat_handle,prog_handle,XTRUE);
		if (stat == X_OK)
			*pNew_prog_handle = prog_handle;
	}


    return stat;
}

PUBFUNC XSTATUS CATALOG_AddItemInternal (_in_  XCATHANDLE			cat_handle,
										 _out_ XPROGHANDLE			*pProg_handle,
										 _in_  XLOCATOR_EVENT		*pEvent_ref,
										 _in_  XTIME				*pTime,
										 _in_  XDURATION			duration,
										 _in_  XBOOKING_STRATEGY	strategy,
                                         _in_  XPVR_RB_HANDLE		pvrRbHandle)
{
 

    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL; //FOR QC
    XSTATUS stat = X_OK; //function status
    XSTATUS rbHandleStat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR; //catalog lock
    XCATHANDLE rb_cat_handle = XCATHANDLE_ILLEGAL;
    XBOOL isInStopRB_Process = XFALSE;
    int numItemsFound = 0;
    XLOCATOR locator;
	XPVR_DEST_ID destID = XPVR_DEST_ID_ILLEGAL;
    XPROGHANDLE progHandleArray[XCATALOG_MAX_SAME_REF_ITEMS];
    XCONNID	stubXconnId = E_XCONNID_UNDEF;
    XBOOL found = XFALSE;
    RB_HANDLE rbHandle = RB_HANDLE_ILLEGAL;
    RB_HANDLE progRbHandle = RB_HANDLE_ILLEGAL;
    XPROGHANDLE newProgHandle = XPROGHANDLE_ILLEGAL;
    int i = 0;
	XUCHAR chRB_ID = RB_ID_ILLEGAL;

    *pProg_handle = XPROGHANDLE_ILLEGAL;

    //lock catalog
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	if (STRATEGY_IS_FOREGROUND_RECORDING(strategy) && pvrRbHandle == XPVR_RB_HANDLE_ILLEGAL) 
	{
		
	// FG bookings must share the booking client RB if there is one
	//	check if there is a RB that associated to the calling client destination which
	//	already have that event in it
		
		if (stat == X_OK)
			stat = CATALOG_GetFirstDestIDOfClient(cat_handle, &destID);

		if ((stat == X_OK) && (destID == XPVR_DEST_ID_ANY)) {
			XMW_LOCATOR_MakeFromLocatorEvent(pEvent_ref, &locator);
			rbHandleStat = RB_FindBySrc(&locator, &rbHandle);

		} else {
			if (stat == X_OK) {
				stat = XCATALOG_ConvertDestIdToDestLocator (destID, &locator);
			}
			if (stat==X_OK)
				rbHandleStat = RB_FindByDestination(&locator, &rbHandle);
		}

		if (stat==X_OK && rbHandleStat!=RB_ERR_NOT_FOUND && rbHandle!=RB_HANDLE_ILLEGAL && (!STRATEGY_IS_XTV_REMIND(strategy)) ) {
			
			// there is a RB running on this dest, check if the event is part of the RB file
			 //if the RB is in stopping return error (the client should try booking again later)
			
			if (stat == X_OK)
				isInStopRB_Process = RB_IsStopping(rbHandle, &stubXconnId);

			if ((stat == X_OK) && (isInStopRB_Process == XTRUE)) {
				
				stat = X_ERROR;
			}

			if (stat==X_OK)
				stat = RB_GetRBCatalog (RB_HANDLE_ILLEGAL ,&rb_cat_handle);

			if (stat==X_OK)
				stat = XCATALOG_FindByRefAll(rb_cat_handle, pEvent_ref, pTime, &numItemsFound, progHandleArray);
		
			for (i=0, found = XFALSE ; stat==X_OK && i<numItemsFound ; i++) {
				if (found == XTRUE) {
					stat = XCATALOG_FreeProgramHandle(rb_cat_handle, progHandleArray[i]);
					continue;
				}
				if (stat==X_OK){
					stat = XCATALOG_GetPropNumber(rb_cat_handle, progHandleArray[i],
						E_XCATALOG_PROP_RB_ID, (XULONG*) &chRB_ID);
						pvrRbHandle = chRB_ID;
				}
				if (stat != X_OK) break;
				if (stat==X_OK)
					stat = RB_GetHandleByPvrRbHandle(pvrRbHandle, &progRbHandle);
				if (progRbHandle == rbHandle) {
					*pProg_handle = progHandleArray[i];
					found = XTRUE;
				}
				else {
					stat = XCATALOG_FreeProgramHandle(rb_cat_handle, progHandleArray[i]);
				}
			} // <--- end of for loop 
			if (stat != X_OK)
				// if there is an error, free all program handles, ignore errors 
				for (i=0 ; i<numItemsFound ; i++)
					XCATALOG_FreeProgramHandle(rb_cat_handle, progHandleArray[i]);
		}
	}
	if (*pProg_handle != XPROGHANDLE_ILLEGAL) 
	{
		// event was found in the RB catalog 
		if (stat == X_OK) {
		   stat = XCATALOG_AddItemFromRB(rb_cat_handle, *pProg_handle, &newProgHandle);
		}
		// do commit because otherwise the show item may not work if the event is marked as "temp" 
		if (stat == X_OK) {
		   stat = CATALOG_CommitItem (rb_cat_handle, newProgHandle, E_COMMIT_CHANGE_SORT);
		}
		
		//convert the prog handle of the RB catalog to prog handle of the calling client catalog,
	//	and free the RB catalog prog handle
		
		if (stat == X_OK) {
		   stat = XCATALOG_GetProgramId(rb_cat_handle, newProgHandle, &prog_id);
		}
		if (stat == X_OK) {
		   stat = XCATALOG_FreeProgramHandle (rb_cat_handle, newProgHandle);
		}
		if (stat == X_OK) {
		   stat = XCATALOG_FindById(cat_handle, pProg_handle, prog_id);
		}

#ifdef ENABLE_CATALOG_IMPLEMENTATION
		
		//the temp_SFRB flag is on, so we must call startProcess internal
		
		if (stat == X_OK)
		   stat = CATALOG_StartProcessInternal (cat_handle, *pProg_handle);
		
#endif // ENABLE_CATALOG_IMPLEMENTATION 			
	}

	if(stat == X_OK && found == XFALSE)
	{	
		stat = CATALOG_actualAddItem(cat_handle, pProg_handle, pEvent_ref, pTime, duration, strategy);
	}	
	else if ((stat == X_OK) && (STRATEGY_IS_XTV(strategy))) 
	{
		if ((stat == X_OK) && (EVENT_InRecordedState (rb_cat_handle, *pProg_handle) == XTRUE) &&
			(EVENT_IsPast (rb_cat_handle, *pProg_handle) == XFALSE)) 
		{
		
			stat = CATALOG_SetPropBooleanInternal (rb_cat_handle, *pProg_handle,E_XCATALOG_PROP_STRATEGY_RESUME,XTRUE,XTRUE);
        }
    }
	if (pvrRbHandle != XPVR_RB_HANDLE_ILLEGAL) 
	{
		if (stat == X_OK)
			stat = CATALOG_SetIsReviewBuffer (cat_handle, *pProg_handle, pvrRbHandle, XTRUE);
    }
	
    //unlock catalog
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);

    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return stat;
}
PUBFUNC XSTATUS CATALOG_SetIsReviewBuffer (_in_ XCATHANDLE		hCatalog ,
										   _in_ XPROGHANDLE		hProgram ,
										   _in_ XPVR_RB_HANDLE  pvrRbHandle,
										   _in_ XBOOL			isReviewBuffer )
{

 

    XULONG		ext_flags = NULL;	// program strategy 
    XSTATUS			stat = X_OK;
    XSTATUS			cat_lock_stat = X_ERROR;

	if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (hCatalog);
        stat = cat_lock_stat;
    }

	if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (hCatalog,
			hProgram, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG *) & ext_flags);
	}

  if (stat == X_OK) {
		if (isReviewBuffer == XTRUE) {
				stat = RB_SetPropHandleID(hCatalog, hProgram, pvrRbHandle);
		} else {
				stat = RB_SetPropHandleID(hCatalog, hProgram, RB_ID_ILLEGAL);
		}
	}

	if (stat == X_OK) {
        if (isReviewBuffer == XTRUE) {
            EXT_FLAGS_SET_REVIEW_BUFFER(ext_flags);
        }
        else {
            EXT_FLAGS_CLR_REVIEW_BUFFER(ext_flags);
        }

        stat = XCATALOG_SetPropNumber (hCatalog,
			hProgram, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG)ext_flags);
    }

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (hCatalog);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return stat;
}

PUBFUNC XSTATUS CATALOG_AddReviewBuffer(XCATHANDLE		cat_handle,
                                        XPROGHANDLE		*prog_handle,
                                        XLOCATOR_EVENT	*event_ref,
										XPVR_RB_HANDLE	pvrRbHandle)

{

    XTIME current_time = XTIME_NULL;		//current time
    XBOOKING_STRATEGY strategy = 0;			//strategy of program
    XSTATUS stat = X_OK;					//function status
#ifdef PSC_DEBUG_ON
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
#endif

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK) {
        STRATEGY_SET_XTV(strategy);
    }

	if (stat == X_OK) {
		stat = CATALOG_getDefaultFG(&strategy);
    }

    //get time
    if (stat == X_OK)
        stat = TDATE_GetCurrent (&current_time);


    //add item
    if (stat == X_OK) {
        stat = CATALOG_AddItemInternal (
						cat_handle, 
						prog_handle, 
						event_ref, 
						&current_time,
						0x7FFFFFFF, 
						strategy, 
						pvrRbHandle);
    }

	if (stat == X_OK)
		stat = CATALOG_SetPropBooleanInternal(cat_handle,(XPROGHANDLE)*prog_handle, E_XCATALOG_PROP_SCHEDULE_INFO_IS_INVALID,
		 XTRUE, XTRUE);

//CQ464031
#ifdef PSC_DEBUG_ON
	if (stat == X_OK)
		stat = XCATALOG_GetProgramId (cat_handle, *prog_handle, &prog_id);
#endif


    return stat;
}

PUBFUNC XSTATUS CATALOG_GetFirstDestIDOfClient(
        _in_   	XCATHANDLE  clientCatHandle,
    	_out_ 	XULONG  *pClientDestId)

{
   

    XSTATUS stat = X_OK;
    XLOCATOR client_dest_locator; // first destination locator of client 

	if (stat == X_OK) {
		stat = CATALOG_GetFirstDestOfClient (clientCatHandle, &client_dest_locator);
	}
	if (stat == X_OK) {
		stat = XCATALOG_ConvertDestLocatorToDestId (&client_dest_locator, pClientDestId);
	} else if (stat == W_CATALOG_DIDNT_FIND_FIRST) {
		*pClientDestId = XPVR_DEST_ID_ANY;
		stat = X_OK;
	}

	return stat;
}


