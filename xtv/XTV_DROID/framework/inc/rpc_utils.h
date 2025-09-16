#ifndef _RPC_UTILS_
#define _RPC_UTILS_
//JU@NDS for MOR 
//#include "opentvx.h"
#include "xtvtypes.h"
#include "xtv1_037.h"
#include "x37_init.h"
#include "xt_t048.h"


//XSTATUS get_xsi_client_handle(o_handle *xsi_handle /* \XRPC OUT */ );

//XSTATUS get_event_info( o_handle sky_event_handle, 
//                       char *event_name /* \XRPC OUT SIZENULL SIZECONST(256)*/ , 
//                       time_o *start_time /* \XRPC OUT */ , 
//                       time_in *duration /* \XRPC OUT */ );

#ifdef XAPP_PROJECT_XTV6
   /* \XRPC_OFF*/ 
#endif
XSTATUS GetConflictHandle( _in_  XRCM_CONFLICT_TYPE conf_type , 
						   _in_  XPROGRAM_ID prog_id , 
						   _in_  E_XRCM_DISK_CONF_MODE mode , 
						   _in_  XCLIENT_ID client_id, 
						   _out_ XRCM_CONFLICT_HANDLE * conflict_handle       /* \XRPC OUT*/ ,
						   _out_ XBOOL * conflict_exists                      /* \XRPC OUT*/ ) ;


XSTATUS GetLiveConflictHandle ( _in_  XRCM_CONFLICT_TYPE conf_type , 
								_in_  E_XRCM_DISK_CONF_MODE mode , 
								_in_  XCLIENT_ID client_id , 
								_in_  XUSHORT channel ,
								_in_  int dest , 
								_in_  XPVR_LIVE_CONFIG live_config ,								
								_out_ XRCM_CONFLICT_HANDLE * conflict_handle  /* \XRPC OUT*/ ,  
								_out_ XBOOL * conflict_exists                 /* \XRPC OUT*/ ) ;

#ifdef XAPP_PROJECT_XTV6
   /* \XRPC_ON*/ 
#endif

PUBFUNC XSTATUS RPC_UTIL_GetPropNumberUCHAR( _in_  XCATHANDLE     cat_handle,
										     _in_  XPROGHANDLE prog_handle,
										     _in_  XCATALOG_PROP prop_num,
										     _out_ XUCHAR         *pVal   /* \XRPC OUT */);

PUBFUNC XSTATUS RPC_UTIL_GetPropNumberUSHORT( _in_  XCATHANDLE     cat_handle,
										     _in_  XPROGHANDLE prog_handle,
										     _in_  XCATALOG_PROP prop_num,
										     _out_ XUSHORT         *pVal   /* \XRPC OUT */);
//JU@NDS for MOR
//XSTATUS RegisterTaskOnOTV ();

XSTATUS PrintToLog(XUCHAR* message /* \XRPC IN SIZENULL SIZECONST(256) */);

XSTATUS GetImageVersions(_out_ char *project /* \XRPC OUT SIZENULL SIZECONST(256)*/, 
						 _out_ char *platform /* \XRPC OUT SIZENULL SIZECONST(256)*/, 
						 _out_ char *tree_version /* \XRPC OUT SIZENULL SIZECONST(256)*/, 
						 _out_ char *xtv_version	 /* \XRPC OUT SIZENULL SIZECONST(256)*/);

XSTATUS GET_TYPE2STR_Xprop(_out_ char *name /* \XRPC OUT SIZENULL SIZECONST(256)*/ , int prop);
XSTATUS GET_TYPE2STR_XeventStatus(_out_ char *name /* \XRPC OUT SIZENULL SIZECONST(256)*/ , int status);
XSTATUS GET_TYPE2STR_XrecordReason(_out_ char *name /* \XRPC OUT SIZENULL SIZECONST(256)*/ , int reason);
void RPC_TestPsc_Set_Client_PowerNeed();


#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER
XSTATUS RPC_GetPvrStatus(XINIT_PVR_STATUS *pstatus/* \XRPC OUT*/);

XSTATUS RPC_Device_ADD_Remove(XCONMGR_EVENT action);
XSTATUS RPC_Fill_device_details(XCONMGR_MESSAGE *dev_details/* \XRPC IN*/,XCONMGR_EVENT action);
#endif
#endif  /* _RPC_UTILS_ */

