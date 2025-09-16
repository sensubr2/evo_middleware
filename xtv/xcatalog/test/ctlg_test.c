/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	catalog test functions.

  ===========================================================================
  VSS file:    $Workfile: ctlg_test.c $    $Revision: 241 $
  VSS last change:    $Author: mfriedli $    $Date: 17/1/07 6:22p $ 

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "catalog_common.h"
#include "type2str.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_CATALOG_TEST_FILE_ID, "CTLG_TEST");

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#ifdef CATALOG_TEST

#define DUMMY_EVENTS_AMOUNT 50 /* total events amount */
#define DUMMY_ADDITION_SIZE 1 /* how much events to add in each call. allowed size is according msg queue */

/* choose here the disribution of Recorded/Future/IPVOD dummy event. Make sure sum of percents is 100 */
#define DUMMY_RECORDED_PERCENTS 0
#define DUMMY_FUTURE_PERCENTS	0
#define DUMMY_IPVOD_PERCENTS	100

static dummy_events_num = 0;

PUBFUNC XSTATUS Catalog_testIPVOD(void);
PUBFUNC XSTATUS Catalog_testOrchid(void);
PUBFUNC XSTATUS Catalog_testFilter(void);
PUBFUNC XSTATUS Catalog_testSearch2StrFullDB(void);
PRVFUNC XSTATUS CATALOG_testCountEventsMatch2Str(XULONG* num_items_found);
PRVFUNC XSTATUS Catalog_testSearch2str(void);
PRVFUNC XSTATUS Catalog_testTimer(XSTRING str,XBOOL is_first);
PRVFUNC XSTATUS CATALOG_testAddDummyEvents(void);
PRVFUNC XSTATUS CATALOG_testAddManualEvents(XCATHANDLE cat_handle,
										 XUCHAR *event_prefix,
										 XULONG *num_records,
										 XULONG *recording_size,
										 XEVENT_STATUS event_status);

PRVFUNC XSTATUS CATALOG_testAddIPVODEvents(XCATHANDLE cat_handle,
										XUCHAR *event_prefix,XULONG *num_events);

PRVFUNC XSTATUS Catalog_testAddIPVODEvent(XCATHANDLE cat_handle,XPROGHANDLE* prog_handle, XUCHAR *event_prefix,XULONG ipvod_prog_id);

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/
PUBFUNC  XSTATUS Catalog_test(int execute){

	XSTATUS stat = X_OK;

	switch(execute){
		case 1:
			if(stat == X_OK){
				stat = Catalog_testOrchid();
			}
			break;
		case 2:
			if(stat == X_OK){
				stat = Catalog_testIPVOD();
			}
			break;
		case 3:
			if(stat == X_OK){
				stat = Catalog_testFilter();
			}
			break;
		case 4:
			if(stat == X_OK){
				stat = Catalog_testSearch2StrFullDB();
			}
			break;

		default:
			break;
	}/* end switch */
	
	return stat;
}

PUBFUNC  XSTATUS Catalog_testIPVOD(void){
#if 0
	XDEBUG_DEFINE_FUNC_INFO("Catalog_testIPVOD");
	XSTATUS			stat = X_OK;
	XBOOL			invoke = XFALSE;
	XUCHAR event_prefix[4] = "DE";
	XPROGHANDLE		prog_handle_header = XPROGHANDLE_ILLEGAL;
	XPROGHANDLE		prog_handle_member = XPROGHANDLE_ILLEGAL;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XLOCATOR_IP_PROGRAM    ip_vod_loc;
	XDATA mem_loc_data;
	int				num_items_found = 0;
	XPROGHANDLE		prog_handle_array[XCATALOG_MAX_SAME_IP_PROGRAM_LOC_ITEMS];
	XSTATUS			cat_lock_stat = X_ERROR;
	MW_IP_PROGRAM_REF	    MW_IP_PROGRAM_REF;
	MW_IP_VOD_ID     mw_ip_vod_id;
	XUCHAR loc_string [PSCTYPE_MAX_LOCATOR_STRING_LEN];	/*ipvod locator str*/
	XCLIENT_ID clientID;
	XUCHAR asset_type;
	XBOOL is_primary_viewed = XTRUE;
	XBOOL is_epg_viewed;
	XULONG group_program_id;
	XULONG size =0;
	XBOOL chech_add_twice = XFALSE;
	XBOOL chech_term = XFALSE;
	XBOOL check_pdl_props = XFALSE;
#ifdef XTVSER_FEATURE_PDL
	XUCHAR 	source_url[XCATALOG_MAX_CONTENT_SRC_URL_LEN];
#endif /* XTVSER_FEATURE_PDL */
	XUCHAR cStreamDef = XSTREAM_DEFINITION_TYPE_UNDEF; /* for testing get/set E_XCATALOG_PROP_STREAM_DEFINITION_TYPE */

	if (stat == X_OK) {
		stat = XCATALOG_Open (&cat_handle, (unsigned char*)"CTLG_TEST");
	}

	if (stat == X_OK) {
		stat = XINIT_GetClient(&clientID);
	}
	if (stat == X_OK) {
		stat = XCATALOG_SetClient(cat_handle, clientID);
	}
	if (stat == X_OK) {
		stat = XCATALOG_FilterSortType( cat_handle, E_XFILTER_IPVOD, E_XSORT_TIME);
	}

	/*lock catalog*/
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}
	
	if (stat == X_OK) {
		stat = Catalog_testAddIPVODEvent(cat_handle,&prog_handle_header,event_prefix, 1444);
	}

	if (stat == X_OK) {
		stat = Catalog_testAddIPVODEvent(cat_handle,&prog_handle_member,event_prefix, 1445);
	}

	/* test for Zahi stream proerty */
	if (stat == X_OK) {
		stat = XCATALOG_SetPropNumber (cat_handle,prog_handle_member, E_XCATALOG_PROP_STREAM_DEFINITION_TYPE,
			(XULONG)XSTREAM_DEFINITION_TYPE_VIDEO_SD);
	}

	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber (cat_handle,prog_handle_member, E_XCATALOG_PROP_STREAM_DEFINITION_TYPE,
			(XULONG*)&cStreamDef);
	}

	XDEBUG_TRACE1_2("cStreamDef %d equals %d ?",cStreamDef,XSTREAM_DEFINITION_TYPE_VIDEO_SD);


