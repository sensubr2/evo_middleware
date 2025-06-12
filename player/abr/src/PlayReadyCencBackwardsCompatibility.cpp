/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "PlayReadyCencBackwardsCompatibility.h"

#include "IsoBmffFragment.h"
#include "IsoBmffBoxDefs.h"
#include "DashConstants.h"

unsigned char *PrCencFindPRO(const unsigned char* const psshStart, const unsigned char* const psshEnd, unsigned int *proDataSize) {

    iso14496_12::IsoBmffFragment frag;
    abr::ScatterCursor proCursor;

    frag.addBuffer(psshStart, psshEnd - psshStart);
    if (frag.parseFragment()) {
        iso23001_7::Pssh *pssh = frag.getFirstBoxWithName<iso23001_7::Pssh>("pssh");
        if (pssh != NULL) {
            uint8_t sysIdSize = 0;
            uint8_t* sysId = pssh->getSystemId(sysIdSize);

            if ((sysIdSize == 16) &&
                (memcmp(sysId, abr::dash::constants::msprUUID, 16) == 0))
            {
                proCursor = pssh->getPsshData();
            }
        }
    }
    // We started off with a contiguous block, so we know that the pssh data block is also contiguous
    // If we found a PRO block then this is valid, otherwise null
    const abr::ScatterListEntry proBlock = proCursor.getContiguousBlock();
    if (proDataSize != NULL) {
        *proDataSize = static_cast<unsigned int>(proBlock.m_length);
    }
    return const_cast<unsigned char *>(proBlock.m_basePointer);
} // LCOV_EXCL_LINE
