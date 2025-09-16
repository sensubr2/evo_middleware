/*****************************************************************************\
  Copyright (C) 2012  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Implementation details:

  ===========================================================================

\*****************************************************************************/

/******************************************************************************\
  \Include Files
\******************************************************************************/

/* project include files */
#include "xtag.h"
#include "mil_xtv_xcatalog_milestones.h"
#include "mil_debug_api.h"
#include "xtagdb.h"
#include "xtagfiltersort.h"
#include "Xtag_version.h"
#include "xsignup.h"
#include "xinfo.h"
#include "ctlg.h"


/******************************************************************************\
  \Definitions
\******************************************************************************/

XDEBUG_DEFINE_VAR(XTAG)

XDEBUG_DEFINE_FILE("XTAG", XTAG)

static XTAG_OBJ xtag_this;

/******************************************************************************\
  \Constants
\******************************************************************************/


/******************************************************************************\
  \Variables
\******************************************************************************/


static XBOOL XtagFreeList[XTAG_DB_MAX_INDEXES];



typedef struct _XTAG_ENTRY
{
	XTAG_VIEW_HANDLE xtag_list_handle;
	XUCHAR name [XTAG_LIST_MAX_NAME_SIZE];
}XTAG_ENTRY;

/* DB client and cursor */

/* Timer for delaying update */
static XTAG_ENTRY open_xtagLists[XTAG_DB_MAX_INDEXES];
static XULONG Xtag_list_indexes[XTAG_DB_MAX_INDEXES];
static XBOOL Is_XtagDB_Active = XFALSE;

#define XTAG_CONVERT_PROP(xtag_prop, xtag_internal_prop)	case xtag_prop:	*pInfoProp = xtag_internal_prop;break
#define XTAG_CONVERT_PROP_BIT(xtag_prop,xtag_internal_prop,bit)	case xtag_prop: *pInfoProp = xtag_internal_prop; *pBit= (XUCHAR) bit; break


const char *TAG_VersionString = XTVSER_VERSION_STRING("XTAG", XTAG_VERSION);

/******************************************************************************\
  \Functions prototypes
\******************************************************************************/

PRVFUNC XSTATUS XTAG_Prepare (void);
PRVFUNC XSTATUS XTAG_Run(void);
PRVFUNC XSTATUS XTAG_Term (void);
PKGFUNC XTAG_OBJ* XTAG_GetThis (void);
PRVFUNC XSTATUS XTAG_storeNewList(_in_ XTAG_VIEW_HANDLE xtag_list_handle,
											_in_ XUCHAR *name);

PRVFUNC XSTATUS XTAG_freeclosedlist(_in_ XTAG_VIEW_HANDLE xtag_list_handle);
PRVFUNC XSTATUS XTAG_findListIndex(_in_ XTAG_VIEW_HANDLE xtag_list_handle,
											 _out_ XLONG *xindex );
PKGFUNC XSTATUS XTAG_SchemaChange(void);
PRVFUNC XSTATUS MOR_SchemaChange (_in_ XULONG new_version,_in_ XULONG old_version);
PRVFUNC XSTATUS XTAG_GetPropNumberInternal(_in_  XTAG_VIEW_HANDLE     tag_list_handle, _in_  XTAG_TAG_HANDLE tag_handle, _in_  E_XTAG_PROP prop_num, _out_ XULONG *pVal);
PRVFUNC XSTATUS XTAG_SetPropNumberInternal(_in_  XTAG_VIEW_HANDLE     tag_list_handle, _in_  XTAG_TAG_HANDLE tag_handle, _in_  E_XTAG_PROP prop_num, _in_ XULONG pVal,_in_ XBOOL do_commit);
PRVFUNC XSTATUS XTAG_SetPropBoolInternal(_in_ XTAG_VIEW_HANDLE tag_list_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop_num, _in_ XBOOL pVal,_in_ XBOOL do_commit);
PRVFUNC XSTATUS XTAG_GetPropBoolInternal(_in_ XTAG_VIEW_HANDLE tag_list_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop_num, _out_ XBOOL *pVal);
PRVFUNC XSTATUS XTAG_SetPropStringInternal(_in_ XTAG_VIEW_HANDLE	tag_list_handle,_in_ XTAG_TAG_HANDLE tag_handle,_in_ E_XTAG_PROP prop_num,_in_ XSTRING str, _in_ XBOOL do_commit);
PRVFUNC XSTATUS XTAG_GetPropStringInternal(_in_ XTAG_VIEW_HANDLE	tag_list_handle,_in_ XTAG_TAG_HANDLE tag_handle,_in_ E_XTAG_PROP prop_num,_in_ XSTRING str);
PRVFUNC XSTATUS XTAG_SetPropDataInternal(_in_  XTAG_VIEW_HANDLE	tag_list_handle,_in_ XTAG_TAG_HANDLE tag_handle, _in_  E_XTAG_PROP prop_num, _in_ XDATA *pVal,_in_ XBOOL do_commit);
PRVFUNC XSTATUS XTAG_GetPropDataInternal(_in_  XTAG_VIEW_HANDLE	tag_list_handle,_in_ XTAG_TAG_HANDLE tag_handle, _in_  E_XTAG_PROP prop_num, _in_ XDATA *pVal);
PRVFUNC XSTATUS XTAG_SetDefaultValues(_in_ XTAG_VIEW_HANDLE tag_list_handle, _in_ XTAG_TAG_HANDLE tag_handle);
PUBFUNC XSTATUS XTAG_FindFirstInternal(_in_ XTAG_VIEW_HANDLE	tag_list_handle,_out_ XTAG_TAG_HANDLE *new_hanle);
PUBFUNC XSTATUS XTAG_FindNextInternal(_in_ XTAG_VIEW_HANDLE	tag_list_handle, _in_ XTAG_TAG_HANDLE old_handle, _out_ XTAG_TAG_HANDLE *new_handle);
PRVFUNC void XTAG_IsSet(_in_ XI64 *bitVal, _in_ XULONG Loc, _out_ XBOOL *is_set);
PRVFUNC void XTAG_Set(_in_ XI64 *bitVal,_in_ XULONG Loc);
PRVFUNC void XTAG_Reset(_in_ XI64 *bitVal,_in_ XULONG Loc);
PRVFUNC XSTATUS XTAG_ConvertProperty(E_XTAG_PROP catProp,E_XTAG_INTERNAL_PROP* pInfoProp,XUCHAR* pBit);
PRVFUNC XSTATUS XTAG_OpenInternal(  _out_ XTAG_VIEW_HANDLE *xtag_list_handle,
										_in_ XSTRING app_name,
									  	 _in_ XTAG_FILTER_FUNC_TYPE filter_type,
									  	 _in_ XTAG_SORT_FUNC_TYPE sort_type
										  );
PRVFUNC XSTATUS XTAG_NotifyPropertyChanged(XTAG_VIEW_HANDLE tag_list_handle,
											   XTAG_TAG_HANDLE tag_handle,
											  E_XTAG_PROP prop_num);

PRVFUNC XSTATUS XTAG_ActualDelete(_in_ XTAG_TAG_HANDLE tag_handle);
PRVFUNC XSTATUS XTAG_GetTagCriteria(_in_ XPROGHANDLE prog_handle, _in_ XCATHANDLE cat_handle,_out_ XUSHORT *event_criteria);

PRVFUNC XSTATUS XTAG_StartTagging(_in_ XUSHORT criteria_type,_in_ XPROGHANDLE prog_handle,_in_ XCATHANDLE cat_handle,_in_ XTAG_TAG_HANDLE tag_handle,_in_ XTAG_VIEW_HANDLE tag_view_handle);

PRVFUNC XSTATUS XTAG_StartAutotag(_in_ XPROGHANDLE prog_handle);
PRVFUNC XSTATUS XTAG_OldAutoTagBookings(_in_ XTAG_TAG_HANDLE tag_handle);
PRVFUNC XSTATUS XTAG_PropogateLock(_in_ XTAG_VIEW_HANDLE tag_list_handle, _in_ XTAG_TAG_HANDLE tag_handle);
PRVFUNC XSTATUS XTAG_PropogateUnLock(_in_ XTAG_VIEW_HANDLE tag_list_handle, _in_ XTAG_TAG_HANDLE tag_handle);
PRVFUNC XSTATUS XTAG_PowerRecovery(void);


/******************************************************************************\
  \Functions bodies
\******************************************************************************/

/*============================================================================*/

PUBFUNC XSTATUS XTAG_Init( void )
{
	XDEBUG_DEFINE_FUNC(XTAG_Init)
	XSTATUS	stat = XSTATUS_OK;
	XTAG_OBJ *this;
	//test purpose
	
#if (XDEBUG_CONFIG_COMPILE_LEVEL+1u > XDEBUG_LEVEL_NONE+1u)	/* if some debug code needs to be generated */
		char * version_str = (char *) TAG_VersionString; /* for compilers that may optimize away variables that are not used */
		stat = XDEBUG_REGISTER(XTAG, XTRUE, EXTRA_DEBUG, version_str, XDEBUG_UNIT_TEST_NONE);
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)	*/
	
	
	if (stat != XSTATUS_OK)
	{
		XDEBUG_WARNING_1(0u, "XTAG_Init: XDEBUG_REGISTER failed (status = %d)", stat);
		stat = XSTATUS_OK;
	}
	this = XTAG_GetThis();
	this->fatal_error = XTAG_ERR_NOT_READY_YET;
	this->is_enabled = XFALSE;
	XDEBUG_LOW_REPORT_1(0u, "XTAG_Init finished stat=%d\n",(XLONG)stat);
	return stat;	
}

/*-----------------------------------------------------------------------------------------------*/

PUBFUNC XSTATUS XTAG_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, 
								   _in_ XSYSTEM_MODE_ACTION action, 
								   _in_ XINIT_CHANGE_MODE_CALLBACK cb, 
								   _in_ XULONG tag)
{
		XDEBUG_DEFINE_FUNC(XTAG_EnterMode)

		XSTATUS stat = X_OK;
		switch(mode){
			case SYSTEM_MODE_LIVE_ONLY:
			if (action == E_XMODE_ACTION_RUN )
			{
				if ( Is_XtagDB_Active == XTRUE ) {
					stat  = XTAG_Term ();
					Is_XtagDB_Active = XFALSE;
				}
			}
			break;
			case SYSTEM_MODE_FULL_PVR:
			if(action == E_XMODE_ACTION_PREPARE)
			{
				stat = XTAG_Prepare();
				XDEBUG_LOW_REPORT_1(0u,"XTAG PREPARE stat %d",stat);
				/* schema change needs to be implemented */
			}else if(action == E_XMODE_ACTION_RUN){
				stat = XTAG_Run();
				XDEBUG_LOW_REPORT_1(0u,"XTAG_Run return stat %d ",stat);
				Is_XtagDB_Active = XTRUE;
			}
		}
	return stat;
}

/*-------------------------------------------------------------------------------------------*/
PRVFUNC XSTATUS XTAG_Run()
{
	XDEBUG_DEFINE_FUNC(XTAG_Run)
	XSTATUS stat = X_OK;
	XTAG_OBJ *this;/*this object*/
	XSTATUS lock_stat = X_ERROR;
	this = XTAG_GetThis();

	if (stat == X_OK) {
		stat = XTAG_DB_ClientAdd(&(this->Dbclient));
		XDEBUG_HIGH_REPORT_1(0u,"XTAG_DB_ClientAdd %d ",stat);
	}

	if (stat==X_OK)
	{
		stat=XCLIENT_Add((XUCHAR *)XTAG_XCLIENT_NAME, &(this->Xtag_ClientID));
		XDEBUG_HIGH_REPORT_1(0u,"XCLIENT_Add %d ",stat);
	}
	
	if (stat==X_OK)
	{
		stat = XCLIENT_Open(this->Xtag_ClientID, E_XCLIENT_NOTIFY_TYPE_FUNCTION, XTAG_ClientNotify);
		XDEBUG_HIGH_REPORT_1(0u,"XCLIENT_Open %d ",stat);
	}
	if(stat == X_OK){
		stat = XCATALOG_Open (&(this->cat_xtag_handle),(XUCHAR *)"XTAG");
		XDEBUG_LOW_REPORT_1(0u,"General XCATALOG_Open %d",stat);
	}
	
	if(stat == X_OK){
		stat = XCATALOG_SetFilterData(this->cat_xtag_handle,XTAG_TAG_HANDLE_ILLEGAL);
	}
	if(stat == X_OK){
		stat = XCATALOG_FilterSortType(this->cat_xtag_handle,E_XFILTER_DISPLAY_EVENTS_IN_TAG,E_XSORT_NONE);
	}
	
	if(stat == X_OK){
		stat = XCATALOG_SetClient(this->cat_xtag_handle,this->Xtag_ClientID);
	}
	if(stat == X_OK){
		stat = XCATALOG_Open(&(this->cat_autotag_handle),(XUCHAR *)"XTAG_AUTOTAG");
		XDEBUG_LOW_REPORT_1(0u,"XCATALOG_Open XTAG_AUTOTAG %d ",stat);
	}
	if (stat==X_OK){
		stat=XCATALOG_FilterSortType (this->cat_autotag_handle,E_XFILTER_AUTOTAG_EVENTS,E_XSORT_TIME);
		XDEBUG_HIGH_REPORT_1(0u," XCATALOG_FilterSortType XTAG_AUTOTAG %d",stat);
	}
	if(stat == X_OK){
		stat = XCATALOG_SetClient(this->cat_autotag_handle,this->Xtag_ClientID);
	}
	if(stat == X_OK){
		stat= XCLIENT_SetPropNumber(this->Xtag_ClientID,E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS,(XULONG)(F_XCLIENT_MSG_GROUP_CATALOG_ADD |F_XCLIENT_MSG_GROUP_CATALOG_DELETE |F_XCLIENT_MSG_GROUP_CATALOG_UPDATE));
	}
	if (stat == X_OK) {
		stat = CATALOG_GetInternalHandle(&(this->psc_cat_handle));	
	}
	if(stat == X_OK) {
		  lock_stat = XTAG_Lock (this->Dbclient);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
        stat = lock_stat;
    }
	if (stat==X_OK){
		  stat=XTAG_OpenInternal (&(this->internal_tag_view_handle),(XSTRING)"XTAG",E_XTAG_FILTER_DEFAULT,E_XTAG_SORT_NONE);
		XDEBUG_LOW_REPORT_1(0u,"XTAG_OpenInternal XTAG_FILTER_DEFAULT %d",stat);
	}	
	
	if (stat == X_OK){
		stat=XTAG_OpenInternal(&(this->auto_tag_view_handle),(XSTRING)"XTAG_AUTOTAG",E_XTAG_FILTER_AUTOTAG_ENABLED,E_XTAG_SORT_NONE);
		XDEBUG_LOW_REPORT_1(0u,"XTAG_OpenInternal E_XTAG_FILTER_AUTOTAG_ENABLED %d",stat);

	}
	if(stat == X_OK){
		stat=XTAG_OpenInternal(&(this->delete_tag_view_handle),(XSTRING)"XTAG_DELETE",E_XTAG_FILTER_MARKED_DELETED,E_XTAG_SORT_NONE);		
		XDEBUG_LOW_REPORT_1(0u,"XTAG_OpenInternal E_XTAG_FILTER_MARKED_DELETED %d",stat);
	}
	if(stat == X_OK){
		stat=XTAG_OpenInternal(&(this->old_booking_tag_view_handle),(XSTRING)"XTAG_AUTOTAGOLD",E_XTAG_FILTER_AUTOTAG_IN_PROGRESS,E_XTAG_SORT_NONE);				
		XDEBUG_LOW_REPORT_1(0u,"XTAG_OpenInternal E_XTAG_FILTER_AUTOTAG_IN_PROGRESS %d",stat);
	}
	
	if(stat == X_OK){
		stat = XTAG_PowerRecovery();
	}
	if(lock_stat == X_OK){
		lock_stat = XTAG_UnLock(this->Dbclient);
	}
	if((stat == X_OK)&&(lock_stat!=X_OK))
		stat = lock_stat;
	if ((this->fatal_error==X_OK)||(this->fatal_error==XTAG_ERR_NOT_READY_YET)){
		this->fatal_error=stat;
	XDEBUG_LOW_REPORT_1(0u," fatal error reset stat %d ",this->fatal_error);
	}
	if(stat == X_OK){
		stat = XTAG_SchemaChange();
	}
	
	if(stat == X_OK){
		this->is_enabled = XTRUE;
	}
	return stat;
}