#ifdef XTVSER_FEATURE_PDL
	if ((stat == X_OK) && (check_pdl_props == XTRUE)) {
		stat = XCATALOG_GetPropString (cat_handle,prog_handle_member, E_XCATALOG_PROP_CONTENT_SRC_URL, source_url);
	}

	XDEBUG_TRACE1_1("source_url %s",source_url);

	strcpy((char*)source_url,"test_set_src_ulr");

	if ((stat == X_OK) && (check_pdl_props == XTRUE)) {
		stat = XCATALOG_SetPropString (cat_handle,prog_handle_member, E_XCATALOG_PROP_CONTENT_SRC_URL, source_url);
	}

	XDEBUG_TRACE1_1("source_url %s",source_url);

	strcpy((char*)source_url,"*test_set_src_ulr_update");

	if ((stat == X_OK) && (check_pdl_props == XTRUE)) {
		stat = XCATALOG_GetPropString (cat_handle,prog_handle_member, E_XCATALOG_PROP_CONTENT_SRC_URL, source_url);
	}

	XDEBUG_TRACE1_1("source_url %s",source_url);
#endif /* XTVSER_FEATURE_PDL */

	if ((stat == X_OK) && (chech_add_twice == XTRUE)) {
		stat = Catalog_testAddIPVODEvent(cat_handle,&prog_handle_member,event_prefix, 1445);
	}
	
	if(stat == X_OK){
		stat = XCATALOG_GetNumItems(cat_handle, &size);
	}

	XDEBUG_TRACE1_1("num of items %d",size);


	if ((stat == X_OK) && (chech_term == XTRUE)) {
		stat = CATALOG_Term();
		return 1;
	}
	//if (stat == X_OK) {
	//	stat = CATALOG_DeleteCleanup();
	//}
	
	if(stat == X_OK){
		stat = XCATALOG_GetPropNumber(cat_handle,prog_handle_header,E_XCATALOG_PROP_PROGRAM_ID,&group_program_id);
	}

	/* should get assert for this setting */
	if((stat == X_OK) && (invoke == XTRUE)){
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle_header,E_XCATALOG_PROP_GROUP_PROGRAM_ID,group_program_id);
	}

	if(stat == X_OK){
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle_member,E_XCATALOG_PROP_GROUP_PROGRAM_ID,group_program_id);
	}

#ifdef XTVSER_FEATURE_PULLVOD

	if(stat == X_OK){
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle_member,
			E_XCATALOG_PROP_IPVOD_ASSET_TYPE,(XULONG)E_XIPVOD_ASSET_TYPE_COLLECTION_MEMBER);
	}

