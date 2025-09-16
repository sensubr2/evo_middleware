#ifndef _RPC_UTILS_
#define _RPC_UTILS_
 
#include "opentvx.h"
#include "xtvtypes.h"
#include "xtv1_037.h"

XSTATUS get_xsi_client_handle(o_handle *xsi_handle /* \XRPC OUT */ );

XSTATUS get_event_info( o_handle sky_event_handle, 
                       char *event_name /* \XRPC OUT SIZENULL SIZECONST(256)*/ , 
                       time_o *start_time /* \XRPC OUT */ , 
                       time_in *duration /* \XRPC OUT */ );

XSTATUS GetConflictHandle( _in_  XRCM_CONFLICT_TYPE conf_type , 
						   _in_  XPROGRAM_ID prog_id , 
						   _in_  E_XRCM_DISK_CONF_MODE mode , 
						   _in_  XCLIENT_ID client_id, 
						   _out_ XRCM_CONFLICT_HANDLE * conflict_handle       /* \XRPC OUT*/ ,
						   _out_ XBOOL * conflict_exists                      /* \XRPC OUT*/ ) ;

/*XSTATUS GetLiveConflictHandle ( _in_  XRCM_CONFLICT_TYPE conf_type , 
								_in_  E_XRCM_DISK_CONF_MODE mode , 
								_in_  XCLIENT_ID client_id , 
								_in_  XLOCATOR src ,
								_in_  XLOCATOR dest , 
								_in_  XPVR_LIVE_CONFIG live_config ,								
								_out_ XRCM_CONFLICT_HANDLE * conflict_handle   ,  
								_out_ XBOOL * conflict_exists                  ) ;
*/

XSTATUS GetLiveConflictHandle ( _in_  XRCM_CONFLICT_TYPE conf_type , 
								_in_  E_XRCM_DISK_CONF_MODE mode , 
								_in_  XCLIENT_ID client_id , 
								_in_  XUSHORT channel ,
								_in_  int dest , 
								_in_  XPVR_LIVE_CONFIG live_config ,								
								_out_ XRCM_CONFLICT_HANDLE * conflict_handle  /* \XRPC OUT*/ ,  
								_out_ XBOOL * conflict_exists                 /* \XRPC OUT*/ ) ;

PUBFUNC XSTATUS RPC_UTIL_GetPropNumberUCHAR( _in_  XCATHANDLE     cat_handle,
										     _in_  XPROGHANDLE prog_handle,
										     _in_  XCATALOG_PROP prop_num,
										     _out_ XUCHAR         *pVal   /* \XRPC OUT */);

PUBFUNC XSTATUS RPC_UTIL_GetPropNumberUSHORT( _in_  XCATHANDLE     cat_handle,
										     _in_  XPROGHANDLE prog_handle,
										     _in_  XCATALOG_PROP prop_num,
										     _out_ XUSHORT         *pVal   /* \XRPC OUT */);

XSTATUS RegisterTaskOnOTV ();

XSTATUS PrintToLog(XUCHAR* message /* \XRPC IN SIZENULL SIZECONST(256) */);

#endif  /* _RPC_UTILS_ */

