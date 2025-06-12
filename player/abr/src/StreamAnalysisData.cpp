/*
 * Copyright (c) 2012: NDS Limited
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
#include "StreamAnalysisData.h"

#include "BitstreamParser.h"
#include "BitstreamBuffer.h"
#include "Pat.h"
#include "PatDecodingProfile.h"
#include "TSPacketNonModifiable.h"

namespace abr {

enum {
    PID_PAT = 0
};

/**
 * Analyses a transport stream, extracting information from the stream, such as
 * PAT and PMT offsets, PMT pid, etc.
 */
StreamAnalysisData::StreamAnalysisData() {
    mapPid(PID_PAT, &StreamAnalysisData::handlePat);
    PidFinder::insert(PID_PAT);
}

void StreamAnalysisData::analyse(unsigned char *buffer, const size_t bufferSizeBytes) {
    PidFinder::findPids(buffer, bufferSizeBytes, porting::bind(&StreamAnalysisData::handlePid, this, _1, _2, _3, _4));
    m_bytesAnalysed += bufferSizeBytes;
}

bool StreamAnalysisData::isPmtDiscovered() const {
    return m_pmtByteOffset != UNKNOWN_LOCATION;
}

size_t StreamAnalysisData::getBytesAnalysed() const {
    return m_bytesAnalysed;
}

unsigned long StreamAnalysisData::getPatByteOffset() const {
    return m_patByteOffset;
}

unsigned long StreamAnalysisData::getPmtByteOffset() const {
    return m_pmtByteOffset;
}

unsigned short StreamAnalysisData::getPmtPid() const {
    return m_pmtPid;
}

bool StreamAnalysisData::multiplePmtDiscovered() const {
    return m_multiplePmtFound;
}

void StreamAnalysisData::mapPid(porting::uint16_t pid, PidHandler pidHandler) {
    // Register the handler for the given pid.
    m_pidHandler[pid] = pidHandler;
    // Tell the pid finder we want to know about this pid now.
    PidFinder::insert(pid);
}

void StreamAnalysisData::handlePid(const porting::uint16_t pid, const unsigned char *const buffer, const unsigned char *tsPacket, bool &continueSearchingForPid) {
    PidHandlerMap::const_iterator handler = m_pidHandler.find(pid);

    if (handler != m_pidHandler.end()) {
        (this->*(handler->second))(pid, buffer, tsPacket, continueSearchingForPid);
    } else {
        LOG_ERROR("No PID handler registered for PID " + porting::lexical_cast<porting::string>(pid) + " but pid finder received.");
    }
}

void StreamAnalysisData::handlePat(const porting::uint16_t pid, const unsigned char *const buffer, const unsigned char *tsPacket, bool &continueSearchingForPid) {

    m_patByteOffset = (tsPacket - buffer) + m_bytesAnalysed;

    // Parse PAT, extract service list, discover PMT pid.
    iso13818_1::TSPacketNonModifiable pkt(&tsPacket[0]);

    if(pkt.checkSyncByte()) {
        unsigned short sectionSize = 0;
        unsigned char *section = pkt.getSectionData(sectionSize);

        if (section) {
            // @TODO_TechDebt: Random access parser would be more efficient here.
            bitstream::BitstreamParser<
                bitstream::BitstreamBuffer<unsigned char *>
            > parser(bitstream::BitstreamBuffer<unsigned char *>(section, sectionSize * BITS_IN_BYTE));

            iso13818_1::pat::Type pat;
            iso13818_1::pat::PatDecodingProfile decodingProfile;

            if (parser.parseAll(pat, decodingProfile)) {
                bool servicePidFound = false;
                m_multiplePmtFound = false;

                for (size_t idx = 0; idx < pat.get<iso13818_1::pat::PROGRAM_ENTRIES>().m_data.size(); ++idx) {
                    iso13818_1::pat::program_entry::Type &programEntry = pat.get<iso13818_1::pat::PROGRAM_ENTRIES>().m_data[idx];

                    if (programEntry.get<iso13818_1::pat::program_entry::PROGRAM_NUMBER>().m_data.m_value == 0) {
                        LOG_LOW("PAT indicates that this stream is carrying NIT.  Ignoring this entry in the program list.");
                    } else if (!servicePidFound) {
                        m_pmtPid = programEntry.get<iso13818_1::pat::program_entry::PID>().m_data.m_value;
                        LOG_LOW("Found program on PID " + porting::lexical_cast<porting::string>(m_pmtPid));
                        servicePidFound = true;
                    } else {
                        LOG_ERROR("Found additional program on PID " + porting::lexical_cast<porting::string>(programEntry.get<iso13818_1::pat::program_entry::PID>().m_data.m_value) + ". Expected only one service.");
                        m_pmtPid.reset();
                        m_multiplePmtFound = true;
                    }
                }

                if (!servicePidFound) {
                    LOG_ERROR("No service information found in PAT.");
                } else if (m_pmtPid != 0) {
                    // Found the pid, map the pid handler to that pid.
                    mapPid(m_pmtPid, &StreamAnalysisData::handlePmt);
                } else {
                    // MISRA requirement to terminate if-else-if with an unconditional else
                }

            } else {
                LOG_ERROR("PAT parsing failed.");
            }
        } else {
            LOG_ERROR("PAT PID is not marked as carrying payload.");
        }
    } else {
        LOG_ERROR("PAT packet is not valid");
    }

    continueSearchingForPid = false;
}

void StreamAnalysisData::handlePmt(const porting::uint16_t pid, const unsigned char *const buffer, const unsigned char *tsPacket, bool &continueSearchingForPid) {
    m_pmtByteOffset = (tsPacket - buffer) + m_bytesAnalysed;
    LOG_LOW("Found PMT at byte offset " + porting::lexical_cast<porting::string>(m_pmtByteOffset));
    continueSearchingForPid = false;
}

} // namespace abr // LCOV_EXCL_LINE
