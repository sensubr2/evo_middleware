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
*  File Name           :  criddb
*  Author              :
*  Originated          :  01/02/02 5:50p
*
*  Description         : CRID Database API
*					   :
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 26 $$Author: Mkraus $$Date: 3/09/04 2:07p $
*
******************************************************************************/


/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/Series/src/criddb.c $
*$Author: Mkraus $ 	mkrause
*$Date: 3/09/04 2:07p $
*$Modtime: 3/09/04 2:07p $
*$Revision: 26 $ 	VSS version number
*$Workfile: criddb.c $ 	File name
*$History: criddb.c $ 	File history, VSS format
 */
#include "xdebug_ng.h"
#include "xvod_p.h"

XDEBUG_DEFINE_FILE(__FILE__, SERS)

#define CRIDDB_MAX_CLIENTS		5			/*maximum clients of crid db*/
#define CRIDDB_MAX_LOCK			500			/*maximum time for lock in mili seconds*/
#define CRIDDB_FLUSH			10000		/*time between flush to disk in mili seconds*/
#define CRIDDB_MAX_RECORDS		1000		/*max records of criddb*/

static XBOOL is_first=XTRUE;

static 	XDB_PROP props[] = {
		{ BC_AUTO_ID,		XDB_PROP_ULONG  | XDB_PROP_SEQ | XDB_PROP_PRIMARY		,	1 },
		{ BC_BIT_MASK,		XDB_PROP_ULONG  | XDB_PROP_NULLMAP | XDB_PROP_PRIMARY	,	1 },
		{ BC_CRID_ID,		XDB_PROP_CHAR	| XDB_PROP_STRING | XDB_PROP_PRIMARY	, CRID_BUF_SIZE },
		{ BC_BOOKING_TIME,	XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },
		{ BC_EXPIRE_TIME,	XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },

		{ BC_SPARE_1,	XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },
		{ BC_SPARE_2,	XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },
		{ BC_SPARE_3,	XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },
		{ BC_SPARE_4,	XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },
		{ BC_SPARE_5,	XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },
		{ BC_SPARE_6,	XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },

		{ BC_PRIV_DATA_RAM,	XDB_PROP_CHAR	| XDB_PROP_STRING | XDB_PROP_PRIMARY	,  CRIDDB_PRIV_RAM_SIZE+1 },
		{ BC_SPARE_DISK_1,	XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },
		{ BC_SPARE_DISK_2,	XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },
		{ BC_SPARE_DISK_3,	XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },
		{ BC_SPARE_DISK_4,	XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },
		{ BC_SPARE_DISK_5,	XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },
		{ BC_SPARE_DISK_6,	XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 },

        { BC_PRIV_DATA_DISK,        XDB_PROP_CHAR   | XDB_PROP_STRING                       ,  CRIDDB_PRIV_DISK_SIZE+1 },
        { BC_CRID_TYPE,             XDB_PROP_UCHAR  | XDB_PROP_PRIMARY                      , 1 },
        { BC_PARENT_CHANNEL_KEY,    XDB_PROP_USHORT | XDB_PROP_PRIMARY                      , 1 },
        { BC_END_GUARD_TIME_EXTENSION,	    XDB_PROP_ULONG	| XDB_PROP_PRIMARY						,	1 }
	};

static XDB_TABLE_INIT tbl_init[] = {
		{
			TBL_CRIDDB,			/* XUSHORT		index;			*/
            CRIDDB_SCHEMA,      /* XULONG       schema;			*/
			"crid.dbf",			/* XSTRING		filename;		*/
			XELEMENTS(props),	/* XUCHAR		num_props;		*/
			props,				/* TBL_PROP		*props;			*/
			CRIDDB_MAX_RECORDS,	/* XSHORT		max_records;	*/
			6,					/* XSHORT		max_cached;		*/
			CRIDDB_MAX_CLIENTS,	/* XUCHAR		max_listeners;	*/
			XTRUE               /* XBOOL		is_use_backup;	*/
		}
	};


static	char sort1[] = {'P' ,BC_CRID_ID,	0};

static	XDB_INDEX_INIT index_init[] = {
		{
			CRIDDB_NDX_CRID_ID,		// index id
			TBL_CRIDDB ,			// table id
			(signed char*)sort1,	/* sort string -[SY@NDS, 30/06/05] Warnings removal */
			NULL,				// filter string
			INDEX_AUTO,			// flags
			CRIDDB_MAX_CLIENTS	// max_clients
		}
};

