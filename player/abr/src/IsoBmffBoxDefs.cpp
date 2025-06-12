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
 * Method's associated with the ISO-BMFF Box class.  This class contains the
 * methods and data which are associated with each "box" contained in a DASH
 * ISO-BMFF file(otherwise known as a fragment)
 *
 * There are two primary files that contain the methods and routines which
 * support and comprise the IsoBmffBox class.  The first is IsoBmffBox, the
 * second is IsoBmffBoxDefs.  The former contains base infrastructure and
 * factory classes.  The later (this file) contains methods that are
 * specific to individual box types.
 *
 * @file IsoBmffBoxDefs.cpp
 * @date February 8, 2013
 *
 * $Id: $
 *
********************************************************************************
 */

#include "IsoBmffBox.h"
#include "IsoBmffBoxDefs.h"
#include "IsoBmffFragment.h"
#include "BitScatterCursor.h"
#include <ctype.h>


#define SDTP_SAMPLE_FLAG_MASK 0x0FF00000
#define SDTP_SAMPLE_FLAG_BIT_POSITION 20

namespace iso14496_12 {

using namespace abr;

/**
 * Sampling Frequency Index table
 * See ISO 14496-3 2005 sp1 Table 1.16
 * Compare to ISO 13818-7 Table 35 - doesn't include 7350
 */
static const uint32_t AacFrequencyTable[13] = { 96000, 88200, 64000, 48000,
44100, 32000, 24000, 22050,
16000, 12000, 11025, 8000,
7350 };

static const size_t AacFrequencyTableSize = sizeof(AacFrequencyTable) / sizeof(uint32_t);

AccessUnitSample::AccessUnitSample()
    : size(*this)
    , duration(*this)
    , flags(*this)
    , cto(*this)
    , m_dataCursor()
    , m_timeScale(0)
    , m_codec(new IsoCodec)
    , m_ctlFlags(NOTHING_SET)
    , m_nalCursor()
    , m_cenc(NULL)
{}

AccessUnitSample::AccessUnitSample(uint32_t timeScale,
                                   porting::shared_ptr<IsoCodec> codec,
                                   const ScatterCursor &dataCursor)
    : size(*this)
    , duration(*this)
    , flags(*this)
    , cto(*this)
    , m_dataCursor(dataCursor)
    , m_timeScale(timeScale)
    , m_codec(codec)
    , m_ctlFlags(NOTHING_SET)
    , m_nalCursor()
    , m_cenc(NULL)
{
    if (m_dataCursor.getRemainingBytes() > 0) {
        size = static_cast<uint32_t>(m_dataCursor.getRemainingBytes());
    }
}

void AccessUnitSample::reset() {
    size.clear();
    duration.clear();
    flags.clear();
    cto.clear();
    m_ctlFlags &= PERSISTENT_FLAGS;
}

bool AccessUnitSample::isIFrame() {
    return iso14496_12::Sdtp::chkDependsOn (
        static_cast<uint8_t>((flags() & SDTP_SAMPLE_FLAG_MASK) >> SDTP_SAMPLE_FLAG_BIT_POSITION),
        iso14496_12::Sdtp::SAMPLE_NOT_DEPENDS_ON_OTHERS);
}


bool AccessUnitSample::nalFind(const ScatterCursor &cursor, uint32_t tgtNalType,
                               uint32_t &startIndex, uint32_t &endIndex)
{
    ScatterCursor nalCursor(cursor);

    /* Assuming there's data to be scanned in cursor, the default condition is
     * for startCodeLen to be zero is "found" - in which case we'll return start
     * and end indexes that describe the whole cursor space
     */
    startIndex = 0;
    endIndex = static_cast<uint32_t>(nalCursor.getRemainingBytes());
    bool retVal = (startIndex != endIndex);

    uint32_t startCodeLen = m_codec->getStartCodeLen();
    if ((startCodeLen > 0) && (endIndex > 0)) {
        /* If startCodeLen is non-zero, than default condition is "not-found" */
        retVal = false;
        uint32_t nalLen;
        uint32_t nalType;
        uint32_t lenShift = static_cast<uint32_t>((sizeof(uint32_t) - startCodeLen) * 8);

        /* Override the default condition state for startIndex and endIndex -
         * setup for the subsequent loop
         */
        startIndex = 0;
        endIndex = startCodeLen;

        /* Iterate until no more data in this cursor or until we find a match */
        do {
            /* Load the nalLen and move cursor forward by startCodeLen bytes */
            nalLen = (nalCursor.get32(startCodeLen) >> lenShift);

            endIndex += nalLen;

            /* Load a byte, extract the NAL_TYPE, and shove the cursor to the
             * next NAL in the cursor.
             */
            nalType = m_codec->getNalType(nalCursor);

            /* Perform a little sanity checking - make sure nalLen was non-zero
             * and that the extracted nalType was valid
             */
            uint64_t remainingBytes = nalCursor.getRemainingBytes();  // MISRA :(
            if ((nalLen == 0) || (nalLen > remainingBytes)) {
                LOG_ERROR("Encountered an nal with an invalid length - "
                          "aborting processing");
                break;

            } else if (nalType > IsoCodec::VALID_NAL) {
                LOG_ERROR("Encountered an UNKNOWN nal type - aborting processing");
                break;

            } else {
                // Feed MISRA to keep her happy
            }

            /* Move the cursor forward to the next NAL */
            nalCursor.move(nalLen);

            /* And check if this was a match or if the match-type was set to
             * ANY
             */
            if ((tgtNalType == nalType) || (tgtNalType == IsoCodec::VALID_NAL))  {
                retVal = true;
                break;
            }

            /* Current NAL didn't match - set retIndex to next NAL */
            startIndex += nalLen;
        } while (nalCursor.getRemainingBytes() > 0);
    }

    return retVal;
}

ScatterCursor AccessUnitSample::injectParamNals(const ScatterCursor &cursor) {
    ScatterCursor auCursor(cursor);

    ParamSetNalList *paramSetNals = m_codec->getParamSetNals();

    /* First order of business - is there anything to inject? */
    if (paramSetNals->size() > 0) {
        /* Create an empty/virgin cursor */
        ScatterCursor tmpCursor;

        /* Attempt to locate a DELIMITER - if none found than we'' just squish
         * the parameter set onto the front of the source cursor
         */
        uint32_t startIndex;
        uint32_t endIndex;
        uint32_t subSamplesOffset = 0;
        if (nalFind(auCursor, IsoCodec::NAL_DELIMITER, startIndex, endIndex)) {
            /* Found a DELIMITER - copy the associated buffer information to our
             * scratch cursor
             */
            tmpCursor.addBuffers(auCursor, endIndex);

            /* Then advance the source cursor past the DELIMITER */
            auCursor.move(endIndex);
            subSamplesOffset = endIndex;
        }

        /* Merge paths - now glue the parameter nal's onto the tail end of the
         * temp cursor. When there's no DELIMITER this would be the head of the
         * temp cursor.  When there *is* a DELIMITER than we're adding to the
         * temp just after the DELIMITER
         */
        ParamSetNalList::iterator paramSetIter = paramSetNals->begin();
        for (; paramSetIter != paramSetNals->end(); ++paramSetIter) {

            iso23001_7::CENC::NalLength nalLength;
            nalLength.type = (*paramSetIter)->nalType;

            ScatterCursor *paramSetCursor = &(*paramSetIter)->cursor;
            uint64_t paramSetCursorRemainingBytes = paramSetCursor->getRemainingBytes();
            tmpCursor.addBuffers(*paramSetCursor, paramSetCursorRemainingBytes);

            // Adjust CENC SubSamples to reflect cursor changes
            if (m_cenc != NULL) {
                m_cenc->addClearSubSamples(subSamplesOffset, paramSetCursorRemainingBytes, &nalLength);
                subSamplesOffset += static_cast<uint32_t>(paramSetCursorRemainingBytes);
            }
        }

        /* Now add on the remainder of the original source cursor */
        uint64_t auCursorRemainingBytes = auCursor.getRemainingBytes();
        tmpCursor.addBuffers(auCursor, auCursorRemainingBytes);

        /* Don't forget to activate this cursor - this cleans up the length
         * fields and set's up the first current buffer pointers.
         */
        tmpCursor.activate();

        /* Finally, copy the temp to the source - we'll return the source */
        auCursor = tmpCursor;
    }

    /* Return whatever cursor we've come up with in this pass */
    return auCursor;
}

static uint8_t startCodePrefix[4] = {0, 0, 0, 1};

ScatterCursor AccessUnitSample::startCodeConvert(const ScatterCursor &cursor) {
    /* Create a copy of the source cursor to use as a source */
    ScatterCursor auCursor(cursor);

    /* Load the startCodeLen from the codec instance. If it is equal to 0 than
     * there's nothing to do
     */
    uint32_t startCodeLen = m_codec->getStartCodeLen();
    if (startCodeLen > 0) {
        ScatterListEntry startCode(&startCodePrefix[4 - startCodeLen], startCodeLen);
        //ScatterListEntry startCode(&startCodePrefix[1], 3);

        /* Create a blank cursor to use as a destination */
        ScatterCursor tmpCursor;

        /* Number of bits to lose off of a 32-bit word to isolate the nalLen */
        uint32_t nalLenShift = ((4 - startCodeLen) * 8);

        /* Iterate until the whole source cursor is transited */
        uint32_t tmpCursorLength = 0;
        while (auCursor.getRemainingBytes() > startCodeLen) {
            /* Load the word containing the NAL length - move cursor by
             * startCodeLen.
             *
             * NOTE that get32 will right-pad with 0 if there aren't enough
             *      bytes remaining in the cursor space.
             */
            uint32_t nalLen = auCursor.get32(startCodeLen) >> nalLenShift;

            /* Check if this AU already has start codes - if so than bail */
            if (nalLen == NAL_START_PREFIX) {
                break;
            }

            if (m_cenc != NULL) {
                m_cenc->subtractBytesFromSubSamples(tmpCursorLength, startCodeLen);
            }

            // Validate extracted length - make sure we don't run amok
            if ((nalLen == 0) || (auCursor.getRemainingBytes() < nalLen)) {
                LOG_ERROR("Encountered a bad NAL length, aborting startcode "
                          "conversion");
                break;
            }

            /* Replace what was the length field with a startCode */
            tmpCursor.addBuffer(startCode);
            if (m_cenc != NULL) {
                iso23001_7::CENC::NalLength nalLength;
                nalLength.toCombineWithNext = true;
                m_cenc->addClearSubSamples(tmpCursorLength, startCode.m_length, &nalLength);
            }
            tmpCursorLength += static_cast<uint32_t>(startCode.m_length);

            /* Tack on the body of the NAL */
            tmpCursor.addBuffers(auCursor, nalLen);
            if (m_cenc != NULL) {
                m_cenc->splitSubSamples(tmpCursorLength, nalLen);
            }
            tmpCursorLength += nalLen;

            /* And advance the source cursor to the next NAL */
            auCursor.move(nalLen);
        }
        /* Prepare the tmpCursor for first usage and copy it over the src */
        tmpCursor.activate();
        auCursor = tmpCursor;
    }

    return auCursor;
}

ScatterCursor AccessUnitSample::addADTSHeader(const ScatterCursor &cursor) {
    /* Create a copy of the source cursor to use as a source */
    ScatterCursor auCursor(cursor);

    ScatterListEntry adtsHdrDesc = m_codec->createAdtsHdr(cursor);

    /* First order of business - is there anything to inject? */
    if (adtsHdrDesc.m_length > 0) {
        /* Create an empty/virgin cursor */
        ScatterCursor tmpCursor;

        /* Add the ADTS header as the first entry */
        tmpCursor.addBuffer(adtsHdrDesc);

        /* Now glue on the original source cursor */
        tmpCursor.addBuffers(auCursor, static_cast<uint32_t>(auCursor.getRemainingBytes()));

        // Adjust the CENC structure to reflect the new sample cursor
        if (m_cenc != NULL) {
            iso23001_7::CENC::NalLength nalLength;
            nalLength.toCombineWithNext = true;
            m_cenc->addClearSubSamples(m_cenc->subSamples.begin(), adtsHdrDesc.m_length, &nalLength);
        }

        /* Don't forget to activate this cursor - this cleans up the length
         * fields and set's up the first current buffer pointers.
         */
        tmpCursor.activate();

        /* Finally, copy the temp to the source - we'll return the source */
        auCursor = tmpCursor;
    }

    /* Return whatever cursor we've come up with in this pass */
    return auCursor;
}


/** Generate a cursor that may or may-not have injected parameter NAL's and may
 * or may-not be delimited by startCodes
 */
ScatterCursor AccessUnitSample::generateAuCursor(uint32_t ctlFlags) {
    ScatterCursor auCursor(m_dataCursor, size());

    /* Check to see if we need to inject the/a parameter set */
    if (ctlFlags & INJECT_PARAMETER_SET) {
        auCursor = injectParamNals(auCursor);
    }

    /* Check to see if we need to convert this stream to start code's */
    if (ctlFlags & START_CODE_DELIMIT) {
        auCursor = startCodeConvert(auCursor);

    /* Check to see if we need to glue an ADTS header onto the front */
    } else if (ctlFlags & PREPEND_ADTS_HEADER) {
        auCursor = addADTSHeader(auCursor);

    } else {
        // Keep MISRA happy
    }

    return auCursor;
}


/** Generate a cursor that describes the *next* NAL from the current AU.  This
 * NAL may or may-not be a parameter NAL.  Any startPrefixes are stripped from
 * the cursor so the data passed to the caller is *just* the body of the nal
 * (includes any nal-header).
 */
bool AccessUnitSample::getNextNal(ScatterCursor &destCursor)
{
    bool retVal = false;

    /* Check if the working AU cursor (m_nalCursor) needs to be generated */
    if (!chkCtl(NAL_CURSOR_READY)) {
        /* getNextNal always skips prefixes and we need the length fields for
         * the traversal. When done, note that the NAL cursor is ready
         */
        m_nalCursor = generateAuCursor(m_ctlFlags & ~START_CODE_DELIMIT);
        setCtl(NAL_CURSOR_READY);
    }

    uint32_t startIdx;
    uint32_t endIdx;
    /* use "find" in a special mode which will just trap out on the first NAL */
    if (nalFind(m_nalCursor, IsoCodec::VALID_NAL, startIdx, endIdx)) {
        /* Found a nal - check that find is working correctly */
        if (startIdx > 0) {
            /* Even if it wasn't, we'll let it go as the data will still make it
             * through to the delivery process... Make some noise so somebody
             * might notice someday.
             */
            LOG_ERROR("Something really bad happened - letting it go");
        }

        /* Copy the cursor data for this NAL to our destination cursor. */
        destCursor = ScatterCursor(m_nalCursor, endIdx);

        /* Advance the destCursor past the prefix (if it's there) */
        destCursor.move(m_codec->getStartCodeLen());

        /* And move the working copy to the next NAL */
        m_nalCursor.move(endIdx);

        retVal = true;
    }

    return retVal;
}

ScatterCursor AccessUnitSample::getAuCursor() {
    return(generateAuCursor(m_ctlFlags));
}

bool CompositionValidator::doAction() {
    bool retVal = true;

    const porting::vector<porting::string> reqBox =
        porting::list_of<porting::string>("moof")("ftyp")("moov")("mdat");
     iso14496_12::IsoBmffBoxGrp tmpBox;


    for (size_t i=0; i<reqBox.size(); ++i) {
        if (!(m_thisFrag.getBoxGrp(reqBox[i], tmpBox))) {
            porting::string errMsg = "RequiredBox \"";
            errMsg += reqBox[i];
            errMsg += "\" is absent";
            reportError(errMsg);
            retVal = false;
            break;
        }
    }

    if (true == retVal) {
        IsoBmffBoxHier hdlrHier = porting::list_of<porting::string>("moov")("trak")("mdia")("hdlr");
        if (!m_thisFrag.getBoxGrp(hdlrHier, tmpBox) || (tmpBox.size() > 1)) {
            reportError("RequiredBox \"hdlr\" is absent or duplicated");
            retVal = false;
        }
    }

    if (true == retVal) {
        IsoBmffBoxHier mdhdHier = porting::list_of<porting::string>("moov")("trak")("mdia")("mdhd");
        if (!m_thisFrag.getBoxGrp(mdhdHier, tmpBox) || (tmpBox.size() > 1)) {
            reportError("RequiredBox \"mdhd\" is absent or duplicated");
            retVal = false;
        }
    }

    if (true == retVal) {
        IsoBmffBoxHier mvhdHier = porting::list_of<porting::string>("moov")("mvhd");
        if (!m_thisFrag.getBoxGrp(mvhdHier, tmpBox) || (tmpBox.size() > 1)) {
            reportError("RequiredBox \"mvhd\" is absent or duplicated");
            retVal = false;
        }
    }

    if (true == retVal) {
        IsoBmffBoxHier trexHier = porting::list_of<porting::string>("moov")("mvex")("trex");
        if (!m_thisFrag.getBoxGrp(trexHier, tmpBox)) {
            reportError("RequiredBox \"trex\" is absent");
            retVal = false;
        }
    }

    if (true == retVal) {
        iso14496_12::IsoBmffBoxGrp moofBoxes;
        if (m_thisFrag.getBoxGrp("moof", moofBoxes)) {

            iso14496_12::IsoBmffBoxGrp::iterator moofBxIter = moofBoxes.begin();
            for (; moofBxIter!= moofBoxes.end(); ++moofBxIter) {
            iso14496_12::IsoBmffBox &moofBox =
                    *static_cast<iso14496_12::IsoBmffBox *>((*moofBxIter).get());
                iso14496_12::IsoBmffBoxGrp trafBoxes;
                if (!moofBox.getBoxGrp("traf", trafBoxes) || (trafBoxes.size() > 1)) {
                    reportError("RequiredBox \"traf\" is absent or duplicated");
                    retVal = false;
                    break;
                }

                iso14496_12::IsoBmffBox &trafBox =
                    *static_cast<iso14496_12::IsoBmffBox *>(trafBoxes[0].get());

                iso14496_12::IsoBmffBoxGrp boxGrp;
                if (!trafBox.getBoxGrp("tfhd", boxGrp) || (boxGrp.size() > 1)) {
                    reportError("RequiredBox \"tfhd\" is absent or duplicated");
                    retVal = false;
                    break;
                }

                if (!trafBox.getBoxGrp("tfdt", boxGrp) || (boxGrp.size() > 1)) {
                    reportError("RequiredBox \"tfdt\" is absent or duplicated");
                    retVal = false;
                    break;
                }

                if(m_thisFrag.getFragment()->m_schm != NULL) {
                    if(m_thisFrag.getFragment()->m_schm->getSchemeType() != Schm::cenc) {
                        reportMessage("Unknown protection scheme in 'schm' box");
                    } else {
                        if(m_thisFrag.getFragment()->m_schm->getSchemeVersion() != 0x00010000) {
                            reportMessage("Unknown version of 'cenc' scheme in 'schm' box");
                        } else {
                            if(m_thisFrag.getFragment()->m_tenc == NULL) {
                                reportError("RequiredBox \"tenc\" is absent");
                                retVal = false;
                                break;
                            } else {
                                if(m_thisFrag.getFragment()->m_tenc->getVersion() != 0) {
                                    reportMessage("Expected 'tenc' box to have version 0, but it is not");
                                }
                            }

                            iso14496_12::IsoBmffBoxGrp saioBoxGrp;
                            iso14496_12::IsoBmffBoxGrp saizBoxGrp;

                            trafBox.getBoxGrp("saio", saioBoxGrp);
                            trafBox.getBoxGrp("saiz", saizBoxGrp);
                            // For each 'saio' box there must be a matching 'saiz' box.
                            if(saioBoxGrp.size() != saizBoxGrp.size()) {
                                reportError("Different number of instances of \"saio\" and \"saiz\" boxes");
                                retVal = false;
                                break;
                            }
                            // For each 'saio' box with aux_info_type X and aux_info_type_parameter Y there must be a matching 'saiz' box.
                            bool unmatchedBoxes = false;
                            iso14496_12::IsoBmffBoxGrp unmatchedSaizBoxGrp = saizBoxGrp;
                            for(iso14496_12::IsoBmffBoxGrp::iterator saioIt = saioBoxGrp.begin(); saioIt != saioBoxGrp.end(); ++saioIt) {
                                bool matched = false;
                                for(iso14496_12::IsoBmffBoxGrp::iterator saizIt = unmatchedSaizBoxGrp.begin(); saizIt != unmatchedSaizBoxGrp.end(); ++saizIt) {
                                        if(reinterpret_cast<Saio*>((*saioIt).get())->getAuxInfo() == reinterpret_cast<Saiz*>((*saizIt).get())->getAuxInfo()) {
                                        unmatchedSaizBoxGrp.erase(saizIt);
                                        matched = true;
                                        break;
                                    }
                                }
                                if(!matched) {
                                    unmatchedBoxes = true;
                                    break;
                                }
                            }
                            if(unmatchedBoxes || !unmatchedSaizBoxGrp.empty()) {
                                reportError("Failed to match aux_info_type between \"saio\" and \"saiz\" boxes");
                                retVal = false;
                                break;
                            }

                            iso14496_12::IsoBmffBoxGrp sbgpBoxGrp;
                            iso14496_12::IsoBmffBoxGrp sgpdBoxGrp;

                            Sbgp *sbgpBox = NULL;
                            Sgpd *sgpdBox = NULL;

                            // 0x73656967 'seig' - defined in CENC
                            if (trafBox.getBoxGrp("sbgp", sbgpBoxGrp)) {
                                iso14496_12::IsoBmffBoxGrp::iterator sbgpIter = sbgpBoxGrp.begin();
                                for (; sbgpIter != sbgpBoxGrp.end(); ++sbgpIter) {
                                    if (reinterpret_cast<Sbgp *>((*sbgpIter).get())->getGroupingType() == ABR_MK4CC('s','e','i','g')) {
                                        sbgpBox = (Sbgp *)(*sbgpIter).get();
                                    }
                                }
                            }

                            if (trafBox.getBoxGrp("sgpd", sgpdBoxGrp)) {
                                iso14496_12::IsoBmffBoxGrp::iterator sgpdIter = sgpdBoxGrp.begin();
                                for (; sgpdIter!= sgpdBoxGrp.end(); ++sgpdIter) {
                                    if (reinterpret_cast<Sgpd *>((*sgpdIter).get())->getGroupingType() == ABR_MK4CC('s','e','i','g')) {
                                        sgpdBox = (Sgpd *)(*sgpdIter).get();
                                    }
                                }
                            }

                            // if grouping type is CencSampleEncryptionInformationGroupEntry "seig"
                            // then For each 'sbgp' box there must be a matching 'sgpd' box.
                            if ((sbgpBox == NULL) != (sgpdBox == NULL)) {
                                reportError("diff group and desc box of type seig");
                                retVal = false;
                                break;
                            }
                            /// @todo: check grouping types when multiple entries are present
                        }
                    }
                }
            }
        }
    }

    return retVal;
}

bool LengthValidator::doAction() {
    bool lengthOK = true;

    iso14496_12::IsoBmffBoxGrp mdatBoxes;
    iso14496_12::IsoBmffBoxGrp moofBoxes;
    if (!m_thisFrag.getBoxGrp("moof", moofBoxes)) {
        reportError("Failed to find valid moof box");
        lengthOK = false;
    }

    if (!m_thisFrag.getBoxGrp("mdat", mdatBoxes)) {
        reportError("Failed to find valid mdat box");
        lengthOK = false;
    }

    if (lengthOK) {
        for (size_t i=0; i<moofBoxes.size(); ++i) {
            iso14496_12::IsoBmffBoxGrp trafBoxes;
            iso14496_12::IsoBmffBoxGrp::iterator trafIter;

            if (!moofBoxes[i]->getBoxGrp("traf", trafBoxes)) {
                continue;
            }

            uint32_t trunOffset = 0;
            uint32_t trunSize = 0;
            for (trafIter=trafBoxes.begin(); trafIter<trafBoxes.end(); ++trafIter) {
                iso14496_12::IsoBmffBoxGrp trunBoxes;
                iso14496_12::IsoBmffBoxGrp sdtpBoxes;

                if (!(*trafIter)->getBoxGrp("trun", trunBoxes)) {
                    continue;
                }

                if((*trafIter)->getBoxGrp("sdtp", sdtpBoxes)) {
                    if(sdtpBoxes.size() != trunBoxes.size()) {
                        reportError("Number of trun boxes didn't match number of sdtp boxes");
                        lengthOK = false;
                        break;
                    }
                }

                for (size_t ii=0; ii<trunBoxes.size(); ++ii) {
                    iso14496_12::Trun *trunBox =
                        (iso14496_12::Trun *)(trunBoxes[ii].get());
                    if (ii == 0) {
                        trunOffset += trunBox->getDataOffset(); // only for the first trun
                    }
                    iso14496_12::Sdtp *sdtpBox = NULL;
                    if(!sdtpBoxes.empty()) {
                        sdtpBox = (iso14496_12::Sdtp *)(sdtpBoxes[ii].get());
                    }

                    trunSize += m_thisFrag.getFragment()->getUsableAuBytes(trunBox, sdtpBox);
                }
            }
            const uint64_t mdatIdx = m_thisFrag.getFragment()->getFragmentCursor().getOffsetOf(mdatBoxes[i]->getCursor());
            const uint64_t moofIdx = m_thisFrag.getFragment()->getFragmentCursor().getOffsetOf(moofBoxes[i]->getCursor());
            const uint64_t mdatOffset = mdatIdx - moofIdx;
            const uint64_t mdatDataOffset = mdatOffset + 8;

            int64_t mdatSize = mdatBoxes[i]->getDataLength();
            if (trunOffset > mdatDataOffset) {
                mdatSize -= trunOffset - mdatDataOffset;
            }
            if (trunSize > mdatSize) {
                // If we know we dont have the whole fragment yet this obviously cant be true. Supress the error to make logs clearer
                if (m_fragComplete) {
                    reportError("trun size didn't match associated mdat box length: trun=" + porting::lexical_cast<porting::string>(trunSize) + " mdat=" + porting::lexical_cast<porting::string>(mdatSize));
                    lengthOK = false;
                }
                break;
            } else if (trunSize == mdatSize) {
                // used all the bytes
            } else {
                // some of the mdat is not used, may or may not be an error
            }
        }
    }

    return lengthOK;
}

VisualSampleEntry::VisualSampleEntry()
    : m_dataReferenceIndex(0)
    , m_width(0)
    , m_height(0)
    , m_horizResolution(0)
    , m_vertResolution(0)
    , m_frameCount(0)
    , m_compressorName()
    , m_depth(0) {}

VisualSampleEntry::VisualSampleEntry(const ScatterCursor &cursor)
    : m_dataReferenceIndex(0)
    , m_width(0)
    , m_height(0)
    , m_horizResolution(0)
    , m_vertResolution(0)
    , m_frameCount(0)
    , m_compressorName()
    , m_depth(0)
{
    ScatterCursor entryCursor(cursor);

    // reserved offset - 6 bytes wide
    entryCursor.move(6);
    m_dataReferenceIndex = entryCursor.get16();
    // reserved and preDefined- 16-bytes wide
    entryCursor.move(16);
    m_width = entryCursor.get16();
    m_height = entryCursor.get16();
    m_horizResolution = entryCursor.get32();
    m_vertResolution = entryCursor.get32();
    // reserved - four bytes wide
    entryCursor.move(4);
    m_frameCount = entryCursor.get16();
    m_compressorName = ScatterCursor(entryCursor, 32);
    entryCursor.move(32);
    m_depth = entryCursor.get16();
    // preDefined - two bytes long
}

VisualSampleEntry::VisualSampleEntry(const VisualSampleEntry &rhs)
    : m_dataReferenceIndex(0)
    , m_width(0)
    , m_height(0)
    , m_horizResolution(0)
    , m_vertResolution(0)
    , m_frameCount(0)
    , m_depth(0)
{
    if (this != &rhs) {
        m_dataReferenceIndex = rhs.m_dataReferenceIndex;
        m_width = rhs.m_width;
        m_height = rhs.m_height;
        m_horizResolution = rhs.m_horizResolution;
        m_vertResolution = rhs.m_vertResolution;
        m_frameCount = rhs.m_frameCount;
        m_compressorName = rhs.m_compressorName;
        m_depth = rhs.m_depth;
    }
}


IsoCodec::IsoCodec()
    : m_fourCC(0xBAADFACE)
    , m_startCodeLen(0)
    , m_paramSetNals(new ParamSetNalList)
{}

ParamSetNal *IsoCodec::buildParamSetNal(ParamNal &paramNal) {
    ParamSetNal *paramSetNal(new ParamSetNal);

    uint32_t startCodeLen = getStartCodeLen();
    uint8_t *nalHdr = &paramSetNal->hdr[0];

     /* Optionally construct and write the header for this NAL - record the
      * number of bytes written.  Currently we construct a header for 'avcC' but
      * not for 'hvcC' so we rely on the associated IsoCodec class to tell us
      * how much had to be *added* to the nal body.
      */
    uint32_t nalHdrBytes = writeNalHdr(paramNal.nalType, &nalHdr[startCodeLen]);

    /* Add the nalHdr bytes to the paramSetNal cursor */
    paramSetNal->cursor.addBuffer(nalHdr, (startCodeLen + nalHdrBytes));
    paramSetNal->startCodeLength = startCodeLen;
    paramSetNal->nalType = filterNalUnitType(paramNal.nalType);

    /* Load the length of the nalBody from the paramNal cursor and adjust
     * upward by the length the optionally constructed header
     */
    uint32_t nalLen =
        static_cast<uint32_t>(paramNal.cursor.getRemainingBytes() + nalHdrBytes);

    /* Check the resulting length against the available bits in the nal
     * length field
     */
    if (nalLen >= (static_cast<uint64_t>(1)<<(startCodeLen * 8))) {
        LOG_ERROR("parameter NAL length exceeds configured startCodeLen"
                  " - curtailing NAL ");
        /* Cap it if necessary (this is probably bogus) */
        nalLen = static_cast<uint32_t>((static_cast<uint64_t>(1)<<(startCodeLen*8)) - 1);
    }

    /* Write out the nalLen into the hdr[] array in network order */
    for (int i=(startCodeLen-1); i>=0; --i) {
        *nalHdr = static_cast<uint8_t>(nalLen >> (i*8));
        ++nalHdr;
    }

    /* Add the main body of the paramNal to the paramSet cursor */
    paramSetNal->cursor.addBuffers(paramNal.cursor,
                                   static_cast<uint32_t>(paramNal.cursor.getRemainingBytes()));

    /* Get the paramSetNal cursor ready for first use */
    paramSetNal->cursor.activate();

    return paramSetNal;
}

uint8_t IsoAvcCCodec::getNalTypeRaw(ScatterCursor& cursor) {
    return cursor.get8(0) & NAL_TYPE_BITS;
}

IsoCodec::NAL_TYPE IsoAvcCCodec::getNalType(ScatterCursor &cursor)
{
    NAL_TYPE retVal = UNKNOWN;

    switch(getNalTypeRaw(cursor)) {
    case NAL_TYPE_AU_DELIMITER:
        retVal = NAL_DELIMITER;
        break;
    case NAL_TYPE_SLICE_IDR:
        retVal = NAL_IDR;
        break;
    case NAL_TYPE_SPS:
        retVal = NAL_SPS;
        break;
    case NAL_TYPE_PPS:
        retVal = NAL_PPS;
        break;

        // All other valid NAL types
    case NAL_TYPE_SLICE:
    case NAL_TYPE_SLICE_DPA:
    case NAL_TYPE_SLICE_DPB:
    case NAL_TYPE_SLICE_DPC:
    case NAL_TYPE_SEI:
    case NAL_TYPE_END_SEQUENCE:
    case NAL_TYPE_END_STREAM:
    case NAL_TYPE_FILLER_DATA:
    case NAL_TYPE_SPS_EXT:
    case NAL_TYPE_NALU_prefix:
    case NAL_TYPE_SPS_subset:
    case NAL_TYPE_AUXILIARY_SLICE:
    case NAL_TYPE_SLICE_EXTENSION:
        retVal = VALID_NAL;
        break;

    default:
        break;
    }
    return retVal;
}


uint8_t IsoHvcCCodec::getNalTypeRaw(ScatterCursor& cursor) {
    const uint16_t nalType = static_cast<uint16_t>((cursor.get16(0) & NAL_TYPE_BITS) >> NAL_TYPE_SHIFT);
    return static_cast<uint8_t>(nalType & 0x3F);
}

IsoCodec::NAL_TYPE IsoHvcCCodec::getNalType(ScatterCursor &cursor)
{
    NAL_TYPE retVal = UNKNOWN;
    const uint8_t nalType = getNalTypeRaw(cursor);
    switch (nalType) {
    case AUD_NUT:
        retVal = NAL_DELIMITER;
        break;
    case IDR_W_RADL:
    case IDR_N_LP:
        retVal = NAL_IDR;
        break;
    case SPS_NUT:
        retVal = NAL_SPS;
        break;
    case PPS_NUT:
        retVal = NAL_PPS;
        break;
    default:
        if (nalType < MAX_HEVC_NAL_TYPE) {
            retVal = VALID_NAL;
        }
        break;
    }

    return retVal;
}


ScatterListEntry IsoMp4aCodec::createAdtsHdr(const ScatterCursor &audCursor) {
    ScatterListEntry retAdtsHdr;
    porting::shared_ptr<porting::vector<uint8_t> > adtsHdr(new porting::vector<uint8_t>(ADTS_HDR_SIZE));

    uint8_t *p8 = &(*adtsHdr.get())[0];

    /* Initialize the return ScatterListEntry*/
    retAdtsHdr.m_basePointer = p8;
    retAdtsHdr.m_length = ADTS_HDR_SIZE;

    /* Add the adtsHeader to the pool - this will be destroyed when the
     * fragment is destroyed, which will happen after the data has been passed
     * to the HOST
     */
    m_pool.push_back(adtsHdr);


    /* Copy the static data from the Mp4a's codec into our pool buffer */
    memcpy(p8, &m_adtsHdr[0], ADTS_HDR_SIZE);

    /* Extract the cursor length and add in the ADTS_HDR_SIZE as the ADTS length
     * is inclusive.  Break the resulting length into the three component chunks
     * that are needed for the ADTS header - place the bits into correct
     * position
     */
    uint32_t audSampleLength = static_cast<uint32_t>(audCursor.getRemainingBytes());
    audSampleLength += ADTS_HDR_SIZE;

    uint8_t lenLowerBits = ((audSampleLength & 0x7) << 5);
    audSampleLength >>= 3;

    uint8_t lenMiddleBits = (audSampleLength & 0xFF);
    audSampleLength >>= 8;

    uint8_t lenUpperBits = (audSampleLength & 0x3);

    /* Merge the length data into this ADTS's body */
    p8[3] |= lenUpperBits;
    p8[4] |= lenMiddleBits;
    p8[5] |= lenLowerBits;

    return retAdtsHdr;
}


uint8_t IsoMp4aCodec::convertFreqRateToIdx(uint32_t sampleRate) {
    uint8_t idx = 0;
    for (; (idx < AacFrequencyTableSize); ++idx) {
        if (sampleRate >= AacFrequencyTable[idx]) {
            break;
        }
    }
    return idx;
}

void IsoMp4aCodec::generateStaticAdtsHdr(uint32_t objectTypeId,
                                         uint32_t sampleRate,
                                         uint32_t channelCfg) {
    uint8_t *adtsHdr = &m_adtsHdr[0];

    /* byte[0] : First 12-bits are 0xFFF, first byte is therefore 0xFF */
    adtsHdr[0] = 0xFF;

    /* byte[1] : Second byte is:
     *   BIT07 - BIT04 : 1111b
     *   BIT03         : MPEG version (MPEG-4:0, MPEG-2:1)
     *   BIT02 - BIT01 : Layer (zero for audio)
     *   BIT00         : Protection Absent (1==NoCRC, 0==CRC)
     */
    adtsHdr[1] = 0xF1;
    /* Check for this being a type MPEG-2 ADTS stream */
    if (objectTypeId == 0x69) {
        adtsHdr[1] |= 0x08;
    }

    /* byte[2] : Third byte is:
     *  BIT07 - BIT06 : profile (MPEG-4 audio object minus 1)
     *  BIT05 - BIT02 : MPEG-4 Sampling Frequency
     *  BIT01         : private stream (ignore when decoding)
     *  BIT00         : MSb(x1) of MPEG-4 Channel Configuration
     */
    uint8_t freqIdx = convertFreqRateToIdx(sampleRate);
    uint32_t profile = 1; /* AAC Main */
    adtsHdr[2] = static_cast<uint8_t>((profile << 6) | (freqIdx << 2) | (channelCfg>>2));

    /* byte[3] : Fourth byte is:
     *  BIT07 - BIT06 : LSb(x2) of MPEG-4 Channel Configuration
     *  BIT05         : originality (ignore when decoding)
     *  BIT04         : home (ignore when decoding)
     *  BIT03         : copyrighted stream (ignore when decoding)
     *  BIT02         : coopyright start (ignore when decoding)
     *  BIT01 - BIT00 : MSb(x2) of Frame Length (inclusive of ADTS hdr)
     */
    adtsHdr[3] = static_cast<uint8_t>((channelCfg & 0x3) << 6);

    /* byte[4] : Fifth byte is:
     *  BIT07 - BIT00 : MIDb(x8) of Frame Length (inclusive of ADTS hdr)
     */
    adtsHdr[4] = 0;

    /* byte[5] : Sixth byte is:
     *  BIT07 - BIT05 : LSb(x3) of Frame Length (inclusive of ADTS hdr)
     *  BIT04 - BIT00 : MSb(x5) of Buffer Fullness
     */
    /* I'm not sure what to put in for bufferFullness.  The silent sample I
     * generated using ffmpeg filled it with 1's so I'll try that out for size
     * and see if it works.
     */
    uint16_t bufferFullness = 0x7FF;
    adtsHdr[5] = static_cast<uint8_t>(bufferFullness >> 6);

    /* byte[6] : Seventh byte is:
     *	BIT07 - BIT02 : LSb(x6) of Buffer Fullness
     *	BIT01 - BIT00 : Number of AAC frames in ADTS minus 1
     */
    adtsHdr[6] = static_cast<uint8_t>(bufferFullness << 2);
}

AvcStreamDef::AvcStreamDef(const porting::string name, ScatterCursor &cursor, int64_t boxSz,
                           const int32_t hdrSz, IsoBmffBox * const parent)
    : Node(cursor, name, boxSz, hdrSz, parent, false)
    , VisualSampleEntry(getCursor(getHdrSize()))
{
    parseBoxes();
}

porting::shared_ptr<IsoCodec> AvcStreamDef::constructIsoCodec() {
    porting::shared_ptr<IsoAvcCCodec> avcCCodec(new IsoAvcCCodec);

    avcCCodec->setFourCC(IsoAvcCCodec::FOURCC);
    avcCCodec->setVisualSampleEntry(*this);
    IsoBmffBoxGrp boxGrp;
    if (getBoxGrp("avcC", boxGrp) && (boxGrp.size() == 1)) {
        AvcC &avcCBox = *(reinterpret_cast<AvcC *>(boxGrp[0].get()));
        avcCCodec->setStartCodeLen(avcCBox.getAuStartCodeLen());
        porting::vector<ParamNal> paramNals = avcCBox.getParamNals();
        porting::vector<ParamNal>::iterator paramNalIter = paramNals.begin();
        for (; paramNalIter!=paramNals.end(); ++paramNalIter) {
            avcCCodec->addParamSetNal(*paramNalIter);
        }
    }

    return avcCCodec;
}

bool AvcStreamDefValidator::doAction() {
    bool retVal = false;

    IsoBmffBoxGrp subBoxes;
   if (thisAvcStreamDef.getBoxGrp("avcC", subBoxes) && (subBoxes.size() == 1)) {
        retVal = true;
    }

    return retVal;
}


AvcC::AvcC(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
        IsoBmffBox * const parent)
    : Leaf(cursor, porting::string("avcC"), boxSz, hdrSz, parent)
    , m_configurationVersion(0)
    , m_avcProfileIndication(0)
    , m_profileCompatability(0)
    , m_avcLevelIndication(0)
    , m_lengthSizeMinusOne(0)
    , m_paramNals() {

    ScatterCursor boxCursor(getCursor(getHdrSize()));

    m_configurationVersion = boxCursor.get8();
    m_avcProfileIndication = boxCursor.get8();
    m_profileCompatability = boxCursor.get8();
    m_avcLevelIndication   = boxCursor.get8();
    m_lengthSizeMinusOne   = (boxCursor.get8() & 0x3);

    uint8_t numSps         = (boxCursor.get8() & 0x1F); // advance boxCursor

    /* Iterate through the SPS entries, creating start codes for each entry and
     * adding them successively to the sps/pps scatterList
     */
    ScatterListEntry contigBlk;
    for (uint8_t idx=0; idx<numSps; ++idx) {
        ParamNal spsNal;

        /* array_completeness of '1' indicates that this NAL is to
         * be injected into the data stream
         */
        spsNal.arrayCompleteness = 1;

        uint16_t spsLength = boxCursor.get16();

        // Police the length somewhat - avoid bogus length fields
        if (spsLength >= boxCursor.getRemainingBytes()) {
            LOG_ERROR("Bad SPS length");
            setBoxState(BOX_INVALID_BAD_CONTENTS);
            return;
        }

        /* Extract and store the nalType byte and adjust spsLength */
        spsNal.nalType = boxCursor.get8();
        --spsLength;

        /* Copy the contiguous block data for this SPS from the boxCursor to
         * spsNal.cursor (NOTE that this excludes nalTypeByte.
         */
        spsNal.cursor.addBuffers(boxCursor, spsLength);

        /* Advance cursor to next SPS */
        boxCursor.move(spsLength);

        spsNal.cursor.activate();
        m_paramNals.push_back(spsNal);
    }

    uint8_t numPps = boxCursor.get8(); // advance boxCursor
    for (uint8_t idx=0; idx<numPps; ++idx) {
        ParamNal ppsNal;

        /* arrayCompleteness of '1' indicates that this NAL is to
         * be injected into the data stream
         */
        ppsNal.arrayCompleteness = 1;

        uint16_t ppsLength = boxCursor.get16();

        // Police the length somewhat - avoid bogus length fields
        if (ppsLength > boxCursor.getRemainingBytes()) {
            LOG_ERROR("Bad PPS length");
            setBoxState(BOX_INVALID_BAD_CONTENTS);
            return;
        }

        /* Extract and store the nalType byte and adjust spsLength */
        ppsNal.nalType = boxCursor.get8();
        --ppsLength;

        /* Copy the contiguous block data for this pps from the boxCursor to
         * ppsNal.cursir
         */
        ppsNal.cursor.addBuffers(boxCursor, ppsLength);

        /* Advance cursor to next PPS */
        boxCursor.move(ppsLength);

        ppsNal.cursor.activate();
        m_paramNals.push_back(ppsNal);
    }
}

Encv::Encv(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent)
        : EncBox()
        , AvcStreamDef("encv", cursor, boxSz, hdrSz, parent) {

    iso14496_12::IsoBmffBoxGrp sinfBoxes;
    if (getBoxGrp("sinf", sinfBoxes) && sinfBoxes.size() == 1) {
        iso14496_12::IsoBmffBoxGrp frmaBoxes;
        if (sinfBoxes.front()->getBoxGrp("frma", frmaBoxes) && frmaBoxes.size() == 1) {
            IsoBmffBox* frma = frmaBoxes.front().get();
            uint32_t dataFormat = static_cast<Frma*>(frma)->getDataFormat();
            porting::string boxName = "1234";
            IsoBmffBox::getBoxNameAsString(boxName, dataFormat);

            // Create box of type dataFormat
            ScatterCursor theCursor = getCursor();
            porting::shared_ptr<IsoBmffBox> underlyingBox = IsoBmffBoxFactory::getInstance().createBox(theCursor, boxName,
                getBoxSize(), 8, this);
            setRealBoxType(underlyingBox);
        }
    }
}


bool Esds::EsDescriptor::parse(ScatterCursor &boxCursor) {
    bool retVal = false;
    if (boxCursor.getRemainingBytes() >= MINLength) {
        /* Most of what we're getting will be locals as we don't currently have
         * persistent need of any of the data.  If we eventually need this
         * stuff, add it to the parent class to keep it kicking around
         */
        uint8_t  length = boxCursor.get8();

        ScatterCursor cursor(boxCursor, length);
        if (length == cursor.getRemainingBytes()) {
            cursor.move(2); /* uint16_t ESID = boxCursor.get16();*/
            uint8_t  bitVal = cursor.get8();
            /** Conflicting Specs: Check class Esds decription for details! **/
            uint8_t  streamDependenceFlag  = ((bitVal >> 7) & 1);
            uint8_t  URL_Flag              = ((bitVal >> 6) & 1);
            uint8_t  OCRstreamFlag         = ((bitVal >> 5) & 1);
                               /* uint8_t  streamPriority        = (bitVal & 0x1F);*/

            if (streamDependenceFlag) {
                /* Skipping 'dependsOn_ES_ID'(16bits) as we don't need it */
                cursor.move(2);
            }
            if (URL_Flag) {
                /* Skipping 'URLLength'(8bits) as we don't need it */
                cursor.move(cursor.get8());
            }

            if (OCRstreamFlag) {
                /* Skipping 'OCR_ES_ID'(16-bits) as we don't need it */
                cursor.move(2);
            }

            boxCursor.move(cursor.getProcessedBytes());
            retVal = true;
        } else {
            boxCursor.move(length);
        }
    }

    return retVal;
}

bool Esds::DecoderInfo::parseAudioSpecificConfig(ScatterCursor &audioCursor) {
    bool retVal = false;
    BitScatterCursor cursor(audioCursor);
    uint8_t audioObjectType = BitCursorReader<5>(cursor);
    if (audioObjectType == 31) {
        audioObjectType = static_cast<uint8_t>(32 + BitCursorReader<6>(cursor));
    }
    uint8_t samplingFrequencyIndex = BitCursorReader<4>(cursor);
    uint32_t samplingFrequency = 0;

    if (samplingFrequencyIndex < AacFrequencyTableSize) {
        samplingFrequency = AacFrequencyTable[samplingFrequencyIndex];
    } else {
        // index 13 and 14 are reserved
        if (samplingFrequencyIndex == 15) {
            // this will not map cleanly to ADTS
            samplingFrequency = BitCursorReader<24>(cursor);
        }
    }
    uint8_t channelConfiguration = BitCursorReader<4>(cursor);

    sampleRate = samplingFrequency;
    channelCount = channelConfiguration;

    if (audioObjectType == 5) {

        uint8_t extSamplingFrequencyIndex = BitCursorReader<4>(cursor);
        if (extSamplingFrequencyIndex == 15) {
            uint32_t extSamplingFrequency = BitCursorReader<24>(cursor);
            (void)extSamplingFrequency;
        }
    }
    return retVal;
}

/** Conflicting Specs: Check class Esds decription for details! **/
bool Esds::DecoderInfo::parse(ScatterCursor &boxCursor) {
    bool retVal = false;
    if (boxCursor.getRemainingBytes() >= MINLength) {
        uint8_t length = boxCursor.get8();

        ScatterCursor cursor(boxCursor, length);
        boxCursor.move(length);

        objectTypeIndication = cursor.get8();
        uint32_t bitVal = cursor.get8();

        streamType = static_cast<uint8_t>(bitVal >> 2);
        upStream   = ((bitVal >> 1) & 1);
        bufferSize = (cursor.get32(3) >> 8);
        maxBitrate = cursor.get32();
        avgBitrate = cursor.get32();

        /* An optional DecoderSpecificInfo would go here - none exist for
         * Mp4a (that I'm aware of)
         */
        if (objectTypeIndication == 0x40) {
            // MPEG-4 Audio
            ScatterCursor descriptorCursor(cursor, cursor.getRemainingBytes());
            while (descriptorCursor.getRemainingBytes() > 0) {
                uint8_t tag = readTag(descriptorCursor);
                uint8_t len = descriptorCursor.get8();
                if (tag == 5) {
                    // decoder specific descriptor type
                    ScatterCursor audioCursor(descriptorCursor, len);
                    parseAudioSpecificConfig(audioCursor);
                }
                if (tag == 6) {
                    // SL config descriptor
                }
                descriptorCursor.move(len);
            }
        }
        /* An optional profileLevelIndicationIndexDescrptor would go here -
         * none exist for Mp4a (that I'm aware of)
         */

        retVal = true;
    }

    return retVal;
}

/** Conflicting Specs: Check class Esds decription for details! **/
bool Esds::DecoderConfig::parse(ScatterCursor &boxCursor) {
    bool retVal = false;
    if (boxCursor.getRemainingBytes() >= MINLength) {
        uint8_t  length = boxCursor.get8();
#ifndef BIG_HAMMER
        boxCursor.move(length);
#else
        uint16_t esStartCodes = boxCursor.get16();
        if (length > 2) {
            /* Skip other unknown entries */
            boxCursor.move(length-2);
        }
#endif
        retVal = true;
    }

    return retVal;
}

bool Esds::SLConfiguration::parse(ScatterCursor &boxCursor) {
    bool retVal = false;
    if (boxCursor.getRemainingBytes() >= MINLength) {
        uint8_t  length = boxCursor.get8();

        ScatterCursor cursor(boxCursor, length);
        boxCursor.move(length);

        uint32_t predefined = cursor.get8();

        /* At present, 'predefined' can have three values:
         *  0 :: Custom
         *  1 :: null SL packet header
         *  2 :: reserved for use in MP4 files
         *  3 - 255 - reserved for ISO use
         */
        if (predefined == PredefinedMP4File) {
            retVal = true;
            /* A value of two constitues the following assumptions:
             *
             *  UseAccessUnitStartFlag    == 0
             *  UseAccessUnitEndFlag      == 0
             *  UseRandomAccessPointFlag  == 0
             *  UsePaddingFlag            == 0
             *  UseTimeStampsFlag         == 1
             *  UseIdleFlag               == 0
             *  DurationFlag              == 0
             *  TimeStampResolution      (N/A)
             *  OCRResolution            (N/A)
             *  TimeStampLength           == 0
             *  OCRlength                 == 0
             *  AU_length                 == 0
             *  InstantBitrateLength      == 0
             *  DegradationPriorityLength == 0
             *  AU_seqNumLength           == 0
             *  PacketSeqNumLength        == 0
             */
        }
    }

    return retVal;
}


Esds::Esds(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
           IsoBmffBox *const parent)
    : Leaf(cursor, porting::string("esds"), boxSz, hdrSz, parent)
{
    uint8_t   version = 0; // MISRA can be dumb...
    uint32_t  flags = 0;   // MISRA can be dumb...

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */
    ScatterCursor boxCursor(getCursor(getHdrSize()));

    /* The first word is actually loaded to pull in flags and version.  We need
     *  to front-load this check to make sure we protect against bogus
     *  box-length entries.
     */
    if (boxSz < static_cast<int64_t>(ISOBMFF_MIN_BOX)) {
        setBoxState(BOX_INVALID_BAD_LENGTH);

    } else {
        decodeBoxExtFields(boxCursor.get32(), flags, version);
        setHeaderFlags(flags);
        setVersion(version);

        bool parseOk = true;
        uint64_t remainingBytes = boxCursor.getRemainingBytes();  // MISRA :(
        while (parseOk && remainingBytes) {
            switch (readTag(boxCursor)) {
            case EsDescriptor::typeVal:
                // Have to get through this to get to DecoderInfo
                parseOk = m_esDescriptor.parse(boxCursor);
                break;

            case DecoderInfo::typeVal:
                // This is the thing we actually need
                parseOk = m_decoderInfo.parse(boxCursor);
                break;

            case DecoderConfig::typeVal:
                // We need this for AAC audio configs, especially for AAC-HE content
                // Handled inside Esds::DecoderInfo::parse() instead of here
                parseOk = m_decoderConfig.parse(boxCursor);
                break;

            case SLConfiguration::typeVal:
                // We probably don't need this either, but it's also provided.
                parseOk = m_slConfiguration.parse(boxCursor);
                break;

            default:
                LOG_MESSAGE("Encountered unknown Esds subBox config - ignoring");
                /* DASH defines a bazillion of these fields (iso14496-1 section
                 * 7.2.2 Common Data Structures). We're only parsing a small
                 * sub-set as we ultimately only need to get to the DecoderInfo
                 * box (for the object-ID). For the rest of the stuff ... it'd
                 * be gravy to parse it all but we really don't need it. For
                 * that reason, if we encounter an unknown type we will just
                 * ignore it (but we'll tell the log about it).
                 */
                remainingBytes = 0;
                // might be a good idea to read a length field and jump over the subBox...
                break;
            }

            remainingBytes = boxCursor.getRemainingBytes();
        }

        if (parseOk == false) {
            setBoxState(BOX_INVALID_BAD_CONTENTS);
        }
    }
}


Ftyp::Ftyp(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
           IsoBmffBox *const parent)
    : Leaf(cursor, porting::string("ftyp"), boxSz, hdrSz, parent)
    , m_majorBrand(0)
    , m_minorBrand(0)
    , m_compatibleBrands()
{
    boxSz = getDataLength();

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for the
     *  structure definition of this space
     */
    ScatterCursor boxCursor(getCursor(getHdrSize()));

    m_majorBrand = boxCursor.get32();
    m_minorBrand = boxCursor.get32();
    while (0 != boxCursor.getRemainingBytes()) {
        m_compatibleBrands.push_back(boxCursor.get32());
    }
}


Hdlr::Hdlr(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
           IsoBmffBox *const parent)
    : Leaf(cursor, porting::string("hdlr"), boxSz, hdrSz, parent)
    , m_type(0)
    , m_dbgName()
{
    boxSz = getDataLength();

    uint8_t   version = 0; // MISRA can be dumb...
    uint32_t  flags = 0;   // MISRA can be dumb...

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for the
     *  structure definition of this space
     */
    ScatterCursor boxCursor(getCursor(getHdrSize()));

    /* The first word is actually loaded to pull in flags and version.  We need
     *  to front-load this check to make sure we protect against bogus
     *  box-length entries.
     */
    if (boxSz < static_cast<int64_t>(ISOBMFF_MIN_BOX)) {
        setBoxState(BOX_INVALID_BAD_LENGTH);

    } else {
        decodeBoxExtFields(boxCursor.get32(), flags, version);
        setHeaderFlags(flags);
        setVersion(version);

        /* 32-bits reserved-0 */
        boxCursor.move(sizeof(uint32_t));

        /* 32-bits of type */
        if (!chkType(boxCursor.get32())) {
            LOG_ERROR("UNKNOWN FRAGMENT TYPE");

        } else {
            getFragment()->setStreamType(getStreamType());
            /* 3*32-bits of reserved-0 */
            boxCursor.move(3 * sizeof(uint32_t));

            /* n-bytes string (used for debug) */
            size_t strLen = static_cast<size_t>(boxCursor.getRemainingBytes());

            /* Limit length to something reasonable - spec doesn't give any
             * guidance here so we'll just pick 32-bytes
             */
            if (strLen > 32) {
                strLen = 32;
            }

            m_dbgName.resize(strLen);
            for (size_t i=0; i<strLen; ++i) {
                m_dbgName[i] = boxCursor.get8();
            }
        }
    }
}

bool Hdlr::chkType(uint32_t type) {
    bool retVal = false;

    switch (type) {
    case HDLR_TYPE_VIDEO:
    case HDLR_TYPE_AUDIO:
    case HDLR_TYPE_HINT:
    case HDLR_TYPE_META:
    case HDLR_TYPE_TEXT:
    case HDLR_TYPE_SUBT:
        m_type = type;
        retVal = true;
        break;
    default:
        break;
    }

    return retVal;
}

ABR_STREAM_TYPE Hdlr::getStreamType() const {
    ABR_STREAM_TYPE retVal = ABR_STREAM_VIDEO;

    switch (m_type) {
    case HDLR_TYPE_VIDEO:
        retVal = ABR_STREAM_VIDEO;
        break;
    case HDLR_TYPE_AUDIO:
        retVal = ABR_STREAM_AUDIO;
        break;
    case HDLR_TYPE_HINT:
        // This isn't right - but we don't have a matching type right now
        retVal = ABR_STREAM_VIDEO;
        break;
    case HDLR_TYPE_TEXT:
    case HDLR_TYPE_SUBT:
        retVal = ABR_STREAM_SUBTITLE;
        break;
    default:
        break;
    }

    return retVal;
}


Hev1::Hev1(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
        IsoBmffBox * const parent)
    : Node(cursor, "hev1", boxSz, hdrSz, parent, false)
    , VisualSampleEntry(getCursor(getHdrSize()))
{

    parseBoxes();
}

porting::shared_ptr<IsoCodec> Hev1::constructIsoCodec() {
    porting::shared_ptr<IsoHvcCCodec> hvcCCodec(new IsoHvcCCodec);

    hvcCCodec->setFourCC(IsoHvcCCodec::FOURCC);
    hvcCCodec->setVisualSampleEntry(*this);
    IsoBmffBoxGrp boxGrp;
    if (getBoxGrp("hvcC", boxGrp) && (boxGrp.size() == 1)) {
        HvcC &hvcCBox = *(reinterpret_cast<HvcC *>(boxGrp[0].get()));
        hvcCCodec->setStartCodeLen(hvcCBox.getAuStartCodeLen());
        porting::vector<ParamNal> paramNals = hvcCBox.getParamNals();
        porting::vector<ParamNal>::iterator paramNalIter = paramNals.begin();
        for (; paramNalIter!=paramNals.end(); ++paramNalIter) {
            hvcCCodec->addParamSetNal(*paramNalIter);
        }
    }

    return hvcCCodec;
}

bool Hev1Validator::doAction() {
    bool retVal = false;

    IsoBmffBoxGrp subBoxes;
    if (thisHev1.getBoxGrp("hvcC", subBoxes) && (subBoxes.size() == 1)) {
        retVal = true;
    }

    return retVal;
}


Hvc1::Hvc1(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
        IsoBmffBox * const parent)
    : Node(cursor, "hvc1", boxSz, hdrSz, parent, false)
    , VisualSampleEntry(getCursor(getHdrSize()))
{

    parseBoxes();
}

porting::shared_ptr<IsoCodec> Hvc1::constructIsoCodec() {
    porting::shared_ptr<IsoHvcCCodec> hvcCCodec(new IsoHvcCCodec);
    hvcCCodec->setFourCC(IsoHvcCCodec::FOURCC);
    hvcCCodec->setVisualSampleEntry(*this);
    IsoBmffBoxGrp boxGrp;
    if (getBoxGrp("hvcC", boxGrp) && (boxGrp.size() == 1)) {
        HvcC &hvcCBox = *(reinterpret_cast<HvcC *>(boxGrp[0].get()));
        hvcCCodec->setStartCodeLen(hvcCBox.getAuStartCodeLen());
        porting::vector<ParamNal> paramNals = hvcCBox.getParamNals();
        porting::vector<ParamNal>::iterator paramNalIter = paramNals.begin();
        for (; paramNalIter!=paramNals.end(); ++paramNalIter) {
            hvcCCodec->addParamSetNal(*paramNalIter);
        }
    }

    return hvcCCodec;
}

bool Hvc1Validator::doAction() {
    bool retVal = false;

    IsoBmffBoxGrp subBoxes;
    if (thisHvc1.getBoxGrp("hvcC", subBoxes) && (subBoxes.size() == 1)) {
        retVal = true;
    }

    return retVal;
}


HvcC::HvcC(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
        IsoBmffBox * const parent)
    : Leaf(cursor, porting::string("hvcC"), boxSz, hdrSz, parent)
    , m_configurationVersion(0)
    , m_generalProfileSpace(0)
    , m_generalTierFlag(0)
    , m_generalProfileIdx(0)
    , m_generalProfileCompatibilityFlags(0)
    , m_generalConstraintIndicatorFlags(0)
    , m_generalLevelIdx(0)
    , m_minSpatialSegmentationIdx(0)
    , m_parallelismType(0)
    , m_chromaFormat(0)
    , m_bitDepthLumaMinus8(0)
    , m_bitDepthChromaMinus8(0)
    , m_avgFrameRate(0)
    , m_constantFrameRate(0)
    , m_numTemporalLayers(0)
    , m_temporalIdNested(0)
    , m_lengthMinusOne(0)
    , m_paramNals() {

    ScatterCursor boxCursor(getCursor(getHdrSize()));

    m_configurationVersion = boxCursor.get8();
    uint8_t aByte          = boxCursor.get8();
    m_generalProfileSpace  = ((aByte & 0xC0) >> 6);
    m_generalTierFlag      = static_cast<uint8_t>((aByte & 0x20) >> 5);
    m_generalProfileIdx    = (aByte & 0x1F);

    m_generalProfileCompatibilityFlags = boxCursor.get32();

    // Attempt to decode this using the 2014 definition - using this definition
    // the generalConstraingIndicatorFlags is 48-bits wide.  For this reason,
    // we'll fetch 64, advance the cursor by 6 (48/8), and loose the lsb(16)
    m_generalConstraintIndicatorFlags = boxCursor.get64(48/8) >> 16;

    m_generalLevelIdx      = boxCursor.get8();

    /* At this point there are a number of fields which pad with binary
     *  '1'. We'll check the next five fields for this binary padding and if it
     *  aligns then we'll continue with the 2014 definition.  If it does not
     *  check out, than we'll see if we can validate against the 2012 draft
     *  definition (yuck)
     */
    m_minSpatialSegmentationIdx = boxCursor.get16();
    m_parallelismType      = boxCursor.get8();
    m_chromaFormat         = boxCursor.get8();
    m_bitDepthLumaMinus8   = boxCursor.get8();
    m_bitDepthChromaMinus8 = boxCursor.get8();

    /* begin compatibility workaround for 2012 draft version (currently produced
     * by CME as of Feb 2014)
     */
    bool bogusCompatibilityMode = false;
    {
        uint32_t paddingData = ((m_minSpatialSegmentationIdx & 0xF000) +
                                (m_parallelismType & 0xFC) +
                                (m_chromaFormat & 0xFC) +
                                (m_bitDepthLumaMinus8 & 0xF8) +
                                (m_bitDepthChromaMinus8 & 0xF8));
        /* unequal means it didn't match up. When this happens, we'll check out the
         * data as it would have been loaded in the 2012 definition.
         */
        if (paddingData != (0xF000 + 0xFC + 0xFC + 0xF8 + 0xF8)) {
            paddingData = static_cast<uint32_t>(
                ((m_generalConstraintIndicatorFlags>>8) & 0xFC) +
                (m_generalConstraintIndicatorFlags & 0xFC)
                );
            paddingData += (m_generalLevelIdx & 0xF8);
            paddingData += ((m_minSpatialSegmentationIdx>>8) & 0xF8);
            if (paddingData == (0xFC + 0xFC + 0xF8 + 0xF8)) {
                /* It's a match - this means we're trying to decode a 2012-DRAFT
                 *  version of this structure. Most prudent option - just rewind the
                 *  cursor and re-do the parse using the older definitions then
                 *  dove-tail into the rest of the decode which is identical between
                 *  the two definitions
                 */
                bogusCompatibilityMode = true;

                boxCursor.move(-13);
                m_generalConstraintIndicatorFlags = boxCursor.get16();
                m_generalLevelIdx           = boxCursor.get8();
                m_minSpatialSegmentationIdx = boxCursor.get8();
                m_parallelismType           = boxCursor.get8();
                m_chromaFormat              = boxCursor.get8();
                m_bitDepthLumaMinus8        = boxCursor.get8();
                m_bitDepthChromaMinus8      = boxCursor.get8();
            }
        }
    }
    /* end of compatibility workaround region */
    m_minSpatialSegmentationIdx = static_cast<uint16_t>(m_minSpatialSegmentationIdx & (~0xF000));
    m_parallelismType	        = static_cast<uint8_t>(m_parallelismType & (~0xFC));
    m_chromaFormat		        = static_cast<uint8_t>(m_chromaFormat & (~0xFC));
    m_bitDepthLumaMinus8        = static_cast<uint8_t>(m_bitDepthLumaMinus8 & (~0xF8));
    m_bitDepthChromaMinus8      = static_cast<uint8_t>(m_bitDepthChromaMinus8 & (~0xF8));
    m_avgFrameRate = boxCursor.get16();

    aByte = boxCursor.get8();
    m_constantFrameRate  = static_cast<uint8_t>((aByte & 0x80) >> 7);
    m_numTemporalLayers  = static_cast<uint8_t>((aByte & 0x38) >> 3);
    m_temporalIdNested	 = static_cast<uint8_t>((aByte & 0x04) >> 2);
    m_lengthMinusOne     = static_cast<uint8_t>(aByte & 0x3);
    if (bogusCompatibilityMode) {
        m_lengthMinusOne = 3;
    }

    int numArrays = boxCursor.get8();

    for(int i=0; i<numArrays; ++i) {
        ParamNal paramNal;
        uint8_t nalCtl = boxCursor.get8();
        paramNal.arrayCompleteness = ((nalCtl & 0x80) >> 7);

        /* Extract and store the nalType information */
        paramNal.nalType = (nalCtl & 0x3F);

        uint32_t nalLength = 0;
        uint16_t numBlks = boxCursor.get16();
        for (int ii=0; ii<numBlks; ++ii) {
            uint16_t blkLength = boxCursor.get16();
            nalLength += blkLength;
            if (blkLength > boxCursor.getRemainingBytes()) {
                LOG_ERROR("NAL length parameter exceeds remaining box data");
                break;
            }

            /* Copy the contiguous block data associated with this NAL from the
             * boxCursor to nalEntry.cursor
             */
            paramNal.cursor.addBuffers(boxCursor, blkLength);

            /* Advance boxCursor to next entry */
            boxCursor.move(blkLength);
        }

        /* Activate the paramNal cursor to setup length and first access */
        paramNal.cursor.activate();

        /* Add the new paramNal to the vector */
        m_paramNals.push_back(paramNal);
    }
}


Meta::Meta(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
           IsoBmffBox * const parent)
    : Node(cursor, porting::string("meta"), boxSz, hdrSz, parent)
{
    uint8_t   version = 0; // MISRA can be dumb...
    uint32_t  flags = 0;   // MISRA can be dumb...

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */
    ScatterCursor boxCursor(getCursor(getHdrSize()));

    /* The first word is actually loaded to pull in flags and version.  We need
     *  to front-load so we can locate the sub-boxes contained inside the Meta
     *  infrastructure.
     */
    if (boxSz < static_cast<int64_t>(ISOBMFF_MIN_BOX)) {
        setBoxState(BOX_INVALID_BAD_LENGTH);

    } else {
        // The one lonely load...
        decodeBoxExtFields(boxCursor.get32(), flags, version);
        setHeaderFlags(flags);
        setVersion(version);

        parseBoxes();
    }

    setBoxState(BOX_VALID);
}


Mdat::Mdat(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
           IsoBmffBox * const parent)
    : Leaf(cursor, porting::string("mdat"), boxSz, hdrSz, parent) {

    // If the entire mdat is downloaded set as valid, otherwise set as incomplete
    int64_t remainingBytes = cursor.getRemainingBytes();
    if (remainingBytes < boxSz) {
        ScatterCursor tmp(cursor, remainingBytes);
        resetBox(tmp);
        setBoxState(BOX_INCOMPLETE);
    } else {
        setBoxState(BOX_VALID);

    }

    if(getFragment()->m_mdatOffset == 0) {
        getFragment()->m_mdatOffset = cursor.getIndex();
        getFragment()->addValidationAction(new CompositionValidator(getFragment()->getParsedHierarchy()));
        getFragment()->addValidationAction(new MdatValidator(*this));
        getFragment()->addValidationAction(new LengthValidator(getFragment()->getParsedHierarchy(), getBoxState() == BOX_VALID));
    }
}

bool MdatValidator::doAction() {
    return true;
}


Mdhd::Mdhd(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
           IsoBmffBox * const parent)
    : Leaf(cursor, porting::string("mdhd"), boxSz, hdrSz, parent)
    , m_creationTime(0)
    , m_modificationTime(0)
    , m_timeScale(ISOBMFF_DEFAULT_TIMESCALE)
    , m_duration(0)
    , m_language("")
{
    boxSz = getDataLength();

    uint8_t   version = 0; // MISRA can be dumb...
    uint32_t  flags = 0;   // MISRA can be dumb...

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */
    ScatterCursor boxCursor(getCursor(getHdrSize()));

    /* The first word is actually loaded to pull in flags and version.  We need
     *  to front-load this check to make sure we protect against bogus
     *  box-length entries.
     */
    if (boxSz < static_cast<int64_t>(ISOBMFF_MIN_BOX)) {
        setBoxState(BOX_INVALID_BAD_LENGTH);

    } else {
        // The one lonely load...
        decodeBoxExtFields(boxCursor.get32(), flags, version);
        setHeaderFlags(flags);
        setVersion(version);

        if (version == 0) {
            m_creationTime = boxCursor.get32();
            m_modificationTime = boxCursor.get32();
            m_timeScale = boxCursor.get32();
            uint32_t duration = boxCursor.get32();
            const uint32_t invalidValue = static_cast<uint32_t>(-1); //0xFFFFFFFF
            if(duration == invalidValue) {
                m_duration = 0;
            } else {
                m_duration = duration;
            }

        } else if (version == 1) {
            m_creationTime = boxCursor.get64();
            m_modificationTime = boxCursor.get64();
            m_timeScale = boxCursor.get32();
            uint64_t duration = boxCursor.get64();
            const uint64_t invalidValue = static_cast<uint64_t>(-1); //0xFFFFFFFFFFFFFFFF
            if(duration == invalidValue) {
                m_duration = 0;
            } else {
                m_duration = duration;
            }

        } else {
            LOG_ERROR("Dash-ISO(MDHD) :: Unknown or unhandled version number " +
                      porting::lexical_cast<porting::string>(version));

            setBoxState(BOX_INVALID_BAD_CONTENTS);
        }

        uint16_t langTmp = boxCursor.get16();
        boxCursor.move(sizeof(uint16_t));

        m_language = "";
        m_language += static_cast<char>(LANGUAGE_CHAR_BASE + ((langTmp >>10) & 0x1F));
        m_language += static_cast<char>(LANGUAGE_CHAR_BASE + ((langTmp >> 5) & 0x1F));
        m_language += static_cast<char>(LANGUAGE_CHAR_BASE + ((langTmp >> 0) & 0x1F));
        getFragment()->addValidationAction(new MdhdValidator(*this));
    }
};

bool MdhdValidator::doAction() {
    return true;
}


Mp4a::Mp4a(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
           IsoBmffBox * const parent)
    : audioBase(porting::string("mp4a"), cursor, boxSz, hdrSz, parent)
{

};

Eac3::Eac3(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
           IsoBmffBox * const parent)
    : audioBase(porting::string("ec-3"), cursor, boxSz, hdrSz, parent)
{

};

Ac3::Ac3(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent)
    : audioBase(porting::string("ac-3"), cursor, boxSz, hdrSz, parent)
{

};

audioBase::audioBase(const porting::string name, ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent)
    : Node(cursor, name, boxSz, hdrSz, parent, false),
 m_dataReferenceIndex(0),
 m_channelCount(0),
 m_sampleSize(0),
 m_sampleRate(0)
{
    boxSz = getDataLength();

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */
    ScatterCursor boxCursor(getCursor(getHdrSize()));

    /* The first word is actually loaded to pull in flags and version.  We need
     *  to front-load this check to make sure we protect against bogus
     *  box-length entries.
     */
    if (boxSz < static_cast<int64_t>(ISOBMFF_MIN_BOX)) {
        setBoxState(BOX_INVALID_BAD_LENGTH);

    } else {
        /*
         * SampleEntry
         * const unsigned int(8)[6] reserved = 0;
         * unsigned int(16) data_reference_index;
         */
        /* 6x bytes of reserved */
        boxCursor.move(6);
        m_dataReferenceIndex = boxCursor.get16();
        // From ISO 14496-12 section 12.2.3.1
        /*
         * Could be AudioSampleEntryV1 if box version is 1
         * Most likely AudioSampleEntry
         */
        /* Potential entry_version, if box version is 1 */
        uint16_t entry_version = boxCursor.get16();
        /* 6x bytes of reserved */
        boxCursor.move(6);
        m_channelCount = boxCursor.get16();
        m_sampleSize = boxCursor.get16();
        /* 2x bytes of "pre-defined" + 2x bytes of reserved/0 */
        boxCursor.move(2);
        boxCursor.move(2);
        /* Sample rate stored in 16.16 fixed-point format (audio sample rate << 16) */
        uint32_t sampleRate = boxCursor.get32();
        uint32_t sampleRateHolder = sampleRate >> 16;

        // ENCODER BUG: Ateme issue with sample rate
        if ( sampleRateHolder == 0 && sampleRate != 0) {
            // Ateme have put the sample rate in the wrong position
            m_sampleRate = sampleRate;
        } else {
            m_sampleRate = sampleRateHolder;
        }

        if (entry_version == 1 && m_sampleRate == 1) {
            uint64_t boxSize = boxCursor.get32();
            uint8_t boxName[4] = { 0 };
            boxName[0] = boxCursor.get8();
            boxName[1] = boxCursor.get8();
            boxName[2] = boxCursor.get8();
            boxName[3] = boxCursor.get8();
            if (boxSize == 1) {
                boxSize = boxCursor.get64();
            }
            if (memcmp(boxName, "srat", 4) == 0) {
                boxCursor.move(4); // skip version and flags
                m_sampleRate = boxCursor.get32();
            }
        }

        getFragment()->addValidationAction(new audioValidator(*this));
    }

    parseBoxes();
}

porting::shared_ptr<IsoCodec> audioBase::constructIsoCodec() {
    porting::shared_ptr<IsoMp4aCodec> mp4aCodec(new IsoMp4aCodec);

    mp4aCodec->setFourCC(IsoMp4aCodec::FOURCC);

    uint32_t objectTypeId = 0;
    uint32_t sampleRate = getSampleRate();
    uint32_t channelCount = getChannelCount();

    IsoBmffBoxGrp boxGrp;
    if (getBoxGrp("esds", boxGrp) && (boxGrp.size() == 1)) {
        Esds &esdsBox = *(reinterpret_cast<Esds *>(boxGrp[0].get()));

        objectTypeId = esdsBox.getObjectTypeId();

        if (esdsBox.getSampleRate() != 0) {
            if (esdsBox.getSampleRate() != sampleRate) {
                // probably HE-AAC ?
                sampleRate = esdsBox.getSampleRate();
            }
        }
    }

    mp4aCodec->generateStaticAdtsHdr(objectTypeId, sampleRate, channelCount);

    return mp4aCodec;
}

Dec3::Dec3(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
           IsoBmffBox * const parent):
    Leaf(cursor, porting::string("dec3"), boxSz, hdrSz, parent)
{

    // DEV-NOTE: Be wary of dodgey content, the 2008 spec for this box had bugs/typos

    boxSz = getDataLength();
    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */
    BitScatterCursor boxCursor(getCursor(getHdrSize()));
    // data rate, 13 bits
    m_dataRate = BitCursorReader<13>(boxCursor);
    // number of independant substreams, 3 bits
    uint16_t numOfIndependantSubstreams = BitCursorReader<3>(boxCursor); // The spec says this will be 1 less than the actual number
    for (uint16_t i = 0; i < numOfIndependantSubstreams + 1; ++i) {
        // fscod, 2 bits **
        m_samplingFrequencyCode = BitCursorReader<2>(boxCursor);
        // bsid, 5 bits **
        m_bitstreamId = BitCursorReader<5>(boxCursor);
        // reserved, 1 bit
        (void)BitCursorReader<1>(boxCursor);
        // asvc 1 bit
        m_isAssociated = BitFlag(boxCursor);
        // bsmod, 3 bits **
        m_bitstreamMode = BitCursorReader<3>(boxCursor);
        // acmod, 3 bits **
        m_audioCodingmode = BitCursorReader<3>(boxCursor);
        // ifeon, 1 bit **
        m_lowFreqEffectsOn = BitFlag(boxCursor);
        // reserved, 3 bits
        (void)BitCursorReader<3>(boxCursor);
        // number of dependant substreams, 4 bits
        m_noOfDependantStreams = BitCursorReader<4>(boxCursor);
        // if num_dep_sub > 0
        if (m_noOfDependantStreams != 0) {
            // chan_loc, 9 bits
            m_channelLocationFlags = BitCursorReader<9>(boxCursor);
        }
    }
}
//Currently Dac3 class is unused outside test
Dac3::Dac3(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
           IsoBmffBox * const parent):
    Leaf(cursor, porting::string("dac3"), boxSz, hdrSz, parent)
{
    boxSz = getDataLength();
    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */

    BitScatterCursor boxCursor(getCursor(getHdrSize()));
    // fscod, 2 bits **
    m_samplingFrequencyCode = BitCursorReader<2>(boxCursor);
    // bsid, 5 bits **
    m_bitstreamId = BitCursorReader<5>(boxCursor);
    // bsmod, 3 bits **
    m_bitstreamMode = BitCursorReader<3>(boxCursor);
    // acmod, 3 bits **
    m_audioCodingmode = BitCursorReader<3>(boxCursor);
    // ifeon, 1 bit **
    m_lowFreqEffectsOn = BitFlag(boxCursor);
    // bit_rate_code, 5 bit **
    m_bitrateCode= BitCursorReader<5>(boxCursor);
    // reserved, 5 bit
    (void)BitCursorReader<5>(boxCursor);
}

Enca::Enca(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
           IsoBmffBox * const parent)
    : EncBox()
    , audioBase(porting::string("enca"), cursor, boxSz, hdrSz, parent)
{
    iso14496_12::IsoBmffBoxGrp sinfBoxes;
    if (getBoxGrp("sinf", sinfBoxes) && sinfBoxes.size() == 1) {
        iso14496_12::IsoBmffBoxGrp frmaBoxes;
        if (sinfBoxes.front()->getBoxGrp("frma", frmaBoxes) && frmaBoxes.size() == 1) {
            porting::shared_ptr<IsoBmffBox> frma = frmaBoxes.front();
            uint32_t dataFormat = reinterpret_cast<porting::shared_ptr<Frma>&>(frma)->getDataFormat();

            porting::string boxName = "1234";
            IsoBmffBox::getBoxNameAsString(boxName, dataFormat);

            // Create box of type dataFormat
            ScatterCursor theCursor = getCursor();
            porting::shared_ptr<IsoBmffBox> underlyingBox = IsoBmffBoxFactory::getInstance().createBox(theCursor, boxName,
                getBoxSize(), 8, this);
            setRealBoxType(underlyingBox);
        }
    }
}

bool audioValidator::doAction() {
    return true;
}


Mvhd::Mvhd(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
           IsoBmffBox * const parent)
    : Leaf(cursor, porting::string("mvhd"), boxSz, hdrSz, parent)
    , m_creationTime(0)
    , m_modificationTime(0)
    , m_timeScale(ISOBMFF_DEFAULT_TIMESCALE)
    , m_duration(0)
    , m_rate(0x00010000)
    , m_volume(0x0100)
    , m_matrixOffset(0)
    , m_nextTrackID(0)
{
    boxSz = getDataLength();

    uint8_t   version = 0; // MISRA can be dumb...
    uint32_t  flags = 0;   // MISRA can be dumb...

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */
    ScatterCursor boxCursor(getCursor(getHdrSize()));

    /* The first word is actually loaded to pull in flags and version.  We need
     *  to front-load this check to make sure we protect against bogus
     *  box-length entries.
     */
    if (boxSz < static_cast<int64_t>(ISOBMFF_MIN_BOX)) {
        setBoxState(BOX_INVALID_BAD_LENGTH);

    } else {
        // The one lonely load...
        decodeBoxExtFields(boxCursor.get32(), flags, version);
        setHeaderFlags(flags);
        setVersion(version);

        if (version == 0) {
            m_creationTime = boxCursor.get32();
            m_modificationTime = boxCursor.get32();
            m_timeScale = boxCursor.get32();
            uint32_t duration = boxCursor.get32();
            const uint32_t invalidValue = static_cast<uint32_t>(-1); //0xFFFFFFFF
            if(duration == invalidValue) {
                m_duration = 0;
            } else {
                m_duration = duration;
            }

        } else if (version == 1) {
            m_creationTime = boxCursor.get64();
            m_modificationTime = boxCursor.get64();
            m_timeScale = boxCursor.get32();
            uint64_t duration = boxCursor.get64();
            const uint64_t invalidValue = static_cast<uint64_t>(-1); //0xFFFFFFFFFFFFFFFF
            if(duration == invalidValue) {
                m_duration = 0;
            } else {
                m_duration = duration;
            }
        } else {
            LOG_ERROR("Dash-ISO(MVHD) :: Unknown or unhandled version number " +
                      porting::lexical_cast<porting::string>(version));

            setBoxState(BOX_INVALID_BAD_CONTENTS);
        }

        m_rate = boxCursor.get32();
        m_volume = boxCursor.get16();  // u16 volume is followed by u16 reserved
        boxCursor.move(sizeof(uint16_t));
        m_matrixOffset = static_cast<uint16_t>(boxCursor.getIndex());
        boxCursor.move(sizeof(uint32_t) * 9);
        m_nextTrackID = boxCursor.get32();

        getFragment()->addValidationAction(new MvhdValidator(*this));
    }
};

bool MvhdValidator::doAction() {
    return true;
}


Sidx::Sidx(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
           IsoBmffBox * const parent)
    : Leaf(cursor, porting::string("sidx"), boxSz, hdrSz, parent)
    , m_reference_ID(0)
    , m_timescale(10000000)
    , m_earliestPresentationTime(0)
    , m_firstOffset(0)
    , m_referenceCount(0)
    , m_totalDuration(0)
    , m_baseSampleEntryOffset(0)
{
    boxSz = getDataLength();

    uint8_t   version = 0; // MISRA can be dumb
    uint32_t  flags = 0;   // MISRA can be dumb...

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */
    ScatterCursor boxCursor(getCursor(getHdrSize()));

    decodeBoxExtFields(boxCursor.get32(), flags, version);

    m_reference_ID = boxCursor.get32();
    m_timescale = boxCursor.get32();

    if (version == 0) {
        m_earliestPresentationTime = boxCursor.get32();
        m_firstOffset = boxCursor.get32();

    } else {
        m_earliestPresentationTime = boxCursor.get64();
        m_firstOffset = boxCursor.get64();
    }

    m_referenceCount = boxCursor.get32();
    m_baseSampleEntryOffset = static_cast<uint16_t>(boxCursor.getIndex());
    if (!(m_referenceCount >> 16)) {
        boxCursor.move(MyOffsetOf(SegmentIndexBoxEntry, subsegment_duration));

        for (uint32_t idx=0; idx<m_referenceCount; ++idx) {
            m_totalDuration += boxCursor.get32(sizeof(SegmentIndexBoxEntry));
            // boxCursor.move(sizeof(SegmentIndexBoxEntry));
        }
        m_totalDuration *= 1000;
        m_totalDuration /= m_timescale;
    }

    setBoxState(BOX_VALID);

    getFragment()->addValidationAction(new SidxValidator(*this));
}

bool Sidx::sampleDuration(uint32_t index, uint32_t &duration, uint32_t &type) {
    if (index > getSampleCount()) {
        return false;
    }

    const size_t seEntryOffset = (index * sizeof(SegmentIndexBoxEntry));
    ScatterCursor se(getCursor(m_baseSampleEntryOffset + seEntryOffset));
    type = (se + MyOffsetOf(SegmentIndexBoxEntry, REF_size)).get32(0);
    type &= SIDX_REF_MASK;
    type >>= SIDX_REF_SHFT;

    duration = (se + MyOffsetOf(SegmentIndexBoxEntry, subsegment_duration)).get32(0);

    return true;
}

bool Sidx::sampleSize(uint32_t index, uint32_t &size, uint32_t &type) {
    if (index > getSampleCount()) {
        return false;
    }

    const size_t seEntryOffset = (index * sizeof(SegmentIndexBoxEntry));
    ScatterCursor se(getCursor(m_baseSampleEntryOffset + seEntryOffset));
    type = (se + MyOffsetOf(SegmentIndexBoxEntry, REF_size)).get32(0);
    size = type & ~SIDX_REF_MASK;
    type = ((type & SIDX_REF_MASK) >> SIDX_REF_SHFT);

    return true;
}

bool Sidx::sampleRAP(uint32_t index, uint32_t &delta,
                     uint32_t &type, uint32_t &RAP) {
    if (index > this->getSampleCount()) {
        return false;
    }

    const size_t seEntryOffset = (index * sizeof(SegmentIndexBoxEntry));
    ScatterCursor se(getCursor(m_baseSampleEntryOffset + seEntryOffset));
    type = (se + MyOffsetOf(SegmentIndexBoxEntry, REF_size)).get32(0);
    type = ((type & SIDX_REF_MASK) >> SIDX_REF_SHFT);

    RAP = (se + MyOffsetOf(SegmentIndexBoxEntry, RAP_delta_time)).get32(0);

    delta = RAP & ~RAP_PRESENT_MASK;
    RAP = ((RAP & RAP_PRESENT_MASK) >> RAP_PRESENT_SHFT);

    return true;
}

bool SidxValidator::doAction() {
    return true;
}


Stsd::Stsd(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
        IsoBmffBox * const parent)
    : Node(cursor, "stsd", boxSz, hdrSz, parent, false){

    ScatterCursor boxCursor(getCursor(getHdrSize()));
    m_reserved = static_cast<uint8_t>(boxCursor.getIndex());
    boxCursor.move(6);
    m_dataReferenceIndex = boxCursor.get16();
    parseBoxes();
}


porting::shared_ptr<IsoCodec> Stsd::getIsoCodec() {
    const IsoBmffBoxLevel *subBoxes(getSubLevel());
    porting::shared_ptr<IsoCodec> retCodec;
    porting::string name;
    IsoBmffBoxGrp boxGrp;
    if (subBoxes->size() >= 1) {
        name = subBoxes->begin()->first;
        boxGrp = subBoxes->begin()->second;
    }

    if (boxGrp.size() == 1) {
        porting::shared_ptr<IsoBmffBox> isoBox = boxGrp[0];
        retCodec = isoBox->constructIsoCodec();
    }

    return retCodec;
}


Tfhd::Tfhd(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
           IsoBmffBox * const parent)
    : Leaf(cursor, porting::string("tfhd"), boxSz, hdrSz, parent)
    , m_trackID(0)
    , m_dataOffset(0)
    , m_descriptionIndex(0)
    , m_defaultSampleDuration(0)
    , m_defaultSampleSize(0)
    , m_defaultSampleFlags(0)
{
    boxSz = getDataLength();

    uint8_t   version = 0; // MISRA can be dumb...
    uint32_t  flags = 0;   // MISRA can be dumb...

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */
    ScatterCursor boxCursor(getCursor(getHdrSize()));

    /* The first word is actually loaded to pull in flags and version.  We need
     *  to front-load this check to make sure we protect against bogus
     *  box-length entries.
     */
    if (boxSz < static_cast<int64_t>(ISOBMFF_MIN_BOX)) {
        setBoxState(BOX_INVALID_BAD_LENGTH);

    } else {
        // The one lonely load...
        decodeBoxExtFields(boxCursor.get32(), flags, version);
        setHeaderFlags(flags);
        setVersion(version);

        m_trackID = boxCursor.get32();
        if (flags & DATA_OFFSET_PRESENT) {
            m_dataOffset = boxCursor.get64();
        }

        if (flags & SAMPLE_DESCRIPTION_INDEX_PRESENT) {
            m_descriptionIndex = boxCursor.get32();
        }

        if (flags & DEFAULT_SAMPLE_DURATION_PRESENT) {
            m_defaultSampleDuration = boxCursor.get32();
        }

        if (flags & DEFAULT_SAMPLE_SIZE_PRESENT) {
            m_defaultSampleSize = boxCursor.get32();
        }

        if (flags & DEFAULT_SAMPLE_FLAGS_PRESENT) {
            m_defaultSampleFlags = boxCursor.get32();
        }

        getFragment()->addValidationAction(new TfhdValidator(*this));
    }
};


bool Tfhd::getDefaultAuSample(AccessUnitSample &au) const {
    if (getHeaderFlags() & DEFAULT_SAMPLE_DURATION_PRESENT) {
        au.duration = m_defaultSampleDuration;
    }

    if (getHeaderFlags() & DEFAULT_SAMPLE_SIZE_PRESENT) {
        au.size = m_defaultSampleSize;
    }

    if (getHeaderFlags() & DEFAULT_SAMPLE_FLAGS_PRESENT) {
        au.flags = m_defaultSampleFlags;
    }

    return true;
}

bool TfhdValidator::doAction() {
    return true;
}


Tfdt::Tfdt(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
           IsoBmffBox * const parent)
    : Leaf(cursor, porting::string("tfdt"), boxSz, hdrSz, parent)
{
    boxSz = getDataLength();

    uint8_t   version = 0; // MISRA can be dumb...
    uint32_t  flags = 0;   // MISRA can be dumb...

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */
    ScatterCursor boxCursor(getCursor(getHdrSize()));

    /* The first word is actually loaded to pull in flags and version.  We need
     *  to front-load this check to make sure we protect against bogus
     *  box-length entries.
     */
    if (boxSz < static_cast<int64_t>(ISOBMFF_MIN_BOX)) {
        setBoxState(BOX_INVALID_BAD_LENGTH);

    } else {
        // The one lonely load...
        decodeBoxExtFields(boxCursor.get32(), flags, version);
        setHeaderFlags(flags);
        setVersion(version);

        if (version == 0) {
            m_baseMediaDecodeTime = boxCursor.get32();
        } else if (version == 1) {
            m_baseMediaDecodeTime = boxCursor.get64();
        } else {
            LOG_ERROR("Dash-ISO(TFDT) :: Unknown or unhandled version number " +
                      porting::lexical_cast<porting::string>(version));

            setBoxState(BOX_INVALID_BAD_CONTENTS);
        }

        getFragment()->addValidationAction(new TfdtValidator(*this));
    }
};


bool TfdtValidator::doAction() {
    return true;
}


Trex::Trex(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
           IsoBmffBox * const parent)
    : Leaf(cursor, porting::string("trex"), boxSz, hdrSz, parent)
    , m_trackID(0)
    , m_descriptionIndex(0)
    , m_defaultSampleDuration(0)
    , m_defaultSampleSize(0)
    , m_defaultSampleFlags(0)
{
    boxSz = getDataLength();

    uint8_t   version = 0; // MISRA can be dumb...
    uint32_t  flags = 0;   // MISRA can be dumb...

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */
    ScatterCursor boxCursor(getCursor(getHdrSize()));

    /* The first word is actually loaded to pull in flags and version.  We need
     *  to front-load this check to make sure we protect against bogus
     *  box-length entries.
     */
    if (boxSz < static_cast<int64_t>(ISOBMFF_MIN_BOX)) {
        setBoxState(BOX_INVALID_BAD_LENGTH);

    } else {
        // The one lonely load...
        decodeBoxExtFields(boxCursor.get32(), flags, version);
        setHeaderFlags(flags);
        setVersion(version);

        m_trackID = boxCursor.get32();
        m_descriptionIndex = boxCursor.get32();
        m_defaultSampleDuration = boxCursor.get32();
        m_defaultSampleSize = boxCursor.get32();
        m_defaultSampleFlags = boxCursor.get32();

        getFragment()->addValidationAction(new TrexValidator(*this));
    }
};

bool Trex::getDefaultAuSample(AccessUnitSample &au) const {
    au.duration = m_defaultSampleDuration;
    au.size = m_defaultSampleSize;
    au.flags = m_defaultSampleFlags;

    return true;
}

bool TrexValidator::doAction() {
    return true;
}


Trun::Trun(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
           IsoBmffBox * const parent)
    : Leaf(cursor, porting::string("trun"), boxSz, hdrSz, parent)
    , m_auTotals()
    , m_dataOffset(0)
    , m_auSampleCount(0)
    , m_auSampleTableOffset(0)
    , m_auSampleWidth(0)
    , m_defaultSize(0)
    , m_defaultDuration(0)
{
    boxSz = getDataLength();

    uint8_t   version = 0; // MISRA can be dumb...
    uint32_t  flags = 0;   // MISRA can be dumb...

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */
    ScatterCursor boxCursor(getCursor(getHdrSize()));

    /* The first word is actually loaded to pull in flags and version.  We need
     *  to front-load this check to make sure we protect against bogus
     *  box-length entries.
     */
    if (boxSz < static_cast<int64_t>(ISOBMFF_MIN_BOX)) {
        setBoxState(BOX_INVALID_BAD_LENGTH);

    } else {
        // The one lonely load...
        decodeBoxExtFields(boxCursor.get32(), flags, version);
        setHeaderFlags(flags);
        setVersion(version);

        // From here on down we're just pulling addresses together.
        m_auSampleCount = boxCursor.get32();

        // data-offset-present
        if (flags & DATA_OFFSET_PRESENT) {
            m_dataOffset = boxCursor.get32();
        }

        // first-sample-flags-present
        if (flags & FIRST_SAMPLE_FLAGS_PRESENT) {
            m_auTotals.flags = boxCursor.get32();
        }

        m_auSampleTableOffset = static_cast<uint8_t>(boxCursor.getIndex());

        uint32_t sampleDurationOffset = 0;
        uint32_t sampleSizeOffset = 0;
        // sample-duration-present
        if (flags & SAMPLE_DURATION_PRESENT) {
            sampleDurationOffset = static_cast<uint8_t>(boxCursor.getIndex());
            m_auSampleWidth += static_cast<uint32_t>(sizeof(uint32_t));
            boxCursor.move(sizeof(uint32_t));
        }

        // sample-size-present
        if (flags & SAMPLE_SIZE_PRESENT) {
            sampleSizeOffset = static_cast<uint8_t>(boxCursor.getIndex());
            m_auSampleWidth += static_cast<uint32_t>(sizeof(uint32_t));
            boxCursor.move(sizeof(uint32_t));
        }

        // sample-flags-present
        if (flags & SAMPLE_FLAGS_PRESENT) {
            m_auSampleWidth += static_cast<uint32_t>(sizeof(uint32_t));
            boxCursor.move(sizeof(uint32_t));
        }

        // sample-composition-flags-present
        if (flags & SAMPLE_CTO_PRESENT) {
            m_auSampleWidth += static_cast<uint32_t>(sizeof(uint32_t));
            boxCursor.move(sizeof(uint32_t));
        }

        /* Overall box length is the sum of the overhead words (sampleCount,
         *  flags/version) plus the table-entries.  The "-1" accounts for the
         *  fact that the first table entry has already been examined.
         */
        int64_t boxLen =
            (boxCursor.getIndex() - (getCursor().getIndex() + getHdrSize()));

        if (m_auSampleCount > 0) {
            boxLen += (m_auSampleWidth * (m_auSampleCount - 1));
        }

        if (boxLen < boxSz) {     // Box content is shorter than claimed length
            setBoxState(BOX_INVALID_BAD_LENGTH);

        } else if (boxLen > boxSz) {// Box content is longer than claimed length
            setBoxState(BOX_INVALID_BAD_LENGTH);

        } else {                  // Box content is equal to claimed length
            setBoxState(BOX_VALID);

            getFragment()->addValidationAction(new TrunValidator(*this));

            ScatterCursor sampleDur(getCursor(sampleDurationOffset));
            ScatterCursor sampleSz(getCursor(sampleSizeOffset));

            AccessUnitSample defaultSample;
            IsoBmffBoxGrp tfhdBoxes;
            if (getParent()->getBoxGrp("tfhd", tfhdBoxes)) {
                Tfhd *tfhd = (Tfhd*)tfhdBoxes[0].get();
                tfhd->getDefaultAuSample(defaultSample);
                if (defaultSample.size) {
                    m_defaultSize = defaultSample.size();
                }
                if (defaultSample.duration) {
                    m_defaultDuration = defaultSample.duration();
                }
            }

            /* Iterate through the table, accumulating the durations into one
             * SUM
             */
            uint32_t totalSize = 0;
            uint32_t totalDuration = 0;
            for (uint32_t idx=0; idx<getAuSampleCount(); ++idx) {
                if (flags & SAMPLE_SIZE_PRESENT) {
                    totalSize += sampleSz.get32(m_auSampleWidth);
                } else {
                    totalSize += m_defaultSize;
                }

                if (flags & SAMPLE_DURATION_PRESENT) {
                    totalDuration += sampleDur.get32(m_auSampleWidth);
                } else {
                    totalDuration += m_defaultDuration;
                }
            }
            if (totalSize > 0) {
                m_auTotals.size = totalSize;
            }
            if (totalDuration > 0) {
                m_auTotals.duration = totalDuration;
            }
        }
    }
}

Trun::AuIterator::AuIterator(Trun *trunBox, bool end)
    : AccessUnitSample()
    , m_auSampWidth(0)
    , m_auSampCount(0)
    , m_trunHdrFlags(0)
    , m_trunFirstSampleFlags(0)
    , m_trunSampCursor()
    , m_defaultSize(0)
    , m_defaultDuration(0)
    , m_auSampPos(0)
{
    if (NULL != trunBox) {
        m_trunSampCursor = trunBox->getAuSampleTable();
        m_auSampCount = trunBox->getAuSampleCount();
        m_auSampWidth = trunBox->getAuSampleWidth();
        m_trunHdrFlags = trunBox->getHeaderFlags();
        m_trunFirstSampleFlags = trunBox->getFirstSampleFlags();

        m_defaultSize = trunBox->getDefaultSize();
        m_defaultDuration = trunBox->getDefaultDuration();

        if (end == true) {
            m_trunSampCursor += (m_auSampCount * m_auSampWidth);
            m_auSampPos = m_auSampCount;
        }
        refreshAu();
    }
}

void Trun::AuIterator::reset(Trun *trunBox, bool end) {
    m_auSampPos = 0;

    if (NULL == trunBox) {
        AccessUnitSample::reset();

        m_trunSampCursor.clear();
        m_auSampCount = 0;
        m_auSampWidth = 0;
        m_trunHdrFlags = 0;

    } else {
        m_trunSampCursor = trunBox->getAuSampleTable();
        m_auSampCount = trunBox->getAuSampleCount();
        m_auSampWidth = trunBox->getAuSampleWidth();
        m_trunHdrFlags = trunBox->getHeaderFlags();
        m_trunFirstSampleFlags = trunBox->getFirstSampleFlags();

        m_defaultSize = trunBox->getDefaultSize();
        m_defaultDuration = trunBox->getDefaultDuration();

        if (end == true) {
            m_trunSampCursor += (m_auSampCount * m_auSampWidth);
            m_auSampPos = m_auSampCount;
        }

        refreshAu();
    }
}

bool Trun::AuIterator::refreshAu() {
    bool retVal = true;

    AccessUnitSample::reset();

    uint32_t remBytes = static_cast<uint32_t>(m_trunSampCursor.getRemainingBytes());
    if (remBytes > 0) {
        if (remBytes % m_auSampWidth) {
            LOG_MESSAGE("Mdat container doesn't hold an integral number "
                        "of Access Units");
            retVal = false;
        } else {
            ScatterCursor tmpCursor = m_trunSampCursor;
            if (m_trunHdrFlags & SAMPLE_DURATION_PRESENT) {
                this->duration = tmpCursor.get32();
            } else if (m_defaultDuration) {
                this->duration = m_defaultDuration;
            }


            if (m_trunHdrFlags & SAMPLE_SIZE_PRESENT) {
                this->size = tmpCursor.get32();
            } else if (m_defaultSize) {
                this->size = m_defaultSize;
            }

            /* If present, the FIRST_SAMPLE_FLAGS entry overrides default for only
             * the first sample in this fragment
             */
            if (atStart() && (m_trunHdrFlags & FIRST_SAMPLE_FLAGS_PRESENT) ) {
                this->flags = m_trunFirstSampleFlags;
            }

            if (m_trunHdrFlags & SAMPLE_FLAGS_PRESENT) {
                this->flags = tmpCursor.get32();
            }

            if (m_trunHdrFlags & SAMPLE_CTO_PRESENT) {
                this->cto = tmpCursor.get32();
            }
        }
    }

    return retVal;
}

bool TrunValidator::doAction() {
    return true;
}


Sdtp::Sdtp(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
           IsoBmffBox * const parent)
    : Leaf(cursor, porting::string("sdtp"), boxSz, hdrSz, parent)
{
    boxSz = getDataLength();

    uint8_t   version = 0; // MISRA can be dumb...
    uint32_t  flags = 0;   // MISRA can be dumb...

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */
    ScatterCursor boxCursor(getCursor(getHdrSize()));

    /* The first word is actually loaded to pull in flags and version.  We need
     *  to front-load this check to make sure we protect against bogus
     *  box-length entries.
     */
    if (boxSz < static_cast<int64_t>(ISOBMFF_MIN_BOX)) {
        setBoxState(BOX_INVALID_BAD_LENGTH);

    } else {
        // The one lonely load...
        decodeBoxExtFields(boxCursor.get32(), flags, version);
        setHeaderFlags(flags);
        setVersion(version);

        m_sdtpSampleCount = static_cast<uint32_t>(boxCursor.getRemainingBytes());
        m_sdtpSampleTableOffset = static_cast<uint8_t>(boxCursor.getIndex());
        m_IDRSampleCount = 0;
        for(uint32_t i = 0; i < m_sdtpSampleCount; ++i) {
            uint8_t sampleInfo = boxCursor.get8();
            if (chkDependsOn(sampleInfo, iso14496_12::Sdtp::SAMPLE_NOT_DEPENDS_ON_OTHERS)) {
                ++m_IDRSampleCount;
            }
        }
        getFragment()->addValidationAction(new SdtpValidator(*this));
    }
}

Sdtp::AuIterator::AuIterator(Sdtp *sdtpBox, bool end)
    : AccessUnitSample()
    , m_sdtpSampCount(0)
    , m_sdtpSampCursor()
{
    if (NULL != sdtpBox) {
        m_sdtpSampCursor = sdtpBox->getSdtpSampleTable();
        m_sdtpSampCount = sdtpBox->getSdtpSampleCount();

        if (end == true) {
            m_sdtpSampCursor += m_sdtpSampCount;
        }

        refreshAu();
    }
}

void Sdtp::AuIterator::reset(Sdtp *sdtpBox, bool end) {
    if (NULL == sdtpBox) {
        AccessUnitSample::reset();

        m_sdtpSampCursor.clear();
        m_sdtpSampCount = 0;

    } else {
        m_sdtpSampCursor = sdtpBox->getSdtpSampleTable();
        m_sdtpSampCount = sdtpBox->getSdtpSampleCount();

        if (end == true) {
            m_sdtpSampCursor += m_sdtpSampCount;
        }

        refreshAu();
    }
}

bool Sdtp::AuIterator::refreshAu() {
    bool retVal = true;

    AccessUnitSample::reset();

    uint32_t remBytes = static_cast<uint32_t>(m_sdtpSampCursor.getRemainingBytes());
    if (remBytes > 0) {
        ScatterCursor tmpCursor = m_sdtpSampCursor;
        this->flags = (uint32_t)(tmpCursor.get8()) << 20;
    }

    return retVal;
}

bool SdtpValidator::doAction() {
    return true;
}

Frma::Frma(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent)
    : Leaf(cursor, porting::string("frma"), boxSz, hdrSz, parent)
    , m_dataFormat(0)
{
    boxSz = getDataLength();

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */
    ScatterCursor boxCursor(getCursor(getHdrSize()));

    /* The first word is actually loaded to pull in flags and version.  We need
     *  to front-load this check to make sure we protect against bogus
     *  box-length entries.
     */
    if (boxSz < static_cast<int64_t>(ISOBMFF_MIN_BOX)) {
        setBoxState(BOX_INVALID_BAD_LENGTH);
    } else {
        // original codec format
        m_dataFormat = boxCursor.get32();
    }
}

bool FrmaValidator::doAction() {
    return true;
}

Saiz::Saiz(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent)
    : Leaf(cursor, porting::string("saiz"), boxSz, hdrSz, parent)
{
    boxSz = getDataLength();

    uint8_t   version = 0; // MISRA can be dumb...
    uint32_t  flags = 0;   // MISRA can be dumb...

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */
    ScatterCursor boxCursor(getCursor(getHdrSize()));

    /* The first word is actually loaded to pull in flags and version.  We need
     *  to front-load this check to make sure we protect against bogus
     *  box-length entries.
     */
    if (boxSz < static_cast<int64_t>(ISOBMFF_MIN_BOX)) {
        setBoxState(BOX_INVALID_BAD_LENGTH);
    } else {
        decodeBoxExtFields(boxCursor.get32(), flags, version);
        setHeaderFlags(flags);
        setVersion(version);

        if(flags & 1) {
            m_auxInfo.setAuxInfo(boxCursor);
        }

        uint8_t default_sample_info_size = boxCursor.get8();

        uint32_t sample_count = boxCursor.get32();
        const int64_t remainingBoxData = boxSz - ISOBMFF_MIN_BOX - sizeof(uint8_t) - sizeof(uint32_t);
        if (default_sample_info_size != 0) {
            // what is a reasonable length here?
            if (sample_count > 100000) {
                LOG_ERROR("Dash-ISO(SAIZ) :: sample count (" + porting::lexical_cast<porting::string>(sample_count) + ") > 100000");
                setBoxState(BOX_INVALID_BAD_CONTENTS);
            }
        } else {
            if (remainingBoxData < static_cast<int64_t>(sample_count)) {
                LOG_ERROR("Dash-ISO(SAIZ) :: sample count (" + porting::lexical_cast<porting::string>(sample_count) + ") > remaining box space (" + porting::lexical_cast<porting::string>(remainingBoxData) + ")");
                setBoxState(BOX_INVALID_BAD_CONTENTS);
            }
        }
        if (getBoxState() == BOX_VALID) {
            m_sampleInfoSize.resize(sample_count);
            for (uint32_t i = 0; i < sample_count; ++i) {
                if (default_sample_info_size != 0) {
                    m_sampleInfoSize[i] = default_sample_info_size;
                } else {
                    m_sampleInfoSize[i] = boxCursor.get8();
                }
            }
        }
    }
}

bool SaizValidator::doAction() {
    return true;
}

Saio::Saio(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent)
    : Leaf(cursor, porting::string("saio"), boxSz, hdrSz, parent)
{
    boxSz = getDataLength();

    uint8_t   version = 0; // MISRA can be dumb...
    uint32_t  flags = 0;   // MISRA can be dumb...

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */
    ScatterCursor boxCursor(getCursor(getHdrSize()));

    /* The first word is actually loaded to pull in flags and version.  We need
     *  to front-load this check to make sure we protect against bogus
     *  box-length entries.
     */
    if (boxSz < static_cast<int64_t>(ISOBMFF_MIN_BOX)) {
        setBoxState(BOX_INVALID_BAD_LENGTH);
    } else {
        decodeBoxExtFields(boxCursor.get32(), flags, version);
        setHeaderFlags(flags);
        setVersion(version);

        if(flags & 1) {
            m_auxInfo.setAuxInfo(boxCursor);
        }

        uint32_t entry_count = boxCursor.get32();
        const int64_t remainingBoxData = boxSz - ISOBMFF_MIN_BOX - sizeof(uint32_t);
        if (version == 0) {
            if (remainingBoxData / 4 < entry_count) {
                LOG_ERROR("Dash-ISO(SAIO) :: entry count (" + porting::lexical_cast<porting::string>(entry_count) + ") > box entry space (" + porting::lexical_cast<porting::string>(remainingBoxData/4) + ")");
                setBoxState(BOX_INVALID_BAD_CONTENTS);
            }
        } else {
            if (remainingBoxData / 8 < entry_count) {
                LOG_ERROR("Dash-ISO(SAIO) :: entry count (" + porting::lexical_cast<porting::string>(entry_count) + ") > box entry space (" + porting::lexical_cast<porting::string>(remainingBoxData / 8) + ")");
                setBoxState(BOX_INVALID_BAD_CONTENTS);
            }
        }
        if (getBoxState() == BOX_VALID) {
            m_offset.resize(entry_count);
            for (uint32_t i = 0; i < entry_count; ++i) {
                if (version == 0) {
                    m_offset[i] = boxCursor.get32();
                } else {
                    m_offset[i] = boxCursor.get64();
                }
            }
        }
    }
}

bool SaioValidator::doAction() {
    return true;
}

Schm::Schm(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent)
    : Leaf(cursor, porting::string("schm"), boxSz, hdrSz, parent)
{
    boxSz = getDataLength();

    uint8_t   version = 0; // MISRA can be dumb...
    uint32_t  flags = 0;   // MISRA can be dumb...

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */
    ScatterCursor boxCursor(getCursor(getHdrSize()));

    /* The first word is actually loaded to pull in flags and version.  We need
     *  to front-load this check to make sure we protect against bogus
     *  box-length entries.
     */
    if (boxSz < static_cast<int64_t>(ISOBMFF_MIN_BOX)) {
        setBoxState(BOX_INVALID_BAD_LENGTH);
    } else {
        decodeBoxExtFields(boxCursor.get32(), flags, version);
        setHeaderFlags(flags);
        setVersion(version);

        m_schemeType = boxCursor.get32();
        m_schemeVersion = boxCursor.get32();

        if(flags & 1) {
            // can read utf-8 encoded browser uri
        }

        getFragment()->m_schm = this;
    }
}

bool SchmValidator::doAction() {
    return true;
}

Sgpd::Sgpd(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent)
    : Leaf(cursor, porting::string("sgpd"), boxSz, hdrSz, parent)
{
    boxSz = getDataLength();

    uint8_t   version = 0; // MISRA can be dumb...
    uint32_t  flags = 0;   // MISRA can be dumb...

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */
    ScatterCursor boxCursor(getCursor(getHdrSize()));

    /* The first word is actually loaded to pull in flags and version.  We need
     *  to front-load this check to make sure we protect against bogus
     *  box-length entries.
     */
    if (boxSz < static_cast<int64_t>(ISOBMFF_MIN_BOX)) {
        setBoxState(BOX_INVALID_BAD_LENGTH);
    } else {
        decodeBoxExtFields(boxCursor.get32(), flags, version);
        setHeaderFlags(flags);
        setVersion(version);

        m_groupingType = boxCursor.get32();
        if(version == 1) {
            m_defaultLength = boxCursor.get32();
        }

        uint32_t entryCount = boxCursor.get32();
        for(uint32_t i = 0; i < entryCount; ++i) {
            uint32_t length = m_defaultLength;
            if(m_defaultLength == 0) {
                length = boxCursor.get32();
            }
            m_entries.push_back(ScatterCursor(boxCursor, length));
            boxCursor.move(length);
        }
    }
}

ScatterCursor Sgpd::getEntry(size_t i) {
    if(i < m_entries.size()) {
        return m_entries[i];
    } else {
        return ScatterCursor();
    }
}

bool SgpdValidator::doAction() {
    return true;
}

Sbgp::Sbgp(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
           IsoBmffBox * const parent)
    : Leaf(cursor, porting::string("sbgp"), boxSz, hdrSz, parent)
{
    boxSz = getDataLength();

    uint8_t   version = 0; // MISRA can be dumb...
    uint32_t  flags = 0;   // MISRA can be dumb...

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */
    ScatterCursor boxCursor(getCursor(getHdrSize()));

    /* The first word is actually loaded to pull in flags and version.  We need
     *  to front-load this check to make sure we protect against bogus
     *  box-length entries.
     */
    if (boxSz < static_cast<int64_t>(ISOBMFF_MIN_BOX)) {
        setBoxState(BOX_INVALID_BAD_LENGTH);
    } else {
        decodeBoxExtFields(boxCursor.get32(), flags, version);
        setHeaderFlags(flags);
        setVersion(version);

        m_groupingType = boxCursor.get32();
        if(version == 1) {
            m_groupingTypeParameter = boxCursor.get32();
        }

        uint32_t entryCount = boxCursor.get32();
        for(uint32_t i = 0; i < entryCount; ++i) {
            SampleToGroup stg;
            stg.sampleCount = boxCursor.get32();
            stg.groupDescriptionIndex = boxCursor.get32();
            m_entries.push_back(stg);
        }
    }
}

bool SbgpValidator::doAction() {
    return true;
}

porting::shared_ptr<iso23001_7::CENC> SampleEntry::sampleToCenc() {

    porting::shared_ptr<iso23001_7::CENC> dstCenc(new iso23001_7::CENC(*this));
    return dstCenc;
}

SampleEntry::operator iso23001_7::CENC() const {

    iso23001_7::CENC dstCenc;
    if (!keyId.empty()) {
        memcpy(dstCenc._keyId._data, &keyId[0], keyId.size());
    }

    if (sencSample.m_initializationVector.size() < 16) {
        // AES-CTR mode should have an 8 byte IV, we add 8 zeros as the initial counter value
        // If we ever need to split this preprocessing info we will need to adjust the IV at the split point
        crypt::InitializationVector ivPlusCounter = sencSample.m_initializationVector;
        ivPlusCounter.reserve(16);
        while (ivPlusCounter.size() < 16) {
            ivPlusCounter.push_back(0);
        }
        dstCenc._iv = ivPlusCounter;
    }
    else {
        dstCenc._iv = sencSample.m_initializationVector;
    }
    dstCenc._ivSize = static_cast<unsigned char>(dstCenc._iv.size());
    dstCenc._schemeType = m_schemeType;
    for (size_t j = 0; j < sencSample._entries.size(); ++j) {
        iso23001_7::CENC::SubSample subSample;
        subSample._clearByteCount = sencSample._entries[j]._bytesOfClearData;
        subSample._encryptedByteCount = sencSample._entries[j]._bytesOfEncryptedData;
        subSample._nalLength.length = subSample._clearByteCount + subSample._encryptedByteCount;
        dstCenc.subSamples.push_back(subSample);
    }
    dstCenc._encryptedBlockCount = m_encryptedByteBlocks;
    dstCenc._skipBlockCount = m_skipByteBlocks;
    dstCenc._flags = m_flags;

    return dstCenc;
}

Emsg::Emsg(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent)
         :Leaf(cursor, porting::string("emsg"), boxSz, hdrSz, parent)
{
    boxSz = getDataLength();

    uint8_t   version = 0; // MISRA can be dumb...
    uint32_t  flags = 0;   // MISRA can be dumb...

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */
    ScatterCursor boxCursor(getCursor(getHdrSize()));

    if (boxSz < static_cast<int64_t>(ISOBMFF_MIN_BOX)) {
        setBoxState(BOX_INVALID_BAD_LENGTH);

    } else {
        decodeBoxExtFields(boxCursor.get32(), flags, version);
        setHeaderFlags(flags);
        setVersion(version);

        uint8_t tmp;

        if (version == 0) {
            /*
            * Initializing the unfilled values with 0xFFFFFFFFFFFFFFFFULL
            * So we won't end up with failures while testing.
            */
            m_presentationTime = UTC_INSTANT_INDEFINITE;

            // string scheme_id_uri - A null terminated string;
            do {
                tmp = boxCursor.get8();
                m_schemeIdUri.push_back(tmp);
            } while (tmp != '\0');
            // string value - a null terminated string;
            do {
                tmp = boxCursor.get8();
                m_value.push_back(tmp);
            } while (tmp != '\0');
            // unsigned int(32) timescale;
            m_timescale = boxCursor.get32();
            // unsigned int(32) presentation_time_delta;
            m_presentationTimeDelta = boxCursor.get32();
            // unsigned int(32) event_duration;
            m_eventDuration = boxCursor.get32();
            // unsigned int(32) id;
            m_id = boxCursor.get32();

        } else {
          /*
           * Initializing the unfilled values with 0xFFFFFFFFUL
           * So we won't end up with failures while testing.
           */
           m_presentationTimeDelta = 0xFFFFFFFFUL;

            // unsigned int(32) timescale;
            m_timescale = boxCursor.get32();
            // unsigned int(64) presentation_time;
            m_presentationTime = boxCursor.get64();
            // unsigned int(32) event_duration;
            m_eventDuration = boxCursor.get32();
            // unsigned int(32) id;
            m_id = boxCursor.get32();
            // string scheme_id_uri;
            do {
                tmp = boxCursor.get8();
                m_schemeIdUri.push_back(tmp);
            } while (tmp != '\0');
            // string value;
            do {
                tmp = boxCursor.get8();
                m_value.push_back(tmp);
            } while (tmp != '\0');
        }
        m_messageData = boxCursor.getBytesAsString();
    }
}

} //namespace iso14496_12

