#ifndef TESTEVOJVMAPP_H
#define TESTEVOJVMAPP_H

#include <QObject>
#include "cmaf_interface.h"

/**
 * @brief The TestEvoJvmApp class
 * this contains the test functions corresponding to each testcase.
 */
class TestEvoJvmApp : public QObject
{
    Q_OBJECT
private slots:
    /**
     * @brief initTestCase
     */
    void initTestCase();

    /**
     * @brief testEvoJvmIntentTest - test to
     * 1. stop container,
     * 2. then issue a valid intent via testintentservice.
     * 3. check for the container started status
     * 4. chek the intent result from the testintentservice
     */
    void testEvoJvmIntentTest();

    /**
     * @brief testEvoJvmIntentRestartTest - test to
     * 1. stop container,
     * 2. then issue a valid intent via testintentservice.
     * 3. check for the container started status
     * 4. chek the intent result from the testintentservice
     */
    void testEvoJvmIntentRestartTest();

    /**
     * @brief testEvoJvmInvalidIntentTest test to
     * 1. stop container,
     * 2. then issue an invalid intent via testintentservice.
     * 3. check for the container started status
     * 4. check for failure staus from from the testintentservice
     */
    void testEvoJvmInvalidIntentTest();

    /**
     * @brief testEvoJvmInvalidFDRTest test to
     * 1. try to load invalid FDR.
     * 2. micro chai execute will fail in middleware
     * 3. check the return status as failure
     */
    void testEvoJvmInvalidFDRTest();

    /**
     * @brief cleanupTestCase
     */
    void cleanupTestCase();
};

class TestEvoJvmUtil: public QObject
{
    Q_OBJECT
public:
    /**
     * @brief checkAndStartPackage - utility method for checking if a process is running ,
     * if not start and return the result of the status
     * @param cmafInterface - instance of CMAFInterface
     * @param canId
     * @return
     */
    static bool checkAndStartPackage(const QString& canId);
    /**
     * @brief checkAndDestroyPackage - utility method for checking if a process is running ,
     * if not start and return the result of the status*
     * @param cmafInterface - instance of CMAFInterface
     * @param canId
     * @return
     */
    static bool checkAndDestroyPackage(const QString& canId);

    /**
     * @brief checkAndDestroyPackage - utility method for checking if a process is running ,
     * if not start and return the result of the status*
     * @param cmafInterface - instance of CMAFInterface
     * @param canId
     * @return
     */
    static QString parseIntentResponse(const QString &jsonString);
};

#endif // TESTEVOJVMAPP_H
