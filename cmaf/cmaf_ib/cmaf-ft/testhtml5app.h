/**
 * The Class TestHtmlApp contains meathod used to test the Html5 based applications.
 */

#ifndef TESTHTML5APP
#define TESTHTML5APP
#include <QObject>

class TestHtmlApp:public QObject
{
    Q_OBJECT
private slots:
    void testHtmlAppStartStop();
    void testRelaunchOfHtmlApp();
    void initTestCase();
    void cleanupTestCase();

};
#endif // TESTHTML5APP