#endif /* XTVSER_FEATURE_PULLVOD */

	//if(stat == X_OK){
	//	stat = XCATALOG_SetPropBool(cat_handle,prog_handle,
	//		E_XCATALOG_PROP_IS_PRIMARY_VIEWED,XTRUE);
	//}
	

	/* get member locator */
	mem_loc_data.data=(XUCHAR*)&ip_vod_loc;
	mem_loc_data.length=sizeof(ip_vod_loc);

	if(stat == X_OK){
		stat = XCATALOG_GetPropData(cat_handle,prog_handle_member, E_XCATALOG_PROP_LOCATOR_IP_PROGRAM, &mem_loc_data);
	}

	TYPE2STR_XlocatorIpProgram(&ip_vod_loc,loc_string);	

	XDEBUG_TRACE1_1("ip_vod_loc %s",loc_string);
	//make sure we didn't filter out this entry
	/* Search for the added item */
	if(stat == X_OK){
		stat = XCATALOG_FindByIpProgramLoc(cat_handle,&ip_vod_loc,&num_items_found,prog_handle_array);
	}
	/* check properties*/
	if(stat == X_OK){
		stat = XCATALOG_GetPropNumber(cat_handle,prog_handle_member,E_XCATALOG_PROP_GROUP_PROGRAM_ID,&group_program_id);
	}
#ifdef XTVSER_FEATURE_PULLVOD
	if(stat == X_OK){
		stat = XCATALOG_GetPropNumber(cat_handle,prog_handle_member,
			E_XCATALOG_PROP_IPVOD_ASSET_TYPE,(XULONG*)&asset_type);
	}

	if(stat == X_OK){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle_member,
			E_XCATALOG_PROP_IS_PRIMARY_VIEWED,&is_primary_viewed);
	}
	if(stat == X_OK){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle_member,
			E_XCATALOG_PROP_IS_EPG_VIEWED,&is_epg_viewed);
	}

	XDEBUG_TRACE1_4("group_program_id = %d,asset_type = %d,is_primary_viewed = %d, is_epg_viewed = %d",group_program_id,asset_type,is_primary_viewed,is_epg_viewed);

#endif /* XTVSER_FEATURE_PULLVOD */
	/* check group filter */
	if (stat == X_OK) {
		XCATALOG_FilterSortType( cat_handle, E_XFILTER_GROUP_MEMBERS, E_XSORT_TIME);
	}
	if(stat == X_OK){
		stat = XCATALOG_FindByIpProgramLoc(cat_handle,&ip_vod_loc,&num_items_found,prog_handle_array);
	}
	if(stat == X_OK){
		stat = XCATALOG_SetFilterData(cat_handle,group_program_id);
	}
	/* check group filter, after change properties */
	if(stat == X_OK){
		stat = XCATALOG_FindByIpProgramLoc(cat_handle,&ip_vod_loc,&num_items_found,prog_handle_array);
	}
	/* DELETE ITEM test */
	if(stat == X_OK){
		stat = XCATALOG_DeleteAll(cat_handle);
	}

	/* check group filter, when view is empty NDSqc00115587*/
	if(stat == X_OK){
		stat = XCATALOG_SetFilterData(cat_handle,XPROGRAM_ID_ILLEGAL);
	}

	if (stat == X_OK) {
		stat = XCATALOG_FilterSortType( cat_handle, E_XFILTER_GROUP_MEMBERS, E_XSORT_TIME);
	}

//	if(stat == X_OK){
//		stat = XCATALOG_CommitDeleteItem(cat_handle,prog_handle);
//	}

	/* SEARCH DELETED ITEM, to make sure it has been deleted */
	/* Invoke this call on a separate call to let Catalog commit deletion change*/
	if(stat == X_OK && invoke == XTRUE){
		stat = XCATALOG_FindByIpProgramLoc(cat_handle,&ip_vod_loc,&num_items_found,prog_handle_array);
	}

	/*unlock catalog*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

	return stat;
#endif /* 0 */
	return X_OK;
}


PUBFUNC  XSTATUS Catalog_testFilter(void){

	XDEBUG_DEFINE_FUNC_INFO("Catalog_testFilter");
	XSTATUS stat = X_OK;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;	
	XCLIENT_ID clientID;
	XBOOL execute = XFALSE;

	if(execute == XFALSE)
		return X_OK;

	if (stat == X_OK) {
		XCATALOG_Open (&cat_handle, (unsigned char*)"CTLG_TESTD");
	}

	if (stat == X_OK) {
		stat = XINIT_GetClient(&clientID);
	}
	if (stat == X_OK) {
		stat = XCATALOG_SetClient(cat_handle, clientID);
	}
	if (stat == X_OK) {
		XCATALOG_FilterSortType(cat_handle, E_XFILTER_EPG_ALL,E_XSORT_TIME);
	}
	XDEBUG_TRACE1_0("display sort by time:");

	CATALOG_DEBUG_DISPLAY_INTERNAL(cat_handle,XFALSE);

	XDEBUG_TRACE1_0("display sort by alphabetic:");
	if (stat == X_OK) {
		XCATALOG_FilterSortType(cat_handle, E_XFILTER_EPG_ALL,E_XSORT_ALPHABETICALLY);
	}
	/* check sort A-Z*/
	CATALOG_DEBUG_DISPLAY_INTERNAL(cat_handle,XFALSE);

	return stat;

}

