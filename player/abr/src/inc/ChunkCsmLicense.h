/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef CHUNKCSMLICENCE_H
#define CHUNKCSMLICENCE_H

#include "Chunk.h"
#include "CsmLicense.h"

namespace abr {

/**
 * A derived Chunk class to pass license from CSM
 */
class ChunkCsmLicense : public Chunk {
public:
    /**
     * Constructor  - calls the Chunk constructor where the chunk has no underlying TS.
     * @param[in] license The license
     */
    ChunkCsmLicense(const porting::shared_ptr<CsmLicense>& license, ABR_STREAM_TYPE type);
    ~ChunkCsmLicense();

    /**
     * Indicates whether the object specified is simply a chunk to send information.
     * @return true - indicating that this chunk is a sendInfo
     */
    virtual bool isSendInfoType() const;

    virtual bool isCsmLicenseType() const;

    porting::shared_ptr<CsmLicense> getLicense() const;
private:

    porting::shared_ptr<CsmLicense> m_license;
    ABR_STREAM_TYPE m_type;

};

}   // namespace abr

#endif // CHUNKCSMLICENCE_H
