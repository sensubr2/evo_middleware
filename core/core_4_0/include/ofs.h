/*****************************************************************************
*  Copyright (c) 2000  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Object Filing System
*  Task/Module Name    :    OFS
*  File Name           :    OFS.H
*  Author              :    A.Boden
*  Originated          :
*
*  Description         :    The core header file for the OFS
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.13  $$Author:   BARNESR  $$Date:   Apr 09 2003 09:38:24  $
*
******************************************************************************/

#ifndef OFS_HEADER_INC
#define OFS_HEADER_INC

#include "api_ffs.h"
/**************
 *  Defines   *
 **************/
#define COOKIE "Cookie"
#define SET_COOKIE "Set-Cookie"
#define FS_IDENTIFIER "://"


/**************
 *  Protos    *
 **************/

/************************** OfsWrite.c **************************/
STATUS OFSWrite (OBJ_TAG object_tag, void *buffer, ULONG bytes_to_write,
                            ULONG *bytes_written,
                            BOOLEAN sync_flag);

/************************** OfsTask.c ***************************/
void OfsTask (void *pdata);

/************************** OfsRemov.c **************************/
STATUS OFSRemove (const UBYTE *object_name);

STATUS OFSCreateObjectTag(OBJ_TAG *p_object_tag, OFSFNCLBK SendClientEv);
STATUS OFSSetObjectProperty(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property);
STATUS OFSGetObjectProperty(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property);
STATUS OFSSetClientProperty(OFS_CLIENT_PROPERTY *client_property, OFSFNCLBK SendClientEv);
STATUS OFSSetObjectPropertyAsync(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property);

/************************** OfsOpen.c ***************************/
STATUS OFSOpen(const UBYTE *object_name, UBYTE *open_mode, ULONG object_size,
    OBJ_TAG *p_object_tag, OS_EVENT *client_ev_queue);
STATUS OFSOpenObject(const UBYTE *object_name, UBYTE *open_mode, ULONG object_size,
    OBJ_TAG *p_object_tag, OFSFNCLBK fn_callback);
STATUS OFSOpenObjectEx(const UBYTE *object_name, UBYTE *open_mode, ULONG object_size,
    OBJ_TAG object_tag, OFSFNCLBK fn_callback);
STATUS OFSReadObject(OBJ_TAG p_object_tag, UBYTE* buffer, ULONG length_to_be_read, ULONG *length_sucessfully_read, BOOLEAN sync_flag);
STATUS OFSPreload(const UBYTE *object_name);
STATUS OfsValidateObject(const UBYTE *object_name,
                         OFS_VALIDATION_MODEL model,
                         OBJ_TAG *p_obj_tag,
                         OFSFNCLBK fn_callback);

STATUS OFSOpenSync(const UBYTE *object_name, UBYTE *open_mode, UBYTE **file_base, ULONG *object_size,
    OBJ_TAG *p_object_tag);
/************************** OfsClose.c **************************/
STATUS OFSClose (OBJ_TAG object_tag);
STATUS OFSSuspend(OBJ_TAG object_tag);

/************************** OfsConn.c ***************************/
#ifdef HTTPC_USED
STATUS OFSConfigReturnPath(IP_NETWK_IFACE *if_config, OFSFNCLBK OFSSendClientEvent);
STATUS OFSConfigServer(PROXY_SERVER *proxy_config, OFSFNCLBK OFSSendClientEvent);
STATUS OFSConfigUserAgent(const UBYTE *user_agent, OFSFNCLBK OFSSendClientEvent);
STATUS OFSMakeConnection(OFSFNCLBK OFSSendClientEvent);
STATUS OFSCloseConnection(OFSFNCLBK OFSSendClientEvent);
/* Newly Added to support hybird connections */
STATUS OFSMakeConnectionEx(IP_IF_TYPE if_type, OFSFNCLBK OFSSendClientEvent);
STATUS OFSSetConnectionType(IP_IF_TYPE if_type, OFSFNCLBK OFSSendClientEvent);
STATUS OFSGetInterfaceAvailability(
                IP_IF_TYPE  if_type,
                OFSFNCLBK   OFSSendClientEvent,
                BOOLEAN     *available,
                ULONG   *accessible);
