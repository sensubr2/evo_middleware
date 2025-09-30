/**
 * The Class TestCmafService has meathod to test the CMAF Services
 */

#ifndef TESTCMAFSERVICE
#define TESTCMAFSERVICE
#include "cmafevent.h"
#include <QObject>
#include <QStringList>

class TestCmafService : public QObject
{
    Q_OBJECT

public:
    TestCmafService ( QStringList serviceInfo );

private:
    QStringList m_ProcessesList;

private slots:
    void initTestCase();
    void testCmafServices();
};

#endif // TESTCMAFSERVICE