/*-------------------------------------------------------------------------------------------*/
PRVFUNC XSTATUS XTAG_Term()
{
	XDEBUG_DEFINE_FUNC(XTAG_Term)
	XSTATUS stat=X_OK;
    XTAG_OBJ *this;
	this=XTAG_GetThis();
	
	if (stat == X_OK) {
        stat = XTAG_Close(this->internal_tag_view_handle);
    }
	if (stat == X_OK) {
        stat = XTAG_Close(this->auto_tag_view_handle);
    }
	 
	if (stat == X_OK) {
		stat = XTAG_Close(this->delete_tag_view_handle);
	}
	if (stat == X_OK) {
		stat = XTAG_Close(this->old_booking_tag_view_handle);
	}
	if(stat == X_OK){
		stat = XCATALOG_Close(this->cat_xtag_handle);
	}
	if(stat == X_OK){
		stat = XCATALOG_Close(this->cat_autotag_handle);
	}
	 if (stat == X_OK){
        stat = XTAG_DB_Term();
    }
	 this ->fatal_error = XTAG_ERR_NOT_READY_YET;
	 XDEBUG_LOW_REPORT_1(0u," XTAG_Term stat %d ",stat);
	 return stat;
}


PUBFUNC XSTATUS XTAG_Lock(_in_ XTAG_VIEW_HANDLE tag_view_handle)
{
	XSTATUS stat=X_OK;
	XTAG_OBJ* this;

	stat = PSC_GetFatalError();
	this=XTAG_GetThis ();
	if(stat == X_OK){
		stat = XTAG_DB_WriteLock(this->Dbclient);
	}
	return stat;
}
PUBFUNC XSTATUS XTAG_UnLock(_in_ XTAG_VIEW_HANDLE tag_view_handle)
{
	XSTATUS stat=X_OK;
	XTAG_OBJ* this;
	stat = PSC_GetFatalError();
	this=XTAG_GetThis ();
	if(stat == X_OK){
		stat = XTAG_DB_WriteUnlock(this->Dbclient);
	}
	return stat;
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS XTAG_Open(  _out_ XTAG_VIEW_HANDLE *xtag_list_handle,
										_in_ XSTRING app_name,
									  	 _in_ XTAG_FILTER_FUNC_TYPE filter_type,
									  	 _in_ XTAG_SORT_FUNC_TYPE sort_type
										  )
{
	XDEBUG_DEFINE_FUNC(XTAG_Open)
	XSTATUS stat = X_OK;/*function status*/
    XSTATUS lock_stat = X_ERROR; /*function status*/
    XTAG_OBJ *this;/*this object*/
	
	this=XTAG_GetThis ();
	stat = PSC_GetFatalError();
	if ((stat==X_OK)&&(this->is_enabled==XFALSE)){
		XDEBUG_LOW_REPORT_0(0u, "db ready, but XTAG==XFALSE Time arrived message has not come !!");
		stat=XTAG_ERR_NOT_READY_YET;
	}
	if (stat == X_OK) {
        lock_stat = XTAG_Lock  (this->Dbclient);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
        stat = lock_stat;
    }
	if(stat == X_OK){
		stat = XTAG_OpenInternal(xtag_list_handle,app_name,filter_type,sort_type);
		
		XDEBUG_LOW_REPORT_1(0u," XTAG_OpenInternal stat %d ",stat);
	}
	 if (lock_stat == X_OK) {
        lock_stat = XTAG_UnLock  (this->Dbclient);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
        stat = lock_stat;
    }
    return  (stat);
}


PRVFUNC XSTATUS XTAG_OpenInternal(  _out_ XTAG_VIEW_HANDLE *xtag_list_handle,
										_in_ XSTRING app_name,
									  	 _in_ XTAG_FILTER_FUNC_TYPE filter_type,
									  	 _in_ XTAG_SORT_FUNC_TYPE sort_type
										  )
{
	XDEBUG_DEFINE_FUNC(XTAG_OpenInternal)
	XSTATUS stat = X_OK;/*function status*/
    XSTATUS open_stat = X_OK;/*function status*/
    XTAG_OBJ *this;/*this object*/
    XUSHORT xindex = (XUSHORT)ILLEGAL_INDEX;
	XUSHORT i = 0;
	FILTERFUNC filter = NULL;
	SORTFUNC sort = NULL; 	

	this=XTAG_GetThis ();
	
	/* Open a new cursor using the client */
	 if (stat == X_OK) {
        open_stat = XTAG_DB_CursorAdd(this->Dbclient,(XDB_CURSOR **) xtag_list_handle);	
		XDEBUG_HIGH_REPORT_1(0u," curssor add return stat %d ",stat);
		
    }
	 
	if ((stat == X_OK) && (open_stat != X_OK)) {
		stat = open_stat;
	}
	   if (stat == X_OK) {
        stat = XTAG_storeNewList(*xtag_list_handle, app_name);
    }
	   
	if(stat == X_OK){
	for (i = 0; i < XTAG_DB_MAX_INDEXES; i++) {
		if (XtagFreeList[i] == XFALSE) {
			xindex = i;
			break;
		}
	}

	if (i >= XTAG_DB_MAX_INDEXES) {
		stat = XTAG_ERR_MAX_VIEWS;
	}
	}

	if (stat == X_OK) {
		stat = XTAG_DB_SetIndex ( *xtag_list_handle, xindex );
			XDEBUG_HIGH_REPORT_2(0u,"XTAG_DB_SetIndex return stat %d index %d\n",stat,xindex);
		}
	if(stat == X_OK){
		XtagFreeList[xindex] = XTRUE;		
	}
	if(stat == X_OK){
        stat = XTAG_GetSortByType(sort_type, &sort);
    }
	if(stat == X_OK){
		stat = XTAG_GetFilterByType(filter_type, &filter);
	}
	if (stat == X_OK) {
		stat = XTAG_DB_Filter_Sort (*xtag_list_handle, filter, sort );
	}
	
	/* If there was an error after opening the ppvman view. */
	if ((stat != X_OK) && (open_stat == X_OK)) {
		XTAG_Close(*xtag_list_handle);
		*xtag_list_handle = XTAG_VIEW_HANDLE_ILLEGAL;
	}

	return (stat);
}

/*------------------------------------------------------------------------------------------------*/

PUBFUNC XSTATUS XTAG_Close(_in_ XTAG_VIEW_HANDLE xtag_list_handle)
{
	XDEBUG_DEFINE_FUNC(XTAG_Close)
	XSTATUS stat = X_OK;
	XSTATUS	lock_stat = X_ERROR;
	XUSHORT xindex = (XUSHORT)ILLEGAL_INDEX;

	stat = PSC_GetFatalError();
	
	if (stat==X_OK){
		if (xtag_list_handle == XTAG_VIEW_HANDLE_ILLEGAL){
			stat=XTAG_ERR_INVALID_VIEW_HANDLE;
		}
	}
	  if (stat == X_OK){
        lock_stat = XTAG_Lock (xtag_list_handle);
	}
    if ((lock_stat != X_OK) && (stat == X_OK)){
        stat = lock_stat;
	}
	if(stat== X_OK)
		stat = XTAG_freeclosedlist(xtag_list_handle);
	
	if(stat == X_OK)
	{
		stat = XTAG_DB_GetIndex(xtag_list_handle,&xindex);
	}
	if(stat == X_OK)
	{
		XtagFreeList[xindex] = XFALSE;
		stat = XTAG_DB_CursorRemove(xtag_list_handle);
		XDEBUG_HIGH_REPORT_1(0u,"close XTAG_DB_CursorRemove %d",stat);
	}
	
	if (lock_stat == X_OK){
		lock_stat = XTAG_UnLock(xtag_list_handle) ;
	 }
	
	if ((lock_stat != X_OK) && (stat == X_OK)){
		stat = lock_stat;
	 }
	return stat;
}

/*---------------------------------------------------------------------------*/


PRVFUNC XSTATUS XTAG_freeclosedlist(_in_ XTAG_VIEW_HANDLE xtag_list_handle)
{

    XDEBUG_DEFINE_FUNC(XTAG_freeclosedlist)
    XSTATUS stat = X_OK;
    XLONG xindex = -1;
    XSTATUS lock_stat = X_ERROR; /*catalog lock*/
	XTAG_OBJ* this;							/*this object*/


	this=XTAG_GetThis ();
    /*lock signup*/
    if (stat == X_OK){
        lock_stat = XTAG_Lock (this->Dbclient);
	}
    if ((lock_stat != X_OK) && (stat == X_OK)){
        stat = lock_stat;
	}
    /*find xindex of list*/
    if (stat == X_OK) {
        stat = XTAG_findListIndex(xtag_list_handle, &xindex);
    }
/*release list*/
    if (stat == X_OK) {
        open_xtagLists[xindex].xtag_list_handle = XTAG_VIEW_HANDLE_ILLEGAL;
    }
    /*unlock signup*/
    if (lock_stat == X_OK){
        lock_stat = XTAG_UnLock (this->Dbclient);
	}
    if ((lock_stat != X_OK) && (stat == X_OK)){
        stat = lock_stat;
	}

    return stat;
}


/*---------------------------------------------------------------------------*/


PRVFUNC XSTATUS XTAG_findListIndex(_in_ XTAG_VIEW_HANDLE xtag_list_handle,
										 _out_ XLONG *xindex )
{
    XDEBUG_DEFINE_FUNC(XTAG_findListIndex)
    XLONG i = -1;
    XSTATUS stat = X_OK;

    if (stat == X_OK) {
        for ( i = 0; i < XTAG_DB_MAX_INDEXES;i++) {
            if (open_xtagLists[i].xtag_list_handle == xtag_list_handle) {
                break;
            }
        }
    }

    if ((i >= XTAG_DB_MAX_INDEXES) && (stat == X_OK)) {
        stat = XTAG_ERR_MAX_VIEWS;
    }

    if (stat == X_OK) {
        *xindex = i;
    }
    return stat;

}

/*----------------------------------------------------------------------------------------*/


PRVFUNC XSTATUS XTAG_storeNewList(_in_ XTAG_VIEW_HANDLE xtag_list_handle,
										_in_ XUCHAR *name)
{
	XDEBUG_DEFINE_FUNC(XTAG_storeNewList)
	XLONG xindex = -1;
    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XTAG_OBJ* this;	
	this = XTAG_GetThis();
	if (stat == X_OK) {
        lock_stat = XTAG_Lock (this->Dbclient);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
        stat = lock_stat;
    }
	
	if (stat == X_OK) {
        for ( xindex = 0; xindex < XTAG_DB_MAX_INDEXES;xindex++) {
            if (open_xtagLists[xindex].xtag_list_handle == XTAG_VIEW_HANDLE_ILLEGAL) {
                open_xtagLists[xindex].xtag_list_handle = xtag_list_handle;
				strncpy((char *)open_xtagLists[xindex].name, (char *)name, XTAG_LIST_MAX_NAME_SIZE);
				open_xtagLists[xindex].name[XTAG_LIST_MAX_NAME_SIZE - 1] = 0;
                break;
            }
        }
    }
	
	if (lock_stat == X_OK)
		  lock_stat = XTAG_UnLock(this->Dbclient);
	  if ((lock_stat != X_OK) && (stat == X_OK))
		  stat = lock_stat;
	  
	 if ((xindex >= XTAG_DB_MAX_INDEXES) && (stat == X_OK)) {
        stat = X_ERROR;
    }
	return stat;
}


/*---------------------------------------------------------------------------*/
PKGFUNC XTAG_OBJ* XTAG_GetThis (void)
{
             //XDEBUG_DEFINE_FUNC(XTAG_GetThis)
	return (&xtag_this);
}
/*-----------------------------------------------------------------------------*/

PRVFUNC XSTATUS XTAG_Prepare (void)
{
	XDEBUG_DEFINE_FUNC(XTAG_Prepare)

	XSTATUS stat = X_OK;   /* function return status */
	int i;
	XTAG_OBJ* this;
	this = XTAG_GetThis();

	if (stat==X_OK){
		/* initialize catalog list */
		for (i = 0;i < XTAG_DB_MAX_INDEXES;i++) {
			open_xtagLists[i].xtag_list_handle = XTAG_VIEW_HANDLE_ILLEGAL;
			XtagFreeList[i] = XFALSE;
		}
	}

	
	if (stat == X_OK){
			stat = XTAG_DB_Prepare();
			XDEBUG_HIGH_REPORT_1(0u," XTAG_DB_Prepare return %d ",stat);
		}
	return stat;
}

PKGFUNC XSTATUS XTAG_SchemaChange(void)
{
	XDEBUG_DEFINE_FUNC(XTAG_SchemaChange)
	XSTATUS stat = X_OK;
	XULONG      old_version  = 0;
	XTAG_OBJ *this;		/*this object*/

	this = XTAG_GetThis();
	if(stat == X_OK)
		stat = XCLIENT_GetPropNumber(this->Xtag_ClientID, E_XCLIENT_PROP_VERSION, &old_version);
	XDEBUG_LOW_REPORT_2(0u,"Xtag old schema version stat %d old_version %d",stat,old_version);
	
	XDEBUG_LOW_REPORT_3(0u, "old:%d,new:%d,0x%x\n",old_version,XTAG_DB_VERSION,stat);
	
	if((stat == X_OK) && (old_version!=XTAG_DB_VERSION)){
		stat = MOR_SchemaChange(XTAG_DB_VERSION,old_version);
		
		if (stat == X_OK){
		stat = XCLIENT_SetPropNumber(this->Xtag_ClientID, E_XCLIENT_PROP_VERSION, XTAG_DB_VERSION);
		}
	}
	return stat;
}

PRVFUNC XSTATUS MOR_SchemaChange (_in_ XULONG new_version,_in_ XULONG old_version)
{
	XDEBUG_DEFINE_FUNC(MOR_SchemaChange)
	XSTATUS stat = X_OK;
	return stat;	
}

PRVFUNC XSTATUS XTAG_GetPropNumberInternal(_in_  XTAG_VIEW_HANDLE     tag_list_handle, _in_  XTAG_TAG_HANDLE tag_handle, _in_  E_XTAG_PROP prop_num, _out_ XULONG *pVal)
{
	XDEBUG_DEFINE_FUNC(XTAG_GetPropNumberInternal)
	XSTATUS stat = X_OK;
	XSTATUS status = X_OK;
	E_XTAG_INTERNAL_PROP tag_intern_prop;
	XUCHAR bit = XTAG_ILLEGAL_BOOL_BIT;
	XUSHORT			prop_size = 0;
	XDB_PROP_FLAGS	prop_flags = (XDB_PROP_FLAGS)0;
	XSTATUS lock_stat=X_ERROR;
	
	if (stat==X_OK){
		lock_stat=XTAG_Lock (tag_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if(stat == X_OK){
	stat = XTAG_ConvertProperty(prop_num,&tag_intern_prop,&bit);
	}
	if(stat == X_OK){
		stat= XTAG_DB_SetHandle(tag_list_handle, tag_handle);
	}
	if (stat==X_OK){
		stat=_XDB_GetSetNumProp (tag_list_handle,(XUCHAR) tag_intern_prop,0,pVal,XFALSE);
	}
	if(stat == XSTATUS_NOT_INITIALIZED)
	{
	    if (status == X_OK) {
			status = XDB_GetPropInfo(tag_list_handle, tag_intern_prop, &prop_size, &prop_flags);
		}

		XDEBUG_ASSERT(status == X_OK);

		if (status == X_OK) {
			if ((XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_CHAR)||
					(XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_UCHAR)){
				*((XUCHAR*)pVal) = (XUCHAR)0;
			}
			if ((XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_SHORT)||
					(XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_USHORT)){
				*((XUSHORT*)pVal) = (XUSHORT)0;
			}
			if ((XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_LONG)||
					(XDB_PROP_FLAGS_BASE_TYPE(prop_flags) == XDB_PROP_ULONG)){
				*pVal = 0;
			}

			XDEBUG_HIGH_REPORT_1(0u,"property = %d not initialized", tag_intern_prop);
			stat = X_OK;

		}
	}
	if (lock_stat==X_OK){
		lock_stat=XTAG_UnLock (tag_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat !=X_OK){
		XDEBUG_LOW_REPORT_3(0u, "[%d]prop:%d,stat:0x%x\n",tag_handle,prop_num,stat);
	}
	return (stat);	
}
PRVFUNC XSTATUS XTAG_SetPropNumberInternal(_in_  XTAG_VIEW_HANDLE tag_list_handle, _in_  XTAG_TAG_HANDLE tag_handle, _in_  E_XTAG_PROP prop_num, _in_ XULONG pVal,_in_ XBOOL do_commit)
{
	XDEBUG_DEFINE_FUNC(XTAG_SetPropNumberInternal)
	XSTATUS stat = X_OK;
	E_XTAG_INTERNAL_PROP tag_intern_prop;
	XUCHAR bit = XTAG_ILLEGAL_BOOL_BIT;
	XSTATUS lock_stat=X_ERROR;
	
	if (stat==X_OK){
		lock_stat=XTAG_Lock (tag_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if(stat == X_OK){
	stat = XTAG_ConvertProperty(prop_num,&tag_intern_prop,&bit);
	}
	if(stat == X_OK){
	stat = XTAG_DB_SetHandle(tag_list_handle, tag_handle);
	}
	if(stat == X_OK){
	stat = _XDB_GetSetNumProp(tag_list_handle, (XULONG)tag_intern_prop, 0, &pVal, XTRUE);
	}

	if((stat == X_OK)&&(do_commit == XTRUE)){
		stat = XTAG_DB_Clever_Refresh (tag_list_handle,tag_handle);
	}
	if(stat == X_OK)
		stat = XTAG_NotifyPropertyChanged(tag_list_handle,tag_handle,prop_num);
	
	if (lock_stat==X_OK){
		lock_stat=XTAG_UnLock (tag_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat !=X_OK){
		XDEBUG_LOW_REPORT_3(0u, "[%d]prop:%d,stat:0x%x\n",tag_handle,prop_num,stat);
	}
	return stat;
}

PRVFUNC XSTATUS XTAG_SetPropBoolInternal(_in_ XTAG_VIEW_HANDLE tag_list_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop_num, _in_ XBOOL pVal,_in_ XBOOL do_commit)
{
	XDEBUG_DEFINE_FUNC(XTAG_SetPropBoolInternal)
	XSTATUS stat = X_OK;
	E_XTAG_INTERNAL_PROP tag_intern_prop;
	XUCHAR bit = XTAG_ILLEGAL_BOOL_BIT;
	XULONG	bitval;
	XSTATUS lock_stat=X_ERROR;

	if (stat==X_OK){
			lock_stat=XTAG_Lock (tag_list_handle);
		}
		if ((lock_stat!=X_OK)&&(stat==X_OK)){
			stat=lock_stat;
		}
	if(stat == X_OK){
	stat = XTAG_ConvertProperty(prop_num,&tag_intern_prop,&bit);
	}
	if (stat == X_OK)
	{
		stat = XTAG_DB_SetHandle(tag_list_handle, tag_handle);
		
	}
	if(stat == X_OK){
		stat = XDB_GetSetNumProp(tag_list_handle, (XULONG)tag_intern_prop, 0, &bitval, XFALSE);
	}
	if (stat == X_OK)
	{
		if (pVal == XTRUE)
		{
			X_SET_BIT(bitval,bit)
		}
		else
		{
			X_CLR_BIT(bitval,bit)
		}
		stat = XDB_GetSetNumProp(tag_list_handle, tag_intern_prop, 0, &bitval, XTRUE);
	}
	if((stat == X_OK)&&(do_commit == XTRUE)){
		stat = XTAG_DB_Clever_Refresh (tag_list_handle,tag_handle);
	}
	
	if(stat == X_OK)
		stat = XTAG_NotifyPropertyChanged(tag_list_handle,tag_handle,prop_num);
	
	if (lock_stat==X_OK){
		lock_stat=XTAG_UnLock (tag_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}

	return (stat);

}
PRVFUNC XSTATUS XTAG_GetPropBoolInternal(_in_ XTAG_VIEW_HANDLE tag_list_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop_num, _out_ XBOOL *pVal)
{
	XDEBUG_DEFINE_FUNC(XTAG_GetPropBoolInternal)
	XSTATUS stat = X_OK;
	E_XTAG_INTERNAL_PROP tag_intern_prop;
	XUCHAR bit = XTAG_ILLEGAL_BOOL_BIT;
	XULONG	bitval;
	
	if(stat == X_OK){
	stat = XTAG_ConvertProperty(prop_num,&tag_intern_prop,&bit);
	}
	if (stat == X_OK)
	{
		stat = XTAG_DB_SetHandle(tag_list_handle, tag_handle);
	}
	if(stat == X_OK){
		stat = XDB_GetSetNumProp(tag_list_handle, (XUCHAR)tag_intern_prop, 0, &bitval, XFALSE);
	}
	
	if (stat == X_OK)
		{
			*pVal= (XBOOL)X_IS_BIT_SET(bitval,bit);
		}
	if (stat == XSTATUS_NOT_INITIALIZED){

		*pVal = XFALSE;

		XDEBUG_HIGH_REPORT_1(0u,"property = %d not initialized", tag_intern_prop);
		stat = X_OK;
	}
	return stat;
}

PRVFUNC XSTATUS XTAG_PropogateLock(_in_ XTAG_VIEW_HANDLE tag_list_handle, _in_ XTAG_TAG_HANDLE tag_handle)
{
	XDEBUG_DEFINE_FUNC(XTAG_PropogateLock)
	XSTATUS stat = X_OK;
	XULONG num_items;
	//XUSHORT lock_count =0;
	XULONG i=0;
	XTAG_OBJ* this;
	XPROGHANDLE prog_handle;
	XPROGHANDLE refresh_prog_handle;
	XI64 prevval;
	XBOOL is_set = XFALSE;
	XSTATUS cat_lock_stat = X_ERROR;
	XSTATUS tag_lock_stat = X_ERROR;
	
	this = XTAG_GetThis();
	if (stat ==	X_OK) {
        cat_lock_stat =	XCATALOG_Lock (this->psc_cat_handle);
       	stat = cat_lock_stat;
   	 }
		 
	if (stat == X_OK){
        tag_lock_stat = XTAG_Lock (tag_list_handle);
		stat = tag_lock_stat;
	}
	XDEBUG_HIGH_REPORT_0(0u,"Lock the events inside the folder");
	if(stat == X_OK)
		stat = XCATALOG_GetNumItems(this->psc_cat_handle, &num_items);
	
	for(i=0;i<num_items;i++){
		if(stat == X_OK){		
			stat = XCATALOG_GetItem (this->psc_cat_handle, &prog_handle, i);
			}
		if(stat == X_OK){
		
			stat = XCATALOG_GetPropXI64(this->psc_cat_handle, prog_handle, E_XCATALOG_PROP_TAG_INFO, &prevval);
		}
		if(stat == X_OK){		
			XTAG_IsSet(&prevval,tag_handle,&is_set);
			
		}
		if((stat == X_OK)&&(is_set == XTRUE)){
			
			stat = CATALOG_SetPropBooleanInternal(this->psc_cat_handle,prog_handle,E_XCATALOG_PROP_KEEP,XTRUE,XTRUE);
			refresh_prog_handle = prog_handle;
			XDEBUG_HIGH_REPORT_1(0u,"Lock is set ture for proghandle %d",prog_handle);
		}
		
	}

	//if(stat == X_OK){
	//	stat = CATALOG_CommitItem(this->psc_cat_handle,refresh_prog_handle,E_COMMIT_CHANGE_SORT);
	//}
	
	if (tag_lock_stat == X_OK){
	    tag_lock_stat = XTAG_UnLock (tag_list_handle);
	}
	if ((tag_lock_stat != X_OK) && (stat == X_OK)){
	    stat = tag_lock_stat;
	}
	if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock	(this->psc_cat_handle);
    if ((cat_lock_stat != X_OK)	&& (stat ==	X_OK))
        stat = cat_lock_stat;
	return stat;
}

PRVFUNC XSTATUS XTAG_PropogateUnLock(_in_ XTAG_VIEW_HANDLE tag_list_handle, _in_ XTAG_TAG_HANDLE tag_handle)
{
	XDEBUG_DEFINE_FUNC(XTAG_PropogateUnLock)
	XSTATUS stat = X_OK;
	XULONG num_items;
	XULONG i=0;
	XTAG_OBJ* this;
	XPROGHANDLE prog_handle;
	XI64 prevval;
	XBOOL is_set = XFALSE;
	XSTATUS cat_lock_stat = X_ERROR;
	XSTATUS tag_lock_stat = X_ERROR;
	XPROGHANDLE refresh_prog_handle;
	
	this = XTAG_GetThis();
	if (stat ==	X_OK) {
        cat_lock_stat =	XCATALOG_Lock (this->psc_cat_handle);
       	stat = cat_lock_stat;
   	 }
		 
	if (stat == X_OK){
        tag_lock_stat = XTAG_Lock (tag_list_handle);
		stat = tag_lock_stat;
	}
	if(stat == X_OK)
		stat = XCATALOG_GetNumItems(this->psc_cat_handle, &num_items);
	XDEBUG_HIGH_REPORT_0(0u,"UnLock the events inside the folder");
	for(i=0;i<num_items;i++){
		if(stat == X_OK)
			stat = XCATALOG_GetItem (this->psc_cat_handle, &prog_handle, i);
		
		if(stat == X_OK)
			stat = XCATALOG_GetPropXI64(this->psc_cat_handle, prog_handle, E_XCATALOG_PROP_TAG_INFO, &prevval);

		if(stat == X_OK)
			XTAG_IsSet(&prevval,tag_handle,&is_set);
		if((stat == X_OK)&&(is_set == XTRUE)){
			stat = CATALOG_SetPropBooleanInternal(this->psc_cat_handle,prog_handle,E_XCATALOG_PROP_KEEP,XFALSE,XTRUE);
			refresh_prog_handle = prog_handle;
			XDEBUG_HIGH_REPORT_1(0u,"Lock is set FALSE for proghandle %d",prog_handle);
		}
			
	}
	//if(stat == X_OK){
	//	stat = CATALOG_CommitItem(this->psc_cat_handle,refresh_prog_handle,E_COMMIT_CHANGE_SORT);
	//}
	
	if (tag_lock_stat == X_OK){
	    tag_lock_stat = XTAG_UnLock (tag_list_handle);
	}
	if ((tag_lock_stat != X_OK) && (stat == X_OK)){
	    stat = tag_lock_stat;
	}
	if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock	(this->psc_cat_handle);
    if ((cat_lock_stat != X_OK)	&& (stat ==	X_OK))
        stat = cat_lock_stat;
	return stat;

}

PUBFUNC XSTATUS XTAG_HasLockEvents(_in_ XTAG_VIEW_HANDLE tag_list_handle, _in_ XTAG_TAG_HANDLE tag_handle, _out_ XBOOL *has_locked_event)
{
	XDEBUG_DEFINE_FUNC(XTAG_HasLockEvents)
	XSTATUS stat = X_OK;
	XULONG num_items;
	XULONG i=0;
	XTAG_OBJ* this;
	XPROGHANDLE prog_handle;
	XI64 prevval;
	XBOOL is_set = XFALSE;
	XBOOL is_keep = XFALSE;
	XSTATUS cat_lock_stat = X_ERROR;
	XSTATUS tag_lock_stat = X_ERROR;
	*has_locked_event = XFALSE;
	
	this = XTAG_GetThis();
	if (stat ==	X_OK) {
        cat_lock_stat =	XCATALOG_Lock (this->psc_cat_handle);
       	stat = cat_lock_stat;
   	 }
		 
	if (stat == X_OK){
        tag_lock_stat = XTAG_Lock (tag_list_handle);
		stat = tag_lock_stat;
	}
	if(stat == X_OK)
		stat = XCATALOG_GetNumItems(this->psc_cat_handle, &num_items);
	for(i=0;i<num_items;i++){
	
		if(stat == X_OK)
			stat = XCATALOG_GetItem (this->psc_cat_handle, &prog_handle, i);
		
		if(stat == X_OK)
			stat = XCATALOG_GetPropXI64(this->psc_cat_handle, prog_handle, E_XCATALOG_PROP_TAG_INFO, &prevval);

		if(stat == X_OK)
			XTAG_IsSet(&prevval,tag_handle,&is_set);	
			if((stat == X_OK)&&(is_set == XTRUE)){
				stat = XCATALOG_GetPropBool(this->psc_cat_handle, prog_handle, E_XCATALOG_PROP_KEEP,&is_keep);
				if((stat == X_OK) && (is_keep == XTRUE)){
					*has_locked_event = XTRUE;
					break;
				}
			}
	}
	
	XDEBUG_HIGH_REPORT_1(0u,"Has locked events in the folder %d",*has_locked_event);
	
	if (tag_lock_stat == X_OK){
	    tag_lock_stat = XTAG_UnLock (tag_list_handle);
	}
	if ((tag_lock_stat != X_OK) && (stat == X_OK)){
	    stat = tag_lock_stat;
	}
	if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock	(this->psc_cat_handle);
    if ((cat_lock_stat != X_OK)	&& (stat ==	X_OK))
        stat = cat_lock_stat;
	return stat;
}

PRVFUNC XSTATUS XTAG_SetPropStringInternal(_in_ XTAG_VIEW_HANDLE	tag_list_handle,_in_ XTAG_TAG_HANDLE tag_handle,_in_ E_XTAG_PROP prop_num,_in_ XSTRING str,_in_ XBOOL do_commit)
{
	XDEBUG_DEFINE_FUNC(XTAG_SetPropStringInternal)
	XSTATUS stat=X_OK;
	E_XTAG_INTERNAL_PROP tag_intern_prop;
	XUCHAR bit = XTAG_ILLEGAL_BOOL_BIT;
	XSTATUS lock_stat=X_ERROR;
	
	if (stat==X_OK){
		lock_stat=XTAG_Lock (tag_list_handle);
		
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}	
	if(stat == X_OK){
	stat = XTAG_ConvertProperty(prop_num,&tag_intern_prop,&bit);
	}
	if (stat==X_OK){
		stat=XTAG_DB_SetHandle (tag_list_handle,tag_handle);
	}
	if (stat==X_OK){
		stat=XDB_GetSetStringProp (tag_list_handle,(XULONG) tag_intern_prop, (XCHAR *)str, XTRUE);
	}
	if((stat == X_OK)&&(do_commit == XTRUE)){
		stat = XTAG_DB_Clever_Refresh (tag_list_handle,tag_handle);
	}

	if(stat == X_OK)
		stat = XTAG_NotifyPropertyChanged(tag_list_handle,tag_handle,prop_num);
	
	if (lock_stat==X_OK){
		lock_stat=XTAG_UnLock (tag_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	return stat;
}
PRVFUNC XSTATUS XTAG_GetPropStringInternal(_in_ XTAG_VIEW_HANDLE	tag_list_handle,_in_ XTAG_TAG_HANDLE tag_handle,_in_ E_XTAG_PROP prop_num,_in_ XSTRING str)
{
	XDEBUG_DEFINE_FUNC(XTAG_GetPropStringInternal)
	XSTATUS stat=X_OK;
	E_XTAG_INTERNAL_PROP tag_intern_prop;
	XUCHAR bit = XTAG_ILLEGAL_BOOL_BIT;

	if(stat == X_OK){
	stat = XTAG_ConvertProperty(prop_num,&tag_intern_prop,&bit);
	}
	if (stat==X_OK){
		stat=XTAG_DB_SetHandle (tag_list_handle,tag_handle);
	}
	if (stat==X_OK){
		stat=XDB_GetSetStringProp (tag_list_handle,(XUCHAR) tag_intern_prop, (XCHAR*)str, XFALSE);
	}
	return stat;
}

PUBFUNC XSTATUS XTAG_SetPropDataInternal(_in_  XTAG_VIEW_HANDLE	tag_list_handle,_in_ XTAG_TAG_HANDLE tag_handle, _in_  E_XTAG_PROP prop_num, _in_ XDATA *pVal,_in_ XBOOL do_commit)
{
	XDEBUG_DEFINE_FUNC(XTAG_SetPropDataInternal)
	XSTATUS stat=X_OK;
	E_XTAG_INTERNAL_PROP tag_intern_prop;
	XUCHAR bit = XTAG_ILLEGAL_BOOL_BIT;
	XSTATUS lock_stat=X_ERROR;
	XUSHORT prop_max_len = 0;
	  
	if (stat==X_OK){
		lock_stat=XTAG_Lock (tag_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if(stat == X_OK){
		stat = XTAG_ConvertProperty(prop_num,&tag_intern_prop,&bit);
	}

	if(stat == X_OK){
		
		stat = XTAG_DB_GetPropLen(tag_list_handle,tag_intern_prop,&prop_max_len);
		
		if(pVal->length > prop_max_len)
		{
        	stat = XSTATUS_PARAM_ERROR;
		}

	}
	if (stat==X_OK){
		stat=XTAG_DB_SetHandle (tag_list_handle,tag_handle);
	}
	if (stat==X_OK){
		stat=XDB_GetSetProp (tag_list_handle,(XUCHAR) tag_intern_prop,0,(XCHAR *)pVal->data,pVal->length,XTRUE);
	}
	if((stat == X_OK)&&(do_commit == XTRUE)){
		stat = XTAG_DB_Clever_Refresh (tag_list_handle,tag_handle);
	}
	if(stat == X_OK)
		stat = XTAG_NotifyPropertyChanged(tag_list_handle,tag_handle,prop_num);
	
	if (lock_stat==X_OK){
		lock_stat=XTAG_UnLock (tag_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	return stat;
}
PUBFUNC XSTATUS XTAG_GetPropDataInternal(_in_  XTAG_VIEW_HANDLE	tag_list_handle,_in_ XTAG_TAG_HANDLE tag_handle, _in_  E_XTAG_PROP prop_num, _in_ XDATA *pVal)
{
	XDEBUG_DEFINE_FUNC(XTAG_GetPropDataInternal)
	XSTATUS stat=X_OK;
	E_XTAG_INTERNAL_PROP tag_intern_prop;
	XUCHAR bit = XTAG_ILLEGAL_BOOL_BIT;
	
	stat = PSC_GetFatalError();
	
	if ((stat == X_OK) && (tag_list_handle == XTAG_VIEW_HANDLE_ILLEGAL)) {
		stat = XTAG_ERR_INVALID_VIEW_HANDLE;
	}
	if(stat == X_OK){
		stat = XTAG_ConvertProperty(prop_num,&tag_intern_prop,&bit);
	}
	if (stat==X_OK){
		stat=XTAG_DB_SetHandle (tag_list_handle,tag_handle);
	}
	if (stat==X_OK){
		stat=XDB_GetSetProp (tag_list_handle,(XUCHAR) tag_intern_prop,0,(XCHAR *)pVal->data,pVal->length,XFALSE);
	}
	return stat;
}

PUBFUNC XSTATUS XTAG_GetPropNumberShort(_in_ XTAG_VIEW_HANDLE tag_list_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, XUSHORT *propval _out_)
{
	XDEBUG_DEFINE_FUNC(XTAG_GetPropNumberShort)
	XSTATUS stat = X_OK;
	
	stat = PSC_GetFatalError();
	
	if ((stat == X_OK) && (tag_list_handle == XTAG_VIEW_HANDLE_ILLEGAL)) {
		stat = XTAG_ERR_INVALID_VIEW_HANDLE;
	}
	
	if (stat==X_OK){
		stat=XTAG_GetPropNumberInternal (tag_list_handle,tag_handle,prop,(XULONG*)propval);
	}

	return stat;
}
PUBFUNC XSTATUS XTAG_SetPropNumberShort(_in_ XTAG_VIEW_HANDLE tag_list_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, _in_ XUSHORT propval)
{
	XDEBUG_DEFINE_FUNC(XTAG_SetPropNumberShort)
	XSTATUS stat = X_OK;
	XMSG msg;
	
	stat = PSC_GetFatalError();
		
	if ((stat == X_OK) && (tag_list_handle == XTAG_VIEW_HANDLE_ILLEGAL)) {
		stat = XTAG_ERR_INVALID_VIEW_HANDLE;
	}
	if(stat == X_OK){
		stat = XTAG_SetPropNumberInternal(tag_list_handle,tag_handle,prop,(XULONG)propval,XTRUE);
	}
	if((stat == X_OK)&&(prop == E_XTAG_PROP_AUTOTAG_CRITERIA)){
		stat = XTAG_SetPropNumberShort(tag_list_handle,tag_handle,E_XTAG_PROP_AUTOTAG_PREV_BOOKINGS,(XUSHORT)AUTOTAG_PREV_BOOK_STARTED);
		if(stat == X_OK){
			msg.XCLASS= XPUSHSEQ_NOTIFY_CLASS;
			msg.XTYPE = E_XTAG_MSG_TYPE_CHECK_NEXT;
			stat=XPUSHSEQ_Notify (&msg);
			XDEBUG_LOW_REPORT_1(0u,"Set auto tag criteria for taghandle %d",tag_handle);
		}
	}
	return stat;
}
PUBFUNC XSTATUS XTAG_GetPropNumberLong(_in_ XTAG_VIEW_HANDLE tag_list_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, XULONG *propval _out_)
{
	XDEBUG_DEFINE_FUNC(XTAG_GetPropNumberLong)
	XSTATUS stat = X_OK;
	
	stat = PSC_GetFatalError();
	
	if ((stat == X_OK) && (tag_list_handle == XTAG_VIEW_HANDLE_ILLEGAL)) {
		stat = XTAG_ERR_INVALID_VIEW_HANDLE;
	}
	if (stat==X_OK){
		stat=XTAG_GetPropNumberInternal (tag_list_handle,tag_handle,prop, propval);
	}

	return stat;
}
PUBFUNC XSTATUS XTAG_SetPropNumberLong(_in_ XTAG_VIEW_HANDLE tag_list_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop,_in_ XULONG propval)
{
	XDEBUG_DEFINE_FUNC(XTAG_SetPropNumberLong)
	XSTATUS stat = X_OK;
	XMSG msg;
	
	stat = PSC_GetFatalError();
	
	if ((stat == X_OK) && (tag_list_handle == XTAG_VIEW_HANDLE_ILLEGAL)) {
		stat = XTAG_ERR_INVALID_VIEW_HANDLE;
	}
	if(stat == X_OK){
		stat = XTAG_SetPropNumberInternal(tag_list_handle,tag_handle,prop,propval,XTRUE);
		
	}
	if((stat == X_OK)&&(prop == E_XTAG_PROP_AUTOTAG_GENRE)){
		stat = XTAG_SetPropNumberShort(tag_list_handle,tag_handle,E_XTAG_PROP_AUTOTAG_PREV_BOOKINGS,(XUSHORT)AUTOTAG_PREV_BOOK_STARTED);
		if(stat == X_OK){
			msg.XCLASS= XPUSHSEQ_NOTIFY_CLASS;
			msg.XTYPE = E_XTAG_MSG_TYPE_CHECK_NEXT;
			stat=XPUSHSEQ_Notify (&msg);
		}
	}
	return stat;
}
PUBFUNC XSTATUS XTAG_SetPropBool(_in_ XTAG_VIEW_HANDLE tag_list_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, _in_ XBOOL propval)
{
	XDEBUG_DEFINE_FUNC(XTAG_SetPropBool)
	XSTATUS stat=X_OK;
	XMSG msg;

		stat = PSC_GetFatalError();
		
		if ((stat == X_OK) && (tag_list_handle == XTAG_VIEW_HANDLE_ILLEGAL)) {
				stat = XTAG_ERR_INVALID_VIEW_HANDLE;
			}
	
		if (stat==X_OK){
			stat=XTAG_SetPropBoolInternal (tag_list_handle,tag_handle,prop,propval,XTRUE);
		}
		if((stat == X_OK)&&(prop == E_XTAG_PROP_AUTOTAG_ENABLED)&&(propval == XTRUE)){
			stat = XTAG_SetPropNumberShort(tag_list_handle,tag_handle,E_XTAG_PROP_AUTOTAG_PREV_BOOKINGS,(XUSHORT)AUTOTAG_PREV_BOOK_STARTED);
			if(stat == X_OK){
				msg.XCLASS= XPUSHSEQ_NOTIFY_CLASS;
				msg.XTYPE = E_XTAG_MSG_TYPE_CHECK_NEXT;
				stat=XPUSHSEQ_Notify (&msg);
				XDEBUG_LOW_REPORT_1(0u,"autotag of previous booking has started tag %d ",tag_handle);
			}
		}
		if((stat == X_OK)&&(prop == E_XTAG_PROP_PROPOGATE_LOCK))
		{
			if(propval == XTRUE){
				XDEBUG_LOW_REPORT_1(0u," propgate lock XTRUE for taghandle %d ",tag_handle);
				stat = XTAG_PropogateLock(tag_list_handle,tag_handle);
			}
			else{
				XDEBUG_LOW_REPORT_1(0u," propgate lock XFALSE for taghandle %d ",tag_handle);
				stat = XTAG_PropogateUnLock(tag_list_handle,tag_handle);
			}
		}
		if (stat !=X_OK){
			XDEBUG_LOW_REPORT_3(0u, "[%d]prop:%d,stat:0x%x\n",tag_list_handle,prop,stat);
		}
		return stat;
}

PUBFUNC XSTATUS XTAG_GetPropBool(_in_ XTAG_VIEW_HANDLE tag_list_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, _out_ XBOOL *propval)
{
	XDEBUG_DEFINE_FUNC(XTAG_GetPropBool)
	XSTATUS stat=X_OK;
	XSTATUS lock_stat=X_ERROR;

	stat = PSC_GetFatalError();
	
	if ((stat == X_OK) && (tag_list_handle == XTAG_VIEW_HANDLE_ILLEGAL)) {
		stat = XTAG_ERR_INVALID_VIEW_HANDLE;
	}
	
	if (stat==X_OK){
		lock_stat=XTAG_Lock (tag_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat==X_OK){
		stat=XTAG_GetPropBoolInternal (tag_list_handle,tag_handle,prop,propval);
	}
	if (lock_stat==X_OK){
		lock_stat=XTAG_UnLock (tag_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat !=X_OK){
		XDEBUG_LOW_REPORT_3(0u, "[%d]prop:%d,stat:0x%x\n",tag_list_handle,prop,stat);
	}
	return stat;
}

PUBFUNC XSTATUS XTAG_SetPropString (_in_ XTAG_VIEW_HANDLE	 tag_list_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, _in_ XSTRING str)
{
	XDEBUG_DEFINE_FUNC(XTAG_SetPropString)
	XSTATUS stat=X_OK;

	stat = PSC_GetFatalError();
		
	if ((stat == X_OK) && (tag_list_handle == XTAG_VIEW_HANDLE_ILLEGAL)) {
		stat = XTAG_ERR_INVALID_VIEW_HANDLE;
	}
	
	if (stat==X_OK){
		stat=XTAG_SetPropStringInternal (tag_list_handle,tag_handle,prop,str,XTRUE);
	}
	
	if (stat !=X_OK){
		XDEBUG_LOW_REPORT_3(0u, "[%d]prop:%d,stat:0x%x\n",tag_list_handle,prop,stat);
	}
	return stat;
}
PUBFUNC XSTATUS XTAG_GetPropString (_in_ XTAG_VIEW_HANDLE	 tag_list_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, _out_ XSTRING str)
{
	XDEBUG_DEFINE_FUNC(XTAG_GetPropString)
	XSTATUS stat=X_OK;
	XSTATUS lock_stat=X_ERROR;

	stat = PSC_GetFatalError();
	
	if ((stat == X_OK) && (tag_list_handle == XTAG_VIEW_HANDLE_ILLEGAL)) {
		stat = XTAG_ERR_INVALID_VIEW_HANDLE;
	}
	
	if (stat==X_OK){
		lock_stat=XTAG_Lock (tag_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat==X_OK){
		stat=XTAG_GetPropStringInternal (tag_list_handle,tag_handle,prop,str);
	}
	if (lock_stat==X_OK){
		lock_stat=XTAG_UnLock (tag_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat !=X_OK){
		XDEBUG_LOW_REPORT_3(0u, "[%d]prop:%d,stat:0x%x\n",tag_list_handle,prop,stat);
	}
	return stat;
}

PUBFUNC XSTATUS XTAG_SetPropData (_in_  XTAG_VIEW_HANDLE	tag_list_handle,_in_ XTAG_TAG_HANDLE tag_handle, _in_  E_XTAG_PROP prop, _in_ XDATA *pVal)
{
	XDEBUG_DEFINE_FUNC(XTAG_SetPropData)
	XSTATUS stat=X_OK;

	stat = PSC_GetFatalError();
		
	if ((stat == X_OK) && (tag_list_handle == XTAG_VIEW_HANDLE_ILLEGAL)) {
		stat = XTAG_ERR_INVALID_VIEW_HANDLE;
	}
	
	if (stat==X_OK){
		stat=XTAG_SetPropDataInternal (tag_list_handle,tag_handle,prop,pVal,XTRUE);
	}
	
	if (stat !=X_OK){
		XDEBUG_LOW_REPORT_3(0u, "[%d]prop:%d,stat:0x%x\n",tag_list_handle,prop,stat);
	}
	return stat;
}
PUBFUNC XSTATUS XTAG_GetPropData (_in_  XTAG_VIEW_HANDLE	tag_list_handle,_in_ XTAG_TAG_HANDLE tag_handle, _in_  E_XTAG_PROP prop, _out_ XDATA *pVal)
{
	XDEBUG_DEFINE_FUNC(XTAG_GetPropData)
	XSTATUS stat=X_OK;
	XSTATUS lock_stat=X_ERROR;

	stat = PSC_GetFatalError();
	if ((stat == X_OK) && (tag_list_handle == XTAG_VIEW_HANDLE_ILLEGAL)) {
		stat = XTAG_ERR_INVALID_VIEW_HANDLE;
	}
	
	if (stat==X_OK){
		lock_stat=XTAG_Lock (tag_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat==X_OK){
		stat=XTAG_GetPropDataInternal (tag_list_handle,tag_handle,prop,pVal);
	}
	if (lock_stat==X_OK){
		lock_stat=XTAG_UnLock (tag_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if (stat !=X_OK){
		XDEBUG_LOW_REPORT_3(0u, "[%d]prop:%d,stat:0x%x\n",tag_list_handle,prop,stat);
	}
	return stat;
}
PUBFUNC XSTATUS XTAG_AddItem(_in_ XTAG_VIEW_HANDLE tag_list_handle, _out_ XTAG_TAG_HANDLE *tag_handle)
{
	XDEBUG_DEFINE_FUNC(XTAG_AddItem)
	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

	if (stat==X_OK){
		if (tag_list_handle == XTAG_VIEW_HANDLE_ILLEGAL){
			stat=XTAG_ERR_INVALID_VIEW_HANDLE;
		}
	}

	if (stat==X_OK){
		lock_stat=XTAG_Lock (tag_list_handle);
	}
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	if(stat == X_OK){
		stat=XTAG_DB_ItemNew (tag_list_handle);
	}
	if(stat == X_OK){
		stat = XTAG_DB_GetHandle(tag_list_handle,tag_handle);
		XDEBUG_LOW_REPORT_2(0u,"XTAG add item handle %d stat %d",*tag_handle,stat);
	}
	if(stat == X_OK)
		stat = XTAG_SetPropBool(tag_list_handle,*tag_handle,E_XTAG_PROP_IS_TEMP,XTRUE);
	
	if(stat == X_OK){
		stat = XTAG_SetDefaultValues(tag_list_handle,*tag_handle);
	}
	if(stat == X_OK)
		stat = XTAG_DB_Clever_Refresh (tag_list_handle,*tag_handle);
	
	if(stat == X_OK)
		stat = XTAG_SetPropBool(tag_list_handle,*tag_handle,E_XTAG_PROP_IS_TEMP,XFALSE);
	
	if(stat == X_OK){
		stat = XCLIENT_NotifyEvent(E_XTAG_NOTIFY_ADDED,
								 *tag_handle,
								 0,
								 XCLIENT_ILLEGAL_ID );
	}
	if(lock_stat == X_OK){
		lock_stat = XTAG_UnLock(tag_list_handle);
	}
	if((lock_stat!=X_OK)&&(stat == X_OK)){
		stat = lock_stat;
	}
	if(stat!=X_OK){
		XDEBUG_LOW_REPORT_2(0u, "Tag creation failed staus %d tag_handle %d",stat,tag_handle);
	}
	return stat;	
}

PRVFUNC XSTATUS XTAG_SetDefaultValues(_in_ XTAG_VIEW_HANDLE tag_list_handle, _in_ XTAG_TAG_HANDLE tag_handle)
{
	XDEBUG_DEFINE_FUNC(XTAG_SetDefaultValues)
	XSTATUS stat = X_OK;
	XTIME   cration_date= {0,0};
	XTIME	deletion_date = {0,0};
	
	if(stat == X_OK){
		stat = XTAG_SetPropStringInternal(tag_list_handle,tag_handle,E_XTAG_PROP_TAGNAME,(XUCHAR *)"",XFALSE);
		
	}
	if(stat == X_OK){
		stat = XTAG_SetPropBoolInternal(tag_list_handle,tag_handle,E_XTAG_PROP_AUTOTAG_ENABLED,XFALSE,XFALSE);
	}
	if(stat == X_OK){
		stat = XTAG_SetPropNumberInternal(tag_list_handle,tag_handle,E_XTAG_PROP_AUTOTAG_CRITERIA,(XULONG)0,XFALSE);
	}
	if(stat==X_OK){
		stat = XTAG_SetPropNumberInternal(tag_list_handle,tag_handle,E_XTAG_PROP_AUTOTAG_GENRE,(XULONG)0,XFALSE);
	}
	if(stat==X_OK){
		stat = XTAG_SetPropBoolInternal(tag_list_handle,tag_handle,E_XTAG_PROP_PROPOGATE_LOCK,XFALSE,XFALSE);
	}
	if(stat==X_OK){
		stat = XTAG_SetPropBoolInternal(tag_list_handle,tag_handle,E_XTAG_PROP_IS_DELETED,XFALSE,XFALSE);
	}
	if(stat==X_OK){
		stat = XTAG_SetPropNumberInternal(tag_list_handle,tag_handle,E_XTAG_PROP_LOCK_COUNT,(XULONG)0,XFALSE);
	}
	if (stat==X_OK){
		stat=TDATE_GetCurrent (&cration_date);
	
		if(stat == X_OK){
		stat = XTAG_SetPropNumberInternal(tag_list_handle,tag_handle,E_XTAG_PROP_CREATION_TIME,cration_date.time,XFALSE);
		}
		else{
		stat = X_OK;
		cration_date.milli=0;
		cration_date.time= XTAG_INVALID_CREATION_TIME;
		stat = XTAG_SetPropNumberInternal(tag_list_handle,tag_handle,E_XTAG_PROP_CREATION_TIME,cration_date.time,XFALSE);
		}
	}
	if(stat == X_OK){
		stat = XTAG_SetPropNumberInternal(tag_list_handle,tag_handle,E_XTAG_PROP_DELETION_TIME,deletion_date.time,XFALSE);
	}
	if(stat == X_OK){
		stat = XTAG_SetPropNumberInternal(tag_list_handle,tag_handle,E_XTAG_PROP_DELETION_STRATEGY,(XULONG)E_XTAG_DELETION_STRATEGY_NONE,XFALSE);
	}
	
	if(stat == X_OK){
		stat = XTAG_SetPropNumberInternal(tag_list_handle,tag_handle,E_XTAG_PROP_DELETION_STAGE,(XULONG)E_XTAG_DELETION_NOT_TRIGGERED,XFALSE);
	}
	if(stat == X_OK){
		stat = XTAG_SetPropNumberInternal(tag_list_handle,tag_handle,E_XTAG_PROP_AUTOTAG_PREV_BOOKINGS,(XULONG)AUTOTAG_PREV_BOOK_NOT_INITIATED,XTRUE);
	}
	return stat;
}
PUBFUNC XSTATUS XTAG_GetNumItems (_in_  XTAG_VIEW_HANDLE	tag_list_handle,_out_ XUSHORT	*pNum)
{
	XDEBUG_DEFINE_FUNC(XTAG_GetNumItems)
	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	*pNum = 0;

	if ((stat == X_OK) && (tag_list_handle == XTAG_VIEW_HANDLE_ILLEGAL)) {
		stat = XTAG_ERR_INVALID_VIEW_HANDLE;
	}
	
	if(stat == X_OK){
		lock_stat = XTAG_Lock(tag_list_handle);
		stat = lock_stat;
	}
	if((lock_stat!= X_OK) && (stat == X_OK))
	{
		stat = lock_stat;
	}
	if(stat == X_OK){
		stat = XTAG_DB_NumItems(tag_list_handle,pNum);
	}
	if (lock_stat==X_OK){
		lock_stat=XTAG_UnLock (tag_list_handle);
	}
	XDEBUG_LOW_REPORT_2(0u,"number of items in the view %d stat %d",*pNum,stat);
	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
	}
	return stat;
}
PUBFUNC XSTATUS XTAG_GetItem(_in_ XTAG_VIEW_HANDLE tag_list_handle, _in_ XUSHORT indx,_out_ XTAG_TAG_HANDLE *tag_handle)
{
	XDEBUG_DEFINE_FUNC(XTAG_GetItem)
	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;

	
	if ((stat == X_OK) && (tag_list_handle == XTAG_VIEW_HANDLE_ILLEGAL)) {
			stat = XTAG_ERR_INVALID_VIEW_HANDLE;
	}
	
	*tag_handle = XTAG_TAG_HANDLE_ILLEGAL;
	if(stat == X_OK){
		lockStat = XTAG_Lock(tag_list_handle);
		stat = lockStat;
	}
	if(stat == X_OK){
		stat = XTAG_DB_Get_Item(tag_list_handle,tag_handle,indx);
	}
	  if (stat != X_OK) {
        *tag_handle = XTAG_TAG_HANDLE_ILLEGAL;
    }
	if(lockStat == X_OK){
		lockStat = XTAG_UnLock(tag_list_handle);
	}
	if((lockStat != X_OK)&&(stat == X_OK)){
		stat = lockStat;
	}

	return stat;
}

PUBFUNC XSTATUS XTAG_FindFirstInternal(_in_ XTAG_VIEW_HANDLE	tag_list_handle,_out_ XTAG_TAG_HANDLE *new_hanle)
{
	XDEBUG_DEFINE_FUNC(XTAG_FindFirstInternal)
	XSTATUS stat = X_OK;
	XUSHORT num_items;

	if ((stat == X_OK) && (tag_list_handle == XTAG_VIEW_HANDLE_ILLEGAL)) {
		stat = XTAG_ERR_INVALID_VIEW_HANDLE;
	}

	if(stat == X_OK){
	stat = XTAG_GetNumItems(tag_list_handle,&num_items);
	}
	if((stat == X_OK)&& (num_items == 0))
	{
		stat = X_ERROR;
	}
	if(stat == X_OK)
	{
		stat = XTAG_DB_First(tag_list_handle);
	}

	if (stat==X_OK){
		stat=XTAG_DB_GetHandle (tag_list_handle,new_hanle);
	}
	return stat;
}

PUBFUNC XSTATUS XTAG_FindNextInternal(_in_ XTAG_VIEW_HANDLE	tag_list_handle, _in_ XTAG_TAG_HANDLE old_handle, _out_ XTAG_TAG_HANDLE *new_handle)
{
	XDEBUG_DEFINE_FUNC(XTAG_FindNextInternal)
	XSTATUS stat = X_OK;
	
	if ((stat == X_OK) && (tag_list_handle == XTAG_VIEW_HANDLE_ILLEGAL)) {
		stat = XTAG_ERR_INVALID_VIEW_HANDLE;
	}
	
	if (stat==X_OK){
		stat=XTAG_DB_SetHandle (tag_list_handle,old_handle);
	}
	if(stat == X_OK){
		stat = XTAG_DB_Next(tag_list_handle);
	}
	if (stat==X_OK){
		stat=XTAG_DB_GetHandle (tag_list_handle,new_handle);
	}
	
	return stat;
}

PUBFUNC XSTATUS XTAG_IsExists (_in_ XTAG_TAG_HANDLE tag_handle,_out_ XBOOL *is_exists)
{
	XDEBUG_DEFINE_FUNC(XTAG_IsExists)
	XSTATUS stat = X_OK;
	XTAG_OBJ* this;

	this = XTAG_GetThis();
	stat = XTAG_DB_IsExists(this->internal_tag_view_handle,tag_handle,is_exists);
	if(stat != X_OK)
	{
		*is_exists = XFALSE;
		stat = X_OK;
	}
	return stat;
}

PUBFUNC XSTATUS XTAG_TagEvent(_in_ XTAG_TAG_HANDLE tag_handle, _in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(XTAG_TagEvent)
	XSTATUS stat = X_OK;
	XBOOL found = XFALSE;
	XBOOL is_locked = XFALSE;
	XTAG_OBJ* this;
	XI64 bitval;
	XSTATUS	cat_lock_stat =	X_ERROR;
	XSTATUS lock_stat = X_ERROR;
	/*No need to check the existance of the tag*/
	this = XTAG_GetThis();
	
	XDEBUG_LOW_REPORT_2(0u,"proghandle %d to be associated %d",prog_handle,tag_handle);
	if (stat == X_OK){
        lock_stat = XTAG_Lock (this->internal_tag_view_handle);
		stat = lock_stat;
	}
	
	if(stat == X_OK)
	{
		stat = XTAG_IsExists(tag_handle,&found);
		XDEBUG_LOW_REPORT_2(0u," XTAG_IsExists stat %d found %d",stat,found);
	}
	if((stat == X_OK) && (found == XFALSE))
	{
		stat = XTAG_ERR_TAG_NOT_FOUND;
	}
	
	
		if (stat ==	X_OK) {
        	cat_lock_stat =	XCATALOG_Lock (cat_handle);
       		stat = cat_lock_stat;
   	 	}
		
		if(stat == X_OK){
			stat = XCATALOG_GetPropXI64(cat_handle, prog_handle, E_XCATALOG_PROP_TAG_INFO, &bitval);
		}
		if(stat == X_OK){
			XTAG_Set(&bitval,tag_handle);
		}
		if(stat == X_OK){
			stat = XCATALOG_SetPropXI64(cat_handle,prog_handle,E_XCATALOG_PROP_TAG_INFO,&bitval);
		}
		if(stat == X_OK){
			stat = XTAG_GetPropBool(this->internal_tag_view_handle,tag_handle,E_XTAG_PROP_PROPOGATE_LOCK,&is_locked);
		}
		
		if((stat == X_OK) && (is_locked)){
			stat = XCATALOG_SetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_KEEP,XTRUE);
		}
		if (cat_lock_stat == X_OK){
            cat_lock_stat = XCATALOG_Unlock	(cat_handle);
			}
		
        if ((cat_lock_stat != X_OK)	&& (stat ==	X_OK))
            stat = cat_lock_stat;
		
	
	if (lock_stat == X_OK){
	    lock_stat = XTAG_UnLock (this->internal_tag_view_handle);
	}
	if ((lock_stat != X_OK) && (stat == X_OK)){
	    stat = lock_stat;
	}
	return stat;
}


PUBFUNC XSTATUS XTAG_TagSelectedEvents(_in_ XTAG_TAG_HANDLE tag_handle, _in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE *prog_handle,_in_  XULONG NoOfEntries)
{
	XDEBUG_DEFINE_FUNC(XTAG_TagSelectedEvents)
	XSTATUS stat = X_OK;
	XULONG i=0;
	XBOOL found = XFALSE;
	XTAG_OBJ* this;
	this = XTAG_GetThis();

	if(stat == X_OK)
	{
		stat = XTAG_IsExists(tag_handle,&found);
		XDEBUG_LOW_REPORT_2(0u," XTAG_IsExists stat %d found %d",stat,found);
	}
	if((stat == X_OK) && (found == XFALSE))
	{
		stat = XTAG_ERR_TAG_NOT_FOUND;
	}
	
	for(i=0;((i<NoOfEntries)&&(stat == X_OK));i++){
		stat = XTAG_TagEvent(tag_handle,cat_handle,prog_handle[i]);
	}
	return stat;
}

PUBFUNC XSTATUS XTAG_UntagEvent(_in_ XTAG_TAG_HANDLE tag_handle, _in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(XTAG_UntagEvent)
	XSTATUS stat = X_OK;
	XBOOL found = XFALSE;
	XBOOL is_locked = XFALSE;
	XBOOL is_associated = XFALSE;
	XTAG_OBJ* this;
	XSTATUS lock_stat = X_ERROR;
	XUSHORT lock_count = 0;
	XI64 bitval;
	
	XI64SetLong(&bitval, 0, 0);
	
	this = XTAG_GetThis();
	if (stat == X_OK){
        lock_stat = XTAG_Lock (this->internal_tag_view_handle);
		stat = lock_stat;
	}
	
	if(stat == X_OK)
	{
		stat = XTAG_IsExists(tag_handle,&found);
		XDEBUG_LOW_REPORT_2(0u," XTAG_IsExists %d found %d \n",stat,found);
	}
	if((stat == X_OK) && (found == XFALSE))
	{
		stat = XTAG_ERR_TAG_NOT_FOUND;
		XDEBUG_LOW_REPORT_1(0u," TAG is not present error %d ",stat);
	}
	if(stat == X_OK)
	{
		stat = XTAG_IsEventAssociated(cat_handle,prog_handle,tag_handle,&is_associated);
		if((stat == X_OK)&&(is_associated == XFALSE))
		stat = XTAG_ERR_INVALID_TAG_HANDLE;
	}
	if(stat == X_OK){
		stat = XCATALOG_GetPropXI64(cat_handle, prog_handle, E_XCATALOG_PROP_TAG_INFO, &bitval);
	}
	if(stat == X_OK){
		XTAG_Reset(&bitval, tag_handle);
	}
	if(stat == X_OK){	
		stat = XCATALOG_SetPropXI64(cat_handle, prog_handle, E_XCATALOG_PROP_TAG_INFO, &bitval);	
	}
	if(stat == X_OK){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_KEEP,&is_locked);
	}

	if((stat == X_OK)&&(is_locked == XTRUE)){
		stat = XTAG_GetPropNumberShort(this->internal_tag_view_handle,tag_handle,E_XTAG_PROP_LOCK_COUNT,&lock_count);

		if(stat == X_OK){
			lock_count--;	
			stat = XTAG_SetPropNumberShort(this->internal_tag_view_handle,tag_handle,E_XTAG_PROP_LOCK_COUNT,lock_count);
		}
	}
	
	if (lock_stat == X_OK){
	    lock_stat = XTAG_UnLock (this->internal_tag_view_handle);
	}
	if ((lock_stat != X_OK) && (stat == X_OK)){
	    stat = lock_stat;
	}
	return stat;
}

PRVFUNC void XTAG_IsSet(_in_ XI64 *bitVal, _in_ XULONG Loc, _out_ XBOOL *is_set)
{
	XDEBUG_DEFINE_FUNC(XTAG_IsSet)
	XI64 temp;
	XLONG	bitval_high,temp_high;
	XULONG  bitval_low,temp_low;
	XI64SetLong(&temp, 0, 1);
	XI64ShiftL(&temp,&temp,Loc);
	XI64GetLong(&temp,&temp_high,&temp_low);
	XI64GetLong(bitVal,&bitval_high,&bitval_low);
	bitval_high &= temp_high;
	bitval_low  &= temp_low;
	if((bitval_high!=0) || (bitval_low!=0))
		*is_set = XTRUE;
	else
		*is_set = XFALSE;
	XDEBUG_LOW_REPORT_2(0u,"Is bit set to %d in the location %d",*is_set,Loc);
}

PRVFUNC void XTAG_Set(_in_ XI64 *bitVal,_in_ XULONG Loc)
{
	XDEBUG_DEFINE_FUNC(XTAG_Set)
	XI64 temp;
	XLONG	bitval_high,temp_high;
	XULONG  bitval_low,temp_low;
	XI64SetLong(&temp, 0, 1);
	XI64ShiftL(&temp,&temp,Loc);
	XI64GetLong(&temp,&temp_high,&temp_low);
	XI64GetLong(bitVal,&bitval_high,&bitval_low);
	XDEBUG_LOW_REPORT_3(0u,"previous bit val low %d high %d loc %d ",bitval_low,bitval_high,Loc);
	bitval_high |= temp_high;
	bitval_low  |= temp_low;
	XI64SetLong(bitVal,bitval_high,bitval_low);
	XDEBUG_LOW_REPORT_3(0u,"final bit val low %d high %d loc %d ",bitval_low,bitval_high,Loc);
}
PRVFUNC void XTAG_Reset(_in_ XI64 *bitVal,_in_ XULONG Loc)
{
	XDEBUG_DEFINE_FUNC(XTAG_Reset)
	XI64 temp;
	XLONG	bitval_high,temp_high;
	XULONG  bitval_low,temp_low;
	XI64SetLong(&temp, 0, 1);
	XI64ShiftL(&temp,&temp,Loc);
	XI64GetLong(&temp,&temp_high,&temp_low);
	XI64GetLong(bitVal,&bitval_high,&bitval_low);	
	XDEBUG_LOW_REPORT_3(0u,"XTAG_Reset previous bit val low %d high %d loc %d",bitval_low,bitval_high,Loc);
	bitval_high = (~(temp_high))& bitval_high;
	bitval_low  = (~(temp_low))& bitval_low;
	XI64SetLong(bitVal,bitval_high,bitval_low);
	
	XDEBUG_LOW_REPORT_3(0u," XTAG_Reset final bit val low %d high %d loc %d ",bitval_low,bitval_high,Loc);
}

PUBFUNC XSTATUS XTAG_UnTagAllEvents(XTAG_VIEW_HANDLE tag_list_handle, XTAG_TAG_HANDLE tag_handle)
{
	XDEBUG_DEFINE_FUNC(XTAG_UnTagAllEvents)
	XSTATUS stat = X_OK;
	XULONG num_items;
	XULONG i=0;
	XTAG_OBJ* this;
	XPROGHANDLE prog_handle;
	XI64 prevval;
	XBOOL is_set = XFALSE;
	XSTATUS cat_lock_stat = X_ERROR;
	XSTATUS tag_lock_stat = X_ERROR;
	XBOOL found = XFALSE;
	
	this = XTAG_GetThis();
	if (stat ==	X_OK) {
        cat_lock_stat =	XCATALOG_Lock (this->psc_cat_handle);
       	stat = cat_lock_stat;
   	 }
	if (stat == X_OK){
        tag_lock_stat = XTAG_Lock (tag_list_handle);
		stat = tag_lock_stat;
	}
	
	if(stat == X_OK)
	{
		stat = XTAG_IsExists(tag_handle,&found);
		XDEBUG_LOW_REPORT_2(0u," XTAG_IsExists %d found %d \n",stat,found);
	}
	if((stat == X_OK) && (found == XFALSE))
	{
		stat = XTAG_ERR_TAG_NOT_FOUND;
		XDEBUG_LOW_REPORT_1(0u," TAG is not present error %d ",stat);
	}
	
	if(stat == X_OK)
		stat = XCATALOG_GetNumItems(this->psc_cat_handle, &num_items);
	
	for(i=0;i<num_items;i++){
		if(stat == X_OK)
			stat = XCATALOG_GetItem (this->psc_cat_handle, &prog_handle, i);
		
		if(stat == X_OK)
			stat = XCATALOG_GetPropXI64(this->psc_cat_handle, prog_handle, E_XCATALOG_PROP_TAG_INFO, &prevval);

		if(stat == X_OK)
			XTAG_IsSet(&prevval,tag_handle,&is_set);
		if((stat == X_OK)&&(is_set))
		{
			XTAG_Reset(&prevval,tag_handle);
			if(stat == X_OK)
			stat = XCATALOG_SetPropXI64(this->psc_cat_handle, prog_handle, E_XCATALOG_PROP_TAG_INFO, &prevval);
		}
	}
	/*commenting this set call as crash is observed in Engiene call this as this property is not used*/
	/*
	if(stat == X_OK)
			stat = XTAG_SetPropNumberShort(tag_list_handle,tag_handle,E_XTAG_PROP_LOCK_COUNT,(XUSHORT)0);
	*/
	if (tag_lock_stat == X_OK){
	    tag_lock_stat = XTAG_UnLock (tag_list_handle);
	}
	if ((tag_lock_stat != X_OK) && (stat == X_OK)){
	    stat = tag_lock_stat;
	}
	if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock	(this->psc_cat_handle);
    if ((cat_lock_stat != X_OK)	&& (stat ==	X_OK))
        stat = cat_lock_stat;
	
	return stat;
}

PRVFUNC XSTATUS XTAG_ConvertProperty(E_XTAG_PROP tagprop,E_XTAG_INTERNAL_PROP* pInfoProp,XUCHAR* pBit)
{
	 XDEBUG_DEFINE_FUNC(XTAG_ConvertProperty)
	*pBit=(XUCHAR)(XTAG_ILLEGAL_BOOL_BIT);
	switch(tagprop)
	{
		XTAG_CONVERT_PROP(E_XTAG_PROP_AUTO_ID,E_XTAG_PROP_INTERNAL_AUTO_ID);
		XTAG_CONVERT_PROP(E_XTAG_PROP_TAGNAME,E_XTAG_PROP_INTERNAL_TAGNAME);
		XTAG_CONVERT_PROP_BIT(E_XTAG_PROP_AUTOTAG_ENABLED,E_XTAG_PROP_INTERNAL_BOOL_PROPERTIES,BIT_PROP_AUTOTAG_ENABLED);
		XTAG_CONVERT_PROP(E_XTAG_PROP_AUTOTAG_CRITERIA,E_XTAG_PROP_INTERNAL_AUTOTAG_CRITERIA);
		XTAG_CONVERT_PROP(E_XTAG_PROP_AUTOTAG_GENRE,E_XTAG_PROP_INTERNAL_AUTOTAG_GENRE);
		XTAG_CONVERT_PROP_BIT(E_XTAG_PROP_PROPOGATE_LOCK,E_XTAG_PROP_INTERNAL_BOOL_PROPERTIES,BIT_PROP_PROPOGATE_LOCK);
		XTAG_CONVERT_PROP(E_XTAG_PROP_CREATION_TIME,E_XTAG_PROP_INTERNAL_CREATE_TIME);
		XTAG_CONVERT_PROP_BIT(E_XTAG_PROP_IS_DELETED,E_XTAG_PROP_INTERNAL_BOOL_PROPERTIES,BIT_PROP_IS_DELETED);
		XTAG_CONVERT_PROP(E_XTAG_PROP_DELETION_STRATEGY,E_XTAG_PROP_INTERNAL_DELETE_STRATEGY);
		XTAG_CONVERT_PROP(E_XTAG_PROP_DELETION_STAGE,E_XTAG_PROP_INTERNAL_DELETE_STAGE);
		XTAG_CONVERT_PROP(E_XTAG_PROP_DELETION_TIME,E_XTAG_PROP_INTERNAL_DELETE_TIME);
		XTAG_CONVERT_PROP(E_XTAG_PROP_AUTOTAG_PREV_BOOKINGS,E_XTAG_PROP_INTERNAL_AUTOTAG_PREVBOOKINGS);
		XTAG_CONVERT_PROP(E_XTAG_PROP_LOCK_COUNT,E_XTAG_PROP_INTERNAL_LOCK_COUNT);
		XTAG_CONVERT_PROP_BIT(E_XTAG_PROP_IS_TEMP,E_XTAG_PROP_INTERNAL_BOOL_PROPERTIES,BIT_PROP_IS_TEMP);

		default:
		XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG, "convert of undefined XTAGPROPERTY property, number = %d",tagprop);	
		XDEBUG_ASSERT_ZERO("convert of undefined tagprop property");
		return X_ERROR;
	}
	return(X_OK);
}


PKGFUNC XSTATUS XTAG_ClientNotify(XULONG client_id,XCLIENT_notifyParams *params)
{
	XDEBUG_DEFINE_FUNC(XTAG_ClientNotify)
	XSTATUS stat = X_OK;
	XTAG_OBJ* this;
	XPROGHANDLE prog_handle;
	XMSG msg;
	XSTATUS cat_lock_stat = X_ERROR;
	F_AUTOTAG_STAGE autotag_stage = AUTOTAG_CHECK_NOT_INITIATED;
	
	this = XTAG_GetThis();
	if(this->is_enabled == XFALSE){
		stat = X_ERROR;
	}
	if (stat ==	X_OK) {
        cat_lock_stat =	XCATALOG_Lock (this->psc_cat_handle);
       	stat = cat_lock_stat;
   	 }
	if((stat == X_OK)&&(client_id == this->Xtag_ClientID)){
		
		switch(params->reason){
	
		case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
			switch(params->result.unsigned_val){
				case E_XCATALOG_PROP_STRATEGY_REMIND:
				case E_XCATALOG_PROP_IS_DOWNLOAD_EVENT:
				case E_XCATALOG_PROP_INTERNAL_RECORD_STATUS:
				case E_XCATALOG_PROP_BOOKING_TYPE:
				case E_XCATALOG_PROP_GENRE:
					stat = XCATALOG_FindById(this->psc_cat_handle,&prog_handle,params->identifier);
					if(stat == X_OK)
					{
						stat = XCATALOG_SetPropNumber(this->psc_cat_handle, prog_handle, E_XCATALOG_PROP_AUTO_TAG_STATUS,(XULONG) AUTOTAG_CHECK_INITIATED);
					}
					if(stat == X_OK){
						XDEBUG_LOW_REPORT_2(0u,"sending change prop notification for auto tag prog %d property %d",prog_handle,params->result.unsigned_val);
						msg.XCLASS= XPUSHSEQ_NOTIFY_CLASS;
						msg.XTYPE = E_XTAG_MSG_TYPE_CHECK_NEXT;
						stat=XPUSHSEQ_Notify (&msg);
					}
					
					break;
				}
				
		break;
		case E_XCATALOG_NOTIFY_PROGRAM_ADDED:
				stat = XCATALOG_FindById(this->psc_cat_handle,&prog_handle,params->identifier);		
				if(stat == X_OK){
					stat = XCATALOG_GetPropNumber(this->psc_cat_handle,prog_handle,E_XCATALOG_PROP_AUTO_TAG_STATUS,(XULONG *)&autotag_stage);
				}
				if((stat == X_OK)&&(autotag_stage!=AUTOTAG_CHECK_COMPLETED))
				{
					stat = XCATALOG_SetPropNumber(this->psc_cat_handle, prog_handle, E_XCATALOG_PROP_AUTO_TAG_STATUS,(XULONG) AUTOTAG_CHECK_INITIATED);
				}
				if(stat == X_OK){
					XDEBUG_LOW_REPORT_1(0u,"sending add notification for prog %d",prog_handle);
					msg.XCLASS = XPUSHSEQ_NOTIFY_CLASS;
					msg.XTYPE = E_XTAG_MSG_TYPE_CHECK_NEXT;
					stat=XPUSHSEQ_Notify (&msg);
				}
				
		break;
		}
	}
	if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock	(this->psc_cat_handle);
    if ((cat_lock_stat != X_OK)	&& (stat ==	X_OK))
        stat = cat_lock_stat;
	
	return stat;
}

PUBFUNC XSTATUS XTAG_FilterSortType(_in_ XTAG_VIEW_HANDLE tag_list_handle, _in_ XTAG_FILTER_FUNC_TYPE filter_type, _in_ XTAG_SORT_FUNC_TYPE sort_type)
{
	XDEBUG_DEFINE_FUNC(XTAG_FilterSortType)
	XSTATUS stat = X_OK;
	XSTATUS lock_stat=X_ERROR;
	FILTERFUNC filter = NULL;
	SORTFUNC sort = NULL;
	XTAG_OBJ *this;

	this = XTAG_GetThis();

	if ((stat == X_OK) && (tag_list_handle == XTAG_VIEW_HANDLE_ILLEGAL)) {
		stat = XTAG_ERR_INVALID_VIEW_HANDLE;
	}
	
	if(stat == X_OK)
		lock_stat = XTAG_Lock(tag_list_handle);
 	if ((lock_stat!=X_OK)&&(stat==X_OK)){
		stat=lock_stat;
    }
	if(stat == X_OK){
        stat = XTAG_GetSortByType(sort_type, &sort);
    }
	if(stat == X_OK){
		stat = XTAG_GetFilterByType(filter_type, &filter);
	}
	if (stat == X_OK) {
		stat = XTAG_DB_Filter_Sort (tag_list_handle, filter, sort );
	}
	if(lock_stat == X_OK){
		lock_stat = XTAG_UnLock(tag_list_handle);
	}
	if((lock_stat!= X_OK)&&(stat == X_OK)){
		stat = lock_stat;
	}
	return stat;
}
PUBFUNC XSTATUS XTAG_IsEventAssociated(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, _in_ XTAG_TAG_HANDLE tag_handle, _out_ XBOOL *is_associated)
{
	XDEBUG_DEFINE_FUNC(XTAG_IsEventAssociated)
	XSTATUS stat = X_OK;
	XTAG_OBJ* this;
	XI64 prevval;
	XBOOL is_set = XFALSE;
	XBOOL found = XFALSE;
	XSTATUS cat_lock_stat = X_ERROR;
	XSTATUS lock_stat=X_ERROR;
	
	this = XTAG_GetThis();

	if (stat == X_OK){
        lock_stat = XTAG_Lock (this->internal_tag_view_handle);
		stat = lock_stat;
	}
	
	if(stat == X_OK)
	{
		stat = XTAG_IsExists(tag_handle,&found);
		XDEBUG_LOW_REPORT_2(0u," XTAG_IsExists %d found %d \n",stat,found);
	}
	
	if(lock_stat == X_OK){
		lock_stat = XTAG_UnLock(this->internal_tag_view_handle);
	}
	if((lock_stat!= X_OK)&&(stat == X_OK)){
		stat = lock_stat;
	}
	
	if((stat == X_OK) && (found == XFALSE))
	{
		stat = XTAG_ERR_TAG_NOT_FOUND;
		XDEBUG_LOW_REPORT_1(0u," TAG is not present error %d ",stat);
	}
	if (stat ==	X_OK) {
        cat_lock_stat =	XCATALOG_Lock (cat_handle);
       	stat = cat_lock_stat;
   	 }
	if(stat == X_OK)
		stat = XCATALOG_GetPropXI64(cat_handle, prog_handle, E_XCATALOG_PROP_TAG_INFO, &prevval);
		
	if(stat == X_OK)
			XTAG_IsSet(&prevval,tag_handle,&is_set);
	if(stat == X_OK){
		if(is_set)
			*is_associated = XTRUE;
		else
			*is_associated = XFALSE;
	}
	
	if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock	(cat_handle);
		
    if ((cat_lock_stat != X_OK)	&& (stat ==	X_OK))
        stat = cat_lock_stat;
		
	return stat;
}

PUBFUNC XSTATUS XTAG_DeleteItem(XTAG_VIEW_HANDLE tag_list_handle, XTAG_TAG_HANDLE tag_handle, XTAG_DELETION_STRATEGY delete_strategy)
{ 
	XDEBUG_DEFINE_FUNC(XTAG_DeleteItem)
	XSTATUS stat = X_OK;
	XULONG num_items=0;
	XULONG i=0;
	XTAG_OBJ* this;
	XPROGHANDLE prog_handle;
	XI64 prevval;
	XBOOL is_set = XFALSE;
	XBOOL is_RB = XFALSE;
	XBOOL is_locked = XFALSE;
	XSTATUS cat_lock_stat = X_ERROR;
    XSTATUS tag_lock_stat = X_ERROR;
	XMSG msg;	
	XTIME	deletion_date = {0,0};
	this = XTAG_GetThis();

	
	if (stat==X_OK){
		if (tag_list_handle == XTAG_VIEW_HANDLE_ILLEGAL){
			stat=XTAG_ERR_INVALID_VIEW_HANDLE;
		}
	}

	if (stat == X_OK){
        tag_lock_stat = XTAG_Lock (tag_list_handle);
		stat = tag_lock_stat;
	}

	if(stat == X_OK){
		stat = XTAG_SetPropNumberShort(tag_list_handle,tag_handle,E_XTAG_PROP_DELETION_STRATEGY,delete_strategy);
	}
	if(stat == X_OK){
		stat = XTAG_SetPropNumberShort(tag_list_handle,tag_handle,E_XTAG_PROP_DELETION_STAGE,(XUSHORT)E_XTAG_DELETION_MARKED_DELETION);
	}
	if((stat == X_OK)&&(delete_strategy == E_XTAG_DELETION_STRATEGY_ALL)){
		stat = XTAG_SetPropBool(tag_list_handle,tag_handle,E_XTAG_PROP_IS_DELETED,XTRUE);
		XDEBUG_LOW_REPORT_1(0u,"mark the tag for deletion %d",tag_handle);
	}
	if (stat==X_OK){
		stat=TDATE_GetCurrent (&deletion_date);
			if(stat == X_OK){
			stat = XTAG_SetPropNumberLong(this->delete_tag_view_handle,tag_handle,E_XTAG_PROP_DELETION_TIME,deletion_date.time);
			}
			else{
			stat = X_OK;
			deletion_date.milli=0;
			deletion_date.time= XTAG_INVALID_CREATION_TIME;
			stat = XTAG_SetPropNumberLong(this->delete_tag_view_handle,tag_handle,E_XTAG_PROP_DELETION_TIME,deletion_date.time);
			}
		}
	if (stat ==	X_OK) {
        cat_lock_stat =	XCATALOG_Lock (this->psc_cat_handle);
       	stat = cat_lock_stat;
   	 }
	if(stat == X_OK){
		stat = XCATALOG_GetNumItems(this->psc_cat_handle, &num_items);
		XDEBUG_LOW_REPORT_1(0u,"get the number of catalog items for deletion %d",num_items);
	}
	
	for(i=0;((i<num_items)&&(stat == X_OK));i++){
		stat = XCATALOG_GetItem (this->psc_cat_handle, &prog_handle, i);
		
		if(stat == X_OK)
			stat = XCATALOG_GetPropXI64(this->psc_cat_handle, prog_handle, E_XCATALOG_PROP_TAG_INFO, &prevval);

		if(stat == X_OK)
			XTAG_IsSet(&prevval,tag_handle,&is_set);
			stat = CATALOG_IsReviewBufferItem (this->psc_cat_handle, prog_handle, &is_RB);			
		if((stat == X_OK)&&(is_set == XTRUE)){
			if(delete_strategy == E_XTAG_DELETION_STRATEGY_ALL){
				stat = XCATALOG_SetPropNumber(this->psc_cat_handle, prog_handle, E_XCATALOG_PROP_SHOW_ITEM, (XULONG)XFALSE);
				XDEBUG_LOW_REPORT_2(0u,"E_XCATALOG_PROP_SHOW_ITEM set to false stat %d for proghandle %d",stat,prog_handle);
				if((stat == X_OK) && (is_RB == XFALSE)){
				stat = XCATALOG_SetPropBool(this->psc_cat_handle, prog_handle, E_XCATALOG_PROP_IS_DELETED, XTRUE);
				}
			}
		
		else if((stat == X_OK)&&(delete_strategy == E_XTAG_DELETION_STRATEGY_UNLOCKED)) {
			stat = XCATALOG_GetPropBool(this->psc_cat_handle,prog_handle,E_XCATALOG_PROP_KEEP,&is_locked);
			if((stat == X_OK)&&(is_locked == XFALSE)){
				stat = XCATALOG_SetPropNumber(this->psc_cat_handle, prog_handle, E_XCATALOG_PROP_SHOW_ITEM, (XULONG)XFALSE);
				if((stat == X_OK) && (is_RB == XFALSE))
				stat = XCATALOG_SetPropBool(this->psc_cat_handle, prog_handle, E_XCATALOG_PROP_IS_DELETED, XTRUE);
				}
			}
		
		}
	}
	if(stat == X_OK){
	/*Send message for XPUSH thread*/
	msg.XCLASS= XPUSHSEQ_NOTIFY_CLASS;
	msg.XTYPE = E_XTAG_MSG_TYPE_CHECK_NEXT;
	//msg.info.s[0] = tag_handle;
	stat=XPUSHSEQ_Notify (&msg);
	XDEBUG_LOW_REPORT_1(0u,"send notification for deletion %d",stat);
	}
	if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock	(this->psc_cat_handle);
    if ((cat_lock_stat != X_OK)	&& (stat ==	X_OK))
        stat = cat_lock_stat;
	if(stat == X_OK){
		XDEBUG_LOW_REPORT_0(0u,"deletion stage is set to permanent");
		stat = XTAG_SetPropNumberShort(tag_list_handle,tag_handle,E_XTAG_PROP_DELETION_STAGE,(XUSHORT)E_XTAG_DELETION_DELETE_PERMANENT);
	}
     if (tag_lock_stat == X_OK){
	    tag_lock_stat = XTAG_UnLock (tag_list_handle);
	}
	if ((tag_lock_stat != X_OK) && (stat == X_OK)){
	    stat = tag_lock_stat;
	}
	return stat;
}

PRVFUNC XSTATUS XTAG_ActualDelete(_in_ XTAG_TAG_HANDLE tag_handle)
{
	XDEBUG_DEFINE_FUNC(XTAG_ActualDelete)
	XSTATUS stat = X_OK;
	XTAG_OBJ *this;
	XTAG_DELETION_STRATEGY deletion_strategy = E_XTAG_DELETION_STRATEGY_NONE;
	XULONG num_items =0,i=0;
	XBOOL is_locked = XFALSE;
	XPROGHANDLE prog_handle;
	XSTATUS cat_lock_stat = X_ERROR;
    XSTATUS tag_lock_stat = X_ERROR;
	XTIME	deletion_date = {0,0};	
	
	this = XTAG_GetThis();
	XDEBUG_LOW_REPORT_1(0u,"inside actual deletion of event for taghandle %d",tag_handle);
	if (stat == X_OK){
        tag_lock_stat = XTAG_Lock (this->internal_tag_view_handle);
		stat = tag_lock_stat;
	}
	if(stat == X_OK)
	stat = XTAG_GetPropNumberShort(this->delete_tag_view_handle,tag_handle,E_XTAG_PROP_DELETION_STRATEGY,(XUSHORT*)&deletion_strategy);
	
	if (stat ==	X_OK) {
        cat_lock_stat =	XCATALOG_Lock (this->cat_xtag_handle);
       	stat = cat_lock_stat;
   	 }
	if(stat == X_OK){
		stat = XCATALOG_SetFilterData(this->cat_xtag_handle,tag_handle);
	}
	//if(stat == X_OK){
	//	stat = XCATALOG_FilterSortType(this->cat_xtag_handle,E_XFILTER_DISPLAY_EVENTS_IN_TAG,E_XSORT_NONE);
	//}
	
	if((stat == X_OK)&&(deletion_strategy == E_XTAG_DELETION_STRATEGY_ALL)){
		stat = XCATALOG_DeleteAll(this->cat_xtag_handle);
		if(stat == X_OK){
		stat = XTAG_SetPropNumberShort(this->delete_tag_view_handle,tag_handle,E_XTAG_PROP_DELETION_STAGE,(XUSHORT)E_XTAG_DELETION_DELETE_COMPLETED);
		}
		if(stat == X_OK){
		stat = XTAG_DB_Delete(this->delete_tag_view_handle,tag_handle);
		}
		if(stat == X_OK){
		stat = XTAG_DB_Clever_Refresh (this->delete_tag_view_handle,tag_handle);
		}
		
		if(stat == X_OK){
			stat = XCLIENT_NotifyEvent(E_XTAG_NOTIFY_DELETE,
									 tag_handle,
									 0,
									 XCLIENT_ILLEGAL_ID );
		}
		/*Send notification that tag got deleted*/
	}
	else if(stat == X_OK){
		stat = XCATALOG_GetNumItems(this->cat_xtag_handle,&num_items);
		for(i=0;((i<num_items)&&(stat==X_OK));i++){
			stat = XCATALOG_GetItem(this->cat_xtag_handle,&prog_handle,i);
			
			if((stat == X_OK)&&(deletion_strategy == E_XTAG_DELETION_STRATEGY_UNLOCKED)){
				stat = XCATALOG_GetPropBool(this->cat_xtag_handle,prog_handle,E_XCATALOG_PROP_KEEP,&is_locked);
			if((stat == X_OK)&&(is_locked == XFALSE))
				stat = XCATALOG_CommitDeleteItem(this->cat_xtag_handle,prog_handle);
			}
		}
		if((stat == X_OK)&&(deletion_strategy == E_XTAG_DELETION_STRATEGY_UNLOCKED))
			stat = XTAG_SetPropNumberShort(this->delete_tag_view_handle,tag_handle,E_XTAG_PROP_DELETION_STAGE,(XUSHORT)E_XTAG_DELETION_NOT_TRIGGERED);
			if(stat == X_OK)
			stat = XTAG_SetPropNumberLong(this->delete_tag_view_handle,tag_handle,E_XTAG_PROP_DELETION_TIME,deletion_date.time);
	}
	//if(stat == X_OK){
	//	stat = XCATALOG_FilterSortType(this->cat_xtag_handle,E_XFILTER_EPG_ALL,E_XSORT_TIME);
	//}
	
	if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock	(this->cat_xtag_handle);
    if ((cat_lock_stat != X_OK)	&& (stat ==	X_OK))
        stat = cat_lock_stat;
		
	if (tag_lock_stat == X_OK){
	    tag_lock_stat = XTAG_UnLock (this->internal_tag_view_handle);
	}
	if ((tag_lock_stat != X_OK) && (stat == X_OK)){
	    stat = tag_lock_stat;
	}	
	return stat;
}
PRVFUNC XSTATUS XTAG_NotifyPropertyChanged(XTAG_VIEW_HANDLE tag_list_handle,
											   XTAG_TAG_HANDLE tag_handle,
											  E_XTAG_PROP prop_num)
											 
{
	XSTATUS stat = X_OK;
	XBOOL	is_del = XFALSE,is_temp = XFALSE;
	
	stat = XTAG_GetPropBool(tag_list_handle,tag_handle, E_XTAG_PROP_IS_DELETED, &is_del);
	if(stat == X_OK)
		stat = XTAG_GetPropBool(tag_list_handle,tag_handle,E_XTAG_PROP_IS_TEMP,&is_temp);
	if((stat == X_OK)&&(is_del == XFALSE)&&(is_temp == XFALSE)) {
		stat = XCLIENT_NotifyEvent (E_XTAG_NOTIFY_PROP_UPDATED,
						tag_handle, prop_num, XCLIENT_ILLEGAL_ID);
	}

	return stat;
}

PRVFUNC XSTATUS XTAG_GetTagCriteria(_in_ XPROGHANDLE prog_handle, _in_ XCATHANDLE cat_handle,_out_ XUSHORT *event_criteria)
{
	XDEBUG_DEFINE_FUNC(XTAG_GetTagCriteria)
	XSTATUS stat = X_OK;
	F_XBOOKING_TYPE  booking_type;	//booking type 
	XBOOL bIsManualRecord = XFALSE;
	XBOOL is_remind = XFALSE;
	XBOOL is_download_event = XFALSE;
	XTAG_OBJ *this;
	XULONG ppvman_id;
	XSTATUS cat_lock_stat = X_ERROR;
	
	*event_criteria = E_AUTOTAG_CRITERIA_UNDEF;
	
	this = XTAG_GetThis();
	if(this->is_enabled == XFALSE){
		stat = X_ERROR;
	}
	if (stat ==	X_OK) {
        cat_lock_stat =	XCATALOG_Lock (cat_handle);
       	stat = cat_lock_stat;
   	}
	if(stat == X_OK){
		stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_BOOKING_TYPE,(XULONG*)&booking_type);
	}
	if(stat == X_OK){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_MANUAL_RECORD,&bIsManualRecord);
	}
	if(stat == X_OK){
		stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_PPVMAN_ID,&ppvman_id);
	}
	if(stat == X_OK){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_REMIND,&is_remind);
	}
	if(stat == X_OK){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_DOWNLOAD_EVENT,&is_download_event);
	}
	//if(stat == X_OK){
	//	stat =  XCATALOG_GetPropNumber (this->cat_autotag_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG *) & rec_status);
	//}
	
	if(stat == X_OK){
		if((bIsManualRecord == XTRUE)&&(!(booking_type&F_XBOOKING_TYPE_RECURRING))){
			*event_criteria|= E_AUTOTAG_CRITERIA_TBR;
		}
		if(booking_type & F_XBOOKING_TYPE_PUSH){
			*event_criteria|=E_AUTOTAG_CRITERIA_PUSH;
		}
		
		if(booking_type&F_XBOOKING_TYPE_REMBOOK){
			*event_criteria|=E_AUTOTAG_CRITERIA_REMOTEBOOKING;
		}
		if((booking_type&F_XBOOKING_TYPE_SERIES)&&(booking_type&F_XBOOKING_TYPE_RECURRING)){
			*event_criteria|=E_AUTOTAG_CRITERIA_SERIES;
		}
		if(ppvman_id != XPROGRAM_ID_ILLEGAL){
			*event_criteria |= E_AUTOTAG_CRITERIA_PPV;
		}
		if(is_remind == XTRUE){
			*event_criteria |= E_AUTOTAG_CRITERIA_REMINDER;
		}
		if(is_download_event == XTRUE){
		  	*event_criteria |= E_AUTOTAG_CRITERIA_PDL;
		}
		//if(rec_status == E_INTERNAL_REC_TO_RECORD){
		//	 event_criteria|= AUTOTAG_CRITERIA_TO_RECORD;
		//}	 	
	}
	
	if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock	(cat_handle);
    if ((cat_lock_stat != X_OK)	&& (stat ==	X_OK))
        stat = cat_lock_stat;
	XDEBUG_LOW_REPORT_1(0u,"Event criteria %d",*event_criteria);
	return stat;
}

PRVFUNC XSTATUS XTAG_StartTagging(_in_ XUSHORT criteria_type,_in_ XPROGHANDLE prog_handle,_in_ XCATHANDLE cat_handle,_in_ XTAG_TAG_HANDLE tag_handle,_in_ XTAG_VIEW_HANDLE tag_view_handle)
{
	XDEBUG_DEFINE_FUNC(XTAG_StartTagging)
	XSTATUS stat = X_OK;
	XUSHORT tag_criteria =0;
	XBOOL is_set;
	XI64 bitval;
	XTAG_OBJ *this;
	XUCHAR tag_genre;
	XUCHAR cat_genre;
	XSTATUS cat_lock_stat = X_ERROR;
	
	
	this= XTAG_GetThis();

	if (stat ==	X_OK) {
        cat_lock_stat =	XCATALOG_Lock (cat_handle);
       	stat = cat_lock_stat;
   	}
			
	if(stat == X_OK)
		stat = XTAG_GetPropNumberShort(tag_view_handle,tag_handle,E_XTAG_PROP_AUTOTAG_CRITERIA,&tag_criteria);
	if(stat == X_OK)
		stat = XCATALOG_GetPropXI64(cat_handle, prog_handle, E_XCATALOG_PROP_TAG_INFO, &bitval);
		XTAG_IsSet(&bitval,tag_handle,&is_set);
			
	if((stat == X_OK)&& (criteria_type&tag_criteria)){	
		if(is_set == XFALSE){
			XTAG_Set(&bitval,tag_handle);
			XDEBUG_LOW_REPORT_2(0u,"AUTO TAG event %d to tag handle %d",prog_handle,tag_handle);
			stat = XCATALOG_SetPropXI64(cat_handle,prog_handle,E_XCATALOG_PROP_TAG_INFO,&bitval);				
		}
	}
	else if(tag_criteria&E_AUTOTAG_CRITERIA_GENRE){
		stat = XTAG_GetPropNumberShort(tag_view_handle,tag_handle,E_XTAG_PROP_AUTOTAG_GENRE,(XUSHORT*)&tag_genre);
		if((stat == X_OK)&&(tag_genre!=0)){
			stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_GENRE,(XULONG*)&cat_genre);
			if((stat == X_OK)&&(cat_genre&tag_genre)){
				if(is_set == XFALSE){
					XTAG_Set(&bitval,tag_handle);
					stat = XCATALOG_SetPropXI64(cat_handle,prog_handle,E_XCATALOG_PROP_TAG_INFO,&bitval);
				}
			}
		}
		else if((stat == X_OK)&&(is_set == XTRUE)){
			XTAG_Reset(&bitval,tag_handle);
			stat = XCATALOG_SetPropXI64(this->cat_autotag_handle,prog_handle,E_XCATALOG_PROP_TAG_INFO,&bitval);
		}
	}
	else if((stat == X_OK)&&(is_set == XTRUE)){
		XTAG_Reset(&bitval,tag_handle);
		stat = XCATALOG_SetPropXI64(this->cat_autotag_handle,prog_handle,E_XCATALOG_PROP_TAG_INFO,&bitval);
	}
	if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock	(cat_handle);
    if ((cat_lock_stat != X_OK)	&& (stat ==	X_OK))
        stat = cat_lock_stat;	
	return stat;
}

PRVFUNC XSTATUS XTAG_StartAutotag(_in_ XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(XTAG_StartAutotag)
	XSTATUS stat = X_OK;
	XTAG_OBJ *this;
	XUSHORT event_criteria = 0;
	XUSHORT num_tags = 0;
	XUSHORT i = 0;
	XTAG_TAG_HANDLE tag_handle;
	XSTATUS tag_lock_stat = X_ERROR;

	this = XTAG_GetThis();

	
	if (stat == X_OK){
        tag_lock_stat = XTAG_Lock (this->internal_tag_view_handle);
		stat = tag_lock_stat;
	}

	if(stat == X_OK){
		stat = XTAG_GetTagCriteria(prog_handle,this->cat_autotag_handle,&event_criteria);
	}
	if(stat == X_OK){
		stat = XTAG_GetNumItems(this->auto_tag_view_handle,&num_tags);
	}
	for(i=0;((i<num_tags)&&(stat == X_OK));i++){
		stat = XTAG_GetItem(this->auto_tag_view_handle,i,&tag_handle);
		if(stat == X_OK){
			stat = XTAG_StartTagging(event_criteria,prog_handle,this->cat_autotag_handle,tag_handle,this->auto_tag_view_handle);
		}
	}
	if(stat == X_OK){
		stat = XCATALOG_SetPropNumber(this->cat_autotag_handle, prog_handle, E_XCATALOG_PROP_AUTO_TAG_STATUS,(XULONG) AUTOTAG_CHECK_COMPLETED);
		XDEBUG_LOW_REPORT_2(0u,"Set auto tag status to permanent stat %d prog handle %d ",stat,prog_handle);
	}
	
	if (tag_lock_stat == X_OK){
	    tag_lock_stat = XTAG_UnLock (this->internal_tag_view_handle);
	}
	if ((tag_lock_stat != X_OK) && (stat == X_OK)){
	    stat = tag_lock_stat;
	}	
	
	
	return stat;
}

PRVFUNC XSTATUS XTAG_OldAutoTagBookings(_in_ XTAG_TAG_HANDLE tag_handle)
{
	XDEBUG_DEFINE_FUNC(XTAG_OldAutoTagBookings)
	XSTATUS stat = X_OK;
	XULONG no_items = 0,i=0;
	XTAG_OBJ *this;
	XPROGHANDLE prog_handle;
	XUSHORT event_criteria = 0;
	XSTATUS tag_lock_stat = X_ERROR;
	XSTATUS cat_lock_stat = X_ERROR;
	
	this = XTAG_GetThis();

	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (this->psc_cat_handle);
		stat = cat_lock_stat;
	}

	if (stat == X_OK){
        tag_lock_stat = XTAG_Lock (this->internal_tag_view_handle);
		stat = tag_lock_stat;
	}

	if(stat == X_OK)
		stat = XCATALOG_GetNumItems(this->psc_cat_handle,&no_items);
	for(i=0;(i<no_items)&&(stat == X_OK);i++){
		stat = XCATALOG_GetItem(this->psc_cat_handle,&prog_handle,i);
		if(stat == X_OK)
			stat = XTAG_GetTagCriteria(prog_handle,this->psc_cat_handle,&event_criteria);
		if(stat == X_OK)
			stat = XTAG_StartTagging(event_criteria,prog_handle,this->psc_cat_handle,tag_handle,this->old_booking_tag_view_handle);
	}
	if(stat == X_OK){
		stat = XTAG_SetPropNumberShort(this->old_booking_tag_view_handle,tag_handle,E_XTAG_PROP_AUTOTAG_PREV_BOOKINGS,(XUSHORT)AUTOTAG_PREV_BOOK_COMPLETED);
	}
	XDEBUG_LOW_REPORT_0(0u,"auto tagging of previous to complete");
	if (tag_lock_stat == X_OK){
	    tag_lock_stat = XTAG_UnLock (this->internal_tag_view_handle);
	}
	if ((tag_lock_stat != X_OK) && (stat == X_OK)){
	    stat = tag_lock_stat;
	}	
	if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock	(this->psc_cat_handle);
    if ((cat_lock_stat != X_OK)	&& (stat ==	X_OK))
        stat = cat_lock_stat;
	
	return stat;
}

PRVFUNC XSTATUS XTAG_PowerRecovery(void)
{
	XDEBUG_DEFINE_FUNC(XTAG_PowerRecovery)
	XSTATUS stat = X_OK;
	XMSG msg;
	XTAG_OBJ *this;
	XULONG no_items =0;
	//XUSHORT i=0;

	this = XTAG_GetThis();

	if(stat == X_OK)
		stat = XCATALOG_GetNumItems(this->cat_autotag_handle,&no_items);
	if((stat == X_OK)&&(no_items>0))
	{
		msg.XCLASS = XPUSHSEQ_NOTIFY_CLASS;
		msg.XTYPE = E_XTAG_MSG_TYPE_CHECK_NEXT;
		stat = XPUSHSEQ_Notify (&msg);
	}	
	if(stat == X_OK){
		no_items = 0;
		stat = XTAG_GetNumItems(this->delete_tag_view_handle,(XUSHORT *)&no_items);
	}
	if((stat == X_OK)&&(no_items>0))
	{
		msg.XCLASS = XPUSHSEQ_NOTIFY_CLASS;
		msg.XTYPE = E_XTAG_MSG_TYPE_CHECK_NEXT;
		stat = XPUSHSEQ_Notify (&msg);
	}	
	if(stat == X_OK){
		no_items = 0;
		stat = XTAG_GetNumItems(this->old_booking_tag_view_handle,(XUSHORT *)&no_items);
	}
	if((stat == X_OK)&&(no_items>0))
	{
		msg.XCLASS = XPUSHSEQ_NOTIFY_CLASS;
		msg.XTYPE = E_XTAG_MSG_TYPE_CHECK_NEXT;
		stat = XPUSHSEQ_Notify (&msg);
	}	
	return stat;
}
PUBFUNC XSTATUS XTAG_Receivemsg(void)
{
	XDEBUG_DEFINE_FUNC(XTAG_Receivemsg)
	XSTATUS stat = X_OK;
	XULONG no_items =0;
	XTAG_OBJ *this;
	XTAG_TAG_HANDLE tag_handle;
	XPROGHANDLE prog_handle;
	XSTATUS tag_lock_stat = X_ERROR;
	XSTATUS cat_lock_stat = X_ERROR;
	XUSHORT i=0;
	
	this = XTAG_GetThis();

	if (stat ==	X_OK) {
        cat_lock_stat =	XCATALOG_Lock (this->psc_cat_handle);
       	stat = cat_lock_stat;
   	}
	
	if (stat == X_OK){
        tag_lock_stat = XTAG_Lock (this->internal_tag_view_handle);
		stat = tag_lock_stat;
	}
	XDEBUG_LOW_REPORT_0(0u,"xtag receive masg");
	if(stat == X_OK){
		stat = XCATALOG_GetNumItems(this->cat_autotag_handle,&no_items);
		XDEBUG_LOW_REPORT_1(0u,"get no. items to auto tag %d",no_items);
	}
	if((stat == X_OK)&&(no_items >0)){
		for(i=0;((i<no_items)&&(stat == X_OK));i++){
			stat = XCATALOG_GetItem(this->cat_autotag_handle,&prog_handle,i);
			if(stat == X_OK){
				stat = XTAG_StartAutotag(prog_handle);
			}
		}
	}
	else if(stat == X_OK){
		no_items = 0;
		stat = XTAG_GetNumItems(this->delete_tag_view_handle,(XUSHORT *)&no_items);
			XDEBUG_LOW_REPORT_1(0u," numer of events to delete %d ",no_items);
		if((stat == X_OK)&&(no_items >0)){
			for(i=0;((i<no_items)&&(stat == X_OK));i++){
				stat = XTAG_GetItem(this->delete_tag_view_handle,i,&tag_handle);
				if(stat == X_OK){
					stat = XTAG_ActualDelete(tag_handle);	
				}
			}
		}	
		else if(stat == X_OK){
			no_items = 0;
			stat = XTAG_GetNumItems(this->old_booking_tag_view_handle,(XUSHORT *)&no_items);
			XDEBUG_LOW_REPORT_1(0u," numer of tags to auto tag previous events %d ",no_items);
			for(i=0;((i<no_items)&&(stat == X_OK));i++){
				/* send notification for autag old booking */
				stat = XTAG_GetItem(this->old_booking_tag_view_handle,i,&tag_handle);
				if(stat == X_OK){
				stat = XTAG_OldAutoTagBookings(tag_handle);
				}
			}
		}
	}

	if (tag_lock_stat == X_OK){
	    tag_lock_stat = XTAG_UnLock (this->internal_tag_view_handle);
	}
	if ((tag_lock_stat != X_OK) && (stat == X_OK)){
	    stat = tag_lock_stat;
	}	
	
	if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock	(this->psc_cat_handle);
    if ((cat_lock_stat != X_OK)	&& (stat ==	X_OK))
        stat = cat_lock_stat;
	
	return stat;
}

