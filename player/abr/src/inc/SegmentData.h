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
#ifndef SEGMENTDATA_H
#define SEGMENTDATA_H

#include "AbrCommon.h"
#include "HttpHandleWrapper.h"
#include "ScatterCursor.h"

namespace abr {
    /**
     * This class stores the data for a DownloadableSegment (for Async transfers)
     * The fragment data is not accessible, as the ScatterCursor should be used.
     */
    class SegmentData : private porting::noncopyable
    {
        /// Handle to use to free the fragment buffer
        HttpHandleWrapper::Ptr m_httpHandle;
        /// Data recieved from async HttpClient transfer, split into 1 or more pieces
        Fragment m_fragmentBuffer;

        /// ScatterCursor referencing the entire fragment buffer
        ScatterCursor m_fragmentCursorOriginal;
        /// ScatterCursor after the fragment has been trimmed
        ScatterCursor m_fragmentCursorTrimmed;
    public:
        /**
         * Constructor - SegmentData is empty
         */
        SegmentData();
        /**
         * Destructor - if fragment data remains it will be freed
         */
        ~SegmentData();
        
        /**
         * Frees any fragment data and returns to empty state
         */
        void clear();

        /**
         * @returns true if this object is empty (setSegmentData has not been called or entire buffer has been trimmed)
         */
        bool empty() const;

        /**
         * Assigns fragment data (if any data has already been assigned it is first freed)
         * @param fragment Fragment that has been received
         * @param handle Handle to HttpClient to free Fragment
         */
        void setSegmentData(const Fragment& fragment, HttpHandleWrapper::Ptr handle);

        /**
         * Removes some of the fragment data from cursor
         * Original |-------|
         * Trimmed   |----|
         * Rrepeated calls will accumulate, so 'trimBuffer(0, 10); trimBuffer(0, 10);' is the same as 'trimBuffer(0, 20)'
         * @param left Amount of data to remove from start of buffer
         * @param right Amount of data to remove from end of buffer
         */
        void trimBuffer(unsigned int left, unsigned int right);

        /**
         * Provides the trimmed ScatterCursor, giving a view of the active fragment data for parsing/segmenting
         * @returns trimmed ScatterCursor
         */
        const ScatterCursor& getCursor() const { return m_fragmentCursorTrimmed; }
    };
} // namespace abr

#endif // SEGMENTDATA
