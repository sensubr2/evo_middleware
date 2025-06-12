/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef ASYNCBRIDGECALLBACK_H
#define ASYNCBRIDGECALLBACK_H

#include "AbrCommon.h"
#include "ConsumerCallback.h"
#include "SyncContextFactory.h"
#include "SyncContext.h"

#include "DeliveryMode.h"
#include "DeliveryPosition.h"

namespace abr {

class AsyncBridgeCallbacks : public ReceiverCallback, public PreprocessorCallback
{
private:
    // no sync preprocessing allowed!
    virtual int preProcessChunk(ABR_CIRCULAR_BUFFER_ENTRY *const chunk, ABR_PREPROCESS_INFO *preProcessInfo) { return PREPROCESSING_NO_CALLBACK; }
protected:
    virtual ~AsyncBridgeCallbacks() {}
public:
    /**
     * @see SyncContextFactory::newContext()
     */
    virtual SyncContext newContext() = 0;
    
    /**
     * @see SyncContextFactory::nullContext()
     */
    virtual SyncContext nullContext() = 0;

    /**
     * Callback to the application to find out which action to take on index
     * retrieval errors.
     * @param abrStatus A status describing the index retrieval error.
     */
    virtual RETRIEVAL_ERROR_ACTION handleIndexingRetrievalError(const ABR_STATUS abrStatus) = 0;

    /**
     * Triggers asynchronous graceful stop, moving to an Idle or SeekableIdle state
     * @param seekable true if seek is allowed
     * @param usePendingSeek true if any pending seek must be used when it goes to the idle state.
     *                       Otherwise any pending seek will be cleared.
     */
    virtual void goToIdleState(bool seekable = true, bool usePendingSeek = true) = 0;

    /**
     * A mechanism to check what type of deliverer is currently being used
     * @return true if currently using an unpaced deliverer
     */
    virtual bool delivererIsUnpaced() = 0;

    /**
     * This is called from the protocols in order for all the listeners 
     * to change their delivery mode
     * @param[in] newDeliveryMode is the new delivery mode 
     */
    virtual void changeDeliveryMode(const ABR_DELIVERY_MODE newDeliveryMode) = 0;

    virtual DeliveryPositionStorageInterface* getDeliveryPositionStorageInterface() = 0;

};

} // namespace abr

#endif // ASYNCBRIDGECALLBACK_H
