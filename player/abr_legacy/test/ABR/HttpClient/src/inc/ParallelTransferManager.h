/*
 * Copyright (c) 2014: Cisco Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from Cisco Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#ifndef __PARALLEL_TRANSFER_MANAGER__
#define __PARALLEL_TRANSFER_MANAGER__


#include "AsyncHandle.h"
#include "ThreadObject.h"
#include "WorkThread.h"
#include "Easy.h"
#include "Multi.h"

namespace abr {

class ParallelTransferManager : private ThreadObject<ParallelTransferManager>
{
public:
    /**
     * get the instance for the singleton class
     */
    static ParallelTransferManager &getInstance();

    /**
     * Thread function.
     */
    void operator()();
    /*
     * start the class thread
     */
    void start();
    // stop the class thread (ref counted)
    void stop();
    
    /**
     * Queues an asynchronous download request
     * @param handle Internal reference handle for the request
     */
    void startNewRequest(curl::AsyncHandle* handle);
    /**
     * Queues a request to call AbrAsyncHttpDataReceived with updated details
     * @param handle Internal reference handle for the request
     */
    void requestUpdate(curl::AsyncHandle* handle);
    /**
     * Queues a request to cancel this tranfer and call AbrAsyncTransferComplete
     * @param handle Internal reference handle for the request
     */
    void requestCancellation(curl::AsyncHandle* handle);
    /**
     * Queues a request to restart this transfer after pausing due to lack of memory
     * @param handle Internal reference handle for the request
     */
    void requestUnpause(curl::AsyncHandle* handle);
    /**
     * Queues a request to free some memory and call 
     * @param handle Internal reference handle for the request
     * @param type type of memory used for the data
     * @param objectData pointer and length of data to free
     */
    void requestTriggerFree(curl::AsyncHandle* handle, const OBJECT_TYPE type, ABR_HTTP_TRANSFER_PIECE objectData);
private:
 
    /// mutex for protecting the internal data
    mutable porting::mutex m_mutex;
    /// indicate if the thread is running. setting this parameter to 0 will stop the thread
    int m_threadRefCount;

    ParallelTransferManager();
    ~ParallelTransferManager();
  
    /**
     * Process the messages returned by multi (if any)
     * @param multiHandle Multi object being used for transfers
     */
    void processMultiMessages(curl::Multi &multiHandle);

    /**
     * handles adding a transfer to the multi 
     * @param multiHandle Multi object being used for transfers
     * @param[in] easyHandle The curl easy handle for the transfer
     */
    void handleStartCurlTransfer(curl::Multi& multiHandle, CURL *easyHandle);

    /**
     * called when curl download is complete, update the download status and notify the client
     * Can also be used to cancel the transfer, with code CURLE_ABORTED_BY_CALLBACK
     * @param multiHandle Multi object being used for transfers
     * @param[in] easyHandle The curl easy handle for the transfer
     * @param[in] code Code returned by curl for this transfer
     */
    void handleCurlDone(curl::Multi &multiHandle, CURL *easyHandle, const CURLcode code);

    /// helper function to check if thread is still alive
    bool isThreadAlive() const;

    /// useful to insert dummy operations into queue to be sure previous action has been fully process
    void addNopToQueue();
    
    /// task that needs to be performed on background thread
    struct actions {
        /// ref-counted handle
        curl::AsyncHandle* handle;
        /// type for free request
        OBJECT_TYPE type;
        /// data for free request
        ABR_HTTP_TRANSFER_PIECE objectData;
        /// curl handle for add, unpause or cancel request
        curl::Easy::Ptr easy;
        enum Op {
            ADD,    /// adds easy to multi handle, starting transfer request
            UPDATE, /// triggers call to AbrAsyncHttpDataReceived
            CANCEL, /// cancels transfer and removes from multi handle
            UNPAUSE,/// restarts a paused request
            FREE,   /// frees some data in background thread

            NOP = -1 /// does nothing, used to know that previous action in queue has been completed
        } op;

        actions()
            : handle(NULL)
            , op(NOP)
        {
        }
    };
    /// Threadsafe Queue for delivering actions to background thread 
    WorkQueue<actions> m_workQueue;

    /**
     * Handles actions received from work queue
     * @param a Action to perform
     * @param multiHandle Multi object being used for transfers
     * @param shuttingDown Flag indicating if new requests should be added or not
     * @returns true if a new request was added to the Multi
     */
    bool processAction(actions &a, curl::Multi& multiHandle, bool shuttingDown);
};

}

#endif
