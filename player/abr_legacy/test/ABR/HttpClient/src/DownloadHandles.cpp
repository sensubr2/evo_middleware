/*
 * Copyright (c) 2011: NDS Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#include <set>
#include <list>

#include "DownloadHandles.h"

namespace abr {

namespace curl {


// A set to hold all the handles that may be created
static std::set<InternalHandle*> downloadHandles;
static abr::porting::mutex mutexHandles;

SyncHandle *handlesCreateHandle(const size_t memoryPoolSize) {
    
    abr::porting::mutex::scoped_lock l(mutexHandles);
    
    // Create the handle and insert into our handle set
    SyncHandle *h = new SyncHandle(memoryPoolSize);
    downloadHandles.insert(h);
    return h;
}

void handlesDestroyHandle(SyncHandle *h) {
    
    abr::porting::mutex::scoped_lock l(mutexHandles);
    
    // Find this handle, delete it and remove it from our handle set
    std::set<InternalHandle*>::iterator iter = downloadHandles.find(h);
    if (iter != downloadHandles.end()) {
        delete *iter;
        downloadHandles.erase(iter);
    } else {
        LOG_ERROR("handlesDestroyHandle: Unable to find the specified handle");
    }
}

SyncHandle *handlesFindHandle(char* objectData) {

    abr::porting::mutex::scoped_lock l(mutexHandles);
    
    SyncHandle *h = 0;
    std::set<InternalHandle*>::iterator iterEnd = downloadHandles.end();
    for (std::set<InternalHandle*>::iterator iterCurr = downloadHandles.begin(); iterCurr != iterEnd && !h; ++iterCurr) {
        SyncHandle* handle = GetFromInternal<SyncHandle>(*iterCurr);
        if (handle != NULL && (handle->m_circularBuffer.containsEntry(objectData) || handle->m_contiguousBuffer.containsEntry(objectData))) {
            h = handle;
        }
    }
    
    if (!h) {
        LOG_ERROR("handlesFindHandle: Unable to find handle related to objectData");
    }
    
    return h;
}

SyncHandle *handlesFindHandle(ABR_CIRCULAR_BUFFER_ENTRY &objectData) {

    abr::porting::mutex::scoped_lock l(mutexHandles);
    
    SyncHandle *h = 0;
    std::set<InternalHandle*>::iterator iterEnd = downloadHandles.end();
    for (std::set<InternalHandle*>::iterator iterCurr = downloadHandles.begin(); iterCurr != iterEnd && !h; ++iterCurr) {
        SyncHandle* handle = GetFromInternal<SyncHandle>(*iterCurr);
        if (handle != NULL && (handle->m_circularBuffer.containsEntry(objectData) || handle->m_contiguousBuffer.containsEntry(objectData))) {
            h = handle;
        }
    }
    
    if (!h) {
        LOG_ERROR("handlesFindHandle: Unable to find handle related to objectData");
    }
    
    return h;
}

}   // namespace curl

}   // namespace abr
