#ifndef TESTEVOJVMCONTAINER_H
#define TESTEVOJVMCONTAINER_H

#include <QObject>
#include "cmaf_interface.h"

/**
 * @brief The TestEvoJvmContainer class
 * this contains the test functions corresponding to each testcase.
 */
class TestEvoJvmContainer : public QObject
{
    Q_OBJECT
private slots:
    /**
     * @brief initTestCase
     */
    void initTestCase();
    void restartContainer();
    void cleanupTestCase();
};

#endif // TESTEVOJVMCONTAINER_H

