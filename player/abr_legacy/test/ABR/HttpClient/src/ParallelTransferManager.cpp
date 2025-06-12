/*
 * Copyright (c) 2014: Cisco Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in Cisco Limited and
 * may not be used except in accordance with the terms of the license that you
 * have entered into with Cisco Limited. Use of this material without an express
 * license from Cisco Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#include "ParallelTransferManager.h"
#include "AbrCommon.h"

namespace abr {

using namespace abr::curl;

ParallelTransferManager::ParallelTransferManager() : m_threadRefCount(0) {
}

ParallelTransferManager::~ParallelTransferManager() {
    if(isThreadAlive()) {
        LOG_ERROR("ParallelTransferManager should have been stopped before destructor called");
        m_threadRefCount = 0;
        m_workQueue.interruptWait();
        ThreadObject<ParallelTransferManager>::join();
    }
}

ParallelTransferManager &ParallelTransferManager::getInstance() {
    static ParallelTransferManager instance;
    return instance;
}

void ParallelTransferManager::start() {
    porting::mutex::scoped_lock lock(m_mutex);

    if (m_threadRefCount == 0) {
        LOG_LOW("Starting ParallelTransferManager HTTP Thread");
        m_threadRefCount = 1;
        ThreadObject<ParallelTransferManager>::start(*this);   
    } else {
        ++m_threadRefCount;
    }
}

bool ParallelTransferManager::isThreadAlive() const {
    porting::mutex::scoped_lock lock(m_mutex);
    return m_threadRefCount != 0;
}

void ParallelTransferManager::addNopToQueue() {
    actions a;
    a.op = actions::NOP;
    m_workQueue.post(a);
}

void ParallelTransferManager::stop() {
    porting::mutex::scoped_lock lock(m_mutex);
    if (m_threadRefCount == 0) {
        LOG_LOW("Already stopped");
    } else if(m_threadRefCount > 1) {
        --m_threadRefCount;
        addNopToQueue(); // ensure that action taken off queue has been processed
        lock.unlock();
        // ensure we have no queued work for the caller by completing it all
        m_workQueue.waitUntilDrained();
    } else {
        m_threadRefCount = 0;
        addNopToQueue(); // force thread to wake up and see that it should exit
        lock.unlock();
        // need to do something to prevent destruction until stop completes? 
        LOG_LOW("Stopping ParallelTransferManager HTTP Thread");
        // interrupt thread
        m_workQueue.interruptWait();
        ThreadObject<ParallelTransferManager>::join();
    }
}

void ParallelTransferManager::startNewRequest(AsyncHandle* handle) {
    porting::mutex::scoped_lock lock(m_mutex);
    if(m_threadRefCount != 0) {
        actions a;
        LOG_LOW("Queuing new HTTP request: " + porting::lexical_cast<porting::string>(handle));
        a.op = actions::ADD;
        a.handle = handle;
        a.easy = handle->m_easy;
        a.handle->addRef();
        m_workQueue.post(a);
    } else {
        LOG_LOW("Ignored (thread stopping) new HTTP request: " + porting::lexical_cast<porting::string>(handle));
    }
}

void ParallelTransferManager::requestUpdate(AsyncHandle* handle) {
    porting::mutex::scoped_lock lock(m_mutex);
    if(m_threadRefCount != 0) {
        actions a;
        LOG_LOW("Queuing update action: " + porting::lexical_cast<porting::string>(handle));
        a.op = actions::UPDATE;
        a.handle = handle;
        a.easy = handle->m_easy;
        a.handle->addRef();
        m_workQueue.post(a);
    } else {
        LOG_LOW("Ignored (thread stopping) update action: " + porting::lexical_cast<porting::string>(handle));
    }
}

void ParallelTransferManager::requestCancellation(AsyncHandle* handle) {
    porting::mutex::scoped_lock lock(m_mutex);
    if(m_threadRefCount != 0) {
        actions a;
        LOG_LOW("Queuing cancel request: " + porting::lexical_cast<porting::string>(handle));
        a.op = actions::CANCEL;
        a.handle = handle;
        a.easy = handle->m_easy;
        a.handle->addRef();
        m_workQueue.post(a);
    } else {
        LOG_LOW("Ignored (thread stopping) cancel action: " + porting::lexical_cast<porting::string>(handle));
    }
}

void ParallelTransferManager::requestUnpause(AsyncHandle* handle) {
    porting::mutex::scoped_lock lock(m_mutex);
    if(m_threadRefCount != 0) {
        actions a;
        LOG_LOW("Queuing continue request: " + porting::lexical_cast<porting::string>(handle));
        a.op = actions::UNPAUSE;
        a.handle = handle;
        a.easy = handle->m_easy;
        a.handle->addRef();
        m_workQueue.post(a);
    } else {
        LOG_LOW("Ignored (thread stopping) continue action: " + porting::lexical_cast<porting::string>(handle));
    }
}

void ParallelTransferManager::requestTriggerFree(AsyncHandle* handle, const OBJECT_TYPE type, ABR_HTTP_TRANSFER_PIECE objectData) {
    porting::mutex::scoped_lock lock(m_mutex);
    if(m_threadRefCount != 0) {
        actions a;
        LOG_LOW("Queuing free request: " + porting::lexical_cast<porting::string>(handle));
        a.op = actions::FREE;
        a.handle = handle;
        a.type = type;
        a.objectData = objectData;
        a.handle->addRef();
        m_workQueue.post(a);
    } else {
        LOG_LOW("Ignored (thread stopping) free action: " + porting::lexical_cast<porting::string>(handle));
    }
}

bool ParallelTransferManager::processAction(actions &a, Multi& multiHandle, bool shuttingDown) {
    bool newTransfer = false;
    switch(a.op) {
    case actions::ADD:
        if(!shuttingDown) {
            LOG_LOW("Processing add request: " + porting::lexical_cast<porting::string>(a.handle));
            handleStartCurlTransfer(multiHandle, a.easy->getPrivateHandle());
            newTransfer = true;
        } else {
            // too late to add
            LOG_LOW("Ignoring (thread stopping) add request: " + porting::lexical_cast<porting::string>(a.handle));
        }
        break;
    case actions::CANCEL:
        LOG_LOW("Processing cancel request: " + porting::lexical_cast<porting::string>(a.handle));
        handleCurlDone(multiHandle, a.easy->getPrivateHandle(), CURLE_ABORTED_BY_CALLBACK);
        break;
    case actions::UPDATE:
        LOG_LOW("Processing update request: " + porting::lexical_cast<porting::string>(a.handle));
        a.handle->transferReportProgress();
        break;
    case actions::UNPAUSE:
        if(!shuttingDown) {
            LOG_LOW("Processing unpause request: " + porting::lexical_cast<porting::string>(a.handle));
            if(a.handle->transferContinuing()) {
                ::curl_easy_pause(a.easy->getPrivateHandle(), CURLPAUSE_CONT);
            }
        } else {
            LOG_LOW("Processing unpause request as cancellation: " + porting::lexical_cast<porting::string>(a.handle));
            handleCurlDone(multiHandle, a.easy->getPrivateHandle(), CURLE_ABORTED_BY_CALLBACK);
        }
        break;
    case actions::FREE:
        LOG_LOW("Processing free request: " + porting::lexical_cast<porting::string>(a.handle));
        a.handle->freeData(a.type, &a.objectData, true);
        break;
    case actions::NOP: // synchronisation action, no work to do
        break;
    }

    if(a.handle != NULL) {
        a.handle->removeRef();
    }
    return newTransfer;
}

void ParallelTransferManager::operator()() {

    bool endThread = false;
    int runningHandles = 0;
    Multi multiHandle;
    LOG_LOW("HTTP background thread running");

    while(!endThread) {
        runningHandles = multiHandle.perform();
        processMultiMessages(multiHandle);
        {
            // check if we should end
            endThread = !isThreadAlive();

            if(!endThread && runningHandles == 0) {
                // wait for new handle to arrive
                LOG_LOW("Waiting for new HTTP work");
                bool workAvailable = m_workQueue.waitForWork(abr::WorkQueue<actions>::NO_TIMEOUT);
                // check if we should end, may have changed after wait
                endThread = !isThreadAlive();

                if(!endThread && workAvailable) {
                    actions a;
                    while(m_workQueue.receive(a)) {
                        // take queued work and update requests
                        if(processAction(a, multiHandle, false)) {
                            ++runningHandles;
                        }
                    }
                }
            } else {
                if(!endThread) {
                    bool doWait = true; // normally need to wait for something happen on the curl sockets
                    actions a;
                    while(m_workQueue.receive(a)) {
                        // take queued work and update requests
                        if(processAction(a, multiHandle, false)) {
                            ++runningHandles;
                        }
                        // some actions should trigger a perform call as soon as possible
                        switch(a.op) {
                        case actions::ADD:
                        case actions::CANCEL:
                        case actions::UNPAUSE:
                            doWait = false;
                            break;
                        default:
                            break;
                        }
                    }

                    if(doWait) {
                        LOG_LOW("Waiting for HTTP activity");
                        // this wait blocks new requests being processed
                        if(multiHandle.waitForActivity(1000) == CURL_STATUS_ERROR) {
                            // no work to do, may as well wait for a while
                            m_workQueue.waitForWork(100);
                        }
                    }
                }
            }
        }
    }

    LOG_LOW("HTTP background thread stopping");
    {
        // drain remaining requests
        actions a;
        while(m_workQueue.receive(a)) {
            processAction(a, multiHandle, true);
        }
    }
    // final chance to complete requests
    if(runningHandles > 0) {
        runningHandles = multiHandle.perform();
        processMultiMessages(multiHandle);
    }
    if(runningHandles != 0) {
        LOG_WARNING("Active HTTP requests while we are shutting down");
    }
    LOG_LOW("HTTP background thread exited");
}

void ParallelTransferManager::processMultiMessages(Multi& multiHandle)
{
    CURLMsg *msg = 0;
    while((msg = multiHandle.getMsg()) != NULL) {
        if(msg->msg == CURLMSG_DONE) {
            LOG_LOW("HTTP request complete");
            handleCurlDone(multiHandle, msg->easy_handle, msg->data.result);
        }
    }
}

void ParallelTransferManager::handleStartCurlTransfer(Multi& multiHandle, CURL *easyHandle) {

    InternalHandle* h = NULL;
    ::curl_easy_getinfo(easyHandle, CURLINFO_PRIVATE, &h);
    
    multiHandle.add(h->m_easy);
    h->addRef();
}

void ParallelTransferManager::handleCurlDone(Multi& multiHandle, CURL *easyHandle, const CURLcode code) {

    InternalHandle* h = NULL;
    ::curl_easy_getinfo(easyHandle, CURLINFO_PRIVATE, &h);
    
    multiHandle.remove(easyHandle);

    h->transferComplete(code);
    h->removeRef();
}

} // namespace abr
