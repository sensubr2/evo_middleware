/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef ACCESSUNITDISPATCHER_H
#define ACCESSUNITDISPATCHER_H

#include "AbrCommon.h"
#include "AccessUnitSegment.h"
#include "ConsumerCallback.h"

namespace abr {
namespace deliverer {
namespace demux {

/**
 * Helper to put the content of the vector (V) into the array (A) for use in a callback.
 */
template<typename A, typename V>
void assignToAbrStruct(A &a, const V &v) {
    a._data = &v.front();
    a._dataCount = v.size();
}

/**
 * Populate a vector of NALs to pass into a callback.
 * @param[in] nals The source NAL collection (internal representation for automatic memory management).
 * @param[out] nalVector The destination NAL collection (with no memory management, just a copy).
 */
template<typename T>
static void populateNalVector(const iso14996_10::NALS &nals, T &nalVector) {
    for(iso14996_10::NALS::const_iterator i = nals.begin();i!=nals.end();++i) {
        ABR_H264_NAL nal;
        nal._nalTypeByte = i->m_nalTypeByte;
        assignToAbrStruct(nal, i->m_data);
        nalVector.push_back(nal);
    }
}

    class AccessUnitDispatcher
    {
    public:
        /**
         * @param callback Callback for deliveries
         */
        AccessUnitDispatcher(DelivererCallback &callback);

        /**
         * Calls delivery callback for segment
         * @param s AccessUnitSegment to deliver
         * @param videoPid PID for video PES
         * @param audioPid PID for audio PES
         */
        void deliverSegment(AccessUnitSegment &s, abr_uint16_t videoPid, abr_uint16_t audioPid, ABR_TRICK_MODE_TYPE trickModeType);

        /**
         * Calls demux data available callback
         * @param segments list of segments that are ready for delivery
         * @returns true if the callback was made
         */
        bool deliverDemuxDataAvailable(const AccessUnitSegment::LIST &segments);

    private:
        DelivererCallback& m_callback;
        /**
         * The original functionality used with the original Android integration
         * errantly returned the 27mHz PCR value (as opposed to the 90kHz value
         * encoded in the actual TS packets). To allow a more flexible environment
         * to support the good/bad behavior - whichever that may be - we'll bake the
         * selection into the constructor. If somebody ever needs to tinker with it
         * they will need to expose the option through to the host, but for now
         * it'll be left as a build-time switch.
         */
        enum PcrClockBase {
            return_90kHz_pcr,
            return_27mHz_pcr
        };
        Primitive<PcrClockBase, return_90kHz_pcr> m_pcrClockBase;
    };

} // namespace demux
} // namespace deliverer
} // namespace abr

#endif // ACCESSUNITDISPATCHER_H