static	XDB_INIT db_init	= {
		XDB_CRIDDB,			// XUSHORT		id;
		0,					// XULONG		version;
		tbl_init,			// TBL_INIT		*db_inits;
		XELEMENTS(tbl_init),// XUSHORT		num_tables;
		index_init,			// INDEX_INIT	*index_inits;
		XELEMENTS(index_init),	// XUSHORT		num_indexes;
		CRIDDB_MAX_CLIENTS,					// XUSHORT		num_clients;
		CRIDDB_MAX_CLIENTS,					// XUSHORT		num_cursors;
		NULL,				// TRANS_INIT	trans_init;
		CRIDDB_MAX_LOCK,	// XLONG		max_lock_milli;
		CRIDDB_FLUSH		// XLONG		flush_milli;
	};

/* [SY@NDS, 30/06/05] Warnings removal */
/*****************************************************************************\
\Extern Functions
\*****************************************************************************/
/* TODO: This declaration shall be removed once these functions are exported to
* the XTVSer/inc library */
/*---------------------------------------------------------------------------*/
extern XSTATUS XDB_IndexSetFirst( XDB_CURSOR *cursor );
/*---------------------------------------------------------------------------*/
extern XSTATUS XDB_IndexSetLast( XDB_CURSOR *cursor );
/*---------------------------------------------------------------------------*/
extern XSTATUS XDB_IndexSetPrev( XDB_CURSOR		*cursor );
/*---------------------------------------------------------------------------*/
extern XSTATUS XDB_IndexSetNext( XDB_CURSOR		*cursor );
/*---------------------------------------------------------------------------*/
/*=====================================================================
CRIDDB Functions
=============================================================*/
/*---------------------------
lock db
-------------------------*/
XSTATUS CRIDDB_ReadLock (CDBHANDLE *cdb_handle){
	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_ReadLock");

	XSTATUS stat=XSTATUS_OK;
	stat=XDB_ReadLock (cdb_handle->db_client_handle);
	return stat;
}
/*---------------------------
unlock db
-------------------------*/
XSTATUS CRIDDB_ReadUnlock (CDBHANDLE *cdb_handle){
	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_ReadUnlock");


	XSTATUS stat=XSTATUS_OK;
	stat=XDB_ReadUnlock (cdb_handle->db_client_handle);
	return stat;
}
/*---------------------------
lock db
-------------------------*/
XSTATUS CRIDDB_WriteLock (CDBHANDLE *cdb_handle){

	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_WriteLock");


	XSTATUS stat=XSTATUS_OK;
	if (cdb_handle->lock_counter==0){
		stat=XDB_WriteLock (cdb_handle->db_client_handle);
	}
	if (stat==XSTATUS_OK){
		cdb_handle->lock_counter++;
	}
	return stat;
}
/*---------------------------
unlock db
-------------------------*/
XSTATUS CRIDDB_WriteUnlock (CDBHANDLE *cdb_handle){
	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_WriteUnlock");

	XSTATUS stat=XSTATUS_OK;
	if (stat==XSTATUS_OK){
		cdb_handle->lock_counter--;
	}
	if (cdb_handle->lock_counter==0){
		stat=XDB_WriteUnlock (cdb_handle->db_client_handle);
	}
	return stat;
}
/*---------------------------
open db
-------------------------*/
XSTATUS CRIDDB_Create (CDBHANDLE *cdb_handle){

	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_Create");

	XSTATUS stat=XSTATUS_OK;
	/* Initialize the database(s)*/

	cdb_handle->db_handle=XNULL;
	cdb_handle->fatal_error=XSTATUS_OK;

	/*!!!! the next 2 lines should work only if no new db for xinfo*/

	/*from here cridddb starts*/
	if (stat==XSTATUS_OK) {
		stat = XDB_DBInit(&db_init);
	}

	return stat;
}

/*---------------------------
close db
-------------------------*/
/* [YS@NDS, 11/08/05] ShutDown Mechanism fix */
XSTATUS CRIDDB_Term ()
{
	XDEBUG_DEFINE_FUNC(CRIDDB_Term)

	XSTATUS status = XSTATUS_OK;

	/* shut off series database upon termination (invoked upon software download) */
	if (!is_first)
	{
		status = XDB_DBTerm(db_init.id);
	}
	if (status != XSTATUS_OK)
	{
		XDEBUG_LOW_REPORT_0(0u, "Series Database failed to terminate session! \n");
	}
	XDEBUG_LOW_REPORT_1(0u, "0x%x\n",status);
	return status;
}


