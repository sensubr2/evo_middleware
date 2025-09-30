/*
 * Copyright Synamedia, All rights reserved
 */
#include <QMetaType>

#include "RegisterMetaTypes.h"
#include "TestIntentServiceUI.h"
#include<QDebug>

/**
 * @brief registerMetaTypes this is used to add the class to the
 * qt known list class types,
 * later QMetaType::type("TestIntentService") should return valid integer
 * this is the way cmaf is creating the objects of the userinterface
 * in the remote component
 *
 */
void registerMetaTypes()
{
    // Register here all your Services
    typedef cmaf::TestIntentServiceUI TestIntentService;
    int retOfReg = qRegisterMetaType<TestIntentService>("TestIntentService");

    int qtInternalType = QMetaType::type("TestIntentService");
    qDebug() << "retOfReg = " << retOfReg << "and qtInternalType : " << qtInternalType;
}

