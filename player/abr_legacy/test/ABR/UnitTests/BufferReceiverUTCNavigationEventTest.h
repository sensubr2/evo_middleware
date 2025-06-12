#ifndef BUFFERRECEIVERUTCNAVIGATIONEVENTTEST_H
#define BUFFERRECEIVERUTCNAVIGATIONEVENTTEST_H

#include "BufferReceiverTest.h"


namespace abr {
namespace network_tests {


class BufferReceiverUTCNavigationEventTest : public BufferReceiverNetworkInteractionTest {
public:

    abr::BaseSystemCounter &replaceStubSystemCounter() {
        //Drop the system counter into the callbacks to allow statistic reporting
        m_observableStatusNotificationCallbackHandler.setSystemCounter(*m_testDownloaderType);
        return *m_testDownloaderType;
    }
    abr::test::BufferReceiverCallbackHandler &replaceStubCallbacks() {
        return m_observableStatusNotificationCallbackHandler;
    }


protected:
    ObservableStatusNotificationCallbackHandler m_observableStatusNotificationCallbackHandler;
};



}
}

#endif // BUFFERRECEIVERUTCNAVIGATIONEVENTTEST_H