/*---------------------------
open db
-------------------------*/
XSTATUS CRIDDB_Open (CDBHANDLE *cdb_handle){

	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_Open");

  XSTATUS			stat=XSTATUS_OK;


	/* Initialize the database(s)*/

	cdb_handle->db_handle=XNULL;
	cdb_handle->fatal_error=XSTATUS_OK;

	if (is_first==XTRUE){
		stat=CRIDDB_Create (cdb_handle);
		is_first=XFALSE;
	}
	/* Initialize the client*/
	if (stat==XSTATUS_OK) {
		stat = XDB_ClientAdd (XDB_CRIDDB, &(cdb_handle->db_client_handle), XFALSE);
	}
	if (stat == XSTATUS_OK) {
		stat = XDB_CursorAdd (cdb_handle->db_client_handle, &(cdb_handle->db_handle));
	}
	/*set the right table to client*/
	if (stat==XSTATUS_OK) {
		stat = XDB_CursorSetTable ( cdb_handle->db_handle, TBL_CRIDDB );
	}
	if (stat==XSTATUS_OK) {
		stat = XDB_CursorSetIndex ( cdb_handle->db_handle, CRIDDB_NDX_CRID_ID );
	}
	cdb_handle->fatal_error=stat;

	return stat;
}

/*-----------------------------------------------
find first
------------------------------------------------*/
XSTATUS CRIDDB_First (CDBHANDLE *cdb_handle){
	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_First");

	XSTATUS stat=XSTATUS_OK;						/*function status*/

	if (stat==XSTATUS_OK)
		stat=XDB_IndexSetFirst (cdb_handle->db_handle);
	/*return error, if no item exist*/
	if (stat==X_ERROR)
		stat=W_CRIDDB_NO_ITEM;
	return stat;
}
/*------------------------------------------
find last in order
------------------------------------------*/
XSTATUS CRIDDB_Last  (CDBHANDLE *cdb_handle){
	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_Last");

	XSTATUS stat=XSTATUS_OK;						/*function status*/
	/*find last and set to it*/
	if (stat==XSTATUS_OK)
		stat=XDB_IndexSetLast (cdb_handle->db_handle);
	/*return error, if no item exist*/
	if (stat==X_ERROR)
		stat=W_CRIDDB_NO_ITEM;
	return stat;

}
/*------------------------------------------
find previous in order
------------------------------------------*/
XSTATUS CRIDDB_Prev (CDBHANDLE *cdb_handle){
	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_Prev");

	XSTATUS stat=XSTATUS_OK;						/*function status*/
	/*find current, increase if possible and set to it*/
	if (stat==XSTATUS_OK)
		stat=XDB_IndexSetPrev (cdb_handle->db_handle);
	/*return error, if no item exist*/
	if (stat==X_ERROR)
		stat=W_CRIDDB_NO_ITEM;
	return stat;

}
/*------------------------------
get to next entry
-----------------------------*/
XSTATUS CRIDDB_Next (CDBHANDLE *cdb_handle){
	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_Next");

	XSTATUS stat=XSTATUS_OK;						/*function status*/
	if (stat==XSTATUS_OK)
		stat=XDB_IndexSetNext (cdb_handle->db_handle);
	/*return error, if no item exist*/
	if (stat==X_ERROR)
		stat=W_CRIDDB_NO_ITEM;
	return stat;
}


