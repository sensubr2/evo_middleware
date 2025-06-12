/*
 * Copyright (c) 2011: NDS Limited 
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

#ifndef TIMEOUT_POLICY_H
#define TIMEOUT_POLICY_H

#include "AbrCommon.h"
#include "Primitive.h"

namespace abr {

class SegmentCount;
struct ConsumerStatusCallback;

/**
 * TimeoutPolicy. An API for the functions in the bandwidth policy related to timeout.
 */

class TimeoutPolicy {
public:
    /**
     * Indicates whether or not the caller should continue or generate a timeout.
     * @param[in] amountTransfered The amount transfered in a set timeframe.
     * @param[in] elapsedTransferTime The time span of the previous transfer.
     * @param[in] expectedTransferSize The size of the entire file currently being downloaded.
     * @return true if the operation should timeout, else false.
     */
    virtual bool isTimeoutRequired(const unsigned long amountTransferred, const DurationMs elapsedTransferTime, const unsigned long expectedTransferSize, const DurationMs totalTimeout, const SegmentCount &segmentCount) = 0;

    /**
     * Determines the maximum time allowed to attempt the next download should be.
     * @return the download timeout in milliseconds.
     */
    virtual DurationMs getDownloadTimeout() = 0;

    /**
     * Returns the amount of time allowed to complete the download.
     * @return The amount of time allowed to complete the download.
     */
    virtual DurationMs getUpdatedDownloadTimeout(const DurationMs elapsedDurationMs) const = 0;

    /**
     * Query if the last timeout was a concious decision.
     */
    virtual bool wasEarlyTimeout() const = 0;

    /**
     * Get the current duration of the buffer in milliseconds.
     */
    virtual DurationMs getBufferDuration() const = 0;

    /**
     * Set the observed bitrate of the last chunk fetched.
     * @param bitrate The bitrate of the last chunk fetched.
     * @param chunkDownloadMs The duration of the download for the last segment fetched
     * @param statusNotifier Used for providing feedback to host app when necessary.
     * @param latency The duration before the first byte arrived in this transfer. Defaults to zero.
     * @param finalUpdate True if this is the final update of this download.  Defaults to false.  Used to ensure very quick downloads are given fair weighting.

     */
    virtual void setObservedTransferRate(const BitsPerSecond bitrate, const DurationMs chunkDownloadMs, ConsumerStatusCallback *const statusNotifier, DurationMs latency = 0, bool finalUpdate = false) = 0;

protected:
    /**
     * Virtual destructor for interface.
     */
    virtual ~TimeoutPolicy() {}

    /**
     * Protected destructor for interface.
     */
    Primitive<bool> m_wasEarlyTimeout;

};

} //namespace abr

#endif //__TIMEOUT_POLICY_H__
