/*
  Copyright (c) NDS Limited 2016

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the license that you have entered into with NDS Limited.
  Use of this material without an express license from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/
/*


\*****************************************************************************/

#ifndef _AVCU_CDM_STATEMACHINE_HPP_
#define _AVCU_CDM_STATEMACHINE_HPP_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#ifdef __cplusplus
extern "C"
{
#endif
    /* includes of c header files */
#include "avcu_cdm_api.h"
#ifdef __cplusplus
}
#endif
#include "avcu_cdm_decrypter.hpp"
/***************************************************************************** \
  \Class
\*****************************************************************************/
#ifdef __cplusplus


namespace CDMCPP
{
    class CdmDecrypterState
    {
        public:
            CdmDecrypterSession *m_cdmDecrypterSession;

            CdmDecrypterState(CdmDecrypterSession *cdmDecrypterSession){m_cdmDecrypterSession=cdmDecrypterSession;}
            virtual ~CdmDecrypterState(){};
            virtual void handleStateEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen) = 0;
    };

    class CdmDecrypterStatePending: public CdmDecrypterState
    {
        public:
            CdmDecrypterStatePending(CdmDecrypterSession *cdmDecrypterSession):CdmDecrypterState(cdmDecrypterSession){}
            void handleStateEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen);
    };

    class CdmDecrypterStateStart: public CdmDecrypterState
    {
        public:
            CdmDecrypterStateStart(CdmDecrypterSession *cdmDecrypterSession):CdmDecrypterState(cdmDecrypterSession){}
            void handleStateEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen);
    };

    class CdmDecrypterStateError: public CdmDecrypterState
    {
        public:
            CdmDecrypterStateError(CdmDecrypterSession *cdmDecrypterSession):CdmDecrypterState(cdmDecrypterSession){}
            void handleStateEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen);
    };

    class CdmDecrypterStateClose: public CdmDecrypterState
    {
        public:
            CdmDecrypterStateClose(CdmDecrypterSession *cdmDecrypterSession):CdmDecrypterState(cdmDecrypterSession){}
            void handleStateEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen);
    };

    class CdmDecrypterStateReady: public CdmDecrypterState
    {
        public:
            CdmDecrypterStateReady(CdmDecrypterSession *cdmDecrypterSession):CdmDecrypterState(cdmDecrypterSession){}
            void handleStateEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen);
    };

    SYSTEM_STATUS AVCU_CDM_StateMachine_MediaKeyRemove(const uint8_t *pEventData, uint32_t eventDataLen);

    SYSTEM_STATUS AVCU_CDM_StateMachine_SendStatusToClient(const uint8_t *pEventData, uint32_t eventDataLen, SYSTEM_STATUS err_status);
};

#endif   /* _cplusplus_ */
#endif /* _AVCU_CDM_STATEMACHINE_HPP_ */