/*----------------------------------
find the right record handle by owner.
NOTE:owner is a unique id
-------------------------------------*/
XSTATUS CRIDDB_FindByID (CDBHANDLE *cdb_handle _in_,
								 XCRID_ID *crid _in_){

	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_FindById");

	XCRID_ID temp_crid;						/*temporary crid*/
	XBOOL is_found=XFALSE;					/*is crid found*/
	XSTATUS stat=XSTATUS_OK;						/*function status*/

	/*loop to find first and then all next till crid is found*/
	if (stat==XSTATUS_OK){
		stat=CRIDDB_First (cdb_handle);
	}
	while (stat==XSTATUS_OK){
		/*get crid*/
		if (stat==XSTATUS_OK){
			stat=CRIDDB_GetCridID (cdb_handle,&temp_crid);
		}
		/*compare*/
		if (stat==XSTATUS_OK){
			if (CRID_Cmp (*crid,temp_crid)==0){
				is_found=XTRUE;
				break;
			}
		}
		/*get next*/
		if (stat==XSTATUS_OK){
			stat=CRIDDB_Next (cdb_handle);
		}
	}
	/*rest stat*/
	if (stat==W_CRIDDB_NO_ITEM){
		stat=XSTATUS_OK;
	}
	/*if no such handle return error*/
	if (is_found==XFALSE){
		stat=W_CRIDDB_NO_ITEM;
	}
#ifndef SERIES_CONFIG_XVOD_TIME_STAMP
	if (stat==XSTATUS_OK){
		XDEBUG_HIGH_REPORT_1(0u, "crid:<%15s> FOUND\n",crid->buf);
	}
#endif
	return stat;

}
/*-----------------------
add an entry
-----------------------*/
XSTATUS CRIDDB_ItemNew  (CDBHANDLE *cdb_handle _in_) {

	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_ItemNew");

	XSTATUS stat=XSTATUS_OK;
	if (stat==XSTATUS_OK)
		stat=XDB_AllocRec (cdb_handle->db_handle);
	return stat;
}
/*-----------------------
delete current entry
-----------------------*/
XSTATUS CRIDDB_ItemRemove (CDBHANDLE *cdb_handle) {

	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_ItemRemove");

	XSTATUS stat=XSTATUS_OK;
	/*if need to delete immidietlly*/
	if (stat==XSTATUS_OK){
		stat=XDB_FreeRec(cdb_handle->db_handle);
	}
	return stat;
}
/*----------------------
get num of crids in table
------------------------*/
XSTATUS _CRIDDB_NumItems (CDBHANDLE *cdb_handle _in_,
					   XULONG *num _out_){
	
	//XDEBUG_DEFINE_FUNC_INFO_N("_CRIDDB_NumItems");

	XUSHORT num_short=0;
	XSTATUS stat=XSTATUS_OK;

	/*get num items*/
	if (stat==XSTATUS_OK){
		stat=XDB_IndexGetNumItems (cdb_handle->db_handle,&num_short);
		*num=(XULONG) num_short;
	}
	/*unlock*/
	return stat;
}
/*==========================================
PROPERTIES
===========================================*/
/*-------------------------
set crid to db
------------------------*/
XSTATUS CRIDDB_SetCridID  (CDBHANDLE *cdb_handle _in_,
									XCRID_ID *crid _in_){

	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_SetCridID");

	XUCHAR buf [CRID_BUF_SIZE];
	XSTATUS stat=XSTATUS_OK;

	if (stat==XSTATUS_OK)
		stat=CRID_ToBuffer (crid,buf);
	if (stat==XSTATUS_OK)
		stat = XDB_GetSetProp(cdb_handle->db_handle, BC_CRID_ID, 0, buf, XELEMENTS(buf), XTRUE);
	 return stat;
}
/*-------------------------
get crid from db
------------------------*/
XSTATUS CRIDDB_GetCridID (CDBHANDLE *cdb_handle _in_,
								XCRID_ID *crid _out_){

	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_GetCridID");

	XUCHAR buf [CRID_BUF_SIZE];
	XSTATUS stat=XSTATUS_OK;
	/*crid*/
	if (stat==XSTATUS_OK)
		stat= XDB_GetSetProp(cdb_handle->db_handle, BC_CRID_ID, 0, buf, XELEMENTS(buf), XFALSE);
	if (stat==XSTATUS_OK)
		stat=CRID_FromBuffer (crid,buf);
	return stat;
}

/*-------------------------
get crid type from db
------------------------*/
XSTATUS CRIDDB_GetCridType (CDBHANDLE *cdb_handle _in_,XCRID_TYPE *crid_type _out_){

	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_GetCridType");
	XSTATUS stat=XSTATUS_OK;

    if (stat==XSTATUS_OK)
        stat= XDB_GetSetProp(cdb_handle->db_handle, BC_CRID_TYPE, 0, crid_type, 1, XFALSE);

    return stat;
}

