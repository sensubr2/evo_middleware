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
#ifndef __ABR_CIRCULARBUFFER_H__
#define __ABR_CIRCULARBUFFER_H__

#include "AbrCommon.h"

typedef abr_uint64_t ABR_DOWNLOAD_OBJECT_SIZE;

namespace abr {

class CircularBuffer {

public:

    /**
     * Constructor
     */
    CircularBuffer(const size_t memoryPoolSize);
    
    /**
     * Destructor
     */
    ~CircularBuffer();

    /** 
     * Accessors for m_currentDownloadExpectedSize
     */
    ABR_DOWNLOAD_OBJECT_SIZE getCurrentDownloadExpectedSize();
    void setCurrentDownloadExpectedSize(ABR_DOWNLOAD_OBJECT_SIZE size);

    /**
     * Access the underlying buffer
     */
    char *getBuffer();
    
    /**
     * Add some content to the buffer
     * @param ptr The content to be added
     * @param size the size in bytes of the content
     * @return A flag indicating that the contant was added successfully - only false if out-of-memory
     */
    bool addContent(const char *const ptr, const size_t contentSize);
        
    /**
     * Add some content to the buffer
     * @param ptr The content to be added
     * @param size the size in bytes of the content
     * @param[out] circularBufferEntry entry giving details of newly added data
     * @return A flag indicating that the contant was added successfully - only false if out-of-memory
     */
    bool addContentEx(const char *const ptr, const size_t contentSize, ABR_CIRCULAR_BUFFER_ENTRY &circularBufferEntry);
    
    /**
     * Free some content from the buffer
     * @param entry Circular buffer entry for the content to be freed
     * @return A flag indicating that the free operation was successful - false if the original allocation was 
     *         not the first allocation in the buffer (ie. it is expected that mem will be allocated and freed
     *         in a FIFO manner)
     */
    bool freeContent(const ABR_CIRCULAR_BUFFER_ENTRY &entry);
    
    /**
     * Reset the circular buffer
     */
    void reset();
    
    /**
     * Update the specified circular buffer entry to reflect the latest downloaded data
     * @param entry The circular buffer entry to be updated
     */
    void updateCircularBufferEntry(ABR_CIRCULAR_BUFFER_ENTRY &circularBufferEntry) const ;
    
    /**
     * Called to set a marker in the buffer where the current download starts from. This is used to construct
     * ABR_CIRCULAR_BUFFER_ENTRY entries as the download progresses
     * @param initialPadding Amount of padding at front of download before the aligned buffer starts
     */
    void initialiseDownloadPoint(size_t initialPadding = 0);
    
    /**
     * Determine if a given circular buffer entry is owned by this circular buffer
     * @param circularBufferEntry The entry we are interested in
     * @return A flag indicating if the specified entry is owned by this circular buffer
     */
    bool containsEntry(ABR_CIRCULAR_BUFFER_ENTRY &circularBufferEntry) const;
    
    /**
     * Determine if the specified data is owned by this circular buffer
     * @param objectData The data we are interested in
     * @return A flag indicating if the specified data is owned by this circular buffer
     */
    bool containsEntry(char *objectData) const;
    
    /**
     * Cancel any download that is currently in progress
     */
    void cancelDownloadInProgress();
    
    /**
     * Returns the number of bad allocations detected by this object.
     * If this value is non-zero during destruction, an error log message will be generated.
     * @param[in] resetCount If true, the counter is reset to zero in this function.
     */
    int getBadAllocationCount(const bool resetCount = false);

    /**
     * Called to indicate that the download was completed successfully.
     */
    void finaliseDownload();

    /**
     * Free the data associated with the currently downloading segment.
     */
    void freeCurrentDownload();
    /**
     * Return the maximum allocation size the buffer can support
     * @return the maximum allocation size the buffer can support
     */
    size_t getMaxAllocationSize() const;
private:

    /**
     * Determine if the buffer is in a wrapped state
     * @return true if the buffer is in a wrapped state
     */
    bool isWrapped() const;
    
    /**
     * @see {cancelDownloadInProgress} called from public functions once mutex obtained
     */
    void privateCancelDownloadInProgress();
    
    /**
     * @see {containsEntry} called from public functions once mutex obtained
     */
    bool privateContainsEntry(char *objectData) const;
    
    /// The underlying buffer
    char *m_pBuffer;
    
    /// The buffer size
    const size_t m_bufferSize;
    
    /// The allocation data step size in use
    /// This has to be a multiple of 16 for decryption
    /// And a multiple of 188 for segmentation of the content
    const size_t m_allocationStep;
    
    /// The list of allocations we have made in the buffer
    porting::list<size_t> m_allocations;
    
    /// The starting allocation point of the current download
    porting::auto_ptr<size_t> m_currentDownloadStartPoint;
    
    /// The expected size of the current download
    ABR_DOWNLOAD_OBJECT_SIZE m_currentDownloadExpectedSize;
    
    ///Number of "bad things" that happened to this object.
    int m_badAllocationCount;

    /// Identifier so multiple buffers can be distinguished
    porting::string m_idStr;

    /// Most recent amount of padding applied by initialiseDownloadPoint
    size_t m_currentDownloadPadding;
};

}   // namespace abr

#endif
