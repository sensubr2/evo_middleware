#include <stdafx.h>
#define __wtypes_h__

extern "C" {
#include <xtv1_037.h>
#include <xt_t048.h>
};

extern "C"{
	int AMS_IsPvrModeEnabled(){
		return 1;
	}
}
namespace std {
	ostream &operator << (ostream &os,const XTIME& tm) {
		os << tm.time;
		os << ' ';
		os << tm.milli;
		return os;
	}
	istream &operator >> (istream &is,XTIME & tm) { 
		char blank;
		is >> tm.time;
		is >> blank;
		is >> tm.milli;
		return is;
	}
	/*
	ostream &operator << (ostream &os,const MW_EVENT_REF& evRef) {
		os << evRef.prog_object_id << ' ' << evRef.channel_object_id << ' ' << evRef.frequency_index << ' ' << evRef.network << ' ' << evRef.start_time;
		return os;
	}
	istream &operator >> (istream &is,MW_EVENT_REF & evRef) { 
		char blank;
		is >> evRef.prog_object_id;
		is >> blank;
		is >> evRef.channel_object_id;
		is >> blank;
		is >> evRef.frequency_index;
		is >> blank;
		is >> evRef.network;
		is >> blank;
		is >> evRef.start_time;
		return is;
	}   	
	ostream &operator << (ostream &os,const XLOCATOR_EVENT& locEv) {
		os << locEv.tag << ' ' << locEv.frequency_index << ' ' << locEv.network << ' ' <<locEv.prog_object_id << ' ' << locEv.channel_object_id << ' ' << locEv.start_time;
		return os;
	}
	istream &operator >> (istream &is,XLOCATOR_EVENT & locEv) { 
		char blank;
		is >> locEv.tag;
		is >> blank;
		is >> locEv.frequency_index;
		is >> blank;
		is >> locEv.network;
		is >> blank;
		is >> locEv.prog_object_id;
		is >> blank;
		is >> locEv.channel_object_id;
		is >> blank;
		is >> locEv.start_time;
		return is;
	} */  
}

/************************************************************************/
/* XCATALOG                                                             */
/************************************************************************/
BMOCK_FUNCTION(XSTATUS,
			   XCATALOG_SetClient,2,(
			   IN(XCATHANDLE,catHandle),
			   IN(XCLIENT_ID,clientId)))

BMOCK_FUNCTION(XSTATUS,
			   XCATALOG_Open,2,(
			   IN(XCATHANDLE *,pCat_handle),
			   IN(XUCHAR *,cat_name)))

BMOCK_FUNCTION(XSTATUS,
			   XCATALOG_FilterSortType,3,(
			   IN(XCATHANDLE,cat_handle),
			   IN(XFILTER_FUNC_TYPE,filter_type),
			   IN(XSORT_FUNC_TYPE,sort_type)))

BMOCK_FUNCTION(XSTATUS,
			   XCATALOG_GetPropBool,4,(
			   IN(XCATHANDLE,cat_handle),
			   IN(XPROGHANDLE,prog_handle),
			   IN(XCATALOG_PROP,prop_num),
			   OUT(XBOOL*,pVal)))

BMOCK_FUNCTION(XSTATUS,
			   XCATALOG_GetPropNumber,4,(
			   IN(XCATHANDLE,cat_handle),
			   IN(XPROGHANDLE,prog_handle),
			   IN(XCATALOG_PROP,prop_num),
			   OUT(XULONG*,pVal)))

BMOCK_FUNCTION(XSTATUS,
			   XPVR_GetRecordTime,2,(
			   IN(XCONNECTION,play_xcon),
			   OUT(XTIME*,pRecord_time)))

BMOCK_FUNCTION(XSTATUS,
			   XPVR_GetSpeed,2,(
			   IN(XCONNECTION,play_handle),
			   OUT(XLONG*,pSpeed)))

BMOCK_FUNCTION(XSTATUS,
			   XPVR_GetProgramId,2,(
			   IN(XCONNECTION,connection),
			   OUT(XPROGRAM_ID*,pProg_id)))

BMOCK_FUNCTION(XSTATUS,
			   XCATALOG_FindById,3,(
			   IN(XCATHANDLE,cat_handle),
			   OUT(XPROGHANDLE*,pProg_handle),
			   IN(XPROGRAM_ID,id)))

BMOCK_FUNCTION(XSTATUS,
			   XCATALOG_FreeProgramHandle,2,(
			   IN(XCATHANDLE,cat_handle),
			   IN(XPROGHANDLE,prog_handle)))

BMOCK_FUNCTION(XSTATUS,
			   XCATALOG_GetPropData,4,(
			   IN(XCATHANDLE,cat_handle),
			   IN(XPROGHANDLE,prog_handle),
			   IN(XCATALOG_PROP,prop_num),
			   RAW_MEM(OUT,XDATA*,pData,sizeof(XLOCATOR_EVENT))))

/************************************************************************/
/* XCLIENT                                                              */
/************************************************************************/

BMOCK_FUNCTION(XSTATUS,
			   XCLIENT_Add,2,(
			   IN_PTR(XUCHAR*,client_name),
			   OUT(XCLIENT_ID*,pClient_id)))

BMOCK_FUNCTION(XSTATUS,
			   XCLIENT_Open,3,(
			   IN(XCLIENT_ID,client_id),
			   IN(XCLIENT_NOTIFY_TYPE,notify_type),
			   CLBK(XCLIENT_notifyFUNC,func)))

BMOCK_FUNCTION(XSTATUS,
			   XCLIENT_SetPropNumber,3,(
			   IN(XCLIENT_ID,client_id),
			   IN(XCLIENT_PROP,prop_num),
			   IN(XULONG,val)))
			   

/************************************************************************/
/* TV_core                                                              */
/************************************************************************/

/*BMOCK_FUNCTION(XSTATUS,
			   XMW_LOCATOR_EVENT_Read,3,(
			   IN(const XLOCATOR_EVENT*,event_ref),
			   OUT(XBOOL*,pValid_event_id),
			   OUT(MW_EVENT_REF*,pMw_event_ref)))*/

