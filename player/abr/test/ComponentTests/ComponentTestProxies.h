
#ifndef COMPONENT_TEST_PROXIES_H
#define COMPONENT_TEST_PROXIES_H


#include "ABR.h"
#include "Primitive.h"
#include "Frameworks/CallbackProxy.h"
#include "Frameworks/CallbackProxySingleton.h"
#include "ProxyDefinitions.h"
#include "ContentRetrievalProxies.h"
#include "DeliveryProxies.h"
#include "SelectionProxies.h"
#include <time.h>
#include "UtcTimeInstant.h"
#include "ITransferHandler.h"
#include "HttpAsyncContentDownloadInternal.h"


namespace abr {


/**
 * catcher for handleStatistics
 * can record if _acquiredByteCount has been change and if it has been reset
 */
class StatisticsCatcher : public ExposeStatsProxy {
public:
    StatisticsCatcher();
    /// Called in expose stats is received
    void execute(ABR_SESSION session, const ABR_FEEDBACK_DETAIL* feedback);
    /// Wait until a new value for Acquired bytes is seen or timeout is reached
    bool waitAcquiredBytesChange(int timeout);
    /// Wait until a new value for bitrate is seen or timeout is reached
    bool waitNewBitrateSeen(int timeout);
    /// Wait until a bitrate higher than 'br' is seen or timeout is reached
    bool waitSeenBitrateHigherThan(BitsPerSecond br, int timeout);
    /// Wait until 'number' of bitrates has been seen or timeout is reached
    bool waitSeenSoManyBitrates(unsigned int number, int timeout);
    /// Wait until a specific 'bitrate' has been seen or timeout is reached
    bool waitSeenThisBitrate(BitsPerSecond bitrate, int timeout = 10);
    /// get bitrates seen
    porting::vector<BitsPerSecond>* getDownloadedChunkBitrates();
    /// clear bitrates seen
    void clearDownloadedChunkBitrates();
    /// get private headers seen
    porting::vector<porting::pair<porting::string, porting::string> >& getCustomPrivateHeaders();
    // get m_CustomPrivateHeadersSeen
    porting::vector<porting::pair<porting::string, porting::string> >& getCustomPrivateHeadersSeen();
    /// clear private headers seen
    void clearCustomPrivateHeaders();
    /// Wait until new data for the private headers is seen or timeout is reached
    bool waitNewPrivateHeaderSeen(int timeout);

public:
    ABR_FEEDBACK_DETAIL m_previousFeedback;
    bool m_hasAcquiredBytesCountBeenReset;
    bool m_bytesChanged;
    bool m_bufferFullnessPercentageHasGrown;
    porting::string m_uri;
    int m_feedbackCounter;
    int m_attainedPlaybackSpeed;
    porting::vector<BitsPerSecond> m_downloadedChunkBitrates;
    porting::vector<porting::pair<porting::string, porting::string> > m_customPrivateHeaders;
private:
    porting::condition m_condStatistics;
    porting::mutex m_lockStatistics;
    porting::mutex m_lockNewBitrateSeen;
    bool m_newBitrateSeen;
    bool m_privateHeaderSeen;

    //This will only be cleared when we see new private headers, and not on every new statistics call
    porting::vector<porting::pair<porting::string, porting::string> > m_customPrivateHeadersSeen;
};


class ComponentTestsFreeCyclicObjectData : public FreeDownloadObjectProxy {
public:
    void execute(ABR_SESSION session, ABR_CIRCULAR_BUFFER_ENTRY* objectData);
};



int proxyPreProcessAsyncFailed(ABR_SESSION session,
                          const ABR_PREPROCESS_INFO *const preProcessInfo,
                          const unsigned char *const sourceData,
                          unsigned char *const intermediateBuffer,
                          unsigned char *const destinationBuffer,
                          const unsigned long dataLength,
                          ABR_PREPROCESS_RESULT *const result);









} // namespace abr

#endif // COMPONENT_TEST_PROXIES_H

