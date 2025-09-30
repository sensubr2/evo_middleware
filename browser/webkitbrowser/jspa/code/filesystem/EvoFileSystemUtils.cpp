/*****************************************************************************
*  Copyright (c) 2014  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems, without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Qt WebKit Browser
*  Task/Module Name    :  JSPA
*  File Name           :  EvoFileSystemUtils.cpp
*  Author              :  Jose Lejin P J
*
*  Description         :  JSPA interface utility for FileSystem
*
******************************************************************************/
#include "wkdebug.h"
#include "EvoJspaCfg.h"
#include "EvoFileSystemUtils.h"

#define WK_DBG(x) WK_JSPA_FILESYSTEM_DBG(x)

#if EVO_JSPA_FILESYSTEM_SHOW_HIDDEN_FILES
#define FILE_FILTER         (QDir::AllDirs | QDir::Files | QDir::NoSymLinks | QDir::NoDot | QDir::NoDotDot | QDir::Hidden)
#else
#define FILE_FILTER         (QDir::AllDirs | QDir::Files | QDir::NoSymLinks | QDir::NoDot | QDir::NoDotDot)
#endif
#define FILE_SORT_FLAGS     (QDir::DirsFirst | QDir::Name)

EvoFileSystemPayload::EvoFileSystemPayload(const unsigned int& srcAppHandle, const QString& filePath,
                     const size_t& fileStartIndex, const size_t& cnt,
                     const QString& reqId)                                 
    : m_soureAppHandle(srcAppHandle)
    , m_path(filePath)
    , m_startIndex(fileStartIndex)    
    , m_count(cnt)        
    , m_requestId(reqId)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
}

EvoFileSystemPayload::~EvoFileSystemPayload()
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
}

EvoFileSystemPayload* EvoFileSystemPayload::initializeFileSystemPayload(const unsigned int& soureAppHandle, const QVariantMap& options)
{
    size_t startIndex = 0; // Default value
    size_t count = EVO_JSPA_FILESYSTEM_MAX_FILE_RETRIVE_COUNT; // Default value
    QString path; 
    QString reqId; 
    
    WK_ENTRY_DBG();
    
    path = options[QLatin1String("path")].toString(); 
    reqId = options[QLatin1String("requestId")].toString(); 

    if (options.contains(QLatin1String("startIndex")) && (!options[QLatin1String("startIndex")].isNull())) {
        startIndex = options[QLatin1String("startIndex")].toInt();
        WK_DBG(("startIndex is available. Default value overridden."));
    } 
    if (options.contains(QLatin1String("count")) && (!options[QLatin1String("count")].isNull())) {
        count = options[QLatin1String("count")].toInt();
        WK_DBG(("count is available. Default value overridden."));                
        if(count > EVO_JSPA_FILESYSTEM_MAX_FILE_RETRIVE_COUNT) {
            count = EVO_JSPA_FILESYSTEM_MAX_FILE_RETRIVE_COUNT; // Reset to max
        }           
    }    
    
    WK_DBG(("soureAppHandle[%d] path[%s] startIndex[%d] count[%d] requestId[%s]", soureAppHandle,
            path.toUtf8().constData(), startIndex, count, reqId.toUtf8().constData()));
            
    EvoFileSystemPayload* payload = new EvoFileSystemPayload(soureAppHandle, path, startIndex,
                                                             count, reqId);
    
    WK_EXIT_DBG();
    
    return payload;
}

EvoFileSystemUtils::EvoFileSystemUtils()                                 
{
    WK_ENTRY_DBG();
    
    m_dir.setFilter(FILE_FILTER);
    m_dir.setSorting(FILE_SORT_FLAGS);
    QString fileNameFilter = QLatin1String(EVO_JSPA_FILESYSTEM_FILE_NAME_FILTER);
    m_dir.setNameFilters(fileNameFilter.split(QLatin1String(" ")));
    
    WK_EXIT_DBG();
}

EvoFileSystemUtils::~EvoFileSystemUtils()
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
}

bool EvoFileSystemUtils::isValidPath(const QString& path)
{
    bool ret = false;
    QPair<QString, QFileInfoList> cacheEntry = getCacheEntry(path);        
    
    WK_ENTRY_DBG();

    if(cacheEntry != QPair<QString, QFileInfoList>()){ // Check in cache first 
        ret = true;
    } else {
        m_dir.setPath(path);    
        ret = m_dir.exists();
    }
    
    WK_EXIT_DBG();
    
    return ret;
}

void EvoFileSystemUtils::getFileInfoList(const QString& path, QFileInfoList& fileList)
{
    QPair<QString, QFileInfoList> cacheEntry = getCacheEntry(path);    
    
    WK_ENTRY_DBG();

    if(cacheEntry != QPair<QString, QFileInfoList>()){ // Check in cache first 
        fileList = cacheEntry.second;
    } else {    
        m_dir.setPath(path);     
        fileList = m_dir.entryInfoList(); 
        
        // Add to cache
        if(getCacheLimit() > 0) { // Cache enabled
#ifdef WK_DEBUG
            WK_DBG(("Cache - before adding entry ->"));                    
            printCache();
#endif            
            
            if((m_cache.size() + 1) > getCacheLimit()) { // Cache limit check
                m_cache.removeLast(); // Evict LRU entry
            }
            m_cache.insert(0, QPair<QString, QFileInfoList>(path, fileList)); // Insert to front of cache

#ifdef WK_DEBUG            
            WK_DBG(("Cache - after adding entry ->"));                    
            printCache();
#endif                 
        }
    }
    
    WK_EXIT_DBG();
}

QPair<QString, QFileInfoList> EvoFileSystemUtils::getCacheEntry(const QString& path)
{
    QPair<QString, QFileInfoList> ret;
    
    WK_ENTRY_DBG();

    if(getCacheLimit() > 0) { // Cache enabled    
        for (int i = 0; i < m_cache.size(); ++i) {
            if(m_cache.at(i).first == path) {
                ret = m_cache.at(i);
                
                if(m_cache.size() > 1) {
                    // Arrange LRU - Put the accessed entry in the front of cache
                    m_cache.removeAt(i);            
                    m_cache.insert(0, ret);
                }
            }
        }
    }
    
    WK_EXIT_DBG();
    
    return ret;
}

void EvoFileSystemUtils::printCache()
{
    WK_ENTRY_DBG();
    
    if(getCacheLimit() > 0) { // Cache enabled       
        for (int i = 0; i < m_cache.size(); ++i) {
            const QFileInfoList& fileList = m_cache.at(i).second;

            WK_DBG(("path[%s] fileList.count[%d]",  m_cache.at(i).first.toUtf8().constData(), fileList.count()));      

            for (int j = 0; j < fileList.count(); ++j) {
                WK_DBG(("fileList[%d] -", j));      
                const QFileInfo& fileInfo = fileList.at(j);
                WK_DBG(("fileInfo.fileName[%s]", fileInfo.fileName().toUtf8().constData()));                
            }                
        }
    }
    
    WK_EXIT_DBG();
}

void EvoFileSystemUtils::clearCache()
{
    WK_ENTRY_DBG();
    
    if(getCacheLimit() > 0) { // Cache enabled      
        m_cache.clear();    
    }
    
    WK_EXIT_DBG();
}

unsigned int EvoFileSystemUtils::getCacheLimit()
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    
    return EVO_JSPA_FILESYSTEM_CACHE_LIMIT;
}
