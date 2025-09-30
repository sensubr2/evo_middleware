/**
 * The Class TestService has meathod to test the start and stop of a service,
 * and serviceManager of CMAF.
 */

#ifndef TESTSERVICE
#define TESTSERVICE
#include "cmafevent.h"
#include <QObject>

class TestService : public QObject
{
    Q_OBJECT
private slots:
    void testStartStopService();
    void initTestCase();
};
#endif // TESTSERVICE
