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
*  Task/Module Name    :  CMAF Service Mock
*  File Name           :  ServiceMock.cpp
*  Author              :  Mock Generator
*  Originated          :
*
*  Description         :  Mock implementation for cmaf::Service providing
*                         test doubles for unit testing of CMAF services.
*
******************************************************************************/

#include "ServiceMock.h"
#include <QDebug>

namespace cmaf {

ServiceMock::ServiceMock(QObject *parent)
    : Service(parent)
{
    qDebug() << "cmaf::ServiceMock constructed";
    m_serviceName = "MockService";
}

ServiceMock::~ServiceMock()
{
    qDebug() << "cmaf::ServiceMock destroyed";
}

} // namespace cmaf

// Note: CMAKE_AUTOMOC automatically handles MOC generation for header-declared Q_OBJECT classes