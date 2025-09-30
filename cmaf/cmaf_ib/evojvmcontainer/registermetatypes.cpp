/*
 * Copyright Synamedia, All rights reserved
 */

#include <QMetaType>

#include "registermetatypes.h"
#include "EvoJvmUserInterface.h"

#include <QDebug>
/**
 * @brief registerMetaTypes this is used to add the class to the
 * qt known list class types,
 * later QMetaType::type("evojvmcontainer") should return valid integer
 * this is the way cmaf is creating the objects of the userinterface
 * in the remote component
 *
 */
void registerMetaTypes() {
    typedef cmaf_evo_jvm::EvoJvmUserInterface evojvmcontainer;
    qRegisterMetaType<evojvmcontainer>("evojvmcontainer");
}