/* ULive00898856 - return path configuration changes required in http wrapper */
STATUS OfsRegisterClient (OFSFNCLBK OFSSendClientEvent);
STATUS OfsRegisterNetworkCallback (IP_IF_TYPE ifType, OFSFNCLBK OFSSendClientEvent);
void OfsGetCurrentNetworkStatus (IP_IF_TYPE ifType, OFSFNCLBK OFSSendClientEvent);
void OfsGetAppConfiguredUserAgent(MEMORY_TAG * user_agent_tag);
/* ULive01480904 */
#ifdef OPEN_RG_SUPPORTED
STATUS OfsDeactivateOpenRG (void);
#endif
#ifndef IOFS_NEW_INTERFACE  /* if verifier is not using new iOFS interface */
STATUS OFSSetSecurityMode(UBYTE *security_blob);
#else
STATUS OFSSetSecurityMode(UBYTE *security_blob, OFSFNCLBK OFSSendClientEvent);
#endif  /* end of if iOFS not defined */
STATUS OFSPost(const UBYTE *object_name, ULONG data_size, const UBYTE *p_data,
    OBJ_TAG *p_object_tag, OFSFNCLBK SendClientEv);

STATUS OFSPostEx( const UBYTE *object_name,
                 ULONG data_size,
                 const UBYTE *p_data,
                 OBJ_TAG object_tag,
                 OFSFNCLBK SendClientEv);
#endif /* HTTPC_USED */

/************************** OfsUpDte.c **************************/
STATUS OFSRequestStartMonitoringObject(const UBYTE *object_name, TAG *tag,
                                       OS_EVENT *client_ev_queue);
STATUS OFSRequestStopMonitoringObject(TAG tag);

STATUS OFSGetCommLinkState(COMM_LINK_IF_TYPE comm_link_type,
                             UBYTE if_device_no,
                             COMM_LINK_STATE * comm_link_state);              /* SKK */

STATUS OfsGetDSMCCObjNameList(UBYTE *carousel_id_tag,
                              USHORT *no_of_objects,
                              OBJECT_REQUEST *object_request,
                              OBJ_NAME_LIST *obj_name_list,
                              BOOLEAN count_only_flag);


STATUS OfsDSMCCScheduleObjectModules(OBJ_NAME_LIST *obj_name_list,
                                     USHORT no_of_objects);

STATUS Ofs_ConvertFFStoOFSErr(FFS_ERROR ffs_err);
FFS_ERROR COREFFS_Open(const UBYTE *filename,OPEN_MODE open_mode, const ULONG file_size,
                       const BOOLEAN create,  ULONG *file_id, const ULONG open_flag);
FFS_ERROR COREFFS_Close(const ULONG file_id);
FFS_ERROR COREFFS_Write(const ULONG file_id, const ULONG offset, const UBYTE *data,
                        const ULONG length,const ULONG write_flag);
FFS_ERROR COREFFS_Read(const ULONG file_id, const ULONG offset, UBYTE *data,  ULONG * length);
FFS_ERROR COREFFS_Delete(const UBYTE *filename);
FFS_ERROR COREFFS_GetFileInfo(const UBYTE *filename, ULONG *file_id, ULONG *file_size);
FFS_ERROR COREFFS_GetFileSize(const ULONG file_id, ULONG *file_size);
FFS_ERROR COREFFS_CreateDirectory(UBYTE *dir_name);
FFS_ERROR COREFFS_GetFileSize(const ULONG file_id, ULONG *file_size);
FFS_ERROR COREFFS_DeleteDirectory(UBYTE *dir_name);

STATUS OfsGetQuotaUsedSizeObject(LONG sam_client_id, MW_LONG64 *quota_size);
STATUS OfsGetQuotaObject(LONG sam_client_id , MW_LONG64 *quota_size);
STATUS Ofs_DeleteDirectory(UBYTE *pdirpath);

#endif /* OFS_HEADER_INC */

