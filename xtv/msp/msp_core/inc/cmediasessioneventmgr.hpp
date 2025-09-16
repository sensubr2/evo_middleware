/*****************************************************************************
*  Copyright (c) 2007  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :   PDL
*  Task/Module Name     :   Media Session Provider (MSP)
*  File Name            :   cmediasessioneventmgr.hpp
*  Author               :   R.Vijay
*  Originated           :   14/05/2007
*
*  Description          :   Definition of class CMediaSessionEventMgr.
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date             Version     Author          Changes
*  ---------------------------------------------------------------------------
*  May 14, 2007     1.00        vijayr          Initial version
*
******************************************************************************/

#ifndef MEDIASESSIONEVENTMGR_HPP
#define MEDIASESSIONEVENTMGR_HPP

#include "mspinc.h"
#ifdef ENABLE_EMD
#include "db_client_api.h"
#endif

class CMediaSessionEventMgr : public CLoggedObject {

    private:

    CList            m_eventSrcList [MAX_SRC_TYPES];
    CMutex           m_eventSrcMutex;
    ULONG            m_diskSpaceThresholdKB;
#ifdef ENABLE_SYNC_AND_GO
    CList            m_catalogUpdateList;
    CMutex           m_catalogListMutex;
#endif

    CMediaSessionEventMgr ();

    public:

    static CMediaSessionEventMgr* GetInstance ();

    MSP_STATUS FindMediaSession (MEDIA_SESSION_EVENT_SRC_TYPE srcType,
                                 MEDIA_SESSION_EVENT_SRC_HANDLE srcHandle,
                                 MEDIA_SESSION_HANDLE *pSessHandle);

    MSP_STATUS AddMediaSessionEventSrc (MEDIA_SESSION_HANDLE sessHandle,
                                        MEDIA_SESSION_EVENT_SRC_TYPE srcType,
                                        MEDIA_SESSION_EVENT_SRC_PARAMS srcParams,
                                        MEDIA_SESSION_EVENT_SRC_HANDLE srcHandle);

    MSP_STATUS AddMediaSessionEventSources (MEDIA_SESSION_HANDLE sessHandle,
                                            CList *pEvtSrcList);

    MSP_STATUS RemoveMediaSessionEventSrc (MEDIA_SESSION_HANDLE sessHandle,
                                           MEDIA_SESSION_EVENT_SRC_TYPE srcType,
                                           MEDIA_SESSION_EVENT_SRC_HANDLE srcHandle);

    MSP_STATUS RemoveMediaSessionEventSources (MEDIA_SESSION_HANDLE sessHandle,
                                               MEDIA_SESSION_EVENT_SRC_PARAMS srcParams);


    MSP_STATUS RemoveMediaSession (MEDIA_SESSION_HANDLE sessHandle);
#ifdef ENABLE_EMD
    void FindAllTranscodeBookings (DBP_NOTIFY_PL *pNotifyParams);

    SYSTEM_STATUS FindAllTranscodeDBBookings(ULONG prog_id,ULONG *int_result_list,ULONG *trans_stat_list, int *result_list);

    static void PVRDBNotifyClBk(DBC_CLIENT_HANDLE client_handle,uint32_t event,void * payload);
#ifdef ENABLE_SYNC_AND_GO
    static void InternalNotificationClBk(DBC_CLIENT_HANDLE	 client_handle, void *	payload);
#endif

#else
    void FindAllTranscodeBookings (XCLIENT_notifyParams *pNotifyParams);
#endif

    BOOL IsDiskFreeSpaceThresholdReached (void);

    void SetDiskFreeSpaceThreshold (ULONG diskFreeSpaceThreshold);

    MSP_STATUS GetDiskFreeSpace (ULONG *diskFreeSpace);

    void AddCatalogUpdateToList (MEDIA_SESSION_CATALOG_UPDATE_LIST catalog_update);

    void GetCatalogUpdateList (CList *catalogUpdateList);

    static XSTATUS PSCNotifyFunc (XCLIENT_ID clientId, XCLIENT_notifyParams *pNotifyParams);

    static void CTMStateNotifyFunc (CTM_SESSION_HANDLE session,
                                    CTM_TRANSFER_HANDLE transfer,
                                    CTM_CONTENT_TYPE tranfer_type,
                                    CTM_TRANSFER_EVENT event,
                                    CTM_LISTENER_NOTIFY_PARAMS_HANDLE params);

    static void CTMProgressNotifyFunc (CTM_TRANSFER_HANDLE transfer_handle,
                                       CTM_LISTENER_PROGRESS_NOTIFY_EVENT event,
                                       CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle);

    static void RCMRetryFunc (XRCM_JOB_HANDLE job);

    static void RCMPerformInstructionFunc (RCM_INSTRUCTION_ITERATOR instructionIterator);

    static void IMPEXPNotifyFunc (IMPEXP_HANDLE handle,
                                  IMPEXP_SESSION_CALLBACK_EVENT event,
                                  XSTATUS stat,
                                  void* tag);

    static void FLMNotifyOpenFunc (FLM_CallbackObject* cb,
                                   FLM_STATUS stat);

    static void FLMNotifyCloseFunc (FLM_CallbackObject* cb,
                                    FLM_STATUS stat);

    static void FLMNotifySetOptFunc (FLM_CallbackObject* cb,
                                     FLM_STATUS stat);

    static void FLMNotifyReadDataFunc(FLM_CallbackObject* cb,
                                      FLM_size_t size,
                                      FLM_STATUS stat);

    static void FLMNotifyGetInfoFunc (FLM_CallbackObject* cb,
                                      FLM_STATUS stat);

    static void FLMNotifyAbortFunc (FLM_CallbackObject* cb,
                                    FLM_STATUS stat);

    static void FLMNotifyReadHeaderFunc (FLM_CallbackObject* cb,
                                         FLM_size_t size,
                                         FLM_STATUS stat);

    static void FLMNotifyWriteHeaderFunc (FLM_CallbackObject* cb,
                                          FLM_size_t size,
                                          FLM_STATUS stat);

    static void FLMNotifyWriteDataFunc (FLM_CallbackObject* cb,
                                        FLM_size_t size,
                                        FLM_STATUS stat);

    static void FLMNotifyErrorFunc (FLM_CallbackObject* cb, FLM_STATUS stat);

#ifdef ENABLE_SYNC_AND_GO
    static USHORT PlayerNotifyFunc (PLAYER_CLIENT_HANDLE handle,
                                    PLAYER_NOTIFY_PAYLOAD *params );
#endif /* ENABLE_SYNC_AND_GO */
    /* Add call backs for each of event sources here (more static functions).*/

};


#endif