/* test function. measure time taken for search entries which two strings property equal given strings
	the test performed on full DB- i.e. put 990 entries - leave 10 entries for RB etc'.
*/
PUBFUNC  XSTATUS Catalog_testSearch2StrFullDB(void){

	XDEBUG_DEFINE_FUNC_INFO("Catalog_testSearch2StrFullDB");
	XSTATUS		stat = X_OK;
	XCATHANDLE	cat_handle = XCATHANDLE_ILLEGAL;	
	XCLIENT_ID	clientID;
	XULONG num_items_found = 0;

	/* add DUMMY_EVENTS_AMOUNT entries to catalog, perform search after all events are added.
		this action is done asynchronously due to msg queue limitation */ 
	Catalog_testTimer((XUCHAR *)"Catalog_testSearch2StrFullDB. Start", XTRUE);

	if(stat == X_OK){
		stat = CATALOG_testAddDummyEvents();
	}

	if(stat == XCATALOG_WARN_PROGRAM_ALREADY_EXIST){
		stat = Catalog_testSearch2str();
	}

	return stat;
}

PRVFUNC XSTATUS CATALOG_testAddDummyEvents(void){
#if 0
	XDEBUG_DEFINE_FUNC_INFO("CATALOG_testAddDummyEvents");
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XULONG num_items = 0;	
	XSTATUS stat = X_OK;
	XMSG msg;

	/* get PSC handle*/
	if(stat == X_OK)
		stat = CATALOG_GetInternalHandle(&cat_handle); 

	/* make sure there no dummy events already in the Catalog*/
	if(stat == X_OK)
		stat = XCATALOG_GetNumItems(cat_handle,&num_items);
	if(stat == X_OK)    
		dummy_events_num = num_items;

    XDEBUG_TRACE1_1("num_item is: %d",num_items);
	if((stat == X_OK) && (num_items >= (DUMMY_EVENTS_AMOUNT-DUMMY_ADDITION_SIZE-20))){ //I don't know why it's not get exactly to DUMMY_EVENTS_AMOUNT- DUMMY_ADDITION_SIZE */ 
		stat = XCATALOG_WARN_PROGRAM_ALREADY_EXIST;/* to sign no need to add dummy events */
	}

	/* send message to add events */
	if(stat == X_OK){
		msg.XCLASS=PSC_MSG_CLASS;
		msg.XTYPE=(XUSHORT) E_PSC_NOTIFY_INTERNAL_CATALOG_ADD_DUMMY_EVENTS;
		msg.CATALOG_MSG_PROGRAM_ID=XPROGRAM_ID_ILLEGAL;
		XTV_SendMessage(&msg);
	}
	return stat;
#endif /* 0 */
	return X_OK;

}

