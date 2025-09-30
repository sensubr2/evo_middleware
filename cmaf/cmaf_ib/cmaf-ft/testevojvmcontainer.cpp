#include <QTest>
#include "util.h"
#include "cmaf_interface.h"
#include "cmaf_intent.h"
#include "testevojvmcontainer.h"
#include <QThread>
#include <QDebug>

void TestEvoJvmContainer::initTestCase()
{
    QVERIFY(true == Util::isProcessRunning("cmaf_app"));

    CMAFInterface cmafInterface(CMAFInterface::AppProxyManager);

    QVERIFY(true == cmafInterface.start("evojvmcontainer/evojvmcontainer"));
    QThread::sleep(10);

    QVERIFY(true == Util::isProcessRunning("evojvmcontainer"));
}

void TestEvoJvmContainer::restartContainer()
{
    CMAFInterface cmafInterface(CMAFInterface::AppProxyManager);

    QVERIFY(true == cmafInterface.destroy("evojvmcontainer/evojvmcontainer"));
    QThread::sleep(10);

    QVERIFY(true == cmafInterface.start("evojvmcontainer/evojvmcontainer"));
    QThread::sleep(10);

    QVERIFY(true == Util::isProcessRunning("evojvmcontainer"));
}

void TestEvoJvmContainer::cleanupTestCase()
{
    CMAFInterface cmafInterface(CMAFInterface::AppProxyManager);

    QVERIFY(true == cmafInterface.destroy("evojvmcontainer/evojvmcontainer"));
    QThread::sleep(10);
}