/*-------------------------
set crid type to db
------------------------*/
XSTATUS CRIDDB_SetCridType  (CDBHANDLE *cdb_handle _in_,
                                    XCRID_TYPE *crid_type _in_){
	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_SetCridType");
	XSTATUS stat=XSTATUS_OK;

	if (stat==XSTATUS_OK)
        stat = XDB_GetSetProp(cdb_handle->db_handle, BC_CRID_TYPE, 0, crid_type, 1, XTRUE);
	 return stat;
}

/*-------------------------
get parent_channel_key from db
------------------------*/
XSTATUS CRIDDB_GetParentChannelKey (CDBHANDLE *cdb_handle _in_,
                                XUSHORT *parent_channel_key _out_){
	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_GetParentChannelKey");

	XSTATUS stat=XSTATUS_OK;

    if (stat==XSTATUS_OK)
        stat= XDB_GetSetProp(cdb_handle->db_handle, BC_PARENT_CHANNEL_KEY, 0, parent_channel_key, 1, XFALSE);

    return stat;
}

/*-------------------------
set parent_channel_key to db
------------------------*/
XSTATUS CRIDDB_SetParentChannelKey (CDBHANDLE *cdb_handle _in_,
                                    XUSHORT *parent_channel_key _in_){
	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_SetParentChannelKey");
	XSTATUS stat=XSTATUS_OK;

	if (stat==XSTATUS_OK)
        stat = XDB_GetSetProp(cdb_handle->db_handle, BC_PARENT_CHANNEL_KEY, 0, parent_channel_key, 1, XTRUE);
	
	return stat;
}

/*-------------------------
is parental key set
------------------------*/
XSTATUS CRIDDB_IsParentChannelKeySet(CDBHANDLE *cdb_handle _in_,XBOOL* is_set _out_) 
{
	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_IsParentChannelKeySet");
	XSTATUS stat=XSTATUS_OK;		/*function status*/

	if (stat==XSTATUS_OK)
		stat = XDB_IsPropSet(cdb_handle->db_handle,BC_PARENT_CHANNEL_KEY,is_set);
	
	return stat;
}


/*-------------------------
get start guard time extension from db
------------------------*/
XSTATUS CRIDDB_GetEndGuardTimeExtension (CDBHANDLE *cdb_handle _in_,
                                XULONG *end_guard_time_ext _out_){

	XSTATUS stat=XSTATUS_OK;

    if (stat==XSTATUS_OK)
        stat= XDB_GetSetProp(cdb_handle->db_handle, BC_END_GUARD_TIME_EXTENSION, 0, end_guard_time_ext, 1, XFALSE);

    return stat;
}

/*-------------------------
set start guard time extension to db
------------------------*/
XSTATUS CRIDDB_SetEndGuardTimeExtension (CDBHANDLE *cdb_handle _in_,
                                    XULONG *end_guard_time_ext _in_){
	XSTATUS stat=XSTATUS_OK;

	if (stat==XSTATUS_OK)
        stat = XDB_GetSetProp(cdb_handle->db_handle, BC_END_GUARD_TIME_EXTENSION, 0, end_guard_time_ext, 1, XTRUE);
	
	return stat;
}

/*-------------------------
is start guard time extension set
------------------------*/
XSTATUS CRIDDB_IsEndGuardTimeExtensionSet(CDBHANDLE *cdb_handle _in_,XBOOL* is_set _out_) 
{
	XSTATUS stat=XSTATUS_OK;		/*function status*/

	if (stat==XSTATUS_OK)
		stat = XDB_IsPropSet(cdb_handle->db_handle,BC_END_GUARD_TIME_EXTENSION,is_set);
	
	return stat;
}

