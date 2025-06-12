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

#include "AdtsFinder.h"
#include "AudioFrameHeaderParser.h"

namespace legacy_abr {
namespace demux {

/**
 * Using linear interpolation, work out the value of an item based on a range and known number of items for that range.
 * This will work for extrapolation too ...
 *
 */
template<typename T>
T interpolateValue(const T deltaForAllItems, const int item, const int totalItemCount) {
    return deltaForAllItems * item / totalItemCount;
}

void AdtsFinder::generatePts(const legacy_iso13818_1::PCR &firstPTS, const legacy_iso13818_1::PCR *pts, legacy_abr::porting::vector<legacy_iso13818_1::PES *> &audioFrames) {
    //the number of frames is now known (size of frames) so interpolate
    //the PTS of each intermediate frame
    if(!audioFrames.empty()) {
        //frame count includes all the frames in the input collection which includes the one
        //in the existing PES structure
        const int frameCount = audioFrames.size();
        //if the end PTS is specified then interpolate from the last PTS and that value
        if(pts != 0) {
            const legacy_iso13818_1::PCR::PCR_BASE_TYPE delta((*pts - firstPTS).getValue());
            //see if the number of frames or delta between pes has changed
            if(m_lastDeltaBetweenPts != delta || m_lastFrameCountPerPes != frameCount) {
                //for logging, calculate the frame durations and see if there's a change
                {
                    const legacy_iso13818_1::PCR::PCR_BASE_TYPE previousFrameDuration = interpolateValue(m_lastDeltaBetweenPts, 1, m_lastFrameCountPerPes);
                    const legacy_iso13818_1::PCR::PCR_BASE_TYPE currentFrameDuration = interpolateValue(delta, 1, frameCount);
                    if(previousFrameDuration != currentFrameDuration) {
                        LOG_MILESTONE("Changing average frame duration from "
                            + legacy_abr::porting::lexical_cast<legacy_abr::porting::string>(previousFrameDuration) + 
                            " to " 
                            + legacy_abr::porting::lexical_cast<legacy_abr::porting::string>(currentFrameDuration));
                    }
                }
                //update the details for the interpolation process
                m_lastDeltaBetweenPts = delta;
                m_lastFrameCountPerPes = frameCount;
            } //else the details are unchanged so just use them again
        } else if(m_lastFrameCountPerPes != frameCount) {
            //In this case, the end pts is not known and the number of frames to use for
            //interpolation does not match the number of frames from last time.
            //Extrapolate the range based on the ratio of frames (we can only assume that
            //the frame duration has not changed)
            m_lastDeltaBetweenPts = interpolateValue(m_lastDeltaBetweenPts, frameCount, m_lastFrameCountPerPes);
            m_lastFrameCountPerPes = frameCount;
        } else { //else the details are unchanged and can be re-used
            // empty else for MISRA compliance
        }

        //using the PTS delta for all the frames, interpolate the PTS values.
        //The first frame is already in the base collection as it is associated with the original PES object
        //that has now been cut up into aac frames. Clearly, its timestamp is known already
        //so there is no point running the interpolation code for the first item.
        for(int n = 1;n < m_lastFrameCountPerPes;++n) {
            const legacy_iso13818_1::PCR adjustment(interpolateValue(m_lastDeltaBetweenPts, n, m_lastFrameCountPerPes));
            audioFrames[n]->m_pts = firstPTS + adjustment;
            push(audioFrames[n]);
        }
    }
}

void AdtsFinder::onCompletedPes(const legacy_iso13818_1::PCR *pts) {
    legacy_iso13818_1::PES *lastPes = current();
    if(lastPes != 0) {
        legacy_iso13818_1::AudioFrameHeaderParser adtsParser;
        unsigned short frameLength = 0;
        if(adtsParser.extractFirstAacFrameLength(lastPes->m_data, frameLength)) {
            //only search for multiple frames if the pes length is larger than the aac frame length
            if(lastPes->m_expectedPesLength > frameLength) {
                const unsigned short expectedLength = static_cast<unsigned short>(lastPes->m_expectedPesLength);
                unsigned short accumulatedLength = 0;
                if(m_lastDeltaBetweenPts == 0) {
                    LOG_MESSAGE("Multiple access units per PES\n");
                }
                legacy_iso13818_1::TS_PAYLOAD_PORTIONS entirePes;
                legacy_iso13818_1::TS_PAYLOAD_PORTIONS audioFrame;
                legacy_abr::porting::vector<legacy_iso13818_1::PES *> frames;
                const legacy_iso13818_1::PCR firstPTS = lastPes->m_pts;
                //move all the content from the last PES into a temporary
                entirePes.swap(lastPes->m_data);
                //use auto pointer to mop up last PES that is unused
                legacy_abr::porting::auto_ptr<legacy_iso13818_1::PES> pes(currentAutoPtr().release());
                //on the first loop, the contents of last PES (i.e. current()) will
                //be updated to only include the first audio frame.
                //Subsequent loops will include just the relevant frame
                while(adtsParser.extractNextAacFrame(entirePes, audioFrame, frameLength)) {
                    //update the expected PES length to avoid misleading log entries
                    pes->m_expectedPesLength = frameLength;
                    accumulatedLength += frameLength;
                    pes->m_data.swap(audioFrame);
                    frames.push_back(pes.release());
                    //generate a new PES entry ready for the next loop
                    pes.reset(new legacy_iso13818_1::PES);
                    pes->m_pcr = frames.back()->m_pcr;
                    //reset frame length so that it is recalculated in the next loop
                    frameLength = 0;
                }
                if(accumulatedLength != expectedLength) {
                    LOG_ERROR("Accumulated frame length does not match PES length");
                }
                //frames now contains each individual audio frame so set a PTS value on each
                generatePts(firstPTS, pts, frames);
            } else if(lastPes->m_expectedPesLength < frameLength) {
                LOG_WARNING("The AAC frame is larger than the PES packet ... ");
            } else {
                // MISRA compliance
            }
        }
    }
}

} //namespace demux
} //namespace legacy_abr

