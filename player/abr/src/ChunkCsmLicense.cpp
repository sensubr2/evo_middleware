/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "ChunkCsmLicense.h"
#include "DownloadableSegment.h"

namespace abr {

ChunkCsmLicense::ChunkCsmLicense(const porting::shared_ptr<CsmLicense>& license, ABR_STREAM_TYPE type)
    : Chunk(porting::shared_ptr<DownloadableSegment>(), SEND_INFO, NOTIFICATION_ONLY)
    , m_license(license)
    , m_type(type)
{
}

ChunkCsmLicense::~ChunkCsmLicense() {
}

bool ChunkCsmLicense::isSendInfoType() const {
    return true;
}

bool ChunkCsmLicense::isCsmLicenseType() const {
    return true;
}

porting::shared_ptr<CsmLicense> ChunkCsmLicense::getLicense() const {
    return m_license;
}

} // namespace abr // LCOV_EXCL_LINE
