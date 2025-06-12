/*
 * Copyright (c) 2012: NDS Limited 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#include "SegmentData.h"

namespace abr {
    
    SegmentData::SegmentData() {}

    SegmentData::~SegmentData() {
        clear();
    }

    void SegmentData::clear() {
        m_fragmentCursorOriginal.clear();
        m_fragmentCursorTrimmed.clear();

        if(m_httpHandle) {
            if(!m_fragmentBuffer.empty()) {
                m_httpHandle->freeFragment(m_fragmentBuffer);
            }
        }
        m_fragmentBuffer.clear();
        m_httpHandle.reset();
    }

    void SegmentData::setSegmentData(const Fragment& fragment, HttpHandleWrapper::Ptr handle) {
        clear();
        m_httpHandle = handle;
        m_fragmentBuffer = fragment;
        for(Fragment::const_iterator piece = m_fragmentBuffer.begin(); piece != m_fragmentBuffer.end(); ++piece) {
            m_fragmentCursorOriginal.addBuffer(piece->data, piece->dataByteCount);
        }
        m_fragmentCursorTrimmed = m_fragmentCursorOriginal;
    }

    void SegmentData::trimBuffer(unsigned int left, unsigned int right) {
        ScatterCursor trimmed = ScatterCursor(m_fragmentCursorTrimmed, m_fragmentCursorTrimmed.getRemainingBytes() - right);
        trimmed.move(left);
        m_fragmentCursorTrimmed = trimmed;
    }
    
    bool SegmentData::empty() const {
        return m_fragmentBuffer.empty() || (m_fragmentCursorTrimmed.getRemainingBytes() == 0);
    }

} // namespace abr // LCOV_EXCL_LINE

