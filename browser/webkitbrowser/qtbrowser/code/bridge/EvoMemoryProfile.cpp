/*****************************************************************************
*  Copyright (c) 2013  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  QT Browser
*  Task/Module Name    :  QT Browser Memory Info
*  File Name           :  EvoMemoryProfile.cpp
*  Author              :  Jose Lejin PJ
*
*  Description         :  This module exposes the Memory Info related methods to application via QT bridge.
*
******************************************************************************/

#include "wkcfg.h"
#include "wkglue.h"
#include "wkdebug.h"

#include "EvoMemoryProfile.h"

#define WK_DBG(x) WK_MEMORY_PROFILE_DBG(x)

EvoMemoryProfile::EvoMemoryProfile()
    : EvoInjectable(QStringList() << QLatin1String("/NDS_EXT/MemoryProfile.js"))    
{
    WK_ENTRY_DBG();
    
    // Injection Object Creation
    m_jsObjList.append(QPair<QString, QObject*>(QLatin1String("__ciscoBrowserMemoryProfile__"), this));

    WK_EXIT_DBG();    
}

EvoMemoryProfile::~EvoMemoryProfile()
{
    WK_ENTRY_DBG();

    WK_EXIT_DBG();
}

QVariantMap EvoMemoryProfile::getMemoryInfo()
{
    QVariantMap memoryInfo;
    QTGLUE_MemoryInstrumentation_t memInfo;
    
    WK_ENTRY_DBG();

    WKGLUE_GetMemoryUsageInfo(&memInfo);

    WK_DBG(("Memory usage status - (usedJSHeapSize = %d, usedGraphicsHeapSize = %d, usedSystemHeapSize = %d)", memInfo.osallocBytes, memInfo.gfxallocBytes, memInfo.mallocBytes));    
    memoryInfo[QLatin1String("usedJSHeapSize")] = memInfo.osallocBytes;
    memoryInfo[QLatin1String("usedGraphicsHeapSize")] = memInfo.gfxallocBytes;
    memoryInfo[QLatin1String("usedSystemHeapSize")] = memInfo.mallocBytes;

    WK_DBG(("Memory usage limits - (totalJSHeapSize = %d, totalGraphicsHeapSize = %d, totalSystemHeapSize = %d)", WEBKIT_BROWSER_JS_HEAP_MAX_BYTES, WEBKIT_BROWSER_PIXMAP_MEMORY_SIZE, WEBKIT_BROWSER_MEMORY_THRESHOLD_MAX_BYTES));    
    memoryInfo[QLatin1String("totalJSHeapSize")] = WEBKIT_BROWSER_JS_HEAP_MAX_BYTES;
    memoryInfo[QLatin1String("totalGraphicsHeapSize")] = WEBKIT_BROWSER_PIXMAP_MEMORY_SIZE;
    memoryInfo[QLatin1String("totalSystemHeapSize")] = WEBKIT_BROWSER_SYSTEM_HEAP_MAX_BYTES;
    
    WK_EXIT_DBG();
    
    return memoryInfo;    
}

#include "moc_EvoMemoryProfile.cpp"
