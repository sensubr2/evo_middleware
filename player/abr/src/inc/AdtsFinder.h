/*
 * Copyright (c) 2011: NDS Limited 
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

#ifndef __ADTS_FINDER_H__
#define __ADTS_FINDER_H__

#include "PesFinder.h"
#include "Primitive.h"

namespace abr {
namespace demux {

/**
 * Parse AAC streams wrapped in adts (audio_data_transport_stream).
 *
 * This class ensures that each ADTS frame is wrapped in a PES header (for the purposes of
 * the demultiplexer) even if the input stream is inserting multiple frames per PES.
 */
class AdtsFinder : public iso13818_1::PesFinder {
    friend class AdtsFinderTest;
public:
    /**
     * Inspect the previous PES for multiple ADTS.
     * If found, interpolate PTS values for each based on the pts specified and 
     * the PTS of the current() frame.
     * @param[in] pts Pointer to the PTS of the next PES header (0 if not available).
     */
    virtual void onCompletedPes(const iso13818_1::PCR *pts);

private:
    /**
     * Generate PTS values for the specified collection of frames using interpolation or extrapolation.
     * @param[in] firstPTS The PTS of the first frame in the range.
     * @param[in] pts Pointer to the PTS immediately after this range (used for interpolation) or NULL if not available (use extrapolation)
     * @param[in, out] frames The frames on which to set timestamps.
     */
    void generatePts(const iso13818_1::PCR &firstPTS, const iso13818_1::PCR *pts, abr::porting::vector<iso13818_1::PES *> &frames);

    /** The last time range between PES headers in the input stream */
    Primitive<iso13818_1::PCR::PCR_BASE_TYPE> m_lastDeltaBetweenPts;

    /** The number of audio frames found between PES headers in the input stream */
    Primitive<int, 1> m_lastFrameCountPerPes;
};

} //namespace demux
} //namespace abr

#endif //__ADTS_FINDER_H__