PUBFUNC XSTATUS CATALOG_testAddXEvents(void){

	XDEBUG_DEFINE_FUNC_INFO("CATALOG_testAddXEvents");
	XUCHAR event_prefix[4] = "DE";
	XUCHAR file_prefix[2] = "DF";
	XULONG torecord_num_records =	(DUMMY_FUTURE_PERCENTS * DUMMY_ADDITION_SIZE)/100;
	XULONG recorded_num_records =	(DUMMY_RECORDED_PERCENTS * DUMMY_ADDITION_SIZE)/100;
	XULONG ipvod_num_records =		(DUMMY_IPVOD_PERCENTS * DUMMY_ADDITION_SIZE)/100;
	XULONG recording_size = 1; /* size in MB units */
	XSTATUS stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XSTATUS			cat_lock_stat = X_ERROR;

	if(dummy_events_num> (DUMMY_EVENTS_AMOUNT- DUMMY_ADDITION_SIZE )){
	    Catalog_testTimer((XUCHAR*)"CATALOG_testAddXEvents: more then  (DUMMY_EVENTS_AMOUNT- DUMMY_ADDITION_SIZE ) dummy events!",XFALSE);
		if(stat == X_OK){
			stat = Catalog_testSearch2str();
		}
		dummy_events_num++;
		return stat;
	}
	/* get Catalog handle*/
	if(stat == X_OK)
		stat = CATALOG_GetInternalHandle(&cat_handle); 

	/*lock catalog*/
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}

	if(stat == X_OK)
		stat = 	CATALOG_testAddManualEvents(cat_handle,event_prefix,&torecord_num_records,&recording_size,      
		E_XEVENT_STAT_RECORD);

	if(stat == X_OK)
		stat = XCATALOG_CreateTestRecordings(cat_handle,event_prefix,file_prefix,&recorded_num_records,
		&recording_size, 0, 0 /*FRAGMENTATION_NORMAL*/, E_XEVENT_STAT_RECORDED);

	if(stat == X_OK)
		stat = 	CATALOG_testAddIPVODEvents(cat_handle,event_prefix,&ipvod_num_records);

	dummy_events_num+= torecord_num_records+recorded_num_records+ipvod_num_records;

	XDEBUG_TRACE1_1("Dummy events added: %d",dummy_events_num);
	
	if(dummy_events_num > DUMMY_EVENTS_AMOUNT){
		Catalog_testTimer((XSTRING)"dummy events amount is  > DUMMY_EVENTS_AMOUNT",XFALSE);
	}

	/*unlock catalog*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

	return stat;

}

PRVFUNC XSTATUS CATALOG_testAddManualEvents(XCATHANDLE cat_handle,
											XUCHAR *event_prefix,
											XULONG *num_records,
											XULONG *recording_size,
											XEVENT_STATUS event_status)
{
#define  MAX_NAME_LENGTH 30
#define  PROG_OBJ_ID 1581193
#define  EV_TAG  17
#define  EV_CHAN_ID  5492
#define  EV_FREQ_INDEX  29
#define  EV_NETWORK  0
#define  EV_START_TIME  63623182
#define  REC_SPEED_IN_MBYTES  2
#define  DAY_DURATION  86400000

	XDEBUG_DEFINE_FUNC_INFO("CATALOG_testAddManualEvents");
	XCATHANDLE temp_cat_handle = XCATHANDLE_ILLEGAL;

	char event_name[MAX_NAME_LENGTH];
	char *service_name = "Dummy Service";

	XLOCATOR_EVENT    event_ref; /* dummy event_ref unique for each program */
	XDURATION         duration = XDURATION_NULL; 
	XBOOKING_STRATEGY strategy = F_XBOOKING_STRATEGY_BACKGROUND_REC;
	XSTATUS stat = X_OK;
	XUSHORT record_index = 0;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XTIME current_time = XTIME_NULL;

	int i = 0;
	int tmp_num = 0;

	XDURATION day_duration = DAY_DURATION;
	X_EXT_FLAGS ext_flags = 0;	


	if (XSTATUS_OK == stat)
	{
		stat = PSC_GetFatalError();

		if ((XSTATUS_OK == stat) && (XCATHANDLE_ILLEGAL == cat_handle))
		{
			stat = E_CATALOG_NULL_POINTER;
		}
	}

	temp_cat_handle = cat_handle;
	if(XSTATUS_OK == stat)   /*Get current Time*/
	{
		stat=TDATE_GetCurrent(&current_time);
		current_time = TDATE_Add(current_time,(+1) * (DAY_DURATION ) * (14));
	}

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
	/* fixed values for locator */
	event_ref.tag = EV_TAG ;
	event_ref.channel_object_id = EV_CHAN_ID;
	event_ref.frequency_index = EV_FREQ_INDEX;
	event_ref.network = EV_NETWORK ;
	event_ref.start_time = EV_START_TIME;
#else /* not XTVSER_CONFIG_PROJECT_DIRECTV */

	/* init values of locator */
	event_ref.tag = 0x03;
	event_ref.channel_key[0] = 0x0; 
	event_ref.channel_key[1] = 0x2;
	event_ref.service_list_id[0] = 0x0;
	event_ref.service_list_id[1] = 0x2;
