/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef STREAMDATASTREAMDETAILCONVERSION_H
#define STREAMDATASTREAMDETAILCONVERSION_H

#include "ExtMediaStreamData.h"

namespace abr {

    /*
     * Convert a vector of ExtMediaStreamDatas to a vector of ABR_STREAM_DETAILs
     * @param streamData A vector of ExtMediaStreamData objects to convert to a vector of ABR_STREAM_DETAIL objects.
     * @return A vector of ABR_STREAM_DETAIL objects.
     */
    porting::vector<ABR_STREAM_DETAIL> ExtMediaStreamDataVectorToAbrStreamDetailVector(const porting::vector<ExtMediaStreamData> &streamData);
}
#endif
