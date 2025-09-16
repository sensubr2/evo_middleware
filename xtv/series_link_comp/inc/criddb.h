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
*  $Revision: 17 $$Author: Mkraus $$Date: 9/10/03 4:05p $
*
******************************************************************************/


/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /Tree/MODULES/XTVSer/Series_Phase4/inc/criddb.h $
*$Author: Mkraus $ 	mkrause
*$Date: 9/10/03 4:05p $
*$Modtime: 8/14/03 12:31p $
*$Revision: 17 $ 	VSS version number
*$Workfile: criddb.h $ 	File name
*$History: criddb.h $ 	File history, VSS format
 * 
 * *****************  Version 17  *****************
 * User: Mkraus       Date: 9/10/03    Time: 4:05p
 * Updated in $/Tree/MODULES/XTVSer/Series_Phase4/inc
 * with db cursor/db client
 *
 * *****************  Version 10  *****************
 * User: Mkraus       Date: 11/20/02   Time: 6:10p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/Series/inc
 * added spare properties
 *
 * *****************  Version 9  *****************
 * User: Mkraus       Date: 8/29/02    Time: 7:24p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 * use xdb.h instead of xdb_inc.h, xdbapi.h
 *
 * *****************  Version 8  *****************
 * User: Snovogro     Date: 29/08/02   Time: 6:28p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/Series/inc
 * changed XDBAPI to XDB.
 *
 * *****************  Version 7  *****************
 * User: Mkraus       Date: 8/08/02    Time: 3:06p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 *
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 8/05/02    Time: 1:09p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 * removed commit types
 *
 * *****************  Version 5  *****************
 * User: Mkraus       Date: 8/01/02    Time: 5:56p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 * changed includes
 *
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 7/31/02    Time: 5:36p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 * new db :
 * no rec handle, a new client handle
 * write lock and read lock
 * series calls crid res
***********************************************/

#ifndef CRIDDB_H
#define CRIDDB_H


/*-------------
Warnings
--------------*/
#define W_CRIDDB_NO_ITEM			91 /*or:XSTATUS_NO_SUCH_PROG?*/
/*---------------
Errors
----------------*/
#define E_CRIDDB_BAD_PARAM		92 /*or XSTATUS_INVALID_PARAMS?*/
#define E_CRIDDB_FATAL			93 /*or any of the of the fatalistics errors*/

/*--------------------------
sizes
-----------------------*/
#define CRIDDB_PRIV_RAM_SIZE	4			/*size of private data on RAM*/
#define CRIDDB_PRIV_DISK_SIZE	16			/*size of private data on DISK*/

#define CRIDDB_SCHEMA   4

enum _tables {
	TBL_CRIDDB = 0
};

enum _indexes {
	CRIDDB_NDX_CRID_ID=0,
	CRIDDB_NDX_AUTONUM
};

typedef enum {
	BC_AUTO_ID,			/* AutoNum*/
	BC_BIT_MASK,			/* NullBitMask*/
	BC_CRID_ID,			/* Null-Terminated STRING STRINGSIZE = 4+1*/
	BC_BOOKING_TIME,		/* long - Time this crid was booked by the STB*/
	BC_EXPIRE_TIME,		/* long - Time this entry will be removed from the DB*/
	BC_SPARE_1,			/* property ofr future use*/
	BC_SPARE_2,			/* property ofr future use*/
	BC_SPARE_3,			/* property ofr future use*/
	BC_SPARE_4,			/* property ofr future use*/
	BC_SPARE_5,			/* property ofr future use*/
	BC_SPARE_6,			/* property ofr future use*/
	BC_PRIV_DATA_RAM,	/* null terminated string PRIV_DATA_LEN=4*/
	BC_SPARE_DISK_1,			/* property ofr future use*/
	BC_SPARE_DISK_2,			/* property ofr future use*/
	BC_SPARE_DISK_3,			/* property ofr future use*/
	BC_SPARE_DISK_4,			/* property ofr future use*/
	BC_SPARE_DISK_5,			/* property ofr future use*/
	BC_SPARE_DISK_6,			/* property ofr future use*/
    BC_PRIV_DATA_DISK,   /* null terminated string PRIV_DATA_LEN=16*/
    BC_CRID_TYPE,         /* XUCHAR - the type of the CRID */
    BC_PARENT_CHANNEL_KEY,         /* XUSHORT - the parent channel key of the series */
    BC_END_GUARD_TIME_EXTENSION         /* XULONG - the end of the guard time extension */
} BC_PROPS;

