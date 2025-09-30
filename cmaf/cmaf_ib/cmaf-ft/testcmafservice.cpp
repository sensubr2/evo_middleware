#include <QTest>
#include <QThread>
#include <QDebug>
#include "testcmafservice.h"
#include "cmaf_interface.h"
#include "util.h"

TestCmafService::TestCmafService ( QStringList serviceInfo )
                :m_ProcessesList( serviceInfo )
{
}

void TestCmafService::initTestCase()
{
    QVERIFY(true == Util::isProcessRunning("cmaf_app"));
}

//Verifies if the Cmaf Services are Running
void TestCmafService::testCmafServices()
{
    bool processStatus = false;

    for ( int i = 0;i < m_ProcessesList.size(); i++ )
    {
        processStatus = Util::isProcessRunning( m_ProcessesList[i] );
        QThread::sleep(1);

        qDebug() <<m_ProcessesList[i]<< " process, alive status: "<< processStatus;
        QVERIFY ( true == processStatus );
    }
}
