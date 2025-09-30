#include <QTest>
#include <QThread>
#include "testservice.h"
#include "cmaf_interface.h"
#include "util.h"

//tests if CMAF is running and impliments the tests if its running else not.
void TestService::initTestCase()
{
    QVERIFY(true == Util::isProcessRunning("cmaf_app"));
}

//starts the service and if started verifies it and stops the service and verifies if its stopped.
void TestService::testStartStopService()
{
    CMAFInterface serviceProxyManager(CMAFInterface::ServiceProxyManager);
    QVERIFY(true == serviceProxyManager.start("SampleLibPid/SampleLibSid"));
    QThread::sleep(5);
    bool ret = Util::isProcessRunning("SampleLibPid");
    QVERIFY(true == ret);
    if(ret == true)
    {
      QVERIFY(true == serviceProxyManager.destroy("SampleLibPid/SampleLibSid"));
      QThread::sleep(5);
      QVERIFY(false == Util::isProcessRunning("SampleLibPid"));
    }
}