#endif /* XTVSER_CONFIG_PROJECT_DIRECTV */

	/* add events loop */
	for(record_index=0;record_index<(*num_records) && (stat == X_OK);record_index++){

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
		event_ref.prog_object_id = PROG_OBJ_ID + record_index ;
#else /* not  XTVSER_CONFIG_PROJECT_DIRECTV */
		/* set unique dummy event_id[2] */
		tmp_num = 0x100 + record_index + dummy_events_num; 
		event_ref.event_id[0] = (tmp_num & 0xFF00)>>8;
		event_ref.event_id[1] = (tmp_num & 0x00FF);

#endif /* XTVSER_CONFIG_PROJECT_DIRECTV */		
		if(stat == X_OK)
			stat = CATALOG_AddItemInternal(temp_cat_handle, &prog_handle, &event_ref, &current_time, duration, strategy, XPVR_RB_HANDLE_ILLEGAL);

		//	stat = XCATALOG_AddManualItem (cat_handle,&prog_handle,&event_ref,&time,duration,strategy,E_XRECORD_MAN_FREQUENCY_ONCE);

		if (XSTATUS_OK == stat)/*set manual record to true for avoiding XSems_Add problems*/
		{
			stat = XCATALOG_GetPropNumber (cat_handle,
				prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY,
				(XULONG *) & ext_flags);
			if (XSTATUS_OK == stat)
			{
				EXT_FLAGS_SET_MANUAL_REC(ext_flags);
				stat = CATALOG_SetPropNumberInternal(cat_handle,
					prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY,
					(XULONG)ext_flags, XTRUE);
			}
		}

		if (XSTATUS_OK == stat) 	  /*Set Service Name*/
		{
			stat = XCATALOG_SetPropString(cat_handle,
				prog_handle,
				E_XCATALOG_PROP_CHANNEL_NAME,
				(XUCHAR*)service_name);
		}
		if (XSTATUS_OK == stat) 			  /*Set event descriptor*/
		{

			stat = XCATALOG_SetPropString(cat_handle,
				prog_handle,
				E_XCATALOG_PROP_EXT_EVENT_DESCR,
				(XUCHAR*)"Dummy Event for Full Disk Testing");

		}

		if (XSTATUS_OK == stat) /*Set Event Name */
		{
			/*Set Event Name*/
			sprintf(event_name,"%2s%d",event_prefix,record_index+dummy_events_num);
			stat = XCATALOG_SetPropString(cat_handle,
				prog_handle,
				E_XCATALOG_PROP_EVENT_NAME,
				(XUCHAR*)event_name);

		}


		if (XSTATUS_OK == stat) 	  /*Set available Info*/
		{
			stat = XCATALOG_SetPropBool(cat_handle,
				prog_handle,
				E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE,
				XTRUE);
		}

		if (XSTATUS_OK == stat) /*Set Event Status*/
		{
			/*Avoid situation of start record */
			//event_status = ((E_XEVENT_STAT_RECORD == event_status)||(E_XEVENT_STAT_RECORDING == event_status)) ? E_XEVENT_STAT_RECORDED : event_status;
			stat = XCATALOG_SetPropNumber(cat_handle,
				prog_handle,
				E_XCATALOG_PROP_EVENT_STATUS,
				event_status);
		}

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
		if (XSTATUS_OK == stat)
			stat = XCATALOG_SetPropNumber ( cat_handle, prog_handle, E_XCATALOG_PROP_PLANNER_VISIBILITY, E_XPLANNER_VISIBILITY_RECORD_START);
#else /* XTVSER_CONFIG_PROJECT_DIRECTV */
		//if (stat == X_OK)
		//	stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
		//	E_XCATALOG_PROP_PLANNER_FLAGS, (XULONG)F_XPLANNER_FLAGS_PLANNER, XFALSE);

		if(stat == X_OK)
			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_SHOW_ITEM ,(XULONG)1 ,XFALSE);

#endif /* XTVSER_CONFIG_PROJECT_DIRECTV */
		if (XSTATUS_OK == stat)
			stat = XCATALOG_SetPropNumber ( cat_handle, prog_handle, E_XCATALOG_PROP_PLANNER_FLAGS, F_XPLANNER_FLAGS_SHOWINGS | F_XPLANNER_FLAGS_SCHEDULE_HISTORY | F_XPLANNER_FLAGS_PLANNER);


		if(stat == X_OK)			
			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_BOOKING_CLIENT_ID,(XULONG)4,XFALSE);
		if(stat == X_OK)
			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_FLAGS ,(XULONG)149537876345382 ,XFALSE);
		if(stat == X_OK)			
			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS ,(XULONG)1 ,XFALSE);
		if(stat == X_OK)			
			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_INTERNAL_REMIND_STATUS ,(XULONG)0 ,XFALSE);
		if(stat == X_OK)			
			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_RECORD_END_GT_OFFSET ,(XULONG)2308398892712480 ,XFALSE);
		if(stat == X_OK)			
			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_EVENT_STATUS ,(XULONG)E_XEVENT_STAT_RECORD ,XFALSE);


		if (XSTATUS_OK == stat) /* Finish process */
		{
			stat = XCATALOG_FinishProcess (cat_handle,prog_handle,XTRUE);	
		}

		//#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
		if (XSTATUS_OK == stat)/*set manual record to false after finish process */
		{
			stat = XCATALOG_GetPropNumber (cat_handle,
				prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY,
				(XULONG *) & ext_flags);
			if (XSTATUS_OK == stat)
			{
				EXT_FLAGS_CLR_MANUAL_REC(ext_flags);
				stat = CATALOG_SetPropNumberInternal (cat_handle,
					prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY,
					(XULONG)ext_flags, XTRUE);
			}
		}
		//#endif /* XTVSER_CONFIG_PROJECT_DIRECTV */

		XDEBUG_TRACE1_3 ("Added To Catalog:Event %s , File Size %u , Duration = %u \n",
			event_name, *recording_size , duration );
		/*get next recording time*/
		current_time = TDATE_Add(current_time, (duration));/* duration is in ms x10 time between two events */

	}

	//#endif
	return CATALOG_DEBUG_RETURN (stat);

}



