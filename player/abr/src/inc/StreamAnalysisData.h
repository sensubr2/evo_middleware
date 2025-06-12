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
#ifndef STREAMANALYSISDATA_H
#define STREAMANALYSISDATA_H

#include "PidFinder.h"

namespace abr {

/**
 * Analyses a transport stream, extracting information from the stream, such as
 * PAT and PMT offsets, PMT pid, etc.
 */
class StreamAnalysisData : private PidFinder {
public:
    StreamAnalysisData();

    /**
     * Analyse a section of the transport stream.
     * @param buffer A pointer to the start of the buffer.
     * @param bufferSizeBytes The size of the buffer in bytes.
     */
    void analyse(unsigned char *buffer, const size_t bufferSizeBytes);

    /**
     * Returns true if the PMT has been discovered in the presented stream.
     * @return True if the PMT has been discovered in the presented stream.
     */
    bool isPmtDiscovered() const;

    /**
     * Returns The number of bytes analysed so far.
     * @return The number of bytes analysed so far.
     */
    size_t getBytesAnalysed() const;

    /**
     * Return the offset of the PAT from the start of the buffer in bytes.
     * @return The byte offset of the PAT in the buffer.
     */
    unsigned long getPatByteOffset() const;

    /**
     * Return the offset of the PMT from the start of the buffer in bytes.
     * @return The byte offset of the PMT in the buffer.
     */
    unsigned long getPmtByteOffset() const;

    /**
     * Return the PMT pid.
     * @return The PMT pid.
     */
    unsigned short getPmtPid() const;


    bool multiplePmtDiscovered() const;
private:
    /// Member function pointer definition for PID handlers.
    typedef void(StreamAnalysisData::*PidHandler)(const porting::uint16_t pid, const unsigned char *const buffer, const unsigned char *tsPacket, bool &continueSearchingForPid);

    /// Typedef for the pid handler map.
    typedef porting::map<porting::uint16_t, PidHandler> PidHandlerMap;
    
    /**
     * Map a pid to a handler.
     * @param pid The pid to map.
     * @param pidHandler The handler to use with this pid
     */
    void mapPid(porting::uint16_t pid, PidHandler pidHandler);

    /**
     * Handles discovery of a pid, dispatching it to the registered pid handler.
     * @param pid The pid being handled.
     * @param buffer The buffer passed to analyse().
     * @param tsPacket Pointer to the ts packet in the buffer.
     * @param[out] continueSearchingForPid When set to false, will stop searching for more pids.
     */
    void handlePid(
        const porting::uint16_t pid,
        const unsigned char *const buffer,
        const unsigned char *tsPacket,
        bool &continueSearchingForPid);

    /**
     * Handle the pat.
     * Extracts the service list from the pat and registers a listener for the 
     * PMT of the first service listed.  If more than one service is listed, 
     * then no services are handled and the parsing is considered an error.
     * For parameters, @see {handlePid}.
     */
    void handlePat(const porting::uint16_t pid, const unsigned char *const buffer, const unsigned char *tsPacket, bool &continueSearchingForPid);

    /**
     * Notes the offset of the first PMT packet in the buffer for later 
     * retrieval.
     * For parameters, @see {handlePid}.
     */
    void handlePmt(const porting::uint16_t pid, const unsigned char *const buffer, const unsigned char *tsPacket, bool &continueSearchingForPid);

    /// A map containing the registered active PID handlers.
    PidHandlerMap m_pidHandler;

    /// A constant to indicate that the offset of an entity is initially unknown.
    enum { UNKNOWN_LOCATION = 0xFFFFFFFFUL };

    /// The discovered location of the PAT packet in bytes from the start of the buffer.
    Primitive<unsigned long, UNKNOWN_LOCATION> m_patByteOffset;

    /// The discovered location of the PMT packet in bytes from the start of the buffer.
    Primitive<unsigned long, UNKNOWN_LOCATION> m_pmtByteOffset;

    /// The discovered pid of the PMT.
    Primitive<porting::uint16_t> m_pmtPid;

    /// The number of bytes that have been analysed.
    Primitive<size_t> m_bytesAnalysed;

    Primitive<bool> m_multiplePmtFound;
};

} // namespace abr

#endif
