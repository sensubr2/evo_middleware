/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    :  CMAF Service Base Class
*  File Name           :  Service.cpp
*  Author              :  Mock Generator
*  Originated          :
*
*  Description         :  Implementation for cmaf::Service base class used by
*                         LoggingService and other CMAF services.
*
******************************************************************************/

#include "Service.h"
#include <QDebug>

namespace cmaf {

Service::Service(QObject *parent)
    : QObject(parent), m_isStarted(false), m_serviceName("DefaultService")
{
    qDebug() << "cmaf::Service constructed";
}

Service::~Service()
{
    qDebug() << "cmaf::Service destroyed";
}

} // namespace cmaf

// Note: CMAKE_AUTOMOC automatically handles MOC generation for header-declared Q_OBJECT classes