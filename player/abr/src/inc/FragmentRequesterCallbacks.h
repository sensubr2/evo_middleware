/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef FRAGMENTREQUESTERCALLBACKS_H
#define FRAGMENTREQUESTERCALLBACKS_H

#include "PortableObjects.h"
#include "HttpTypesAsync.h"
#include "AbrCommon.h"
#include "IFragmentRequesterProgressNotificator.h"
#include "PreprocessInfo.h"



namespace abr {
    struct PreprocessContext {
        const MemoryPoolType m_pool;
        //ABR_HTTP_HANDLE handle; // @TODO_TechDebt need this? how to tell if transfer already completed?
        IFragmentRequesterProgressNotificator* m_notificator; // @TODO_TechDebt use shared_ptr for this?
        ABR_HTTP_TRANSFER_PIECE m_block;
        PreprocessInfo m_preProcessingInfo;
        AbsoluteTimeValue m_arriveTime;
        int m_id;
        // Dash specific. Not ideal, but will just be ignored in non dash cases.
        int m_sampleNo;

        PreprocessContext(MemoryPoolType pool)
            : m_pool(pool)
            , m_notificator(NULL)
            , m_arriveTime(0)
            , m_id(0)
            , m_sampleNo(-1)
        {
            m_block.data = NULL;
            m_block.dataByteCount = 0;
        }

        PreprocessContext(MemoryPoolType pool, 
                            IFragmentRequesterProgressNotificator* notificator,
                            ABR_HTTP_TRANSFER_PIECE block,
                            const PreprocessInfo& preProcessingInfo,
                            AbsoluteTimeValue arriveTime,
                            int id,
                            int sampleNo)
            : m_pool(pool)
            , m_notificator(notificator)
            , m_block(block)
            , m_preProcessingInfo(preProcessingInfo)
            , m_arriveTime(arriveTime)
            , m_id(id)
            , m_sampleNo(sampleNo)
        {
        }

        PreprocessContext& operator=(const PreprocessContext &pc) {
            if (m_pool != pc.m_pool) {
                LOG_ERROR("Context pool mismatch!")
            }
            m_notificator = pc.m_notificator;
            m_block = pc.m_block;
            m_preProcessingInfo.clone(pc.m_preProcessingInfo);
            m_arriveTime = pc.m_arriveTime;
            m_id = pc.m_id;
            m_sampleNo = pc.m_sampleNo;
            return *this;
        }
    };
}

#endif // FRAGMENTREQUESTERCALLBACKS_H
