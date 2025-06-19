#if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD))

#ifndef _APPVODSERVER_H_
#define _APPVODSERVER_H_


/*******************************************************************************
 *  Function    : ENGAPIGetVODGroupIDInfo_Stub
 *  Description : refer to ENGAPIGetVODGroupIDInfo
 *
 *  Parameters  : Get Audio Control
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIGetVODGroupIDInfo_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);



#endif

#endif /*#if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD))*/

