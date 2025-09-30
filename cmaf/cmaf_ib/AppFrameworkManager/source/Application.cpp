/**
 *  Copyright (c) Synamedia Limited 2020
 *
 *  P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  Synamedia Limited and may not be used except in accordance with the terms
 *  of the licence that you have entered into with Synamedia Limited.
 *  Use of this material without an express license from Synamedia Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 */


#include "Application.h"
#include "cmaflogger.h"

/*
 *====================
 * Application.cpp
 *====================
 * This is the base abstract class for the Applications which will be controlled by App Framework Mgr.
 */

namespace cmaf_appframeworkmgr
{

/**
 * @brief Application, defines base abstract class for the Applications which will be controlled by App Framework Mgr.
 */

Application::Application ():
    m_id(AFM_APP_ID_INVALID),
    m_state(AFM_APP_STATE_NOT_RUNNING),
    m_subType(AFM_APP_SUB_TYPE_PRIMARY)
{
    m_name = QString();
    m_version = QString();

    qDebug() << "Initializing with default Constructor";
}


Application::Application (int appId, QString appName):
    m_state(AFM_APP_STATE_NOT_RUNNING),
    m_subType(AFM_APP_SUB_TYPE_PRIMARY)
{
    qDebug() << "Initializing with appId:" << appId << " appName:" << appName;

    m_id = appId;
    m_name = appName;

    m_version = QString();
}


Application::~Application ()
{
    qDebug() << "Terminating with default Destructor";
}


} //namespace cmaf_appframeworkmgr
