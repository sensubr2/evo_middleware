/*
 * Copyright (c) 2013: NDS Limited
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

/**
*******************************************************************************
 * Method's associated with the ISO-BMFF Fragment class.  This class contains
 * the top-level methods and data which is associated with the entirety of an
 * DASH ISO-BMFF file (otherwise known as a fragment)
 *
 * @file IsoBmffFragment.cpp
 * @date February 10, 2013
 *
 * $Id: $
 *
********************************************************************************
 */

#include "IsoBmffFragment.h"
#include "DashConstants.h"


namespace iso14496_12 {

using namespace abr;

AuDataBlock::AuDataBlock()
    : tfhdDefAu()
    , trunBox(NULL)
    , sdtpBox(NULL)
    , mdatAuCursor()
{}

AuDataBlock::~AuDataBlock() {
    trunBox = NULL;
}


IsoBmffFragment::AuIterator::AuIterator(IsoBmffFragment &frag,
                                        bool end,
                                        bool iFrameFilter)
    : AccessUnitSample(frag.m_cache.timeScale, frag.m_cache.codec)
    , m_fragCache(frag.m_cache)
    , m_auBlkIter(frag.m_cache.blks.begin())
    , m_trunAuIter(NULL)
    , m_sdtpAuIter(NULL)
    , m_iFrameFilter(iFrameFilter)
{
    /* A bit of defensive coding - so as to avoid
     */
    if (m_fragCache.blks.size() > 0) {
        /* For the begin iterator we need to
         * a) setup the au block iterator to the begin() entry of the blks
         *    vector (it already is)
         * b) set the trun AU iterator to the start position
         * c) set the dataCursor to its begin condition (0 processed bytes)
         */
        if (end != true) {
            m_trunAuIter.reset(m_auBlkIter->trunBox);
            m_sdtpAuIter.reset(m_auBlkIter->sdtpBox);
            *this += m_trunAuIter;
            *this += m_sdtpAuIter;
            *this += m_auBlkIter->tfhdDefAu;
            *this += m_fragCache.trexDefAu;
            this->m_dataCursor = m_auBlkIter->mdatAuCursor;

        } else {
            /* For the end iterator we need to
             * a) setup the au block iterator to the end() entry of the blks
             *    vector
             * b) set the trun AU iterator to NULL (it already is)
             * c) set the dataCursor to its end condition (NULL cursor - it
             *    already is)
             */
            m_auBlkIter = m_fragCache.blks.end();
        }
    }
}


void IsoBmffFragment::AuIterator::advanceAu() {
    do {
        /* Pre-increment the trun AU iterator as well as the dataCursor. In the event
         * that there *are* no trun boxes, then this fragment iterator will
         * self-limit based on the dataCursor limit.
         */
        ++m_trunAuIter;
        ++m_sdtpAuIter;
        if( (!m_iFrameFilter) || ( (m_iFrameFilter) && (isIFrame()) ) ) {
            this->m_dataCursor.move(this->size());
        }

        /* If either
         *   a) the trunAuIter has hit end (no more data) OR
         *   b) the dataCursor has hit the end of the available data region then
         *      attempt to move to the next contiguous block of AU's
         */
        if (m_trunAuIter.atEnd()  || (this->m_dataCursor.getRemainingBytes() == 0)) {
            if (m_auBlkIter == m_fragCache.blks.end()) {
                // Defensive coding - second/subsequent times log an error
                LOG_ERROR("Attempt to advance fragment AU iterator encountered "
                          "end()");
                return;

            } else if (++m_auBlkIter != m_fragCache.blks.end()) {
                // Normal path - bump the Au Blocks forward
                m_trunAuIter.reset(m_auBlkIter->trunBox);
                m_sdtpAuIter.reset(m_auBlkIter->sdtpBox);
                this->m_dataCursor = m_auBlkIter->mdatAuCursor;

            } else {
                // We're done - reset returned data to empty/0
                m_trunAuIter.reset(NULL);
                m_sdtpAuIter.reset(NULL);
                this->m_dataCursor.clear();
                AccessUnitSample::reset();
                return;
            }
        }

        AccessUnitSample::reset();
        *this += m_trunAuIter;
        *this += m_sdtpAuIter;
        *this += m_auBlkIter->tfhdDefAu;
        *this += m_fragCache.trexDefAu;
    } while( (m_iFrameFilter) && (!isIFrame()) );
}


void IsoBmffFragment::AuIterator::rewindAu() {
    do {
        if (m_trunAuIter.atStart() || (this->m_dataCursor.getProcessedBytes() == 0)) {
            if (m_auBlkIter == m_fragCache.blks.begin()) {
                LOG_ERROR("Attempt to rewind fragment AU iterator encountered "
                          "begin()");
                AccessUnitSample::reset();
                return;
            } else {
                --m_auBlkIter;
                m_trunAuIter.reset(m_auBlkIter->trunBox, true);
                m_sdtpAuIter.reset(m_auBlkIter->sdtpBox, true);
                this->m_dataCursor = (m_auBlkIter->mdatAuCursor +
                                      m_auBlkIter->mdatAuCursor.getRemainingBytes());
            }
        }
        --m_trunAuIter;
        --m_sdtpAuIter;
        *this += m_trunAuIter;
        *this += m_sdtpAuIter;
        *this += m_auBlkIter->tfhdDefAu;
        *this += m_fragCache.trexDefAu;
        if( (!m_iFrameFilter) ||
            ( (m_iFrameFilter) && (isIFrame()) ) ) {
            this->m_dataCursor.move(0 - this->size());
        }
    } while( (m_iFrameFilter) && (!isIFrame()) );
}



IsoBmffFragment::IsoBmffFragment(uint32_t segmentNumber)
    : m_tenc(NULL)
    , m_schm(NULL)
    , m_topBox(*this)
    , m_progressTracker()
    , m_boxCount(0)
    , m_fragCursor()
    , m_cache(segmentNumber)
    , m_validator()
{
}


IsoBmffFragment::~IsoBmffFragment() {

    vIsoBmffValidator::iterator bxValIter;
    for (bxValIter=m_validator.begin(); bxValIter<m_validator.end(); ++bxValIter) {
        delete *bxValIter;
        *bxValIter = NULL;
    }
}


FragCacheData::FragCacheData(uint32_t _segmentNumber)
    : segmentNumber(_segmentNumber)
    , timeScale(0)
    , baseDecodeTime(0)
    , totalDuration(0)
    , type(ABR_STREAM_VIDEO)
    , languageCode("und")
    , codec(new IsoCodec)
    , trexDefAu()
    , blks()
{}


bool IsoFragPostInitialize::doAction() {
    IsoBmffBox frag = thisFrag.m_topBox;
    return thisFrag.postParseInitialize(m_iframeOnly);
}

bool IsoBmffFragment::postParseInitialize(bool iframeOnly) {

    bool retVal = true;
    IsoBmffBoxGrp boxGrp;

    /* Load the top-level default AccessUnitSample from the trex box. This is
     * the last resort fallback for any AccessUnitSample data.
     */
    {
        IsoBmffBoxHier trexHier = porting::list_of<porting::string>("moov")("mvex")("trex");
        if (m_topBox.getBoxGrp(trexHier, boxGrp)) {
            Trex &trexBox = *(Trex *)(boxGrp[0].get());
            trexBox.getDefaultAuSample(m_cache.trexDefAu);
        }
    }

    /* Setup the timescale - used to convert IsoBmff box durations into
     * real-time values (seconds, milliseconds, etc)
     *
     * Setup the totalDuration - specific to this particular fragment.
     */
    {
        IsoBmffBoxHier mdhdHier = porting::list_of<porting::string>("moov")("trak")("mdia")("mdhd");
        IsoBmffBoxHier mvhdHier = porting::list_of<porting::string>("moov")("mvhd");

        m_cache.timeScale = ISOBMFF_DEFAULT_TIMESCALE;

        if (m_topBox.getBoxGrp(mdhdHier, boxGrp)) {
            // Pre-validated to only contain one entry
            Mdhd &mdhdBox = *(Mdhd *)(boxGrp[0].get());
            m_cache.timeScale = mdhdBox.getTimeScale();
            // This box can also be found in the init, in which case a timescale is still useful but the duration will be zero
            m_cache.totalDuration = mdhdBox.getDuration();
            if (m_cache.totalDuration == 0) {
                LOG_MESSAGE("MDHD box parsing has not given a valid segment duration: 0");
            }
        } else if (m_topBox.getBoxGrp(mvhdHier, boxGrp)) {
            // Pre-validated to only contain one entry
            Mvhd &mvhdBox = *(Mvhd *)(boxGrp[0].get());
            m_cache.timeScale = mvhdBox.getTimeScale();
            // This box can also be found in the init, in which case a timescale is still useful but the duration will be zero
            m_cache.totalDuration = mvhdBox.getDuration();
            if (m_cache.totalDuration == 0) {
                LOG_MESSAGE("MVHD box parsing has not given a valid segment duration: 0");
            }
        } else {
            // Feed MISRA!
        }
    }

    /* Walk the mdat and moof box structures, breaking the data into blocks of
     * sequential NAL's. Each sequential block is stuffed into an AuDataBlk and
     * is appended to m_blks.
     */
    IsoBmffBoxGrp moofGrp;
    IsoBmffBoxGrp mdatGrp;
    IsoBmffBoxGrp trunGrp;
    Mdat         *mdatBox;
    Trun         *trunBox;
    Sdtp         *sdtpBox;

    /* Failure conditions are:
     *    1) no mdat group - no mdat == no data.  No data == FAIL!
     *    2) no moof group - no moof == no way to describe the mdat data. No
     *       data == FAIL!
     *    3) mdat and moof exist but they have different counts.  In a correctly
     *       formed dash IsoBmff fragment, there will be equal numbers of moof's
     *       and mdat's.  Lacking this we don't know how to account for the data
     *       that we have on hand. - FAIL!
     */
    if (!m_topBox.getBoxGrp("mdat", mdatGrp) || !m_topBox.getBoxGrp("moof", moofGrp) ||
        (moofGrp.size() != mdatGrp.size())) {
        retVal = false;

    } else {
        if (moofGrp.size() > 1) {
            LOG_WARNING("There are more than one \"moof\" boxes for this segment. They might have different base decode times.");
        }

        size_t grpIdx = 0;
        for (; (grpIdx<mdatGrp.size()) && (retVal==true); ++grpIdx) {   // Will this handle only having part of the mdat?
            mdatBox = (Mdat *)mdatGrp[grpIdx].get();
            ScatterCursor mdatCursor(mdatBox->getCursor(mdatBox->getHdrSize()));
            const uint64_t mdatIdx = getFragmentCursor().getOffsetOf(mdatBox->getCursor());
            const uint64_t moofIdx = getFragmentCursor().getOffsetOf(moofGrp[grpIdx]->getCursor());
            const uint64_t mdatOffset = mdatIdx - moofIdx;
            const uint64_t mdatDataOffset = mdatOffset + 8;

            /* Test for the boundary case - else condtion covers this issue */
            AccessUnitSample tfhdDefAu;
            if (moofGrp[grpIdx]->getBoxGrp("traf", boxGrp)) {
                Node &trafBox = *(Node *)(boxGrp[0].get());

                if (trafBox.getBoxGrp("tfhd", boxGrp)) {
                    Tfhd &tfhdBox = *(Tfhd *)(boxGrp[0].get());
                    tfhdBox.getDefaultAuSample(tfhdDefAu);
                }

                /* If there are TRUN boxes, than we'll need an AuDataBlk for
                 * each entry as they may all describe different chunks of the
                 * Mdat (mostly there'll just be one trun box). Iterate through
                 * the trun boxes and initialize these blocks.
                 */
                if (trafBox.getBoxGrp("trun", boxGrp)) {
                    IsoBmffBoxGrp sdtpBoxes;
                    IsoBmffBoxGrp::iterator sdtpBoxesIter;
                    if(trafBox.getBoxGrp("sdtp", sdtpBoxes)) {
                        if(sdtpBoxes.size() != boxGrp.size()) {
                            LOG_ERROR("Number of trun boxes didn't match number of sdtp boxes");
                            retVal = false;
                        } else {
                            sdtpBoxesIter = sdtpBoxes.begin();
                        }
                    }

                    if(retVal == true) {
                        uint32_t trunBytes = 0;
                        IsoBmffBoxGrp::iterator boxIter = boxGrp.begin();
                        for (; boxIter != boxGrp.end(); ++boxIter) {
                            AuDataBlock auDataBlk;
                            auDataBlk.tfhdDefAu = tfhdDefAu;
                            trunBox = (Trun *)(*boxIter).get();

                            if (trunBox->getDataOffset() > mdatDataOffset && boxIter == boxGrp.begin()) {
                                trunBytes += static_cast<uint32_t>(trunBox->getDataOffset() - mdatDataOffset);
                                mdatCursor.move(trunBox->getDataOffset() - mdatDataOffset);
                            }

                            /* trunBox - used to setup the trun AuIterator which is
                             * used to walk the AuSample information in the trun
                             * body.
                             */
                            auDataBlk.trunBox = trunBox;

                            if(!sdtpBoxes.empty()) {
                                sdtpBox = (Sdtp *)(*sdtpBoxesIter).get();
                                /* sdtpBox - used to setup the sdtp AuIterator which is
                                 * used to walk the AuSample information in the sdtp
                                 * body.
                                 */
                                auDataBlk.sdtpBox = sdtpBox;

                                ++sdtpBoxesIter;
                            }

                            /* Extract the number of usable samples described by this trun
                             * box. Usable samples depends on whether we operate in normal mode
                             * or in trickmode. We'll use this to setup the AuCursor associated
                             * with this trun box. The AuCursor is used to craft the
                             * cursor in the AccessUnitSample which specifically
                             * described the target AU
                             */
                            uint32_t trunAuBytes = getUsableAuBytes(auDataBlk.trunBox, auDataBlk.sdtpBox);
                            uint64_t remainingLength = mdatCursor.getRemainingBytes();
                            auDataBlk.mdatAuCursor = ScatterCursor(mdatCursor,
                                                                    mdatCursor.getRemainingBytes());

                            /* Advance the mdatCursor beyond this trun's data */
                            mdatCursor += trunAuBytes;

                            /* Sum the total bytes used - make sure it matches the
                             * mdat content
                             */
                            trunBytes += trunAuBytes;


                            // trim this au dataBlock to an AU boundary.
                            for (Trun::AuIterator iter = trunBox->begin(); iter != trunBox->end(); ++iter) {
                                if (!iframeOnly || iter.isIFrame()) {
                                    if (iter.size() > remainingLength) {
                                        auDataBlk.mdatAuCursor.rstrip(remainingLength);
                                        break;
                                    } else {
                                        remainingLength -= iter.size();
                                    }
                                } else {
                                    // In I-frame only mode, the mdat buffer only contains I-frames
                                    // Data for other frames must be ignored
                                }
                            }

                            /* Stash this entry then loop back for more */
                            if (auDataBlk.mdatAuCursor.getRemainingBytes() != 0) {
                                m_cache.blks.push_back(auDataBlk);
                            }
                        }
                        if (getBoxState() < BOX_INCOMPLETE) {
                            if (mdatBox->getDataLength() < trunBytes) {
                                // not as much data as expected, bad content
                                LOG_ERROR("Sum of Trun length didn't equal mdat data length - mdat missing " + porting::lexical_cast<porting::string>(trunBytes - mdatBox->getDataLength()) + " bytes");
                                retVal = false;
                            } else if (mdatBox->getDataLength() == trunBytes) {
                                // used all the bytes in the mdat
                            } else {
                                // extra data getting ignored
                                LOG_WARNING("Sum of Trun length didn't equal mdat data length - mdat extra " + porting::lexical_cast<porting::string>(mdatBox->getDataLength() - trunBytes) + " bytes");
                            }
                        }
                    }
                } else {

                    /* When there's no trun box, the entire mdat is described as
                     * one contiguous block of AU's. The size field will be
                     * supplied in either of the default containers - tfhd or
                     * trex.
                     */
                    AuDataBlock auDataBlk;
                    AccessUnitSample au(tfhdDefAu);

                    au += m_cache.trexDefAu;
                    if (!au.size || (au.size() == 0)) {
                        LOG_ERROR("Can't calculate auCount due to lack of a valid au size");
                        retVal = false;

                    } else {
                        auDataBlk.tfhdDefAu = tfhdDefAu;  // One of these per mdat
                        auDataBlk.trunBox = NULL;
                        auDataBlk.mdatAuCursor = mdatCursor;

                        m_cache.blks.push_back(auDataBlk);
                    }
                }
            }
        }
    }

    /* Setup a convenient location for the total fragment duration (avoids
     * having to recalculate it later on)
     *
     * NOTE that this is a bit of an incenstuous operation, as the fragment
     *      iterator depends on the auCtl blocks that we've just finished
     *      setting up. That's why we don't run this if the setup went amiss.
     */
    if (true == retVal) {
        iso14496_12::IsoBmffFragment::AuIterator fragAuIter = this->begin();
        iso14496_12::IsoBmffFragment::AuIterator fragAuIterEnd = this->end();

        uint64_t fragDuration = 0;
        for (; fragAuIter != fragAuIterEnd; ++fragAuIter) {
            if (!fragAuIter.size || !fragAuIter.duration) {
                LOG_ERROR("not all required AU entries are set!");
                retVal = false;
                break;
            }
            fragDuration += fragAuIter.duration();
        }
        m_cache.totalDuration = fragDuration;
    }

    if (m_cache.totalDuration == 0 && getBoxState() < BOX_INCOMPLETE) {
        LOG_ERROR("No valid segment duration could be calculated");
        retVal = false;
    } else {
        /* First order of business complete - we have a valid fragment
         * duration.  Continue to extract further information in order to fill
         * out the remainder of the m_cache data.
         */

        /* Setup the fragment type */
        {
            IsoBmffBoxHier hdlrHier =
                porting::list_of<porting::string>("moov")("trak")("mdia")("hdlr");

            if (m_topBox.getBoxGrp(hdlrHier, boxGrp)) {
                // Pre-validated to only contain one entry
                Hdlr &hdlrBox = *(Hdlr *)(boxGrp[0].get());
                m_cache.type = hdlrBox.getStreamType();
            }
        }

        {
            IsoBmffBoxHier mdhdHier =
                porting::list_of<porting::string>("moov")("trak")("mdia")("mdhd");

            if (m_topBox.getBoxGrp(mdhdHier, boxGrp)) {
                // Pre-validated to only contain one entry
                Mdhd &hdlrBox = *(Mdhd *)(boxGrp[0].get());
                m_cache.languageCode = hdlrBox.getLanguage();
            }
        }

        /* Dig down to the 'stsd' box and ask it <nicely> to describe the codec
         * for this fragment.
         */
        {
            IsoBmffBoxHier stsdHier =
                porting::list_of<porting::string>("moov")("trak")("mdia")("minf")("stbl")("stsd");

            if (m_topBox.getBoxGrp(stsdHier, boxGrp) && (boxGrp.size() == 1)) {
                Stsd &stsdBox = *(Stsd *)(boxGrp[0].get());
                m_cache.codec = stsdBox.getIsoCodec();
            }
        }

        {
            /* Setup base decode time. If there are multiple "moof" boxes
             * there might be multiple different base decode times. Currently
             * we only use decode time of the first moof ignoring the others.
             */
            IsoBmffBoxHier tfdtHier =
                porting::list_of<porting::string>("moof")("traf")("tfdt");

            if (m_topBox.getBoxGrp(tfdtHier, boxGrp)) {
                // Pre-validated to only contain one entry
                Tfdt &tfdtBox = *(Tfdt *)(boxGrp[0].get());
                m_cache.baseDecodeTime = tfdtBox.getMediaDecodeTime();

                /* Version 0 uses a 32-bit baseDecodeTime. Some encapsulators
                 * (ahem, CME) use a timeScale of 10,000,000 (video) and
                 * 96,000,000 (audio), which efectively means that the 32-bit
                 * baseDecodeTime rolls over every 429 seconds (yuck) or 43
                 * seconds (absurd!).
                 *
                 * Conversion from the baseDecodeTime to a PTS value must
                 * take discontinuities into account!
                 */
            }
        }
    }

    return retVal;
}


bool IsoBmffFragment::parseFragment(bool iframeOnly)
{
    bool retVal = false;
    m_parsedAsIframeOnly = iframeOnly;
    if (m_topBox.getBoxState() == BOX_MEDIA_INCOMPLETE) {
        //This is a continuation.
        m_topBox.resetBox(m_fragCursor);
        m_cache.blks.clear();
        // Remove current box from parent's container, as it will have an inaccurate SC
        IsoBmffBox *lastParent = m_progressTracker.lastTried->getParent();
        if (!lastParent->discardLastBox(m_progressTracker.lastTried)) {
            LOG_ERROR("Could not find the partial mdat to remove, will try to continue, but expect bad stuff....");
        }
        // Reset the scatter cursor to our current progress point
        if (lastParent->reinstateScOffset(m_progressTracker._lastOffset)) {
            // Ask the parent to restart parsing from this new location
            if (lastParent->parseBoxes()) {
                retVal = true;
            } else {
                LOG_ERROR("Parse continuation failed");
            }
        } else {
            LOG_ERROR("Fragment buffer appears even smaller than before, something has gone badly wrong...");
        }
    } else {
        // First time round the merry-go-round, or didnt even reach useful data first time around
        resetValidationActions();
        m_topBox.resetBox(m_fragCursor);
        m_topBox.clearBoxes();
        m_cache.blks.clear();
        if (m_topBox.parseBoxes()) {
            addValidationAction(new IsoFragPostInitialize(*this, iframeOnly));
            retVal = true;  // entire box was parsed successfully...
            LOG_LOW("Entire box was parsed successfully");

        } else {
            LOG_LOW("Either parse failed or we dont have enough data to do anything useful, will retry after next download");
        }
    }

    return retVal;
}

void IsoBmffFragment::resetParsing() {
    resetValidationActions();
    m_topBox.resetBox(m_fragCursor);
    m_topBox.clearBoxes();
    m_cache.blks.clear();
}

double IsoBmffFragment::getBaseDecodeTime(uint32_t scaleFact) {
    double fact = (static_cast<double>(scaleFact)/m_cache.timeScale);
    return static_cast<double>(m_cache.baseDecodeTime) * fact;
}


double IsoBmffFragment::getFragmentDuration(uint32_t scaleFact) {
    double fact = (static_cast<double>(scaleFact)/m_cache.timeScale);
    return static_cast<double>(m_cache.totalDuration) * fact;
}


bool IsoBmffFragment::validateFragment() {
    vIsoBmffValidator::iterator boxValIter;
    for (boxValIter=m_validator.begin(); boxValIter<m_validator.end(); ++boxValIter) {
        if (!(*boxValIter)->doAction()) {
            return false;
        }
    }

    return true;
}

size_t IsoBmffFragment::prepareIDRSamples(uint32_t initSegSize)
{
    // Prepare IDR frames list in a given segment
    if (!m_IDRDetails.empty())
    {
        m_IDRDetails.clear();
    }

    IsoBmffBoxGrp moofBoxGrp;
    if (m_topBox.getBoxGrp("moof", moofBoxGrp)) {
        for (IsoBmffBoxGrp::iterator moofBoxIt = moofBoxGrp.begin(); moofBoxIt != moofBoxGrp.end(); ++moofBoxIt) {
            IsoBmffBox &moof = *(*moofBoxIt).get();

            uint64_t mdat_offset = getFragmentCursor().getOffsetOf(moof.getCursor()) + moof.getBoxSize() + sizeof(iso14496_12::IsoBmffBox::IsoBoxHdr);
            mdat_offset -= initSegSize;

            IsoBmffBoxGrp boxGrp;
            if (moof.getBoxGrp("traf", boxGrp)) {
                IsoBmffBox& traf = *boxGrp[0];

                Trun *trunBox = NULL;
                if (traf.getBoxGrp("trun", boxGrp)) {
                    trunBox = (Trun *)(boxGrp[0].get());
                    Trun::AuIterator trunIterator = trunBox->begin();

                    Sdtp *sdtpBox = NULL;
                    porting::auto_ptr<Sdtp::AuIterator> sdtpIterator;
                    if (traf.getBoxGrp("sdtp", boxGrp)) {
                        sdtpBox = (Sdtp *)(boxGrp[0].get());
                        sdtpIterator.reset(new Sdtp::AuIterator(sdtpBox->begin()));
                    }

                    AccessUnitSample auSample;
                    IsoBmffBoxGrp mdhdGetter;
                    IsoBmffBoxHier mdhdHier = porting::list_of<porting::string>("moov")("trak")("mdia")("mdhd");
                    m_topBox.getBoxGrp(mdhdHier, mdhdGetter); // this is safe as validation would have failed without one present
                    const uint64_t segmentDuration = ((trunBox->getAuTotalDuration() * MILLISECONDS_IN_SECOND) / static_cast<Mdhd*>(mdhdGetter[0].get())->getTimeScale());

                    uint32_t sampleCounter = 0;
                    for (; trunIterator != trunBox->end(); ++trunIterator) {
                        auSample.reset();
                        auSample += trunIterator;
                        if (sdtpIterator.get() != NULL) {
                            auSample += *sdtpIterator;
                            ++(*sdtpIterator);
                        }

                        /* Assuming that first Sample is always an IDR */
                        if (!sampleCounter || auSample.isIFrame()) {
                            IDRFrameEntry idrFrame = { 0 };
                            idrFrame.m_mdatOffset = mdat_offset;
                            idrFrame.m_sizeOfIDRSample = auSample.size();
                            idrFrame.m_idx = sampleCounter;
                            idrFrame.m_offsetFromStartOfSegment = (uint32_t)((segmentDuration * sampleCounter )/trunBox->getAuSampleCount());
                            m_IDRDetails.push_back(idrFrame);
                            // In trick mode, the only thing that should be downloaded is IDR frames, so only increment the offset when we have one.

                        }
                        mdat_offset += auSample.size();
                        ++sampleCounter;
                    }
                    if (!m_IDRDetails.empty()) {
                        // Get the duration for the entire segment, and split it evenly amongst the iframes we downloaded
                        uint64_t frameDuration = segmentDuration / m_IDRDetails.size();
                        uint64_t runningTotal = 0;
                        for (porting::vector<IDRFrameEntry>::iterator iter = m_IDRDetails.begin(); iter != m_IDRDetails.end(); ++iter) {
                            iter->m_duration = static_cast<DurationMs>(frameDuration);
                            runningTotal += frameDuration;
                        }
                        // Add anything lost by rounding errors to the last frame in the segment
                        if (runningTotal < segmentDuration) {
                            m_IDRDetails.back().m_duration += static_cast<DurationMs>(segmentDuration - runningTotal);
                        }
                    }
                }
            } // if condition - traf box
        } // for loop - moof iterator
    } // if loop - moof box
    return static_cast<size_t>(m_IDRDetails.size());
}


size_t IsoBmffFragment::getIDRDetails(porting::vector<iso14496_12::IDRFrameEntry>& entries) {
    entries = m_IDRDetails;
    return static_cast<size_t>(m_IDRDetails.size());
}

/**
 * This API will parse the emsg in the segment and fit that into DashTimedMetadata
 */
porting::shared_ptr<DashTimedMetadata> IsoBmffFragment::getEmsgsAsDataRangeInfoList() {
    IsoBmffBoxGrp emsgBoxGrp;
    Emsg *emsgpBox = NULL;
    porting::shared_ptr<DashTimedMetadata> timedMetadata;

    // Parsing emsgBoxGrp from m_topBox and fill them to m_emsgEntries
    if (m_topBox.getBoxGrp("emsg", emsgBoxGrp)) {
        timedMetadata.reset(new DashTimedMetadata());
        for (size_t i = 0; i < emsgBoxGrp.size(); ++i) {
            emsgpBox = (Emsg *)(emsgBoxGrp[i].get());
            EmsgEntry emsg;
            if (emsgpBox != NULL) {
                emsg.m_schemeIdUri = emsgpBox->getSchemeIdUri();
                emsg.m_value = emsgpBox->getValue();
                emsg.m_messageData = emsgpBox->getEmsgData();
                emsg.m_timescale = emsgpBox->getTimeScale();
                emsg.m_presentationTimeDelta = emsgpBox->getPresentationTimeDelta();
                emsg.m_eventDuration = emsgpBox->getEventDuration();
                emsg.m_id = emsgpBox->getMessageIdString();
                emsg.m_presentationTime = emsgpBox->getPresentationTime();

                timedMetadata->m_emsgEntries.push_back(emsg);
            }
        }
    }

    // Iterates through m_emsgEntries and fit that data to DashTimedMetadata
    if (timedMetadata && !timedMetadata->m_emsgEntries.empty()) {

        /**
         * Reserve the vector size with the m_emsgEntries to avoid vector reallocation in the middle of the loop after we have taken address to fill in ABR_DATE_RANGE_INFO.
         * Also we assuming that we have 1 _dateRangeParam per emsg entry.
         */
        size_t dataRangeParamRequiredSize = timedMetadata->m_emsgEntries.size() * 1;
        timedMetadata->m_dateRangeParamsData.reserve(dataRangeParamRequiredSize);

        if (timedMetadata->m_dateRangeParamsData.capacity() < dataRangeParamRequiredSize ){
            LOG_ERROR("Unable to allocate memory for m_dateRangeParamsData, so skipping all emsg !!");
            timedMetadata->m_emsgEntries.clear();
            timedMetadata.reset();
        }
        else {

            for (porting::vector<iso14496_12::EmsgEntry>::const_iterator itNew = timedMetadata->m_emsgEntries.begin(); itNew != timedMetadata->m_emsgEntries.end(); ++itNew) {
                ABR_DATE_RANGE_INFO dateRangeInfoTemp;
                memset(&dateRangeInfoTemp, 0, sizeof(dateRangeInfoTemp));
                size_t drip_start_offset = timedMetadata->m_dateRangeParamsData.size();

                dateRangeInfoTemp._classId = reinterpret_cast<unsigned char*>(const_cast<char*>(itNew->m_schemeIdUri.c_str()));
                dateRangeInfoTemp._classIdLength = itNew->m_schemeIdUri.size();
                dateRangeInfoTemp._classIdValue = reinterpret_cast<unsigned char*>(const_cast<char*>(itNew->m_value.c_str()));
                dateRangeInfoTemp._classIdValueLength = itNew->m_value.size();
                dateRangeInfoTemp._id = reinterpret_cast<unsigned const char*>(itNew->m_id.c_str());
                dateRangeInfoTemp._idLength = itNew->m_id.size();

                /**
                 * _startOffset and _endOffset are set to 0 for Dash emsgEntry since we are not using it for now.
                 * Need proper implementation.
                 */
                dateRangeInfoTemp._startOffset = 0;
                dateRangeInfoTemp._endOffset = 0;

                /**
                 *  message_data from 'emsg' is filled as attrValue in a ABR_DATE_RANGE_INSTANCE_PARAMS_INFO
                 * entry with attrId set to 'msgData'.
                 */
                ABR_DATE_RANGE_INSTANCE_PARAMS_INFO drip_emsg;
                memset(&drip_emsg, 0, sizeof(drip_emsg));
                drip_emsg._attrId = reinterpret_cast<unsigned char*>(const_cast<char*>(dash::constants::eventPayloadTypeMessageData.c_str()));
                drip_emsg._attrIdLength = dash::constants::eventPayloadTypeMessageData.size();
                drip_emsg._attrValue = reinterpret_cast<unsigned char*>(const_cast<char*>(itNew->m_messageData.c_str()));
                drip_emsg._attrValueLength = itNew->m_messageData.size();

                timedMetadata->m_dateRangeParamsData.push_back(drip_emsg);

                /**
                 *   If we have multiple emsgEntries, then m_dateRangeParamsData will have multiple entries in it.
                 *   So we fill _dateRangeParams with only entries added in this loop of emsgEntry processing.
                 */
                dateRangeInfoTemp._dateRangeParams = &timedMetadata->m_dateRangeParamsData[drip_start_offset];
                dateRangeInfoTemp._dateRangeParamsCount = timedMetadata->m_dateRangeParamsData.size() - drip_start_offset;

                timedMetadata->m_dateRangeData.push_back(dateRangeInfoTemp);
            }
        }
    }
    return timedMetadata;
}

int IsoBmffFragment::getNextIframeNo(uint64_t &iFrameOffset, DurationMs progressMadeMs, bool forward, DurationMs& durationUntilFrameMs, uint32_t &sampleOffset, bool compensate) {
    bool firstFromSegment = iFrameOffset == 0;
    uint64_t inputOffset = iFrameOffset;
    int counter = 0;
    porting::max(progressMadeMs, DurationMs(0));
    if (forward) {
        durationUntilFrameMs = 0;
        for (porting::vector<iso14496_12::IDRFrameEntry>::const_iterator iter = m_IDRDetails.begin(); iter != m_IDRDetails.end(); ++iter) {
            if (iter->m_mdatOffset >= static_cast<uint64_t>(iFrameOffset)) {
                iFrameOffset = iter->m_mdatOffset;
                if (progressMadeMs >= iter->m_duration) {
                    progressMadeMs -= iter->m_duration;
                } else {
                    break;
                }
            }
            // We want to make sure we deliver at least one thing from a downloaded segment
            if (counter != static_cast<int>(m_IDRDetails.size()-1) || !firstFromSegment) {
                durationUntilFrameMs += iter->m_duration;
                ++counter;
            }
        }
        if( iFrameOffset == inputOffset && compensate == true) {
            if( m_IDRDetails.size() <= 1 ) {
                LOG_MESSAGE("In forward we are returning same index picture again, because we have only one index picture in this segment");
            } else {
                if( counter < static_cast<int>(m_IDRDetails.size()-1) ) {
                    LOG_MESSAGE("During forward, we have hit problematic scenario with inputTime passed as " + porting::lexical_cast<porting::string>(progressMadeMs) + " and offset is " + porting::lexical_cast<porting::string>(inputOffset) + " and counter is " + porting::lexical_cast<porting::string>(counter));
                    durationUntilFrameMs += m_IDRDetails[counter].m_duration;
                    ++counter;
                    LOG_LOW("Updated counter during forward is " + porting::lexical_cast<porting::string>(counter));
                    iFrameOffset = m_IDRDetails[counter].m_mdatOffset;
                }
            }
        }
    } else {
        // calculate the total duration of the i-frames first
        DurationMs totalDuration = 0;
        for (porting::vector<iso14496_12::IDRFrameEntry>::const_iterator iter = m_IDRDetails.begin(); iter != m_IDRDetails.end(); ++iter) {
            totalDuration += iter->m_duration;
        }
        //reverse trick mode
        durationUntilFrameMs = totalDuration;
        counter = static_cast<int>(m_IDRDetails.size() -1);
        for (porting::vector<iso14496_12::IDRFrameEntry>::const_reverse_iterator iter = m_IDRDetails.rbegin(); iter != m_IDRDetails.rend(); ++iter) {
            if (iter->m_mdatOffset <= static_cast<uint64_t>(iFrameOffset) || iFrameOffset == 0) {
                iFrameOffset = iter->m_mdatOffset;
                if (progressMadeMs >= iter->m_duration) {
                    progressMadeMs -= iter->m_duration;
                } else {
                    durationUntilFrameMs -= iter->m_duration;
                    break;
                }
            }
            // We want to make sure we deliver at least one thing from a downloaded segment
            if (counter != 0 || !firstFromSegment) {
                durationUntilFrameMs -= iter->m_duration;
                --counter;
            }
        }
        //Since we are looking for a next I frame, no point sending
        //same I frame again, irrespective of time passed. So find if
        //next index picture is there.
        if( inputOffset == iFrameOffset && compensate == true) {
            if( m_IDRDetails.size() <= 1 ) {
                LOG_MESSAGE("Returning same index picture again, because we have only one index picture in this segment");
            } else {
                //It is quite safe assumption that each segment would have at least one index picture.
                if( counter > 0 ) {
                    //This means that we at least one more index picture before this.
                    //So return counter of previous picture to the one for which offset is
                    //already passed.
                    LOG_MESSAGE("During rewind, we have hit problematic scenario with inputTime passed as " + porting::lexical_cast<porting::string>(progressMadeMs) + " and offset is " + porting::lexical_cast<porting::string>(inputOffset) + " and counter is " + porting::lexical_cast<porting::string>(counter));
                    durationUntilFrameMs -= m_IDRDetails[counter].m_duration;
                    --counter;
                    LOG_MESSAGE("Updated counter is " + porting::lexical_cast<porting::string>(counter));
                    iFrameOffset = m_IDRDetails[counter].m_mdatOffset;
                } else {
                    LOG_MESSAGE("Reached first index picture of this segment, nothing more need to be done here");
                }
            }
        }
    }
    //Populate sampleOffset
    if (counter >=0 && counter < static_cast<int>(m_IDRDetails.size())) {
        sampleOffset = static_cast<uint32_t>(m_IDRDetails[counter].m_offsetFromStartOfSegment);
    } else {
        sampleOffset = 0;
    }
    return counter;
}

unsigned int IsoBmffFragment::getTotalIdrCount() {

    int retVal = 1;  // even if there is no SDTP, then we assume there is still one IDR frame, the first one.
    // Do we have a parsed sdtp?
    IsoBmffBoxHier sdtpHier =
                porting::list_of<porting::string>("moof")("traf")("sdtp");
    IsoBmffBoxGrp boxGrp;
    if (m_topBox.getBoxGrp(sdtpHier, boxGrp)) {
    //if so, how many iframes does it say we will have
        Sdtp* sdtp = (Sdtp*)boxGrp[0].get(); // Safe to assume only one?
        retVal = sdtp->getIDRSampleCount();
    }
    return retVal;
}

uint64_t IsoBmffFragment::getMoofSize() {
    uint64_t size = 0;
    IsoBmffBox *bx = getFirstBoxWithName<IsoBmffBox>("moof");
    if (bx) {
        size = bx->getDataLength();
    } else {
        size = m_progressTracker._moofEndPoint;
    }
    return size;
}

unsigned int IsoBmffFragment::getSampleCountForIframe(unsigned int iframeIdx, Saiz &saizBox, uint64_t &samplePos) {
    unsigned int sampleCounter = 0;
    if (iframeIdx < m_IDRDetails.size()) {
        sampleCounter = m_IDRDetails[iframeIdx].m_idx;
        samplePos = 0;
        const porting::vector<uint8_t>& sampleInfo = saizBox.getSampleInfoSize();
        if (sampleCounter <= sampleInfo.size()) {
            for (unsigned int i = 0; i < sampleCounter; ++i) {
                samplePos += sampleInfo[i];
            }
        } else {
            LOG_WARNING("Unable to get sample position for Iframe " + porting::lexical_cast<porting::string>(iframeIdx)
                + ", sample " + porting::lexical_cast<porting::string>(sampleCounter));
            sampleCounter = saizBox.getSampleCount();
        }
    } else {
        sampleCounter = saizBox.getSampleCount();
    }
    return sampleCounter;
}

size_t IsoBmffFragment::prepareAvailableSamples(bool iframesOnly) {
    if (iframesOnly) {
        if (m_parsedAsIframeOnly) {
            // mdat has I-frames only, we are fetching I-frames only
        } else {
            // mdat has all frames, we are extracting only the I-frame data
        }
    } else {
        // if we get here then we parsed an mdat with only I-frame data and now want all the samples
        // should have called prepareAvailableSamples(true) !
        LOG_ASSERT(!m_parsedAsIframeOnly, "Attempt to prepare non-Iframe samples when mdat only has Iframes");
    }

    if (!m_availableSamples.empty()) {
        // We only want the samples that have not already been queued for decryption
        m_availableSamples.clear();
    }
    m_newSamplesOffset = m_samplesDecrypted;
    m_samplesDecrypted = 0;

    const Schm* schmBox = m_topBox.getFragment()->m_schm;
    iso23001_7::Tenc *tencBox = m_topBox.getFragment()->m_tenc;

    const IsoBmffBoxHier psshHier1 =
        porting::list_of<porting::string>("moof")("pssh");
    const IsoBmffBoxHier psshHier2 =
        porting::list_of<porting::string>("moov")("pssh");
    IsoBmffBoxGrp psshGrp1;
    m_topBox.getBoxGrp(psshHier1, psshGrp1);
    IsoBmffBoxGrp psshGrp2;
    m_topBox.getBoxGrp(psshHier2, psshGrp2);
    IsoBmffBoxGrp psshGrp;
    psshGrp.insert(psshGrp.end(), psshGrp1.begin(), psshGrp1.end());
    psshGrp.insert(psshGrp.end(), psshGrp2.begin(), psshGrp2.end());

    // Look for CENC scheme (version 1), use saio and saiz boxes to find sample information
    if(tencBox != NULL && schmBox != NULL && (schmBox->getSchemeType() == Schm::cenc)&& (schmBox->getSchemeVersion() == 0x00010000)) {
        // use saio and saiz boxes
        // this is the start of the mdat payload (entire buffer +cached init segment + offset to mdat header + header size)
        iso14496_12::IsoBmffFragment::AuIterator fragAuIter = this->begin();
        iso14496_12::IsoBmffFragment::AuIterator fragAuIterEnd = this->end();

        IsoBmffBoxGrp moofBoxGrp;
        if(m_topBox.getBoxGrp("moof", moofBoxGrp)) {
            for(IsoBmffBoxGrp::iterator moofBoxIt = moofBoxGrp.begin(); moofBoxIt != moofBoxGrp.end(); ++moofBoxIt) {
                IsoBmffBox& moof = *(*moofBoxIt).get();

                IsoBmffBoxGrp boxGrp;
                if(moof.getBoxGrp("traf", boxGrp)) {
                    IsoBmffBox& traf = *boxGrp[0]; // There can only be one
                    Tfhd* tfhdBox = NULL;
                    Saio *saioBox = NULL;
                    Saiz *saizBox = NULL;
                    Sbgp *sbgpBox = NULL;
                    Sgpd *sgpdBox = NULL;

                    if(traf.getBoxGrp("tfhd", boxGrp)) {
                        tfhdBox = (Tfhd *)(boxGrp[0].get());
                    }
                    if(traf.getBoxGrp("saio", boxGrp)) {
                        // find the right box for CENC scheme
                        for(IsoBmffBoxGrp::const_iterator box = boxGrp.begin(); box != boxGrp.end(); ++box) {
                            Saio* saio = (Saio *)(*box).get();
                            if(!saio->getAuxInfo().valid() || saio->getAuxInfo().hasType(AuxInfo::cenc)) {
                                saioBox = saio;
                                break;
                            }
                        }
                    }
                    if(traf.getBoxGrp("saiz", boxGrp)) {
                        // find the right box for CENC scheme
                        for(IsoBmffBoxGrp::const_iterator box = boxGrp.begin(); box != boxGrp.end(); ++box) {
                            Saiz* saiz = (Saiz *)(*box).get();
                            if(!saiz->getAuxInfo().valid() || saiz->getAuxInfo().hasType(AuxInfo::cenc)) {
                                saizBox = saiz;
                                break;
                            }
                        }
                    }
                    if(traf.getBoxGrp("sbgp", boxGrp)) {
                        sbgpBox = (Sbgp *)(boxGrp[0].get());
                    }

                    if(traf.getBoxGrp("sgpd", boxGrp)) {
                        sgpdBox = (Sgpd *)(boxGrp[0].get());
                    }

                    // the boxes should already be present as the CompositionValidator checks for them
                    if(tfhdBox != NULL && saioBox != NULL && saizBox != NULL) {
                        // this is not supporting Constant IVs!
                        const uint8_t defaultIVSize = tencBox->getDefaultPerSampleIVSize();
                        const iso23001_7::KeyId defaultKeyId = tencBox->getDefaultKeyId();
                        const uint8_t defaultProtected = tencBox->getDefaultProtected();
                        const uint8_t defaultCryptByteCount = 0;
                        const uint8_t defaultSkipByteCount = 0;

                        unsigned int sampleCounter = 0;
                        unsigned int iframeCounter = 0;
                        uint64_t samplePos = 0;

                        if (iframesOnly && m_parsedAsIframeOnly) {
                            sampleCounter = getSampleCountForIframe(iframeCounter, *saizBox, samplePos);
                        }

                        for (; fragAuIter != fragAuIterEnd && sampleCounter < saizBox->getSampleCount(); ++fragAuIter) {
                            const ScatterCursor auCursor = fragAuIter.getAuCursor();
                            const uint64_t mdatOffset = getFragmentCursor().getOffsetOf(auCursor);
                            const uint32_t sizeOfCursor = static_cast<uint32_t>(auCursor.getLength());
                            const uint32_t sizeOfSample = static_cast<uint32_t>(fragAuIter.size());
                            const uint64_t fragSCLength = getFragmentCursor().getLength();
                            const uint8_t sampleInfoSize = saizBox->getSampleInfoSize(sampleCounter);
                            // Should stop us sending things for decryption that we haven't fully downloaded yet
                            if (mdatOffset + sizeOfSample <= fragSCLength && sizeOfSample == sizeOfCursor) {

                                uint64_t offset = tfhdBox->getDataOffset();
                                if(saioBox->getEntryCount() == 1) {
                                    // single contiguous block of entries
                                    offset += saioBox->getOffset(0);
                                    offset += samplePos;
                                } else {
                                    // 1 sample per entry
                                    offset += saioBox->getOffset(sampleCounter);
                                }

                                ScatterCursor sc = moof.getCursor(static_cast<uint32_t>(offset));
                                ScatterCursor sampleAuxiliaryData(sc, sampleInfoSize);

                                uint8_t IVSize = defaultIVSize;
                                iso23001_7::KeyId keyId = defaultKeyId;
                                uint8_t isProtected = defaultProtected;
                                uint8_t cryptByteCount = defaultCryptByteCount;
                                uint8_t skipByteCount = defaultSkipByteCount;
                                abr::crypt::InitializationVector perSampleIV;
                                // get per-sample settings from Sample Group Descriptor
                                if(sbgpBox != NULL && sgpdBox != NULL) {
                                    uint32_t groupDescription = 0;
                                    uint32_t samples = 0;
                                    for(size_t i = 0; i < sbgpBox->getEntryCount(); ++i) {
                                        const Sbgp::SampleToGroup& stg = sbgpBox->getEntry(i);
                                        if(sampleCounter < samples + stg.sampleCount) {
                                            // if stg.groupDescriptionIndex > 0x10000 then this is moof-scoped
                                            // see section 8.9.4 of ISO 14496-12
                                            groupDescription = stg.groupDescriptionIndex & 0xFFFF;
                                            break;
                                        }
                                        samples += stg.sampleCount;
                                    }

                                    if (groupDescription > 0 && groupDescription <= sgpdBox->getEntryCount()) {
                                        ScatterCursor entryCursor = sgpdBox->getEntry(groupDescription - 1);
                                        iso23001_7::CencSampleEncryptionInformationGroupEntry sei(entryCursor);
                                        IVSize = sei.getPerSampleIVSize();
                                        keyId = sei.getKeyId();
                                        isProtected = sei.getProtected();
                                        cryptByteCount = sei.getCryptByteCount();
                                        skipByteCount = sei.getSkipByteBlock();
                                        perSampleIV = sei.getPerSampleIV();
                                    }
                                }

                                if(isProtected > 0) {
                                    // If we are not in trick mode, or we are in trick mode but this SE refers to an iframe (the first frame as assumed always an iframe
                                    if (!iframesOnly || m_availableSamples.empty() || fragAuIter.isIFrame()) {
                                        iso23001_7::SampleEntry se;
                                        if (se.sencSample.parseFromSampleAuxiliaryData(sampleAuxiliaryData, IVSize, sampleInfoSize, sizeOfSample)) {
                                            se.ivSize = IVSize;
                                            keyId.toVector(se.keyId);
                                            se.sampleSC = auCursor;
                                            se.m_encryptedByteBlocks = cryptByteCount;
                                            se.m_skipByteBlocks = skipByteCount;
                                            se.m_schemeType = schmBox->getSchemeType();
                                            if (!perSampleIV.empty()) {
                                                se.sencSample.m_initializationVector = perSampleIV;
                                            }

                                            for (IsoBmffBoxGrp::const_iterator psshBoxIt = psshGrp.begin(); psshBoxIt != psshGrp.end(); ++psshBoxIt) {
                                                const iso23001_7::Pssh *pssh = static_cast<const iso23001_7::Pssh *>((*psshBoxIt).get());
                                                se.psshBoxes.push_back(pssh->getCursor());
                                            }
                                            m_availableSamples.push_back(se);
                                        } else {
                                            LOG_LOW("Not enough data available to get sample decryption information");
                                            break;
                                        }
                                    }
                                }
                                ++m_samplesDecrypted;
                            }
                            if (iframesOnly && m_parsedAsIframeOnly) {
                                ++iframeCounter;
                                if (iframeCounter < m_IDRDetails.size()) {
                                    sampleCounter = getSampleCountForIframe(iframeCounter, *saizBox, samplePos);
                                } else {
                                    break; // give up, exit loop
                                }
                            } else {
                                samplePos += sampleInfoSize;
                                ++sampleCounter;

                            }
                        }
                    } else {
                        LOG_ERROR("Required decryption boxes not found");
                    }
                }
            }
        }
    } else {

        iso14496_12::IsoBmffFragment::AuIterator fragAuIter = this->begin();
        iso14496_12::IsoBmffFragment::AuIterator fragAuIterEnd = this->end();
        const IsoBmffBoxHier sencHier =
            porting::list_of<porting::string>("moof")("traf")("senc");
        IsoBmffBoxGrp boxGrp;
        iso23001_7::Senc *sencBox = NULL;
        if (m_topBox.getBoxGrp(sencHier, boxGrp)) {
            sencBox = (iso23001_7::Senc *)(boxGrp[0].get());   // There can only be one
        }
        //this is the start of the mdat payload (entire buffer +cached init segment + offset to mdat header + header size)

        for (; fragAuIter != fragAuIterEnd; ++fragAuIter) {
            const ScatterCursor auCursor = fragAuIter.getAuCursor();
            const uint64_t mdatOffset = getFragmentCursor().getOffsetOf(auCursor);
            const uint32_t sizeOfSample = static_cast<uint32_t>(auCursor.getLength());
            const uint64_t fragSCLength = getFragmentCursor().getLength();
            // Should stop us sending things for decryption that we havent fully downloaded yet
            if (mdatOffset + sizeOfSample <= fragSCLength) {
                // If we are not in trick mode, or we are in trick mode but this SE refers to an iframe (the first frame as assumed always an iframe)
                if (!iframesOnly || m_availableSamples.empty() || fragAuIter.isIFrame()) {
                    iso23001_7::SampleEntry se;
                    if (sencBox != NULL) {
                        uint32_t sampleNo = m_samplesDecrypted;
                        if (iframesOnly && m_parsedAsIframeOnly) {
                            if (sampleNo < m_IDRDetails.size()) {
                                sampleNo = m_IDRDetails[sampleNo].m_idx;
                            } else {
                                break; // give up, exit loop
                            }
                        }
                        se.sencSample = sencBox->getSencSampleAt(sampleNo);
                        if (!sencBox->isSubsampleEncryption()) {
                            // not subsample encryption
                            // get the length from elsewhere and add an entry to show it is all encrypted
                            se.sencSample.m_sampleSize = sizeOfSample;
                            iso23001_7::SencSubSampleEntry ssse;
                            ssse._bytesOfClearData = static_cast<uint16_t>(0);
                            ssse._bytesOfEncryptedData = sizeOfSample;
                            se.sencSample._entries.push_back(ssse);
                        }
                        se.ivSize = sencBox->getIVSize();
                        sencBox->getKeyId().toVector(se.keyId);
                    } else {
                        // this is clear. Still need to know about available samples for trick modes
                        se.sencSample.m_sampleSize = sizeOfSample;
                        iso23001_7::SencSubSampleEntry ssse;
                        ssse._bytesOfClearData = static_cast<uint16_t>(sizeOfSample);
                        ssse._bytesOfEncryptedData = 0;
                        se.sencSample._entries.push_back(ssse);
                    }
                    se.sampleSC = auCursor;
                    for (IsoBmffBoxGrp::const_iterator psshBoxIt = psshGrp.begin(); psshBoxIt != psshGrp.end(); ++psshBoxIt) {
                        const iso23001_7::Pssh *pssh = static_cast<const iso23001_7::Pssh *>((*psshBoxIt).get());
                        se.psshBoxes.push_back(pssh->getCursor());
                    }
                    m_availableSamples.push_back(se);
                    ++m_samplesDecrypted;
                }
            }
        }
    }
    return static_cast<size_t>(m_availableSamples.size());
}

size_t IsoBmffFragment::getAvailableSamples(porting::vector<iso14496_12::SampleEntry>& entries) {

    entries = m_availableSamples;
    return m_newSamplesOffset;
}

uint32_t IsoBmffFragment::getUsableAuBytes(Trun *trunBox, Sdtp *sdtpBox) {
    uint32_t auBytes = 0;
    if(trunBox) {
        if (m_parsedAsIframeOnly) {
            AccessUnitSample auSample;
            Trun::AuIterator trunIterator(trunBox);
            Sdtp::AuIterator sdtpIterator(sdtpBox);

            /* Assuming that the first sample is always an IDR frame,
             * initialize the auBytes with size of first sample
             */
            auBytes = trunIterator.size();

            ++trunIterator;
            ++sdtpIterator;

            for (; trunIterator != trunBox->end(); ++trunIterator, ++sdtpIterator) {
                auSample.reset();
                auSample += trunIterator;
                auSample += sdtpIterator;

                if (auSample.isIFrame()) {
                    auBytes += auSample.size();
                }
            }
        } else {
            auBytes = static_cast<uint32_t>(trunBox->getAuTotalBytes());
        }
    }
    return auBytes;
}

} //namespace iso14496_12 // LCOV_EXCL_LINE
