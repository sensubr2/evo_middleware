//
// Copyright (c) 2014 Conviva. All rights reserved.
// CCL - Conviva Client Library
//

/// @file ccl_platform_if.h
/// @author Ali Lakhia <lakhia@conviva.com>
/// @author Alban Nicolas <anicolas@conviva.com>
/// @date July 2014

/// @defgroup PlatformInterface ccl_platform_if
/// @{
/// @brief Abstraction for system/platform utilities.
///
/// This structure has pointers to functions implemented at the
/// platform/OS abstraction layer to perform various low-level duties.<br>
/// These functions will be called by the Conviva library when needed.

#ifndef CCLPLATFORMIF_H
#define CCLPLATFORMIF_H

#include <stdint.h>

/// Constants for valid device types.
typedef enum {

    /// The device type is not known or does not fit any other category.
    CCL_DEVICE_TYPE_UNKNOWN = 0, // default when memset to 0.

    /// The device is a desktop/laptop computer.
    CCL_DEVICE_TYPE_DESKTOP,

    /// The device is a gaming console.
    CCL_DEVICE_TYPE_CONSOLE,

    /// The device is a set-top box.
    CCL_DEVICE_TYPE_SETTOP,

    /// The device is a mobile phone.
    CCL_DEVICE_TYPE_MOBILE,

    /// The device is a tablet.
    CCL_DEVICE_TYPE_TABLET,

    /// The device is a smart TV.
    CCL_DEVICE_TYPE_SMARTTV

} ccl_device_type_t;

#define CCL_MAX_PLATFORM_METADATA_LENGTH 128

/// Encapsulates platform-specific metadata to be reported to Conviva.
typedef struct ccl_platform_metadata {
    /// @brief Brand of the device.
    ///
    /// Ex: "iPhone", "Samsung SmartTV"
    char device_brand[CCL_MAX_PLATFORM_METADATA_LENGTH];

    /// @brief Manufacturer of the device.
    ///
    /// Ex: "Samsung", "Apple"
    char device_manufacturer[CCL_MAX_PLATFORM_METADATA_LENGTH];

    /// @brief Model of the device.
    ///
    /// Ex: "iPhone 6 Plus", "HTC One", "Roku 3", "Samsung SmartTV 2015"
    char device_model[CCL_MAX_PLATFORM_METADATA_LENGTH];

    /// @brief Type of the device. Case sensitive.
    ccl_device_type_t device_type;

    /// @brief Version of the device.
    ///
    /// Usually low-level information pertaining to the hardware.
    ///
    /// Ex: "DTP-BP-0869-34"
    char device_version[CCL_MAX_PLATFORM_METADATA_LENGTH];

    /// @brief Name of the main framework used by your application, if applicable.
    ///
    /// It can be the name of application framework itself, or the name of the player framework used for video playback.
    ///
    /// Ex: "AVFoundation", "OSMF"
    char framework_name[CCL_MAX_PLATFORM_METADATA_LENGTH];

    /// @brief Version of the framework used by your application, if applicable.
    ///
    /// Ex: "alpha12", "4.28.4433"
    char framework_version[CCL_MAX_PLATFORM_METADATA_LENGTH];

    /// @brief Name of the operating system used by the device, in uppercase.
    ///
    /// Ex: "WINDOWS", "LINUX", "IOS", "MAC", ANDROID".
    ///
    /// If unknown, an approximation can be used.
    ///
    /// Ex: "ROKU", "PLAYSTATION".
    char operating_system_name[CCL_MAX_PLATFORM_METADATA_LENGTH];

    /// @brief Version of the operating system used by the device.
    ///
    /// Ex: "10.10.1", "8.1", "T-INFOLINK2012-1012"
    char operating_system_version[CCL_MAX_PLATFORM_METADATA_LENGTH];

} ccl_platform_metadata_t;

/// @brief Callback function for use with timers.
typedef void (*ccl_timer_callback) (void *timer_data);

/// @brief Callback function to communicate HTTP responses back to Conviva.
/// @param http_data Opaque HTTP context to pass along.
/// @param status CCL_SUCCESS or CCL_ERROR.
/// @param response The HTTP response string.
/// @param response_length The length of the HTTP response string.
typedef void (*ccl_http_callback) (int status, void *http_data, const char *response, unsigned int response_length);

/// @brief Callback function to notify a local data to the ccl library.
/// @param status CCL_SUCCESS or CCL_ERROR.
/// @param data a client id string on CCL_SUCCESS, or an error string on CCL_ERROR.
/// @param length the length of the data or the error string.
typedef void (*ccl_load_callback) (int status, const char *data, unsigned int length);

/// @brief Callback function to notify a status of saving operation to the ccl library.
/// @param status CCL_SUCCESS or CCL_ERROR.
/// @param error an error string on CCL_ERROR,  NULL on CCL_SUCCESS.
/// @param length the length of the error string on CCL_ERROR, 0 on CCL_SUCCESS.
typedef void (*ccl_save_callback) (int status, const char *error, unsigned int length);

