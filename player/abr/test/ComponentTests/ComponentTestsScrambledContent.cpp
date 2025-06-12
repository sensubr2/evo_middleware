#include "ComponentTestsScrambledContent.h"

#include "HttpAsyncContentDownload.h"
#include "SystemClockDrivenPts.h"
#include "StreamPcrDrivenPts.h"
#include "HttpCurlUtils.h"
#include "HttpTypesAsync.h"

#include "../src/inc/AbrCommon.h"
#include "../src/inc/SystemCounter.h"
#include "../src/inc/ThreadObject.h"
#include "../src/inc/TSPacket.h"

namespace abr {

static ComponentTestsScrambledContent * f_pTestsClass;

ComponentTestsScrambledContent::ComponentTestsScrambledContent() {
    f_pTestsClass = this;
}

void ComponentTestsScrambledContent::CheckPreProcessingCalled() {
    
    // add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);
    
    porting::shared_ptr<CallbackProxy> myStreamingReadyCatcher(static_cast<StreamingReadyProxy*>(new checkChunkInfo(m_callbacks._network._preProcessAsync != &proxyPreProcessAsyncFailed)));
    m_streamingReadyCatcher.addProxy(myStreamingReadyCatcher);

    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {

        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        // Wait for one ABR_PREPROCESS_CHUNK callback so that our handler can check them
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_PREPROCESS_CHUNK, &m_bailout, 30000)) << 
            "ABR_PREPROCESS_CHUNK not received, and no error status update seen"; 

        // Check that we got a START_OF_CHUNK notification after the preprocessing completed.
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_CHUNK, &m_bailout, 30000)) << 
            "ABR_START_OF_CHUNK not received, and no error status update seen"; 

        doNormalStopAndDestroy();
    }
}

TEST_P(ComponentTestsScrambledContent, StartStreamAndStopAsyncPreprocess) {

    // same as ComponentTestsScrambledContent.StartStreamAndStop but using an async preprocess callback
    // should behave the same
    // This is a fake scrambled asset, do not do real preprocessing
    m_callbacks._network._preProcessAsync = &fakeProxyPreProcessAsync;

    CheckPreProcessingCalled();
}

// instantiate Test cases for Asynchronous HTTP client 
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsScrambledContent, testing::ValuesIn(getConfigsAndUris(SCRAMBLED_CONTENT, ABR_HTTP_ASYNC_TYPE)));

}; // namespace abr
