/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include <AbrCommon.h>
#include <ABRBridgeCommon.h>
#include <UserCallLogger.h>

#ifdef ABR_ENABLE_DUMP_BLOB_TO_LOG
#include "CompressUtil.h"
#include "Base64String.h"
#endif

namespace abr {
    porting::string to_string(ABR_STREAM_TYPE type) {
#ifdef ABR_ENABLE_LOGGING
        return paramToStr(type);
#else
        return porting::string();
#endif
    }
    porting::string to_string(ABR_POSITION_TYPE type) {
#ifdef ABR_ENABLE_LOGGING
        return paramToStr(type);
#else
        return porting::string();
#endif
    }

    porting::string to_string(ABR_SEEK_BOUNDARY_CLIPPING type) {
#ifdef ABR_ENABLE_LOGGING
        return paramToStr(type);
#else
        return porting::string();
#endif
    }

    porting::string to_string(ABR_DELIVERY_MODE type) {
#ifdef ABR_ENABLE_LOGGING
        return paramToStr(type);
#else
        return porting::string();
#endif
    }

    porting::string to_string(ABR_STATUS type) {
#ifdef ABR_ENABLE_LOGGING
        return paramToStr(type);
#else
        return porting::string();
#endif
    }

    porting::string to_string(ABR_ASSET_TYPE type) {
#ifdef ABR_ENABLE_LOGGING
        return paramToStr(type);
#else
        return porting::string();
#endif
    }

    void logBlob(const porting::string &filePath, const porting::string &prefix, const porting::vector<char> &source)
    {
#if defined(ABR_ENABLE_LOGGING) && defined(ABR_ENABLE_DUMP_BLOB_TO_LOG)
        porting::vector<char> dest;
        compressVector(source, dest);

        const int charsInARow = 64; // Log lines appear like: "ABR.cpp:NN: MPD:....64 chars ...."
        const porting::string compressed_base64 = Base64Encoder::fromVector(dest, true);
        const int wholeLines = static_cast<int>(compressed_base64.size()) / charsInARow;
        const int leftover = static_cast<int>(compressed_base64.size()) % charsInARow;

        LOG_WARNING("Dumping blob named '" + filePath + "'");
        LOG_WARNING(prefix + "_NUM_LINES:" + porting::lexical_cast<porting::string>(wholeLines + (leftover ? 1 : 0)));
        for (int i=0; i<wholeLines; i++) {
            LOG_WARNING(prefix + ":" + compressed_base64.substr(i * charsInARow, charsInARow));
        }

        if (leftover > 0) {
            LOG_WARNING(prefix + ":" + compressed_base64.substr(wholeLines * charsInARow, leftover));
        }
#else
        LOG_LOW("Not dumping blob named '" + filePath + "', feature not compiled in.");
#endif
    }

    void logDateRangeInfo(const porting::string& prefix, const porting::vector<ABR_DATE_RANGE_INFO>& dateRangeInfo)
    {
#if defined(ABR_ENABLE_LOGGING)
        LOG_LOW("----- START Date Range Info ("+prefix+")-----")
        for(unsigned int i= 0; i<dateRangeInfo.size(); ++i)
        {
            const ABR_DATE_RANGE_INFO& dri = dateRangeInfo[i];
            const porting::string _id(reinterpret_cast<const char*>(dri._id), dri._idLength);
            const porting::string _classId(reinterpret_cast<const char*>(dri._classId), dri._classIdLength);
            const porting::string _classIdValue(reinterpret_cast<const char*>(dri._classIdValue), dri._classIdValueLength);
            porting::string _dashPeriodIdLogStr = "";
            // Just so we can LOG the period ID along with the other top level fields.
            for (unsigned int j=0; j<dri._dateRangeParamsCount; j++) {
                const porting::string attrId(reinterpret_cast<char*>(dri._dateRangeParams[j]._attrId), dri._dateRangeParams[j]._attrIdLength);
                if (attrId == ABR_DATE_RANGE_INFO_ATTR_PERIOD_ID) {
                    _dashPeriodIdLogStr = ", periodId = '"
                        + porting::string(reinterpret_cast<char*>(dri._dateRangeParams[j]._attrValue),
                                          dri._dateRangeParams[j]._attrValueLength) + "'";
                }
            }
            LOG_LOW(prefix + " : DateRangeInfo["+porting::lexical_cast<porting::string>(i)+"] : "
                    + "timerange=[" + porting::lexical_cast<porting::string>(dri._startOffset) + ", "
                    + porting::lexical_cast<porting::string>(dri._endOffset) + "], "
                    + "_id("+porting::lexical_cast<porting::string>(dri._idLength)+")='"+_id+"', "
                    + "_classId("+porting::lexical_cast<porting::string>(dri._classIdLength)+")='" + _classId +"', "
                    + "_classIdValue("+porting::lexical_cast<porting::string>(dri._classIdValueLength)+")='"+ _classIdValue
                    + "', paramCount=" + porting::lexical_cast<porting::string>(dri._dateRangeParamsCount)
                    + _dashPeriodIdLogStr);

            // The following dumps all INSTANCE PARAMS (including the
            // period ID).
            for (unsigned int j=0; j<dri._dateRangeParamsCount; j++) {
                const ABR_DATE_RANGE_INSTANCE_PARAMS_INFO& drip = dri._dateRangeParams[j];
                const porting::string attrId(reinterpret_cast<char*>(drip._attrId), drip._attrIdLength);
                const porting::string attrValue(reinterpret_cast<char*>(drip._attrValue), drip._attrValueLength);

                LOG_LOW(prefix + " : - DateRangeInfoParam["+porting::lexical_cast<porting::string>(j)
                        + "]: (" + porting::lexical_cast<porting::string>(drip._attrIdLength) + ") '" + attrId
                        + "' = (" + porting::lexical_cast<porting::string>(drip._attrValueLength) +") '" + attrValue + "'");
            }
        }
        LOG_LOW("----- END Date Range Info ("+prefix+")-----")
#endif
    }
}
