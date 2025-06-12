/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "StreamDataStreamDetailConversion.h"

namespace abr {

porting::vector<ABR_STREAM_DETAIL> ExtMediaStreamDataVectorToAbrStreamDetailVector(const porting::vector<ExtMediaStreamData> &streamData) {
    porting::vector<ABR_STREAM_DETAIL> streamDetails;

    for (porting::vector<ExtMediaStreamData>::const_iterator iterStreamData = streamData.begin(); iterStreamData != streamData.end(); ++iterStreamData) {
        ABR_STREAM_DETAIL detail = {};
        detail._friendlyName = iterStreamData->getName().c_str();
        detail._id = static_cast<abr_uint16_t>(iterStreamData->getId());
        detail._isSelected = iterStreamData->isSelected();

        enum {charArraySize = 3};
        if (iterStreamData->getLang().size() <= charArraySize) {
            strcpy(&detail._lang[0], iterStreamData->getLang().c_str());
        } else {
            detail._lang[0] = '\0';
        }
        detail._extendedLang = iterStreamData->getLang().c_str();

        detail._parentGroup = iterStreamData->getGroupId().c_str();
        detail._selectionProperties = iterStreamData->getMediaSelectionFlags();
        detail._type = iterStreamData->getStreamType();
        detail._fullCodecName = iterStreamData->getCodec().c_str();
        streamDetails.push_back(detail);
    }

    return streamDetails;
}

} // namespace abr // LCOV_EXCL_LINE
