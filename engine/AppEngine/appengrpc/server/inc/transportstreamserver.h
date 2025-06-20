/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  AppEngine
*  Task/Module Name    :  TransportStream Support
*  File Name           :
*  Author              :  Rajendrak
*  Originated          :
*
*  Description         :  Generic interface between the client(EPG/ITV/BROWSER/NF)
*                         and server for TransportStream.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/

#ifndef _TRANSPORTSTREAM_SERVER_H_
#define _TRANSPORTSTREAM_SERVER_H_

/*******************************************************************************
 *  Function    : ENGAPITransportStreamRegisterSignalQualityHandler_Stub
 *  Description : To register callback
 *
 *  Parameters  : _in_ register/deregister, callback
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPITransportStreamRegisterSignalQualityHandler_Stub(BOOLEAN reg,
                                                                     uint8_t *pl,
                                                                     uint32_t pl_sz,
                                                                     IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPITransportStreamRegisterSignalQualityExHandler_Stub
 *  Description : To register callback
 *
 *  Parameters  : _in_ register/deregister, callback
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPITransportStreamRegisterSignalQualityExHandler_Stub(BOOLEAN reg,
                                                                       uint8_t *pl,
                                                                       uint32_t pl_sz,
                                                                       IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPITransportStreamEnableSignalQualityExMonitoring_Stub
 *  Description : Refer ENGAPITransportStreamEnableSignalQualityExMonitoring
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPITransportStreamEnableSignalQualityExMonitoring_Stub(uint32_t msg_id,
                                                                        uint8_t *pl,
                                                                        uint32_t pl_sz,
                                                                        IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef_Stub
 *  Description : Refer ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef_Stub(uint32_t msg_id,
                                                                            uint8_t *pl,
                                                                            uint32_t pl_sz,
                                                                            IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPITransportStreamGetFrontEndTypes_Stub
 *  Description : Refer ENGAPITransportStreamGetFrontEndTypes
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPITransportStreamGetFrontEndTypes_Stub(uint32_t msg_id,
                                                         uint8_t *pl,
                                                         uint32_t pl_sz,
                                                         IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPITransportStreamGetStartupEntryPointInfo_Stub
 *  Description : Refer ENGAPITransportStreamGetStartupEntryPointInfo
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPITransportStreamGetStartupEntryPointInfo_Stub(uint32_t msg_id,
                                                                uint8_t *pl,
                                                                uint32_t pl_sz,
                                                                IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPITransportStreamGetTSFromIndexSrc_Stub
 *  Description : Refer ENGAPITransportStreamGetTSFromIndexSrc
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPITransportStreamGetTSFromIndexSrc_Stub(uint32_t msg_id,
                                                               uint8_t *pl,
                                                               uint32_t pl_sz,
                                                               IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPITransportStreamRegisterSignalLockHandler_Stub
 *  Description : Stub
 *
 *  Parameters  : Register/Deregister, Callback
 *  Returns     : SYSTEM_STATUS_OK on success else failure.
 ******************************************************************************/
SYSTEM_STATUS ENGAPITransportStreamRegisterSignalLockHandler_Stub(BOOLEAN reg,
                                                                  uint8_t *pl,
                                                                  uint32_t pl_sz,
                                                                  IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPITransportStreamGetCurrentTuningStatus_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/

SYSTEM_STATUS ENGAPITransportStreamGetCurrentTuningStatus_Stub(uint32_t msg_id,
                                                              uint8_t *pl,
                                                              uint32_t pl_sz,
                                                              IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPITransportStreamTuneToTransportStream_Stub
 *  Description : Refer ENGAPITransportStreamEnableSignalQualityExMonitoring
 *
 *  Parameters  :Handler arguments
 *  Returns     : SYSTEM_STATUS.
 ******************************************************************************/
SYSTEM_STATUS ENGAPITransportStreamTuneToTransportStream_Stub(uint32_t msg_id,
                                                         uint8_t *pl,
                                                         uint32_t pl_sz,
                                                         IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPITransportStreamEnableSignalQualityMonitoring_Stub
 *  Description : Refer ENGAPITransportStreamEnableSignalQualityMonitoring
 *
 *  Parameters  :Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPITransportStreamEnableSignalQualityMonitoring_Stub(uint32_t msg_id,
                                                         uint8_t *pl,
                                                         uint32_t pl_sz,
                                                         IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPITransportStreamGetDeliveryDescriptorFromXconn_Stub
 *  Description : Refer ENGAPITransportStreamGetDeliveryDescriptorFromXconn
 *
 *  Parameters  :Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPITransportStreamGetDeliveryDescriptorFromXconn_Stub(uint32_t msg_id,
                                                         uint8_t *pl,
                                                         uint32_t pl_sz,
                                                         IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPITransportStreamGetCurrentServiceLocator_Stub
 *  Description : Refer ENGAPITransportStreamGetCurrentServiceLocator
 *
 *  Parameters  :Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPITransportStreamGetCurrentServiceLocator_Stub( uint32_t msg_id,
                                                                uint8_t *pl,
                                                                uint32_t pl_sz,
                                                                IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPITransportStreamGetDescriptorInfo_Stub
 *  Description : Refer ENGAPITransportStreamGetDescriptorInfo
 *
 *  Parameters  :Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPITransportStreamGetDescriptorInfo_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg);

#endif /* _TRANSPORTSTREAM_SERVER_H_ */

