#ifndef DUMMYTIMEOUTPOLICY_H
#define DUMMYTIMEOUTPOLICY_H

#include "TimeoutPolicy.h"

namespace abr {

// Forward declarations
struct ConsumerStatusCallback;

class DummyTimeoutPolicy : public TimeoutPolicy {
public:
    virtual bool isTimeoutRequired(const unsigned long amountTransferred, const DurationMs elapsedTransferTime, const unsigned long expectedTransferSize, const DurationMs totalTimeout, const SegmentCount &) { return false; }
    virtual DurationMs getDownloadTimeout() { return 0; }
    virtual DurationMs getUpdatedDownloadTimeout(const DurationMs) const { return 0; }
    virtual void setWasEarlyTimeout() {}
    virtual bool wasEarlyTimeout() const { return false; }
    virtual DurationMs getBufferDuration() const { return 0; }
    virtual void setObservedTransferRate(const BitsPerSecond bitrate, const DurationMs chunkDownloadMs, ConsumerStatusCallback *const statusNotifier, DurationMs latency = 0, bool finalUpdate = false) {}
};

} // namespace abr

#endif

