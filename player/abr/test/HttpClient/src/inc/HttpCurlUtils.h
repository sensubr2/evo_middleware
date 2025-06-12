/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef __HTTP_CURL_UTILS_H__
#define __HTTP_CURL_UTILS_H__

#include "HttpTypesBase.h"
#include "PortableObjects.h"

extern "C" {

// Typedef for the CURLOPT_WRITEFUNCTION
typedef size_t(*CurlWriteFunc)(char *ptr, size_t size, size_t nmemb, void *downloadHandle);

/**
 * Copy headers curl callback, copy the headers to the handle data structure.
 * Triggers headersComplete() InternalHandle callback if this is the last header.
 * @param[in] ptr headers data
 * @param[in] size size*nmemb is the size of the data retrieved
 * @param[in] nmemb size*nmemb is the size of the data retrieved
 * @param[in] downloadHandle The download handle (AsyncHandle pointer)
 */
size_t headersReceivedCallback(char *ptr, size_t size, size_t nmemb, void *downloadHandle);
/**
 * Copy headers curl callback, copy the headers to the handle data structure.
 * Triggers headersComplete() InternalHandle callback if this is the last header.
 * Unlike headersReceivedCallback(), this locks the InternalHandle mutex
 * @param[in] ptr headers data
 * @param[in] size size*nmemb is the size of the data retrieved
 * @param[in] nmemb size*nmemb is the size of the data retrieved
 * @param[in] downloadHandle The download handle (AsyncHandle pointer)
 */
size_t headersReceivedThreadedCallback(char *ptr, size_t size, size_t nmemb, void *downloadHandle);

/**
 * Create a basic curl request for download using easy. 
 * @param[in] objectURI URI for the request
 * @param[in] downloadHandle Private handle - the request details will be stored in this handle
 * @param[in] curlWriteFunc callback for the response data, can be null if we want headers only
 * @param[in] curlHeaderFunc callback for getting the headers, can be null if headers are not needed.
 * @param[in] userData user data that will be received with the callbacks
 */
void createBasicEasyGetRequest(const char *const objectURI, 
                                      ABR_HTTP_HANDLE downloadHandle, CurlWriteFunc curlWriteFunc, CurlWriteFunc curlHeaderFunc,
                                      void *userData) ;
/**
 * Helper function for finding an header stored in the InternalHandle
 * @param[in] downloadHandle the handle - should be InternalHandle
 * @param[in] responseHeader Header title for search (not including the ':' at the end
 * @param[out] responseValue Value of the header (if found)
 * @output true if the header was found and false if it was not found
 */
bool findHeader(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char ** const responseValue) ;

/**
 * Add a range header to the http request
 * @param[in] downloadHandle the handle - should be InternalHandle
 * @param[in] offset The offset from the beginning of the file.
 * @param[in] size size of data to request
 */
void setRequestRange(ABR_HTTP_HANDLE downloadHandle, abr::porting::uint64_t offset, abr::porting::uint64_t size);

/**
 * Set curl internal download buffer size
 * @param[in] downloadHandle the handle - should be InternalHandle
 * @param[in] size size of the buffer
 */
void setBufferSize(ABR_HTTP_HANDLE downloadHandle, unsigned long size);

/**
 * Helper function to issue a HEAD request for the given URL.
 * @param[in] The URL to request.
 * @return true if the response was successful
 */
bool issueHeadRequest(const char *const objectUrl);

}

#endif