/// @brief Encapsulates function pointers for system utilities like logging, timers, locks, etc.
typedef struct {

    /// @brief Save data on local storage.
    ///
    /// @param data Data to be saved.
    /// @param length Length of the Data.
    /// @param func Callback function to notifiy the status of saving operation.
    ///
    /// @note Data will not exceed 1000 bytes.
    /// @note Data should be persisted for as long as possible, across application/device restarts.
    void (*save_data) (const char *data, unsigned int length, ccl_save_callback func);

    /// @brief Retrieve data from persistent storage.
    /// @param func Callback function to notifiy the data.
    ///
    /// @note The returned string will be freed by Conviva.
    void (*load_data) (ccl_load_callback func);

    /// @brief Send a request over the HTTP post method.
    ///
    /// The function should be a non-blocking call and return quickly.<br>
    /// The recommended timeout for the HTTP request should be enforced.<br>
    /// For HTTPS URLs, SSL must be supported.
    ///
    /// @param url URL of the HTTP resource to make the request to.
    /// @param content_type Content type to be used in HTTP headers.
    /// @param request Data to be sent for POST requests.
    /// @param request_length Length of the data to be sent for POST requests.
    /// @param timeout Recommended timeout for the HTTP request.<br>
    /// Cancel the request and callback Conviva with CCL_ERROR when timeout is reached.
    /// @param func Callback to communicate success status and HTTP response to Conviva.
    /// @param http_data Opaque HTTP context to pass along with the callback.
    void (*http_post_request) (const char *url, const char *content_type,
                               const char *request, unsigned int request_length,
                               unsigned int timeout,
                               ccl_http_callback func, void *http_data);

    /// @brief Log debugging messages to the console.
    ///
    /// @param message Message to be logged to the console.
    void (*console_log) (const char *message);

    /// @brief Fetch the current time since Unix epoch, in milliseconds.
    ///
    /// @returns Current time since Unix epoch, in milliseconds.
    uint64_t (*epoch_time_ms) (void);

    /// @brief Provide metadata specific to this platform.
    ///
    /// @param platform_metadata Pointer to ccl_platform_metadata_t to be fill in with relevant metadata.
    void (*get_platform_metadata) (ccl_platform_metadata_t *platform_metadata);

    /// @brief Create a new periodic timer.
    /// 
    /// @param func Function to be regularly invoked by the timer.
    /// @param timer_data Opaque data for the function.
    /// @param initial_time Initial delay before the timer is created. In milliseconds.
    /// @param interval Invoke the function every interval. In milliseconds.
    ///
    /// @return Timer handle for later use with ccl_platform_t::destroy_timer.
    void * (*create_timer) (ccl_timer_callback func, void *timer_data,
                            unsigned int initial_time, unsigned int interval);

    /// @brief Destroy an existing periodic timer.
    ///
    /// @param timer_handle Timer handle obtained via ccl_platform_t::create_timer.
    void (*destroy_timer) (void *timer_handle);

    /// @brief Generate a random number.
    ///
    /// @returns A random number.
    int (*rand) (void);

    /// @brief Initialize a mutex.
    ///
    /// @return New mutex.
    void * (*mutex_init) (void);

    /// @brief Lock a mutex.
    ///
    /// @param lock Mutex to be locked.
    void (*mutex_lock) (void *lock);

    /// @brief Unlock a mutex.
    ///
    /// @param lock Mutex to be unlocked.
    void (*mutex_unlock) (void *lock);

    /// @brief Destroy the mutex.
    ///
    /// @param lock Mutex to be destroyed.
    void (*mutex_destroy) (void *lock);

    /// @brief Initialize a read-write lock object. if the read/write lock doen't exist then use existing mutex lock
    ///
    /// @return New read-write lock object.
    void * (*rwlock_init) (void);

    /// @brief Lock a read-write lock object for reading. If it is not exist then use mutex lock
    ///
    /// @param rwlock Read-write lock object to be locked for reading.
    void (*rwlock_rdlock) (void *rwlock);

    /// @brief Lock a read-write lock object for writing. If it is not exist use existing mutex lock
    ///
    /// @param rwlock Read-write lock object to be locked for writing.
    void (*rwlock_wrlock) (void *rwlock);

    /// @brief Unlock a read-write lock object.
    ///
    /// @param rwlock Read-write lock object to be unlocked.
    void (*rwlock_unlock) (void *rwlock);

    /// @brief Destroy a read-write lock object.
    ///
    /// @param rwlock Read-write lock object to be destroyed.
    void (*rwlock_destroy) (void *rwlock);

    /// @brief Allocates memory for the specified size.
    ///
    /// @param mem_size Memory size to be allocated.
    ///
    /// @return Allocated memory pointer otherwise NULL
    void * (*mem_alloc) (size_t mem_size);

    /// @brief Frees the memory
    ///
    /// @param memory Memory pointer that needs to be freed
    void (*mem_free) (void *memory);

} ccl_platform_t;

#endif /* CCLPLATFORMIF_H */

/// @}
