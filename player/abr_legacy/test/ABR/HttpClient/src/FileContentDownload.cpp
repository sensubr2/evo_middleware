/*
 * Copyright (c) 2012: NDS Limited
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

#include<fstream>
#include<vector>

#include "DownloadHandles.h"
#include "HttpContentDownload.h"

extern "C" {

/**
 * File load for object downloader
 */
ABR_DOWNLOAD_STATUS DoAbrLoadFileObject(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength) {
    using namespace abr::curl;
    ABR_DOWNLOAD_STATUS result = ABR_DOWNLOAD_OBJECT_NOT_FOUND;
    
    SyncHandle *h = GetFromHttpHandle<SyncHandle>(downloadHandle);
    if(h == NULL) {
        result = ABR_DOWNLOAD_BAD_HTTP_HANDLE;
    } else {
        // Open the file
        std::ifstream file(objectURI, std::ios::binary);
        if (file) {
            // seek to the end of the file to get its length
            file.seekg (0, std::ios::end);
            *objectDataLength = file.tellg();

            // Go back to the beginning
            file.seekg (0, std::ios::beg);

            // Use the memory allocated for the contiguous buffer
            *objectData = h->m_contiguousBuffer.getBuffer();

            // read data as a block:
            file.read (*objectData, *objectDataLength);

            // Close the file
            file.close();
            result = ABR_DOWNLOAD_COMPLETE;
        }
    }

    return result;
}

/**
 * File load for cyclic object downloader
 */
ABR_DOWNLOAD_STATUS DoAbrLoadFileCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, ABR_CIRCULAR_BUFFER_ENTRY* entry) {
    using namespace abr::curl;
    ABR_DOWNLOAD_STATUS result = ABR_DOWNLOAD_OBJECT_NOT_FOUND;
    
    SyncHandle *h = GetFromHttpHandle<SyncHandle>(downloadHandle);
    if(h == NULL) {
        result = ABR_DOWNLOAD_BAD_HTTP_HANDLE;
    } else {
        // Open the file
        std::ifstream file(objectURI, std::ios::binary);
        if (file) {
            // seek to the end of the file to get its length
            file.seekg (0, std::ios::end);
            unsigned int fileSize = file.tellg();

            // Go back to the beginning
            file.seekg (0, std::ios::beg);

            // read data as a block:
            std::vector<char> fileBuffer(fileSize);
            file.read(&fileBuffer[0], fileSize);

            // Setup the circular buffer entry
            h->m_circularBuffer.initialiseDownloadPoint();
            if (h->m_circularBuffer.addContent(&fileBuffer[0], fileSize)) {
                h->m_circularBuffer.updateCircularBufferEntry(*entry);
                h->m_circularBuffer.finaliseDownload();
                result = ABR_DOWNLOAD_COMPLETE;
            } else {
                h->m_circularBuffer.cancelDownloadInProgress();
                result = ABR_DOWNLOAD_INSUFFICIENT_MEMORY;
            }

            // Close the file
            file.close();
        }
    }

    return result;
}

} // Extern "C"
