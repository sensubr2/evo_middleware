/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef ASYNCTOSYNCCHUNKADAPTOR_H
#define ASYNCTOSYNCCHUNKADAPTOR_H

#include "ContentCommonTypes.h"
#include "HttpHandleWrapper.h"
#include "DownloadableSegment.h"
#include "Chunk.h"

namespace abr {

    struct DeliveryData : public Allocatable
    {
        ABR_CIRCULAR_BUFFER_ENTRY m_entry;
        Primitive<bool> m_allocatedMemory;
        Fragment m_fragment;
        bool m_subFragment;   /*!< True if the fragment in this DeliveryData is part of another fragment contained in another DeliveryData. In this case we don't want to release the actual data when this DeliveryData is deleted. */
        HttpHandleWrapper::Ptr m_handle;

        DeliveryData(const HttpHandleWrapper::Ptr& handle, const Fragment& fragment, bool sub_fragment);

        ~DeliveryData();

        void freeFragment();

        void freeCyclicObjectData(ABR_CIRCULAR_BUFFER_ENTRY  *circular_buffer_entry);

        ABR_CIRCULAR_BUFFER_ENTRY getCyclicObjectData();

        ABR_CIRCULAR_BUFFER_ENTRY getCyclicObjectDataWithoutPaddingData(unsigned long paddingDataLegth);
    };

    struct HttpCallbackAdaptor : public HttpDownloadCallback, public porting::noncopyable
    {
    private:
        porting::list<porting::shared_ptr<DeliveryData> > dataList;
        porting::mutex dataMutux;
    public:

        HttpCallbackAdaptor();

        ~HttpCallbackAdaptor();

        bool isEmpty();

        porting::shared_ptr<DeliveryData> addData(const HttpHandleWrapper::Ptr& handle, const Fragment& fragment, bool sub_fragment = false);

        // adaptor for memory free callback
        virtual void freeCyclicObjectData(ABR_CIRCULAR_BUFFER_ENTRY  *circular_buffer_entry);
    };


    /// Helper to switch from new Receiver to old Deliverer interfaces
    struct AsyncToSyncChunkAdaptor {

        static porting::shared_ptr<Chunk> makeChunk(const porting::shared_ptr<DownloadableSegment>& downloadableSegment,
            const ABR_STREAM_TYPE streamType,
            const HttpHandleWrapper::Ptr& handle,
            const Fragment& fragment,
            const Padding& padding,
            const unsigned int streamInfo);

        static porting::shared_ptr<DeliveryData> prepareBuffer(const HttpHandleWrapper::Ptr& handle, const Fragment& partialFragment, porting::shared_ptr<DownloadableSegment> segment);

    };
} // namespace abr

#endif // ASYNCTOSYNCCHUNKADAPTOR_H
