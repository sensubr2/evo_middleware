#ifndef _XPVR_MS_BDL_H_
#define _XPVR_MS_BDL_H_
		   						   
PUBFUNC XPVR_BDL_STATUS XPVR_BDL_MS_OpenSession(
    _in_  XCONNECTION                xcon,
    _in_  XPVRNFY_MS_SessionNfy         session_nfy_func,
    _in_  XPVRNFY_MS_ContentEventUpdate ce_update_func,
    _in_  void*                      p_user_data);

PUBFUNC XPVR_BDL_STATUS XPVR_BDL_MS_CloseSession(
    _in_ XPVR_BDL_HANDLE handle);

PUBFUNC XPVR_BDL_STATUS XPVR_BDL_MS_NotifyCeStatus(
    _in_ XPVR_BDL_HANDLE    handle, 
    _in_ XULONG             cid,
    _in_ XPVR_BDL_CE_AV_CONTENT_STATUS ce_status);

#endif /* _XPVR_MS_BDL_H_ */
