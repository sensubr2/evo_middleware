/*
 * Copyright (c) 2017: NDS Limited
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

#include "IsoBmffEncryptionDefs.h"
#include "IsoBmffBoxDefs.h"
#include <ctype.h>
#include "Casts.h"

namespace iso23001_7 {

using namespace abr;

void CENC::addClearSubSamples(porting::list<SubSample>::iterator it, uint64_t clearBytesToAdd, NalLength* nalLength) {
    uint64_t remainingBytesAdded = clearBytesToAdd;
    while (remainingBytesAdded > 0) {
        SubSample clearSubSample;
        clearSubSample._clearByteCount = saturating_cast<abr_uint16_t>(remainingBytesAdded);
        clearSubSample._encryptedByteCount = 0;
        if (nalLength != NULL) {
            clearSubSample._nalLength.length = clearSubSample._clearByteCount + clearSubSample._encryptedByteCount;
            clearSubSample._nalLength.type = nalLength->type;
            clearSubSample._nalLength.toCombineWithNext = nalLength->toCombineWithNext;
        }
        subSamples.insert(it, clearSubSample);
        remainingBytesAdded -= clearSubSample._clearByteCount;
    }
}

void CENC::addClearSubSamples(uint32_t cursorOffset, uint64_t clearBytesToAdd, NalLength* nalLength) {
    // Work out where the cursor offset is
    uint32_t subSamplesBytes = 0;
    uint32_t subSampleOffset = cursorOffset;
    porting::list<SubSample>::iterator it;
    for (it = subSamples.begin();
        it != subSamples.end() && subSamplesBytes < cursorOffset;
        ++it) {
        const uint32_t subSampleSize = it->_clearByteCount + it->_encryptedByteCount;
        subSamplesBytes += subSampleSize;
        if (subSampleOffset >= subSampleSize) {
            subSampleOffset -= subSampleSize;
        }
    }
    // check if the place we are inserting a new subsample is in the middle of an existing subsample
    if (subSampleOffset > 0 && it != subSamples.begin()) {
        // split this sample
        --it;
        while (subSampleOffset != 0 && it != subSamples.end()) {
            // This subSample has to be split into 2 subSamples
            // Encrypted bytes follow clear bytes in a subSample
            if (subSampleOffset > it->_clearByteCount + it->_encryptedByteCount) {
                subSampleOffset -= (it->_clearByteCount + it->_encryptedByteCount);
                it++;
            }
            else {
                SubSample newSubSample;
                if (subSampleOffset < it->_clearByteCount) {
                    newSubSample._clearByteCount = static_cast<unsigned short>(subSampleOffset);
                    newSubSample._encryptedByteCount = 0;
                    newSubSample._nalLength.length = newSubSample._clearByteCount + newSubSample._encryptedByteCount;
                    newSubSample._nalLength.type = it->_nalLength.type;
                    newSubSample._nalLength.toCombineWithNext = it->_nalLength.toCombineWithNext;

                    it->_clearByteCount = static_cast<unsigned short>(it->_clearByteCount - subSampleOffset);
                    // it->_encryptedByteCount stays the same
                    it->_nalLength.length = it->_clearByteCount + it->_encryptedByteCount;

                    subSamples.insert(it, newSubSample); // before the current one
                    subSampleOffset = 0;
                }
                else if (subSampleOffset >= it->_clearByteCount && subSampleOffset < it->_clearByteCount + it->_encryptedByteCount) {
                    newSubSample._clearByteCount = it->_clearByteCount;
                    newSubSample._encryptedByteCount = subSampleOffset - it->_clearByteCount;
                    newSubSample._nalLength.length = newSubSample._clearByteCount + newSubSample._encryptedByteCount;
                    newSubSample._nalLength.type = it->_nalLength.type;
                    newSubSample._nalLength.toCombineWithNext = it->_nalLength.toCombineWithNext;

                    it->_clearByteCount = static_cast<unsigned short>(0);
                    it->_encryptedByteCount -= newSubSample._encryptedByteCount;
                    it->_nalLength.length = it->_clearByteCount + it->_encryptedByteCount;

                    subSamples.insert(it, newSubSample); // before the current one
                    subSampleOffset = 0;
                }
                else {
                    subSampleOffset = 0;
                }
            }
        }
    }
    // Add subSamples with clear bytes only
    addClearSubSamples(it, clearBytesToAdd, nalLength);
}

void CENC::subtractBytesFromSubSamples(uint32_t cursorOffset, uint32_t skipBytes) {
    // Work out where the cursor offset is
    uint32_t subSamplesBytes = 0;
    porting::list<SubSample>::iterator it;
    for (it = subSamples.begin();
        it != subSamples.end() && subSamplesBytes < cursorOffset;
        ++it) {
        subSamplesBytes += (it->_clearByteCount + it->_encryptedByteCount);
    }

    while (skipBytes != 0 && it != subSamples.end()) {
        if (skipBytes <= it->_clearByteCount) {
            it->_clearByteCount = static_cast<uint16_t>(it->_clearByteCount - skipBytes);
            skipBytes = 0;
            it->_nalLength.length = it->_clearByteCount + it->_encryptedByteCount;
        }
        else if (skipBytes > it->_clearByteCount && skipBytes < it->_clearByteCount + it->_encryptedByteCount) {
            it->_encryptedByteCount -= (skipBytes - it->_clearByteCount);
            it->_clearByteCount = static_cast<uint16_t>(0);
            it->_nalLength.length = it->_clearByteCount + it->_encryptedByteCount;
            skipBytes = 0;
        }
        else {
            skipBytes -= (it->_clearByteCount + it->_encryptedByteCount);
            it = subSamples.erase(it);
        }
    }
}

void CENC::splitSubSamples(uint32_t cursorOffset, uint32_t firstSubSampleBytes) {
    // Work out where the cursor offset is
    uint32_t subSamplesBytes = 0;
    porting::list<SubSample>::iterator it;
    for (it = subSamples.begin();
        it != subSamples.end() && subSamplesBytes < cursorOffset;
        ++it) {
        subSamplesBytes += (it->_clearByteCount + it->_encryptedByteCount);
    }

    while (firstSubSampleBytes != 0 && it != subSamples.end()) {
        // This subSample has to be split into 2 subSamples
        // Encrypted bytes follow clear bytes in a subSample
        if (firstSubSampleBytes > it->_clearByteCount + it->_encryptedByteCount) {
            firstSubSampleBytes -= (it->_clearByteCount + it->_encryptedByteCount);
            it++;
        }
        else {
            SubSample newSubSample;
            if (firstSubSampleBytes < it->_clearByteCount) {
                newSubSample._clearByteCount = static_cast<unsigned short>(firstSubSampleBytes);
                newSubSample._encryptedByteCount = 0;
                newSubSample._nalLength.length = newSubSample._clearByteCount + newSubSample._encryptedByteCount;
                newSubSample._nalLength.type = it->_nalLength.type;
                newSubSample._nalLength.toCombineWithNext = it->_nalLength.toCombineWithNext;

                it->_clearByteCount = static_cast<unsigned short>(it->_clearByteCount - firstSubSampleBytes);
                // it->_encryptedByteCount stays the same
                it->_nalLength.length = it->_clearByteCount + it->_encryptedByteCount;

                subSamples.insert(it, newSubSample); // before the current one
                firstSubSampleBytes = 0;
            }
            else if (firstSubSampleBytes >= it->_clearByteCount && firstSubSampleBytes < it->_clearByteCount + it->_encryptedByteCount) {
                newSubSample._clearByteCount = it->_clearByteCount;
                newSubSample._encryptedByteCount = firstSubSampleBytes - it->_clearByteCount;
                newSubSample._nalLength.length = newSubSample._clearByteCount + newSubSample._encryptedByteCount;
                newSubSample._nalLength.type = it->_nalLength.type;
                newSubSample._nalLength.toCombineWithNext = it->_nalLength.toCombineWithNext;

                it->_clearByteCount = static_cast<unsigned short>(0);
                it->_encryptedByteCount -= newSubSample._encryptedByteCount;
                it->_nalLength.length = it->_clearByteCount + it->_encryptedByteCount;

                subSamples.insert(it, newSubSample); // before the current one
                firstSubSampleBytes = 0;
            }
            else {
                firstSubSampleBytes = 0;
            }
        }
    }
}

void CENC::assignToAbrCencAndNalLengths(ABR_CENC& dstCenc, porting::vector<ABR_CENC::SubSample>& dstSubSamples, porting::vector<ABR_NAL_LENGTH>* dstNalLengths) {
    dstCenc._flags = _flags;
    dstCenc._ivSize = _ivSize;
    if (!_iv.empty()) {
        dstCenc._iv = &_iv[0];
    }
    memcpy(dstCenc._keyId, _keyId._data, sizeof(_keyId._data));
    dstCenc._skipBlockCount = _skipBlockCount;
    dstCenc._schemeType = _schemeType;
    dstCenc._encryptedBlockCount = _encryptedBlockCount;
    dstCenc._subsampleCount = static_cast<unsigned short>(subSamples.size());
    unsigned int nalLengthToCombine = 0;
    for (porting::list<SubSample>::iterator it = subSamples.begin(); it != subSamples.end(); ++it) {
        ABR_CENC::SubSample subsample;
        subsample._clearByteCount = it->_clearByteCount;
        subsample._encryptedByteCount = it->_encryptedByteCount;
        dstSubSamples.push_back(subsample);

        if (dstNalLengths != NULL) {
            if (it->_nalLength.toCombineWithNext) {
                nalLengthToCombine = it->_nalLength.length;
            }
            else {
                ABR_NAL_LENGTH abrNalLength;
                abrNalLength._nalLength = it->_nalLength.length + nalLengthToCombine;
                abrNalLength._nalType = it->_nalLength.type;
                dstNalLengths->push_back(abrNalLength);
            }
        }
    }
}

void CENC::setNalTypes(iso14496_12::IsoCodec* codec, const ScatterCursor& cursor) {
        ScatterCursor auCursor(cursor);
        auCursor.reset();

        for (porting::list<SubSample>::iterator it = subSamples.begin(); it != subSamples.end(); ++it) {
            if (it->_nalLength.type == 0 && codec != NULL) {
                it->_nalLength.type = codec->filterNalUnitType(codec->getNalTypeRaw(auCursor));
            }
            auCursor.move(it->_clearByteCount + it->_encryptedByteCount);
        }
}

} // namespace iso14496_12 // LCOV_EXCL_LINE