PRVFUNC XSTATUS CATALOG_testAddIPVODEvents(XCATHANDLE cat_handle,
										   XUCHAR *event_prefix,
										   XULONG* ipvod_num_records)
{
	
	XDEBUG_DEFINE_FUNC_INFO("CATALOG_testAddIPVODEvents");
	XSTATUS			stat = X_OK;
	int  i = 0;
	XSTATUS			cat_lock_stat = X_ERROR;
	XCLIENT_ID clientID;
	XPROGHANDLE prog_handle;

	/* create fake ipvod_prog_id. 
	if other users are adding ipvod items, there is a risk of adding item with same locator twice. 
	but chance is quite low*/
	static ipvod_prog_id = 0; 

	for(i=0;((i<*ipvod_num_records) && (stat == X_OK)); i++){
		stat = Catalog_testAddIPVODEvent(cat_handle, &prog_handle, event_prefix, ipvod_prog_id);
		ipvod_prog_id++;
	}/* end for loop*/

	XDEBUG_TRACE1_2("add %d items. stat = %d",i,stat);

	return stat;
}


PRVFUNC XSTATUS Catalog_testAddIPVODEvent(XCATHANDLE cat_handle,XPROGHANDLE* prog_handle, XUCHAR *event_prefix,XULONG ipvod_prog_id)
{
#if 0
	XDEBUG_DEFINE_FUNC_INFO("Catalog_testAddIPVODEvent");
	XSTATUS stat = X_OK;
	XLOCATOR_IP_PROGRAM    ip_vod_loc;
	XIP_PROGRAM_BOOKING_PARAMS booking_params;
	MW_IP_PROGRAM_REF	    mw_ip_vod_ref;
	MW_IP_VOD_ID     mw_ip_vod_id;
	char event_name[MAX_NAME_LENGTH];
	unsigned char string_data[MW_MAX_EVENT_NAME];
	XBOOL is_primary_viewed = XFALSE;

	*prog_handle = XPROGHANDLE_ILLEGAL;
	/* build unique locator */
	mw_ip_vod_id.catalogue_id = 13;
	mw_ip_vod_id.group_programme_id = 1555;
	mw_ip_vod_id.programme_id = ipvod_prog_id;
	mw_ip_vod_ref.tag = XLOCATOR_TYPE_IP_VOD_ID;
	mw_ip_vod_ref.data.ip_vod_id = mw_ip_vod_id;

	booking_params.strategy =  F_XBOOKING_STRATEGY_CIMP;
	booking_params.version = E_XIP_PROGRAM_BOOKING_PARAMS_TYPE_VERSION1;

	if (stat == X_OK) {
		stat = XMW_LOCATOR_IP_PROGRAM_Make(mw_ip_vod_ref,&ip_vod_loc);
	}

	if(stat == X_OK){
		stat = XCATALOG_AddIpProgramItem
			(cat_handle,prog_handle,&ip_vod_loc,&booking_params);
	}


	if (XSTATUS_OK == stat) 	  /*Set Service Name*/
	{
		stat = XCATALOG_SetPropString(cat_handle,*prog_handle,E_XCATALOG_PROP_CHANNEL_NAME,(unsigned char*)"Dummy Service");
	}

	if (XSTATUS_OK == stat) 			  /*Set event descriptor*/
	{
		stat = XCATALOG_SetPropString(cat_handle,*prog_handle,E_XCATALOG_PROP_EXT_EVENT_DESCR,(unsigned char*)"Dummy Event for Testing");
	}
	if (XSTATUS_OK == stat) /*Set Event Name */
	{
		sprintf(event_name,"%2s%d",event_prefix,ipvod_prog_id);
		stat = XCATALOG_SetPropString(cat_handle,*prog_handle,E_XCATALOG_PROP_EVENT_NAME,(XUCHAR*)event_name);
	}

	/* Commit addition */
	if(stat == X_OK){
		stat = XCATALOG_FinishProcess (cat_handle,*prog_handle,XTRUE);
	}

	return stat;
#endif /* 0 */
	return X_OK;
}