typedef struct _CDBHANDLE {
	XDB_CLIENT		*db_client_handle;		/*db client*/
	XDB_CURSOR		*db_handle;				/*db cursor*/
	XUSHORT			lock_counter;		/*record pointer*/
	XSTATUS			fatal_error;		/*fatal error*/
} CDBHANDLE;

/*===========================================================================*/
XSTATUS CRIDDB_Open (_in_out_ CDBHANDLE *cdb_handle );
/*!<
  \Description: open new view
  \Parameters: 
      \- cdb_handle : crid db handle
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDB_Close (_in_out_ CDBHANDLE *cdb_handle );
/*!<
  \Description: close view
  \Parameters: 
      \- cdb_handle : crid db handle
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
/* [YS@NDS, 11/08/05] ShutDown Mechanism fix */
XSTATUS CRIDDB_Term (void);
/*!<
\Description: close the series datase
\Parameters: 
\- cdb_handle : crid db handle
\Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDB_ReadLock (_in_out_ CDBHANDLE *cdb_handle );
/*!<
  \Description: lock db
  \Parameters: 
      \- cdb_handle : crid db handle
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDB_ReadUnlock (_in_out_ CDBHANDLE *cdb_handle );
/*!<
  \Description: unlock db
  \Parameters: 
      \- cdb_handle : crid db handle
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDB_WriteLock (_in_out_ CDBHANDLE *cdb_handle );
/*!<
  \Description: lock db
  \Parameters: 
      \- cdb_handle : crid db handle
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDB_WriteUnlock (_in_out_ CDBHANDLE *cdb_handle );
/*!<
  \Description: unlock db
  \Parameters: 
      \- cdb_handle : crid db handle
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDB_SetCridID (_in_out_ CDBHANDLE *cdb_handle ,_in_ XCRID_ID *crid );
/*!<
  \Description: set cird prop
  \Parameters: 
      \- cdb_handle : crid db handle
      \- crid : crid
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDB_GetCridID (_in_out_ CDBHANDLE *cdb_handle ,_out_ XCRID_ID *pCrid );
/*!<
  \Description: get crid prop
  \Parameters: 
      \- cdb_handle : crid db handle
      \- pCrid : crid
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDB_SetBookingTime (_in_out_ CDBHANDLE *cdb_handle ,_in_ XTIME time );
/*!<
  \Description: set booking time prop
  \Parameters: 
      \- cdb_handle : crid db handle
      \- time : booking time
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDB_GetBookingTime(_in_out_ CDBHANDLE *cdb_handle ,_out_ XTIME *pTime );
/*!<
  \Description: get booking time
  \Parameters: 
      \- cdb_handle : crid db handle
      \- pTime : booking time
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDB_SetExpireTime (_in_out_ CDBHANDLE *cdb_handle ,_in_ XTIME time );
/*!<
  \Description: set crid expiration time
  \Parameters: 
      \- cdb_handle : crid db handle
      \- time : expiration time
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDB_GetExpireTime (_in_out_ CDBHANDLE *cdb_handle ,_out_ XTIME *pTime );
/*!<
  \Description: get crid expiration time
  \Parameters: 
      \- cdb_handle : crid db handle
      \- pTime : expiration time
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDB_SetPrivDataRam (_in_out_ CDBHANDLE *cdb_handle,_in_ XUCHAR *bitmask );
/*!<
  \Description: set ram cached private data
  \Parameters: 
      \- cdb_handle : crid db handle
      \- bitmask : private data
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDB_GetPrivDataRam (_in_out_ CDBHANDLE *cdb_handle,_out_ XUCHAR *pBitmask );
/*!<
  \Description: set ram cached private data
  \Parameters: 
      \- cdb_handle : crid db handle
      \- pBitmask :  private data
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDB_SetPrivDataDisk (_in_out_ CDBHANDLE *cdb_handle,_in_ XUCHAR *bitmask );
/*!<
  \Description: set disk private data
  \Parameters: 
      \- cdb_handle : crid db handle
      \- bitmask : private data
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDB_GetPrivDataDisk (_in_out_ CDBHANDLE *cdb_handle,_out_ XUCHAR *pBitmask );
/*!<
  \Description: set disk private data
  \Parameters: 
      \- cdb_handle : crid db handle
      \- pBitmask :  private data
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDB_SetRamPrivBit (_in_out_ CDBHANDLE *cdb_handle ,_in_ XULONG bitnum,_in_ XBOOL val );
/*!<
  \Description: set bit in private data
  \Parameters: 
      \- cdb_handle : crid db handle
      \- bitnum : bit number
      \- val : value to set
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDB_GetRamPrivBit (_in_out_ CDBHANDLE *cdb_handle ,_in_ XULONG bitnum,_out_ XBOOL *pVal );
/*!<
  \Description: get bit from private data
  \Parameters: 
      \- cdb_handle : crid db handle
      \- bitnum : bit number
      \- pVal : retrieved value
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDB_SetDiskPrivBit (_in_out_ CDBHANDLE *cdb_handle ,_in_ XULONG bitnum,_in_ XBOOL val );
/*!<
  \Description: set bit in private data
  \Parameters: 
      \- cdb_handle : crid db handle
      \- bitnum : bit number
      \- val : value to set
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDB_GetDiskPrivBit (_in_out_ CDBHANDLE *cdb_handle ,_in_ XULONG bitnum,_out_ XBOOL *pVal );
/*!<
  \Description: get bit from private data
  \Parameters: 
      \- cdb_handle : crid db handle
      \- bitnum : bit number
      \- pVal : retrieved value
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS CRIDDB_ItemNew (_in_out_ CDBHANDLE *cdb_handle );
/*!<
  \Description: create new entry in db
  \Parameters: 
      \- cdb_handle : crid db handle
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS CRIDDB_ItemRemove (_in_out_ CDBHANDLE *cdb_handle );
/*!<
  \Description: remove entry from db
  \Parameters: 
      \- cdb_handle : crid db handle
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS CRIDDB_FindByID (_in_out_ CDBHANDLE *cdb_handle ,_in_ XCRID_ID *crid);
/*!<
  \Description: set db to point on entry based on its crid
  \Parameters: 
      \- cdb_handle : crid db handle
      \- crid : the searched crid
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS CRIDDB_First  (_in_out_ CDBHANDLE *cdb_handle );
/*!<
  \Description: set cursor to point on first entry
  \Parameters: 
      \- cdb_handle : crid db handle
  \Returns: 
\*===========================================================================*/
XSTATUS CRIDDB_Last  (_in_out_ CDBHANDLE *cdb_handle );
/*!<
  \Description: set cursor to point on last entry
  \Parameters: 
      \- cdb_handle : crid db handle
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS CRIDDB_Next  (_in_out_ CDBHANDLE *cdb_handle );
/*!<
  \Description: set cursor to point on next entry
  \Parameters: 
      \- cdb_handle : crid db handle
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS CRIDDB_Prev  (_in_out_ CDBHANDLE *cdb_handle );
/*!<
  \Description: set cursor to point on previous entry
  \Parameters: 
      \- cdb_handle : crid db handle
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS _CRIDDB_NumItems (_in_out_ CDBHANDLE *cdb_handle ,_out_ XULONG *pNum );
/*!<
  \Description: return num of items in db view
  NOTE:_CINFO_NumItems shoud be used minimally
  \Parameters: 
      \- cdb_handle : crid db handle
      \- pNum : num of crids in db
  \Returns: 
\*===========================================================================*/
XSTATUS CRIDDB_SetCridType (CDBHANDLE *cdb_handle _in_out_,XCRID_TYPE *crid_type _in_);
XSTATUS CRIDDB_GetCridType (CDBHANDLE *cdb_handle _in_out_,XCRID_TYPE *crid_type _out_);
XSTATUS CRIDDB_SetParentChannelKey ( CDBHANDLE *cdb_handle,XUSHORT *parent_channel_key );
XSTATUS CRIDDB_GetParentChannelKey ( CDBHANDLE *cdb_handle,XUSHORT *parent_channel_key );
XSTATUS CRIDDB_IsParentChannelKeySet(CDBHANDLE *cdb_handle _in_,XBOOL* is_set _out_);
XSTATUS CRIDDB_GetEndGuardTimeExtension (CDBHANDLE *cdb_handle _in_,
                                XULONG *end_guard_time_ext _out_);
XSTATUS CRIDDB_SetEndGuardTimeExtension (CDBHANDLE *cdb_handle _in_,
                                    XULONG *end_guard_time_ext _in_);
XSTATUS CRIDDB_IsEndGuardTimeExtensionSet(CDBHANDLE *cdb_handle _in_,XBOOL* is_set _out_) ;

/* The Database will be autorefresh.
If this causes performance problems,
ask Reuven to implement semi-automatic.
*/




#endif /*end of doc*/