namespace iso23001_7{


CencSampleEncryptionInformationGroupEntry::CencSampleEncryptionInformationGroupEntry(ScatterCursor& cursor) {
    if(cursor.isActive()) {
        ScatterCursor boxCursor(cursor);
        // reserved
        boxCursor.get8();
        {
            uint8_t tmp = boxCursor.get8();
            m_cryptByteBlock = static_cast<uint8_t>(tmp >> 4);
            m_skipByteBlock  = static_cast<uint8_t>(tmp & 0x0F);
        }
        m_isProtected = boxCursor.get8();
        m_perSampleIVSize = boxCursor.get8();
        for (int i=0; i<16; ++i) {
            m_KID._data[i] = boxCursor.get8();
        }
        // CENC specific magic...Not sure how this works/what it means but will parse it now anyway...
        if (m_perSampleIVSize ==0) {
            m_constantIVSize = boxCursor.get8();
            for (int ivCounter = 0; ivCounter < m_constantIVSize; ++ivCounter) {
                m_constantIV.push_back(boxCursor.get8());
            }
        }
    }
}

Pssh::Pssh(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
           IsoBmffBox * const parent)
    :Leaf(cursor, porting::string("pssh"), boxSz, hdrSz, parent)
{
    boxSz = getDataLength();

    uint8_t   version = 0; // MISRA can be dumb...
    uint32_t  flags = 0;   // MISRA can be dumb...

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */

    ScatterCursor boxCursor(getCursor(getHdrSize()));

    /* The first word is actually loaded to pull in flags and version.  We need
     *  to front-load this check to make sure we protect against bogus
     *  box-length entries.
     */
    if (boxSz < static_cast<int64_t>(ISOBMFF_MIN_BOX)) {
        setBoxState(BOX_INVALID_BAD_LENGTH);

    } else {

        uint32_t flagLoc = boxCursor.get32();
        if (flagLoc == 0xD08A4F18) {
            // This indicates that this is a PIFF pssh, which contains an extended header.
            // We need to move on 16 bytes so that regardless of the type, we will be in the correct place for parsing the flags/version next
            for (int i = 0; i < 4; ++i) {
                flagLoc = boxCursor.get32();
            }
        }

        decodeBoxExtFields(flagLoc, flags, version);
        setHeaderFlags(flags);
        setVersion(version);

        for (int i = 0; i < 16; ++i) {
            m_systemId[i] = boxCursor.get8();
        }
        if (version > 0) {
            uint32_t kidCount = boxCursor.get32();
            for (uint32_t i = 0; i < kidCount; ++i) {
                KeyId kid;
                for (int y = 0; y < 16; ++y) {
                    kid._data[y] = boxCursor.get8();
                }
                m_keyIds.push_back(kid);
            }
        }

        uint32_t dataSize = boxCursor.get32();
        m_dataBlock = ScatterCursor(boxCursor, dataSize);
    }
}

bool SencSample::parseFromSampleAuxiliaryData(ScatterCursor &sc, uint8_t IV_size, uint8_t sample_info_size, uint32_t sizeOfSample) {
    m_initializationVector.clear();
    m_initializationVector.reserve(IV_size);

    for (uint8_t ivCounter = 0; ivCounter < IV_size; ++ivCounter) {
        m_initializationVector.push_back(static_cast<unsigned char>(sc.get8()));
    }

    _entries.clear();
    if(sample_info_size > IV_size) {
        //This is subsample encryption
        m_sampleSize = 0;
        uint16_t subsampleCount = sc.get16();
        for (uint16_t subSampCounter = 0; subSampCounter < subsampleCount; ++subSampCounter) {
            iso23001_7::SencSubSampleEntry ssse;
            memset(&ssse, 0, sizeof(ssse));
            ssse._bytesOfClearData = sc.get16();
            ssse._bytesOfEncryptedData = sc.get32();
            m_sampleSize += (ssse._bytesOfClearData + ssse._bytesOfEncryptedData);
            _entries.push_back(ssse);
        }
    } else {
        // this is full sample encryption
        // get the length from elsewhere and add an entry to show it is all encrypted
        m_sampleSize = sizeOfSample;
        iso23001_7::SencSubSampleEntry ssse;
        ssse._bytesOfClearData = static_cast<uint16_t>(0);
        ssse._bytesOfEncryptedData = sizeOfSample;
        _entries.push_back(ssse);
    }
    return (m_sampleSize == sizeOfSample);
}

Senc::Senc(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent)
         :Leaf(cursor, porting::string("senc"), boxSz, hdrSz, parent)
{
    boxSz = getDataLength();

    uint8_t   version = 0; // MISRA can be dumb...
    uint32_t  flags = 0;   // MISRA can be dumb...

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */
    ScatterCursor boxCursor(getCursor(getHdrSize()));

    if (boxSz < static_cast<int64_t>(ISOBMFF_MIN_BOX)) {
        setBoxState(BOX_INVALID_BAD_LENGTH);

    } else {

        uint32_t flagLoc = boxCursor.get32();
        if (flagLoc == 0xA2394F52) {
            // This indicates that this is a PIFF senc, which contains an extended header.
            // We need to move on 16 bytes so that regardless of the type, we will be in the correct place for parsing the flags/version next
            for(int i=0; i<4; ++i) {
                flagLoc = boxCursor.get32();
            }
        }

        decodeBoxExtFields(flagLoc, flags, version);
        setHeaderFlags(flags);
        setVersion(version);

        if (flags & 0x000001) {
            uint32_t tmp = boxCursor.get32();
            m_algorithmId = tmp /0x100;
            m_IVSize = static_cast<uint8_t>(tmp & 0xFF);
            for (int i=0; i<16; ++i) {
                m_KID._data[i] = boxCursor.get8();
            }
        } else if (getFragment()->m_tenc != NULL) {
            m_IVSize = getFragment()->m_tenc->getDefaultPerSampleIVSize();

        } else {
            // Not right flag setting for iv size, and no access to tenc = no IVSIZE... Lets default to 8 for a 'best effort'
            m_IVSize = static_cast<uint8_t>(8);
        }
        uint32_t sampleCount = boxCursor.get32();
        for (uint32_t i=0; i < sampleCount; ++i) {
            SencSample sample;
            for (uint8_t ivCounter = 0; ivCounter < m_IVSize; ++ivCounter) {
                sample.m_initializationVector.push_back(static_cast<unsigned char>(boxCursor.get8()));
            }
            if (flags & 0x000002) {
                //This is subsample encryption
                m_subSampleEncryption = true;
                uint16_t subsampleCount = boxCursor.get16();
                for (uint16_t subSampCounter = 0; subSampCounter < subsampleCount; ++subSampCounter) {
                    SencSubSampleEntry ssse;
                    memset(&ssse, 0, sizeof(ssse));
                    ssse._bytesOfClearData = boxCursor.get16();
                    ssse._bytesOfEncryptedData = boxCursor.get32();
                    sample.m_sampleSize += (ssse._bytesOfClearData + ssse._bytesOfEncryptedData);
                    sample._entries.push_back(ssse);
                }
            } else {
                // this is full sample encryption
                // we dont have information about sample lengths in the SENC in this case.

            }
            m_samples.push_back(sample);
        }
    }
}

Tenc::Tenc(ScatterCursor &cursor, int64_t boxSz, const int32_t hdrSz,
         IsoBmffBox * const parent)
         :Leaf(cursor, porting::string("tenc"), boxSz, hdrSz, parent)
{
    boxSz = getDataLength();

    uint8_t   version = 0; // MISRA can be dumb...
    uint32_t  flags = 0;   // MISRA can be dumb...

    /* Point to the data-block of this box.  See IsoBmffBoxDefs.h for
     * the structure definition of this space
     */
    ScatterCursor boxCursor(getCursor(getHdrSize()));

    if (boxSz < static_cast<int64_t>(ISOBMFF_MIN_BOX)) {
        setBoxState(BOX_INVALID_BAD_LENGTH);

    } else {

        uint32_t flagLoc = boxCursor.get32();
        if (flagLoc == 0x8974DBCE) {
            // This indicates that this is a PIFF tenc, which contains an extended header.
            // We need to move on 16 bytes so that regardless of the type, we will be in the correct place for parsing the flags/version next
            for(int i=0; i<4; ++i) {
                flagLoc = boxCursor.get32();
            }
        }
        decodeBoxExtFields(flagLoc, flags, version);
        setHeaderFlags(flags);
        setVersion(version);

        boxCursor.get8(); // first 8 bits are reserved. Throw away.
        if (version == 0) {
            boxCursor.get8(); // and again
        } else {
            uint8_t tmp = boxCursor.get8();
            m_defaultCryptByteBlock = static_cast<uint8_t>(tmp >> 4);
            m_defaultSkipByteBlock = static_cast<uint8_t>(tmp & 0x0F);
        }
        m_isProtected = boxCursor.get8();
        m_defaultPerSampleIVSize = boxCursor.get8();
        for (int i=0; i<16; ++i) {
            m_defaultKID._data[i] = boxCursor.get8();
        }
        // CENC specific magic...Not sure how this works/what it means but will parse it now anyway...
        if (m_defaultPerSampleIVSize ==0) {
            m_defaultConstantIVSize = boxCursor.get8();
            for (int ivCounter = 0; ivCounter < m_defaultConstantIVSize; ++ivCounter) {
                m_defaultConstantIV.push_back(static_cast<unsigned char>(boxCursor.get8()));
            }
        }
        getFragment()->m_tenc = this;
    }
}

} // namespace iso14496_12 // LCOV_EXCL_LINE
