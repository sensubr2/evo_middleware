/**
* Copyright (c) Synamedia Limited 2019
*
* P R O P R I E T A R Y & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* Synamedia Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with Synamedia Limited.
* Use of this material without an express license from Synamedia Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*/

#include <QMetaType>
#include "registermetatypes.h"
#ifdef MERGE_CMAF_SERVICES
#include "sdlm_service/src/RegisterMetaTypes.h"
#endif
#include "AFMUserInterface.h"
#include <QDebug>
/**
 * @brief registerMetaTypes this is used to add the class to the
 * qt known list class types,
 * later QMetaType::type("AppFrameworkManager") should return valid integer
 * this is the way cmaf is creating the objects of the userinterface
 * in the remote component
 *
 */
void registerMetaTypes() {
    typedef cmaf_appframeworkmgr::AFMUserInterface AppFrameworkManager;
    qRegisterMetaType<AppFrameworkManager>("AppFrameworkManager");
#ifdef MERGE_CMAF_SERVICES
    registerSDLMBaseTypes();
#endif
}