/*-------------------------
set crid to db
------------------------*/
XSTATUS CRIDDB_SetBookingTime  (CDBHANDLE *cdb_handle _in_,
									XTIME time _in_){

	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_SetBookingTime");

	XSTATUS stat=XSTATUS_OK;

	if (stat==XSTATUS_OK)
		stat=XDB_GetSetProp( cdb_handle->db_handle, BC_BOOKING_TIME, 0, &(time.time), 1, XTRUE);
	 return stat;
}
/*-------------------------
get crid from db
------------------------*/
XSTATUS CRIDDB_GetBookingTime (CDBHANDLE *cdb_handle _in_,
								XTIME *time _out_){

	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_GetBookingTime");

	XSTATUS stat=XSTATUS_OK;
	/*get time*/
	if (stat==XSTATUS_OK){
		time->milli=0;
		stat=XDB_GetSetProp( cdb_handle->db_handle, BC_BOOKING_TIME, 0, &(time->time), 1, XFALSE);
	}
	return stat;
}
/*-------------------------
set crid to db
------------------------*/
XSTATUS CRIDDB_SetExpireTime  (CDBHANDLE *cdb_handle _in_,
									XTIME time _in_){
	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_SetExpireTime");

	XSTATUS stat=XSTATUS_OK;

	/*set time*/
	if (stat==XSTATUS_OK)
		stat=XDB_GetSetProp( cdb_handle->db_handle, BC_EXPIRE_TIME, 0, &(time.time), 1, XTRUE);
	 return stat;
}
/*-------------------------
get crid from db
------------------------*/
XSTATUS CRIDDB_GetExpireTime (CDBHANDLE *cdb_handle _in_,
								XTIME *time _out_){
	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_GetExpireTime");

	XSTATUS stat=XSTATUS_OK;
	/*get time*/
	if (stat==XSTATUS_OK){
		time->milli=0;
		stat=XDB_GetSetProp( cdb_handle->db_handle, BC_EXPIRE_TIME, 0, &(time->time), 1, XFALSE);
	}
	return stat;
}
/*--------------------------------------------------
set bit in private data
--------------------------------------------------*/
XSTATUS CRIDDB_SetPrivDataRam ( CDBHANDLE *cdb_handle,
							 XUCHAR *bitmask ){
	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_SetPrivDataRam");

	XSTATUS stat=XSTATUS_OK;
	/*set bitmask*/
	if (stat==XSTATUS_OK)
		stat= XDB_GetSetProp(cdb_handle->db_handle,BC_PRIV_DATA_RAM, 0, bitmask,XELEMENTS(bitmask), XTRUE);
	 return stat;

}
/*--------------------------------------------------
set bit in private data
--------------------------------------------------*/
XSTATUS CRIDDB_GetPrivDataRam ( CDBHANDLE *cdb_handle,
							 XUCHAR *bitmask ){
	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_GetPrivDataRam");

	XSTATUS stat=XSTATUS_OK;
	/*set bitmask*/
	if (stat==XSTATUS_OK)
		stat= XDB_GetSetProp(cdb_handle->db_handle,BC_PRIV_DATA_RAM, 0, bitmask,XELEMENTS(bitmask), XFALSE);
	 return stat;
}
/*--------------------------------------------------
set  private data
--------------------------------------------------*/
XSTATUS CRIDDB_SetPrivDataDisk ( CDBHANDLE *cdb_handle,
							 XUCHAR *bitmask ){
	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_SetPrivDataDisk");

	XSTATUS stat=XSTATUS_OK;
	/*set bitmask*/
	if (stat==XSTATUS_OK){
		stat= XDB_GetSetProp(cdb_handle->db_handle,BC_PRIV_DATA_DISK, 0, bitmask,XELEMENTS(bitmask), XTRUE);
	}
	 return stat;
}
/*--------------------------------------------------
set  private data
--------------------------------------------------*/
XSTATUS CRIDDB_GetPrivDataDisk ( CDBHANDLE *cdb_handle,
							 XUCHAR *bitmask ){

	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_GetPrivDataDisk");

	XSTATUS stat=XSTATUS_OK;
	/*set bitmask*/
	if (stat==XSTATUS_OK){
		stat= XDB_GetSetProp(cdb_handle->db_handle,BC_PRIV_DATA_DISK, 0, bitmask,XELEMENTS(bitmask), XFALSE);
	}
	 return stat;

}
/*--------------------------------------------------
set bit in private data
--------------------------------------------------*/
XSTATUS CRIDDB_SetRamPrivBit ( CDBHANDLE *cdb_handle,
							 XULONG bitnum,
							 XBOOL val){
	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_SetRamPrivBit");

	XSTATUS stat=XSTATUS_OK;
	XUCHAR bitmask [CRIDDB_PRIV_RAM_SIZE];
	XULONG bitnum_div=0;
	XULONG bitnum_mod=0;
	/*get bitmask*/
	if (stat==XSTATUS_OK){
		stat= XDB_GetSetProp(cdb_handle->db_handle,BC_PRIV_DATA_RAM, 0, bitmask,XELEMENTS(bitmask), XFALSE);
	}
	/*set val*/
	if (stat==XSTATUS_OK){
		bitnum_div=bitnum/8;
		bitnum_mod=bitnum%8;
		if (val==XTRUE){
			X_SET_BIT(bitmask[bitnum_div],bitnum_mod);
		}
		else {
			X_CLR_BIT(bitmask[bitnum_div],bitnum_mod);
		}
	}
	/*set bitmask*/
	if (stat==XSTATUS_OK){
		stat= XDB_GetSetProp(cdb_handle->db_handle,BC_PRIV_DATA_RAM, 0, bitmask,XELEMENTS(bitmask), XTRUE);
	}
	return stat;
}
/*--------------------------------------------------
get bit in private data-ram
--------------------------------------------------*/
XSTATUS CRIDDB_GetRamPrivBit ( CDBHANDLE *cdb_handle,
							 	  XULONG bitnum,
								  XBOOL *val){

	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_GetRamPrivBit");

	XSTATUS stat=XSTATUS_OK;
	XUCHAR bitmask [CRIDDB_PRIV_RAM_SIZE];
	XULONG bitnum_div=0;
	XULONG bitnum_mod=0;
	/*get bitmask*/
	if (stat==XSTATUS_OK)
		stat= XDB_GetSetProp(cdb_handle->db_handle,BC_PRIV_DATA_RAM, 0, bitmask,XELEMENTS(bitmask), XFALSE);
	/*get val*/
	if (stat==XSTATUS_OK){
		bitnum_div=bitnum/8;
		bitnum_mod=bitnum%8;
		*val=(XBOOL) (X_IS_BIT_SET(bitmask[bitnum_div],bitnum_mod));
	}
	return stat;

}
/*--------------------------------------------------
set bit in private data-disk
--------------------------------------------------*/
XSTATUS CRIDDB_SetDiskPrivBit ( CDBHANDLE *cdb_handle,
							  XULONG bitnum,
							  XBOOL val){
	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_SetDiskPrivBit");

	XSTATUS stat=XSTATUS_OK;
	XUCHAR bitmask [CRIDDB_PRIV_DISK_SIZE];
	XULONG bitnum_div=0;
	XULONG bitnum_mod=0;
	/*get bitmask*/
	if (stat==XSTATUS_OK){
		stat= XDB_GetSetProp(cdb_handle->db_handle,BC_PRIV_DATA_DISK, 0, bitmask,XELEMENTS(bitmask), XFALSE);
	}
	/*set val*/
	if (stat==XSTATUS_OK){
		bitnum_div=bitnum/8;
		bitnum_mod=bitnum%8;
		if (val==XTRUE){
			X_SET_BIT(bitmask[bitnum_div],bitnum_mod);
		}
		else {
			X_CLR_BIT(bitmask[bitnum_div],bitnum_mod);
		}
	}
	/*set bitmask*/
	if (stat==XSTATUS_OK)
		stat= XDB_GetSetProp(cdb_handle->db_handle,BC_PRIV_DATA_DISK, 0, bitmask,XELEMENTS(bitmask), XTRUE);
	 return stat;
}
/*--------------------------------------------------
get bit in private data-ram
---------------------------------------------*/
XSTATUS CRIDDB_GetDiskPrivBit (CDBHANDLE *cdb_handle,
							  	XULONG bitnum,
							  XBOOL *val){
	//XDEBUG_DEFINE_FUNC_INFO_N("CRIDDB_GetDiskPrivBit");


	XSTATUS stat=XSTATUS_OK;
	XUCHAR bitmask [CRIDDB_PRIV_DISK_SIZE];
	XULONG bitnum_div=0;
	XULONG bitnum_mod=0;

	/*get bitmask*/
	if (stat==XSTATUS_OK)
		stat= XDB_GetSetProp(cdb_handle->db_handle,BC_PRIV_DATA_DISK, 0, bitmask,XELEMENTS(bitmask), XFALSE);
	/*get val*/
	if (stat==XSTATUS_OK){
		bitnum_div=bitnum/8;
		bitnum_mod=bitnum%8;
		*val=(XBOOL) (X_IS_BIT_SET(bitmask[bitnum_div],bitnum_mod));
	}
	return stat;
}
/*===========================================================================*/
/*								EOF:criddb									 */
/*===========================================================================*/
