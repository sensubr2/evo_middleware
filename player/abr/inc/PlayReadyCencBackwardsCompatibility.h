/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef __ABR_PR_CENC_BACK_COMPAT__
#define __ABR_PR_CENC_BACK_COMPAT__

/**
* This file contains helpers for old Microsoft PlayReady architectures when working with DASH CENC schemes
*/

#ifdef __cplusplus
extern "C" {
#endif
    
    /**
     * The PlayReady Header Object can be contained in a PSSH box.
     * Legacy systems need the PRO data itself, this function checks if the PSSH box is a PlayReady box
     * @param psshStart Start of a PSSH box
     * @param psshEnd End of a PSSH box (psshStart + pssh length)
     * @param[out] proDataSize Length of PRO data is written to the integer pointed at
     * @returns NULL if no PRO found, points into pssh box at start of PRO if found
     */
    unsigned char *PrCencFindPRO(const unsigned char* const psshStart, const unsigned char* const psshEnd, unsigned int *proDataSize);


#ifdef __cplusplus
}
#endif

#endif