PRVFUNC XSTATUS CATALOG_testCountEventsMatch2Str(XULONG* num_items_found){
	XDEBUG_DEFINE_FUNC_INFO("CATALOG_testCountEventsMatch2Str");
	XSTATUS stat = X_OK;
	XCATHANDLE cat_handle;
	XCLIENT_ID clientID;
	
	/* open a catalog_handle,set filter to the test 2str filter */
	if (stat == X_OK) {
		XCATALOG_Open (&cat_handle, (unsigned char*)"CTLG_TEST2STR");
	}
	Catalog_testTimer((XSTRING)"after XCATALOG_Open",XFALSE);
	if (stat == X_OK) {
		stat = XINIT_GetClient(&clientID);
	}
	if (stat == X_OK) {
		stat = XCATALOG_SetClient(cat_handle, clientID);
	}

	Catalog_testTimer((XSTRING)"before XCATALOG_FilterSortType",XFALSE);
	if (stat == X_OK) {
		XCATALOG_FilterSortType(cat_handle, E_XFILTER_TEST_2STR,E_XSORT_NONE);
	}
	Catalog_testTimer((XSTRING)"after XCATALOG_FilterSortType E_XFILTER_TEST_2STR,E_XSORT_NONE",XFALSE);
	/* get number of items in cat_handle */
	if(stat == X_OK){
		stat = XCATALOG_GetNumItems(cat_handle,num_items_found);
	}
	Catalog_testTimer((XSTRING)"after XCATALOG_GetNumItems",XFALSE);
	XDEBUG_TRACE1_2("num of items in catalog_handle: %d,staus: %d",*num_items_found,stat);

	Catalog_testTimer((XSTRING)"before XCATALOG_FilterSortType",XFALSE);
	if (stat == X_OK) {
		XCATALOG_FilterSortType(cat_handle, E_XFILTER_HIDDEN,E_XSORT_NONE);
	}
	Catalog_testTimer((XSTRING)"after XCATALOG_FilterSortType E_XFILTER_HIDDEN,E_XSORT_NONE",XFALSE);
	/* get number of items in cat_handle */
	if(stat == X_OK){
		stat = XCATALOG_GetNumItems(cat_handle,num_items_found);
	}
	Catalog_testTimer((XSTRING)"after XCATALOG_GetNumItems",XFALSE);
	XDEBUG_TRACE1_2("num of items in catalog_handle: %d,staus: %d",*num_items_found,stat);


	/* close the catalog_handle */
	if (stat == X_OK) {
		XCATALOG_Close(cat_handle);
	}

	return stat;
}

PRVFUNC XSTATUS Catalog_testTimer(XSTRING str,XBOOL is_first){

	XDEBUG_DEFINE_FUNC_INFO("catalog_testTimer");
	static XULONG ticks;
	static int counter;
	if(is_first == XTRUE){
		ticks = X_NDS_OS_Get_Time_In_Ticks();
		counter = 0;
	}
	
	XDEBUG_WARN1_4("a. %d: [%s] time in seconds: %d.%d\n", counter, str, 
						(X_NDS_OS_Get_Time_In_Ticks()-ticks)/X_NDS_OS_Time_Tick_Per_Sec(), 
						(X_NDS_OS_Get_Time_In_Ticks()-ticks)%X_NDS_OS_Time_Tick_Per_Sec());

	ticks = X_NDS_OS_Get_Time_In_Ticks();
	counter++;

	return X_OK;
}

PRVFUNC XSTATUS Catalog_testSearch2str(void){

	XDEBUG_DEFINE_FUNC_INFO("Catalog_testSearch2str");
	XSTATUS stat = X_OK;
	XULONG num_items_found = 0;

	/* search entries, all entries equal search criteria */
	Catalog_testTimer((XUCHAR *)"Catalog_testSearch2Str. Before CATALOG_testCountEventsMatch2Str", XFALSE);
	if(stat == X_OK){
		stat = CATALOG_testCountEventsMatch2Str(&num_items_found);
	}

	Catalog_testTimer((XUCHAR *)"Catalog_testSearch2Str. After CATALOG_testCountEventsMatch2Str", XFALSE);
	XDEBUG_TRACE1_2("num_items_found = %d, stat = %d",num_items_found,stat);

	/* search entries, no entry equal search criteria */
	//if(stat == X_OK){
	//	stat = CATALOG_testCountEventsMatch2Str("Dummy Service","Dummy Event for Testing__", &num_items_found);
	//}

	//Catalog_testTimer((XUCHAR *)"Catalog_testSearch2Str. After search to found none",XFALSE);

	//XDEBUG_TRACE1_2("num_items_found = %d, stat = %d",num_items_found,stat);

	return stat;

}

PUBFUNC XSTATUS Catalog_testOrchid(void)
{
	return X_OK;
}

#endif /* CATALOG_TEST */
