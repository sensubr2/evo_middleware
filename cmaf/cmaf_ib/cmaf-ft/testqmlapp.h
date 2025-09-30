/**
 * The Class TestQmlApp contains meathod used to test the qml based ui applications.
 */

#ifndef TESTQMLAPP_H
#define TESTQMLAPP_H
#include <QObject>

class TestQmlApp : public QObject
{
    Q_OBJECT
private slots:
    void testValidQmlAppStart();
    void initTestCase();
};

#endif // TESTQMLAPP_H
