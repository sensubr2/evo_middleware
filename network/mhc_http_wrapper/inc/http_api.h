 /*
Copyright (c) NDS Limited 2005

PROPRIETARY & CONFIDENTIAL

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/


#ifndef _HTTP_API_H_
#define _HTTP_API_H_

#include "system_common.h"
#include <sys/types.h>


/**
 * @defgroup HTTP_API HTTP_API : HTTP client API
 *
 * The HTTP component is a set of functions allowing retrieving data from
 * and sending data to a remote server using the HTTP protocol.
 * The component takes care of establishing the connection with the
 * server and prepares the proper HTTP headers according to options
 * specified by the caller.
 *
 * It also handles proxy use, redirection and HTTP authentication, as
 * well as chunk-encoded transfers. Cookies are handled, on a per session
 * basis, or in a more permanent way (in which case the caller has to
 * store them somewhere and provide them before starting a transfer).
 *
 * Some additional functions allow converting strings to HTTP URL.
 *
 * The versions of the protocol handled by the component are : 1.0
 * and 1.1
 *
    @par Example Code
    @par
    @code

    SYSTEM_STATUS status;
    HTTP_API_Handle_t *handle;

    // Initialize the interface
    status = HTTP_API_Init();
    // Check that status is ok

    // Create a session
    handle = HTTP_API_SessionCreate();
    // Check that handle is not NULL

    // Set various options
    status = HTTP_API_Setopt(handle, HTTP_API_OPT_URL, "http://www.example.com");
    // Check that status is ok
    status = HTTP_API_Setopt(handle, HTTP_API_OPT_WRITEFUNCTION, my_write_cb);
    // Check that status is ok
    // etc.

    // Perform transfer. Data is received through callback set with HTTP_API_OPT_WRITEFUNCTION.
    status = HTTP_API_Perform(handle);
    // Check that status is ok

    // Destroy the session
    HTTP_API_SessionDestroy(handle);

    // Terminate the interface
    status = HTTP_API_Term();

    @endcode

    @par Example Code Basic GET request
    @par
    @code

    SYSTEM_STATUS status = HTTP_API_E_OK;
    HTTP_API_Handle_t *handle = NULL;
    struct HTTP_API_Slist *list = NULL;
    long http_code = 0;


    // Initialize the interface
    status = HTTP_API_Init();
    // Check that status is ok


    // Create a session
    handle = HTTP_API_SessionCreate();
    // Check that handle is not NULL


    // Set the url you want to request
    status = HTTP_API_Setopt(handle, HTTP_API_OPT_URL, "http://www.example.com");
    // Check that status is ok

    //Set the write callback that will be called each time a buffer of the wanted data has been retrieved.
    //The data in the buffer provided by this callback are valid till the callback returns.
    status = HTTP_API_Setopt(handle, HTTP_API_OPT_WRITEFUNCTION, my_write_cb);
    // Check that status is ok
    // Give some user data you may want to have when the write cb is called.
    status = HTTP_API_Setopt(handle, HTTP_API_OPT_WRITEDATA, my_user_data);
    // Check that status is ok

    //Set the security value
    //Here force a clear request.
    status = HTTP_API_Setopt(handle, HTTP_API_OPT_SECURITY_MODE, HTTP_API_SECURITY_MODE_CLEAR_SCHEME);
    // Check that status is ok

    // If you are interested in the http headers, you can register a header cb.
    // It will be called each time a http header has been retrieved.
    // The buffer that contains the received header will be valid until the callback returns.
    status = HTTP_API_Setopt(handle, HTTP_API_OPT_HEADERFUNCTION, my_header_cb);
    // Check that status is ok
    // Give some user data you may want to have when the header cb is called.
    status = HTTP_API_Setopt(handle, HTTP_API_OPT_WRITEHEADER, my_user_data);
    // Check that status is ok

    // If you want to set a timeout after which the transfer will end even if it is still running.
    //The default value is 60 seconds.
    status = HTTP_API_Setopt(handle, HTTP_API_OPT_TIMEOUT, time_in_sec);
    // Check that status is ok

    //If you want to add some http headers
    //Note that mandatory http headers are filled by the HTTP library.
    //If you add a http header that is already set by the library, your header will override the default one.
    headersList = HTTP_API_SlistAppend(headersList,
                                       header);
    // Check that headersList is not NULL.
    status = HTTP_API_Setopt(handle, HTTP_API_OPT_HTTPHEADER, headersList);
    // Check that status is ok

    //If you want to track the progression of the transfer.
    status = HTTP_API_Setopt(handle, HTTP_API_OPT_PROGRESSFUNCTION, my_progress_cb);
    // Check that status is ok
    // Give some user data you may want to have when the progress cb is called.
    status = HTTP_API_Setopt(handle, HTTP_API_OPT_PROGRESSDATA, my_user_data);
    // Check that status is ok
    //If you use the progress callback.
    status = HTTP_API_Setopt(handle, HTTP_API_OPT_NOPROGRESS, 0);
    // Check that status is ok

    //If you want to specify a port.
    status = HTTP_API_Setopt(handle, HTTP_API_OPT_PORT, port);
    // Check that status is ok

    //If you want to perform a HEAD request.
    status = HTTP_API_Setopt(handle, HTTP_API_OPT_NOBODY, 1);
    // Check that status is ok

    //If you want to perform a POST request.
    status = HTTP_API_Setopt(handle, HTTP_API_OPT_POST, 1);
    // Check that status is ok
    status = HTTP_API_Setopt(handle, HTTP_API_OPT_POSTFIELDS, pointer_to_post_buffer);
    // Check that status is ok
    status = HTTP_API_Setopt(handle, HTTP_API_OPT_POSTFIELDSIZE, size of the post buffer content);
    // Check that status is ok

    //If you want to make a ssl request. This is just a use case among many.
    status = HTTP_API_Setopt(handle, HTTP_API_OPT_SSLVERSION,HTTP_API_SSLVERSION_TLSV1);
    // Check that status is ok
    status = HTTP_API_Setopt(handle, HTTP_API_OPT_CAINFO, ssl_cainfo);
    // Check that status is ok
    status = HTTP_API_Setopt(handle, HTTP_API_OPT_SSL_CIPHER_LIST,ssl_cipher_list);
    // Check that status is ok
    //If you dont want to verify the host identity
    status = HTTP_API_Setopt(handle, HTTP_API_OPT_SSL_VERIFYHOST, 0);
    // Check that status is ok
    //If you dont want to verify the peer identity
    status = HTTP_API_Setopt(handle, HTTP_API_OPT_SSL_VERIFYPEER, 0);
    // Check that status is ok


    // Perform transfer.
    status = HTTP_API_Perform(handle);
    // Check that status is ok


    //If you have registered callbacks, they will be called now and until the download ends.
    //Here you will get this call (among others):
    // nb_data_received = my_write_cb(pointer_to_buffer_containing_a_part_of_the_data,size_of_an_item, nb_items, my_user_data);
    // nb_data_received should be the value size_of_an_item * nb_items
    // Your body callback (aka write cb) should be something like :
    // int my_write_cb(pointer_to_buffer_containing_a_part_of_the_data,size_of_an_item, nb_items, my_user_data)
    // {
    //    //Copy of the data in pointer_to_buffer_containing_a_part_of_the_data into your buffer here
    //
    //    return size_of_an_item * nb_items;
    // }


    //Dont forget to free the HeaderList if you have added one.
    HTTP_API_SlistFreeAll(headersList);


    //If you want to retrieve info on the download, once it is finished. For instance the http status code.
    status = HTTP_API_GetInfo(handle,HTTP_API_INFO_RESPONSE_CODE, &http_code)
    // Check that status is ok


    // Destroy the session
    HTTP_API_SessionDestroy(handle);


    // Terminate the interface
    status = HTTP_API_Term();

    @endcode

 */




/** @addtogroup HTTP_API
  *  @{
  */

/*! @brief  HTTP ID */
#define HTTP_API_ID       (0)

/*! @brief  HTTP info definition */
#define _HTTP_INFO(e)   \
        SYSTEM_MAKE_COMPONENT_STATUS(\
                                HTTP_COMP_ID,\
                                HTTP_API_ID,\
                                SEVERITY_NONE,\
                                (e))
/*! @brief  HTTP warning definition */
#define _HTTP_WARNING(e)        \
        SYSTEM_MAKE_COMPONENT_STATUS(\
                                HTTP_COMP_ID,\
                                HTTP_API_ID,\
                                SEVERITY_WARNING,\
                                (e))
/*! @brief  HTTP fatal error definition */
#define _HTTP_FATAL(e)  \
        SYSTEM_MAKE_COMPONENT_STATUS(\
                                HTTP_COMP_ID,\
                                HTTP_API_ID,\
                                SEVERITY_FATAL,\
                                (e))

/*!
 * @brief
 *  Define an HTTP handle that has to be used as input to the component functions
 */
typedef void HTTP_API_Handle_t;


/*!
 * @brief
 * These are values are to be used to activate/deactivate trigger for write cb.
 *
 * @see
 *  HTTP_API_TriggerWriteCallback()
 */
#define HTTP_API_DEACTIVATE_TRIGGER     (0)
#define HTTP_API_ACTIVATE_TRIGGER       (1)


/*!
 * @brief
 * The maximum amount of data that can be passed to the write callback
 * is defined by the define HTTP_API_MAX_WRITE_SIZE.
 */
#define HTTP_API_MAX_WRITE_SIZE    (16384)

/*!
 * @brief
 *  Callback called by the component as soon as there is data received that needs to be saved.
 * The callback function will be passed as much data as possible in all invokes, but the client
 * cannot possibly make any assumptions. It may be one byte, it may be thousands.
 * The maximum amount of data that can be passed to the write callback is defined by the define HTTP_API_MAX_WRITE_SIZE.
 * @param[in]  buffer     Contains data received that needs to be saved
 * @param[in]  size       Size of an item
 * @param[in]  nitems     Number of items
 * @param[in]  outstream  This argument is set with the #HTTP_API_OPT_WRITEDATA option.
 * @return     number     The number of bytes actually taken care of.
 * If that amount differs from the amount passed to your function, it'll signal
 * an error to the library and it will abort the transfer and return HTTP_API_WRITE_ERROR.
 * @see
 *  #HTTP_API_OPT_WRITEFUNCTION, #HTTP_API_OPT_WRITEDATA, HTTP_API_Setopt()
 */
typedef size_t(*HTTP_API_WriteCallback_t) (char *buffer, size_t size, size_t nitems, void *outstream);

/*!
 * @brief
 * This is a return code for the read callback that, when returned, will
 * signal the component to immediately abort the current transfer.
 */
#define HTTP_API_READFUNC_ABORT     (0x10000000)


/*!
 * @brief
 * This is a return code for the read callback that, when returned, will
 * signal the component to pause the current transfer.
 */
#define HTTP_API_READFUNC_PAUSE     (0x10000001)

/*!
 * @brief
 *  Callback called by the component as soon as it needs to read data in order to send it to the peer.
 * The function must return the actual number of bytes that the client stored in that memory area.
 * Returning 0 will signal end-of-file to the component and cause it to stop the current transfer.
 * @param[in]  buffer    Should be filled by the client
 * @param[in]  size      Size of an item
 * @param[in]  nitems    Number of items
 * @param[in]  instream  This argument is set with the #HTTP_API_OPT_READDATA option.
 * @return     number    Actual number of bytes that the client stored in.
 * @see
 *  #HTTP_API_OPT_PROGRESSFUNCTION, #HTTP_API_OPT_PROGRESSDATA,
 *  HTTP_API_Setopt()
 */
typedef size_t(*HTTP_API_ReadCallback_t) (char *buffer, size_t size, size_t nitems, void *instream);

/*!
 * @brief
 *  Callback called during transfer to indicate its progression
 * @param[in]  clientp  user data specified by the #HTTP_API_OPT_PROGRESSDATA option
 * @param[in]  dltotal double value indicating the total data to download
 * @param[in]  dlnow   double value indicating the data downloaded by now
 * @param[in]  ultotal double value indicating the total data to upload
 * @param[in]  ulnow   double value indicating the data uploaded by now
 * @return     number  Returning a non-zero value from this callback will cause HTTP
 *                     to abort the transfer and return HTTP_API_E_ABORTED_BY_CALLBACK
 * @see
 *  #HTTP_API_OPT_PROGRESSFUNCTION, #HTTP_API_OPT_PROGRESSDATA,
 *  HTTP_API_Setopt()
 */
typedef int (*HTTP_API_ProgressCallback_t) (void *clientp, double dltotal, double dlnow, double ultotal, double ulnow);

/*!
 * @brief
 *  Enumeration defining the error codes for the ioctl functions
 */
typedef enum HTTP_API_IoctlError_t
{
    HTTP_API_IOE_OK = 0,        /*!< @brief I/O operation successful        */
    HTTP_API_IOE_UNKNOWNCMD,    /*!< @brief command was unknown to callback */
    HTTP_API_IOE_FAILRESTART,   /*!< @brief failed to restart the read      */
    HTTP_API_IOE_LAST           /*!< @brief never used                      */
} HTTP_API_IoctlError_t;

/*!
 * @brief
 *  Enumeration defining the commands for the ioctl functions
 */
typedef enum HTTP_API_IoctlCommands_t
{
    HTTP_API_IOCMD_NOP,         /*!< @brief no operation */
    HTTP_API_IOCMD_RESTARTREAD, /*!< @brief restart the read stream from start */
    HTTP_API_IOCMD_LAST         /*!< @brief never used */
} HTTP_API_IoctlCommands_t;

/*!
 * @brief
 *  Prototype of the generic ioctl functions
 * @param[in]  handle  the session handle
 * @param[in]  cmd the ioctl command (right now only #HTTP_API_IOCMD_RESTARTREAD)
 * @param[in]  clientp the user data specified by the #HTTP_API_OPT_IOCTLDATA option
 * @retval     #HTTP_API_IOE_OK     I/O operation successful
 * @retval     #HTTP_API_IOE_UNKNOWNCMD command was unknown to callback
 * @retval     #HTTP_API_IOE_FAILRESTART    failed to restart the read
 * @see
 *  #HTTP_API_OPT_IOCTLFUNCTION, #HTTP_API_OPT_IOCTLDATA,
 *  HTTP_API_Setopt()
 */
typedef HTTP_API_IoctlError_t(*HTTP_API_IoctlCallback_t) (HTTP_API_Handle_t * handle, int cmd, void *clientp);

/*
 *  Definition of the different error codes.
 */
#define HTTP_API_E_OK                      (_HTTP_INFO(0))    /*!< @brief Success */
#define HTTP_API_E_INTERNAL_ERROR          (_HTTP_FATAL(1))   /*!< @brief Internal error */
#define HTTP_API_E_UNSUPPORTED_PROTOCOL    (_HTTP_FATAL(2))   /*!< @brief Unsupported protocol */
#define HTTP_API_E_FAILED_INIT             (_HTTP_FATAL(3))   /*!< @brief Initialization failed */
#define HTTP_API_E_URL_MALFORMAT           (_HTTP_FATAL(4))   /*!< @brief URL using bad/illegal format or missing URL */
#define HTTP_API_E_COULDNT_RESOLVE_PROXY   (_HTTP_FATAL(5))   /*!< @brief Couldn't resolve proxy name */
#define HTTP_API_E_COULDNT_RESOLVE_HOST    (_HTTP_FATAL(6))   /*!< @brief Couldn't resolve host name */
#define HTTP_API_E_COULDNT_CONNECT         (_HTTP_FATAL(7))   /*!< @brief Couldn't connect to server */
#define HTTP_API_E_PARTIAL_FILE            (_HTTP_FATAL(8))   /*!< @brief Transferred a partial file */
#define HTTP_API_E_HTTP_RETURNED_ERROR     (_HTTP_FATAL(9))   /*!< @brief HTTP response code said error */
#define HTTP_API_E_WRITE_ERROR             (_HTTP_FATAL(10))  /*!< @brief Failed writing received data */
#define HTTP_API_E_READ_ERROR              (_HTTP_FATAL(11))  /*!< @brief Failed to open/read local data */
#define HTTP_API_E_OUT_OF_MEMORY           (_HTTP_FATAL(12))  /*!< @brief Out of memory */
#define HTTP_API_E_OPERATION_TIMEOUTED     (_HTTP_FATAL(13))  /*!< @brief A timeout time was reached */
#define HTTP_API_E_HTTP_RANGE_ERROR        (_HTTP_FATAL(14))  /*!< @brief A range was requested but the server did not deliver it */
#define HTTP_API_E_HTTP_POST_ERROR         (_HTTP_FATAL(15))  /*!< @brief Internal problem setting up the POST */
#define HTTP_API_E_BAD_DOWNLOAD_RESUME     (_HTTP_FATAL(16))  /*!< @brief Couldn't resume download */
#define HTTP_API_E_FILE_COULDNT_READ_FILE  (_HTTP_FATAL(17))  /*!< @brief Couldn't read a file:// file */
#define HTTP_API_E_ABORTED_BY_CALLBACK     (_HTTP_FATAL(18))  /*!< @brief The operation was aborted by an application callback */
#define HTTP_API_E_BAD_FUNCTION_ARGUMENT   (_HTTP_FATAL(19))  /*!< @brief An HTTP function was given a bad argument */
#define HTTP_API_E_TOO_MANY_REDIRECTS      (_HTTP_FATAL(20))  /*!< @brief Catch endless re-direct loops */
#define HTTP_API_E_GOT_NOTHING             (_HTTP_FATAL(21))  /*!< @brief Server returned nothing (no headers, no data) */
#define HTTP_API_E_SEND_ERROR              (_HTTP_FATAL(22))  /*!< @brief Failed sending network data */
#define HTTP_API_E_RECV_ERROR              (_HTTP_FATAL(23))  /*!< @brief Failure in receiving network data */
#define HTTP_API_E_BAD_CONTENT_ENCODING    (_HTTP_FATAL(24))  /*!< @brief Unrecognized transfer encoding */
#define HTTP_API_E_FILESIZE_EXCEEDED       (_HTTP_FATAL(25))  /*!< @brief Maximum file size exceeded */
#define HTTP_API_E_SEND_FAIL_REWIND        (_HTTP_FATAL(26))  /*!< @brief Sending the data requires a rewind that failed */
#define HTTP_API_E_LOGIN_DENIED            (_HTTP_FATAL(27))  /*!< @brief User, password or similar was not accepted and we failed to login */

/* SSL related errors */
#define HTTP_API_E_SSL_CONNECT_ERROR       (_HTTP_FATAL(28))  /*!< @brief SSL connection failure */
#define HTTP_API_E_SSL_ENGINE_NOTFOUND     (_HTTP_FATAL(29))  /*!< @brief SSL crypto engine not found */
#define HTTP_API_E_SSL_ENGINE_SETFAILED    (_HTTP_FATAL(30))  /*!< @brief Can not set SSL crypto engine as default */
#define HTTP_API_E_SSL_ENGINE_INITFAILED   (_HTTP_FATAL(31))  /*!< @brief Failed to initialise ENGINE */
#define HTTP_API_E_SSL_SHUTDOWN_FAILED     (_HTTP_FATAL(32))  /*!< @brief Failed to shut down the SSL connection */
#define HTTP_API_E_USE_SSL_FAILED          (_HTTP_FATAL(33))  /*!< @brief Requested FTP SSL level failed */

/* SSL certificate related errors */
#define HTTP_API_E_SSL_CIPHER              (_HTTP_FATAL(34))  /*!< @brief Couldn't use specified cipher */
#define HTTP_API_E_SSL_CACERT              (_HTTP_FATAL(35))  /*!< @brief Problem with the CA cert (path?) */
#define HTTP_API_E_SSL_CERTPROBLEM         (_HTTP_FATAL(36))  /*!< @brief Problem with the local certificate */
#define HTTP_API_E_SSL_CACERT_BADFILE      (_HTTP_FATAL(37))  /*!< @brief Could not load CACERT file, missing or wrong format */
#define HTTP_API_E_SSL_ISSUER_ERROR        (_HTTP_FATAL(38))  /*!< @brief Issuer check failed */
#define HTTP_API_E_SSL_CRL_BADFILE         (_HTTP_FATAL(39))  /*!< @brief Could not load CRL file, missing or wrong format */

#define HTTP_API_E_LastValue               (_HTTP_FATAL(40))  /*!< @brief Never used */


/*!
 * @brief
 *  Enumeration defining the different proxy types
 */
typedef enum HTTP_API_ProxyType_t
{
    HTTP_API_PROXY_NONE = 0,    /*!< @brief Never used */
    HTTP_API_PROXY_HTTP = 1,    /*!< @brief HTTP proxy */
    HTTP_API_PROXY_SOCKS4 = 4,  /*!< @brief SOCKS4 proxy */
    HTTP_API_PROXY_SOCKS5 = 5,  /*!< @brief SOCKS5 proxy */
    HTTP_API_PROXY_LAST = 6     /*!< @brief Never used */
} HTTP_API_ProxyType_t;


/*
 *  Constants defining the HTTP authentication\n
 */
#define HTTP_API_AUTH_NONE         (0)               /*!< @brief No authentication */
#define HTTP_API_AUTH_BASIC        (((uint32_t)1)<<0)            /*!< @brief Basic authentication (default) */
#define HTTP_API_AUTH_DIGEST       (((uint32_t)1)<<1)            /*!< @brief Digest authentication */
#define HTTP_API_AUTH_ANY          ~0                /*!< @brief All types set */
#define HTTP_API_AUTH_ANYSAFE (~HTTP_API_AUTH_BASIC) /*!< @brief All safe types set */

#define HTTP_API_AUTH_NDS_DIGEST   (((uint32_t)1)<<4)            /*!< @brief NDS Digest authentication */

/* These are the values allowed for the HTTP_API_OPT_IPRESOLVE option. If a host
   name resolves addresses using more than one IP protocol version, this
   option shall be handled to force HTTP to use a specific IP version.
   Note: pay attention these values must be equal to the corresponding values CURL_IPRESOLVE_* in curl.h  */
#define HTTP_API_IPRESOLVE_WHATEVER 0 /* default, resolves addresses to all IP
                                   versions that your system allows */
#define HTTP_API_IPRESOLVE_V4       1 /* resolve to ipv4 addresses */
#define HTTP_API_IPRESOLVE_V6       2 /* resolve to ipv6 addresses */

/*! @brief
 *  Buffer to receive error messages must be at least
 *  HTTP_API_ERROR_SIZE bytes large
 */
#define HTTP_API_ERROR_SIZE     (256)

/*!
 * @brief
 *  Enumeration used in the #HTTP_API_OPT_HTTP_VERSION option
 */
typedef enum HTTP_API_Version_t
{
    HTTP_API_VERSION_NONE,      /*!< @brief setting this means we don't care,
                                   and that we'd like the library to choose
                                   the best possible for the caller */
    HTTP_API_VERSION_1_0,       /*!< @brief please use HTTP 1.0 in the request */
    HTTP_API_VERSION_1_1,       /*!< @brief please use HTTP 1.1 in the request */

    HTTP_API_VERSION_LAST       /*!< @brief *ILLEGAL* http version */
} HTTP_API_Version_t;

/*!
 * @brief
 *  Enumeration used in the #HTTP_API_OPT_SSLVERSION option
 */
typedef enum HTTP_API_SSLVersion_t
{
    HTTP_API_SSLVERSION_DEFAULT,/*!< @brief use SSL DEFAULT */
    HTTP_API_SSLVERSION_TLSV1,  /*!< @brief use TLSv1 */
    HTTP_API_SSLVERSION_SSLV2,  /*!< @brief use SSLv2 */
    HTTP_API_SSLVERSION_SSLV3,  /*!< @brief use SSLv3 */

    // Added by taking from 7.34.0
    HTTP_API_SSLVERSION_TLSv1_0,
    HTTP_API_SSLVERSION_TLSv1_1,
    HTTP_API_SSLVERSION_TLSv1_2,

    HTTP_API_SSLVERSION_LAST    /*!< @brief *ILLEGAL* SSL version */
} HTTP_API_SSLVersion_t;

/*!
 * @brief
 *  Enumeration passed to the #HTTP_API_OPT_TIMECONDITION option
 */
typedef enum HTTP_API_Timecond_t
{
    HTTP_API_TIMECOND_NONE = 0,     /*!< @brief never used */
    HTTP_API_TIMECOND_IFMODSINCE,   /*!< @brief for condition If-Modified-Since */
    HTTP_API_TIMECOND_IFUNMODSINCE, /*!< @brief for condition If-Unmodified-Since */
    HTTP_API_TIMECOND_LASTMOD,      /*!< @brief for condition Last-Modified */
    HTTP_API_TIMECOND_LAST          /*!< @brief never used */
} HTTP_API_Timecond_t;

/*!
 * @brief
 *  Enumeration defining the security mode that are allowed in the option SECURITY_MODE.
 *  Note that SSL is a protocol in a different layer not impacted by the security mode used.
 *
 * @see
 *  HTTP_API_Setopt()
 */
typedef enum _HTTP_API_SECURITY_MODE_t
{
    HTTP_API_SECURITY_MODE_NONE = 0,               /*!< @brief never used */
    HTTP_API_SECURITY_MODE_CLEAR_SCHEME,           /*!< @brief No security will be applied at HTTP level. (This option does not concern SSL) */
    HTTP_API_SECURITY_MODE_DRM_SCHEME,             /*!< @brief Security mode DRM_SCHEME, meaning SAC will be used for HTTP transactions */
    HTTP_API_SECURITY_MODE_CA_SCHEME,              /*!< @brief Security mode CA_SCHEME, meaning SAC will be used for HTTP transactions */
    HTTP_API_SECURITY_MODE_URI_DRIVEN_SCHEME,      /*!< @brief Security mode URI_DRIVEN_SCHEME, meaning SAC will be used for HTTP transactions */
    HTTP_API_SECURITY_MODE_DIGEST_SRP_SCHEME,      /*!< @brief Security mode DIGEST_SRP_SCHEME, NDS_DIGEST will be used for HTTP transactions */
    HTTP_API_SECURITY_MODE_LAST                    /*!< @brief never used */
} HTTP_API_SECURITY_MODE_t;

/*!
 * @brief
 *  Enumeration defining the Form mode that are allowed in the HTTP_API_Formadd().
 *
 * @see
 *  HTTP_API_Formadd()
 */
typedef enum _HTTP_API_FORM_t
{
    HTTP_API_FORM_NOTHING = 0,               /*!< @brief never used */
    HTTP_API_FORM_COPYNAME,
    HTTP_API_FORM_PTRNAME,
    HTTP_API_FORM_NAMELENGTH,
    HTTP_API_FORM_COPYCONTENTS,
    HTTP_API_FORM_PTRCONTENTS,
    HTTP_API_FORM_CONTENTSLENGTH,
    HTTP_API_FORM_FILECONTENT,
    HTTP_API_FORM_ARRAY,
    HTTP_API_FORM_OBSOLETE,
    HTTP_API_FORM_FILE,
    HTTP_API_FORM_BUFFER,
    HTTP_API_FORM_BUFFERPTR,
    HTTP_API_FORM_BUFFERLENGTH,
    HTTP_API_FORM_CONTENTTYPE,
    HTTP_API_FORM_CONTENTHEADER,
    HTTP_API_FORM_FILENAME,
    HTTP_API_FORM_END,
    HTTP_API_FORM_OBSOLETE2,
    HTTP_API_FORM_STREAM,
    HTTP_API_FORM_LAST                    /*!< @brief never used */
} HTTP_API_FORM_t;

/*!
 * @brief
 *  Enumeration defining the Form add error mode that are returned from the HTTP_API_Formadd().
 *
 * @see
 *  HTTP_API_Formadd()
 */
typedef enum {
  HTTP_API_E_FORMADD_OK, /* first, no error */

  HTTP_API_E_FORMADD_MEMORY,
  HTTP_API_E_FORMADD_OPTION_TWICE,
  HTTP_API_E_FORMADD_NULL,
  HTTP_API_E_FORMADD_UNKNOWN_OPTION,
  HTTP_API_E_FORMADD_INCOMPLETE,
  HTTP_API_E_FORMADD_ILLEGAL_ARRAY,
  HTTP_API_E_FORMADD_DISABLED, /* libcurl was built with this disabled */

  HTTP_API_E_FORMADD_LAST /* last */
} HTTP_API_FORMcode;

/*!
 * @brief
 *  Linked list structure for various options passed to HTTP_API_Setopt()
 */
typedef struct HTTP_API_Slist
{
    char *data;                     /*!< @brief Pointer to data */
    struct HTTP_API_Slist *next;    /*!< @brief Pointer to next element */
} HTTP_API_Slist_t;

typedef struct HTTP_API_Httppost {
  struct HTTP_API_Httppost *next;       /* next entry in the list */
  char *name;                       /* pointer to allocated name */
  long namelength;                  /* length of name length */
  char *contents;                   /* pointer to allocated data contents */
  long contentslength;              /* length of contents field */
  char *buffer;                     /* pointer to allocated buffer contents */
  long bufferlength;                /* length of buffer field */
  char *contenttype;                /* Content-Type */
  struct HTTP_API_Slist *contentheader; /* list of extra headers for this form */
  struct HTTP_API_Httppost *more;       /* if one field name has more than one
                                       file, this link should link to following
                                       files */
  long flags;                       /* as defined below */
#define HTTPPOST_FILENAME (1<<0)    /* specified content is a file name */
#define HTTPPOST_READFILE (1<<1)    /* specified content is a file name */
#define HTTPPOST_PTRNAME (1<<2)     /* name is only stored pointer
                                       do not free in formfree */
#define HTTPPOST_PTRCONTENTS (1<<3) /* contents is only stored pointer
                                       do not free in formfree */
#define HTTPPOST_BUFFER (1<<4)      /* upload file from buffer */
#define HTTPPOST_PTRBUFFER (1<<5)   /* upload file from pointer contents */
#define HTTPPOST_CALLBACK (1<<6)    /* upload file contents by using the
                                       regular read callback to get the data
                                       and pass the given pointer as custom
                                       pointer */

  char *showfilename;               /* The file name to show. If not set, the
                                       actual file name will be used (if this
                                       is a file part) */
  void *userp;                      /* custom pointer used for
                                       HTTPPOST_CALLBACK posts */
} HTTP_API_Httppost_t;


/*!
 * @brief
 *  Enumeration defining the different options for HTTP_API_Setopt()
 *
 * @see
 *  HTTP_API_Setopt()
 */
typedef enum HTTP_API_Option_t
{
    HTTP_API_OPT_NONE = 0,          /*!< @brief Never used */
    HTTP_API_OPT_AUTOREFERER,       /*!< @brief We want the referer field set automatically when following locations */
    HTTP_API_OPT_BUFFERSIZE,        /*!< @brief Instruct HTTP to use a smaller receive buffer */
    HTTP_API_OPT_CONNECTTIMEOUT,    /*!< @brief Set the value of the timeout for establishing TCP connections in seconds */
    HTTP_API_OPT_COOKIE,            /*!< @brief Set cookie in request */
    HTTP_API_OPT_COOKIEFILE,        /*!< @brief Point to a file to read the initial cookies from */
    HTTP_API_OPT_COOKIEJAR,         /*!< @brief Specify which file name to write all known cookies in after completed
     operation */

    HTTP_API_OPT_COOKIESESSION,     /*!< @brief Mark this as start of a cookie session */

    HTTP_API_OPT_COOKIELIST,        /*!< @brief Feed cookies into cookie engine */
    HTTP_API_OPT_ENCODING,          /*!< @brief Set the Accept-Encoding string */
    HTTP_API_OPT_ERRORBUFFER,       /*!< @brief Set buffer to receive error messages in */
    HTTP_API_OPT_FAILONERROR,       /*!< @brief Don't output the >=400 error code HTML-page */

    HTTP_API_OPT_FILETIME,          /*!< @brief Get the date of the requested document */

    HTTP_API_OPT_FOLLOWLOCATION,    /*!< @brief Follow any Location: header  */
    HTTP_API_OPT_HEADERFUNCTION,    /*!< @brief Pass callback function that will be called to store headers */
    HTTP_API_OPT_HTTPAUTH,          /*!< @brief Set authentications methods */
    HTTP_API_OPT_HTTPGET,           /*!< @brief Set this to force the HTTP request to get back to GET */
    HTTP_API_OPT_HTTPHEADER,        /*!< @brief Pass a linked list of headers */
    HTTP_API_OPT_HTTP_VERSION,      /*!< @brief Specify which HTTP version to use */
    HTTP_API_OPT_IGNORE_CONTENT_LENGTH, /*!< @brief Ignore Content-Length */
    HTTP_API_OPT_INFILESIZE,        /*!< @brief If HTTP_API_OPT_READDATA is used to pass a file, specify file size (long) */
    HTTP_API_OPT_INFILESIZE_LARGE,  /*!< @brief Same as HTTP_API_OPT_INFILESIZE with an off_t */
    HTTP_API_OPT_INTERFACE,         /*!< @brief Set the interface string to use as outgoing network interface */
    HTTP_API_OPT_IOCTLDATA,         /*!< @brief User data passed to ioctl callback */
    HTTP_API_OPT_IOCTLFUNCTION,     /*!< @brief ioctl callback called when something special I/O-related needs to be done */
    HTTP_API_OPT_LOW_SPEED_LIMIT,   /*!< @brief Set the download low speed limit below which HTTP will return error in B/s*/
    HTTP_API_OPT_LOW_SPEED_TIME,    /*!< @brief Set the period of time during which HTTP will check the low speed limit in seconds */
    HTTP_API_OPT_MAXFILESIZE,       /*!< @brief Set this option to limit the size of a file that will be downloaded (long) */
    HTTP_API_OPT_MAXFILESIZE_LARGE, /*!< @brief Same as HTTP_API_OPT_MAXFILESIZE with an off_t */
    HTTP_API_OPT_MAXREDIRS,         /*!< @brief Maximum number of http redirects to follow */
    HTTP_API_OPT_NOBODY,            /*!< @brief Use HEAD to get http document */
    HTTP_API_OPT_PORT,              /*!< @brief Port number to connect to */
    HTTP_API_OPT_POST,              /*!< @brief HTTP POST method, if this option is set, POSTFIELD and POSTFIELDSIZE must be set */
    HTTP_API_OPT_POSTFIELDS,        /*!< @brief POST input fields */
    HTTP_API_OPT_POSTFIELDSIZE,     /*!< @brief Size of the POST input data (long) */
    HTTP_API_OPT_POSTFIELDSIZE_LARGE,  /*!< @brief Same as HTTP_API_OPT_POSTFIELDSIZE, with an off_t */
    HTTP_API_OPT_PRIVATE,           /*!< @brief User data */
    HTTP_API_OPT_PROGRESSDATA,      /*!< @brief User data for progress callback */
    HTTP_API_OPT_PROGRESSFUNCTION,  /*!< @brief Progress callback */
    HTTP_API_OPT_PROXY,             /*!< @brief Name of proxy to use */
    HTTP_API_OPT_PROXYAUTH,         /*!< @brief Set proxy authentication methods */
    HTTP_API_OPT_PROXYPORT,         /*!< @brief Port of the proxy */
    HTTP_API_OPT_PROXYTYPE,         /*!< @brief Specify type of proxy */
    HTTP_API_OPT_PROXYUSERPWD,      /*!< @brief "name:password" to use with proxy */
    HTTP_API_OPT_RANGE,             /*!< @brief Range to get, specified as an ASCII string */
    HTTP_API_OPT_READDATA,          /*!< @brief User data for read callback */
    HTTP_API_OPT_READFUNCTION,      /*!< @brief Read callback */
    HTTP_API_OPT_REFERER,           /*!< @brief Set the referer page */
    HTTP_API_OPT_RESUME_FROM,       /*!< @brief Set the continuation offset (off_t) */
    HTTP_API_OPT_RESUME_FROM_LARGE, /*!< @brief Same as HTTP_API_OPT_RESUME_FROM with an xoff_t */
    HTTP_API_OPT_TIMECONDITION,     /*!< @brief What kind of HTTP time condition to use */
    HTTP_API_OPT_TIMEVALUE,         /*!< @brief Time to use with time condition */
    HTTP_API_OPT_UNRESTRICTED_AUTH, /*!< @brief Continue to send authentication (user+password) when following locations, even when hostname changed */
    HTTP_API_OPT_UPLOAD,            /*!< @brief Tells the library to prepare for an upload, means using the PUT request unless you specify otherwise */
    HTTP_API_OPT_URL,               /*!< @brief Set the url */
    HTTP_API_OPT_USERAGENT,         /*!< @brief Set the User-Agent string */
    HTTP_API_OPT_USERPWD,           /*!< @brief "name:password" to use when fetching */
    HTTP_API_OPT_WRITEDATA,         /*!< @brief User data for write callback */
    HTTP_API_OPT_WRITEFUNCTION,     /*!< @brief Write callback, called when data is received */
    HTTP_API_OPT_WRITEHEADER,       /*!< @brief User data for headers callback */
    HTTP_API_OPT_CAINFO,            /*!< @brief The CApath or CAfile used to validate the peer certificate */
    HTTP_API_OPT_SSLVERSION,        /*!< @brief Specify what version to use */
    HTTP_API_OPT_SSL_VERIFYHOST,    /*!< @brief Set if we should verify the Common name from the peer certificate in ssl handshake */
    HTTP_API_OPT_SSL_CIPHER_LIST,   /*!< @brief Specify which SSL ciphers to use */
    HTTP_API_OPT_TIMEOUT,           /*!< @brief Maximum time in seconds that the transfer is allowed to take */
    HTTP_API_OPT_SSL_VERIFYPEER,    /*!< @brief Set if we should verify the peer certificate in ssl handshake */
    HTTP_API_OPT_DEBUGFUNCTION,     /*!< @brief Specify a function to get libcurl traces */
    HTTP_API_OPT_VERBOSE,           /*!< @brief Enable libcurl traces */
    HTTP_API_OPT_TCP_KEEPALIVE,     /*!< @brief Enable TCP keepalive on socket */
    HTTP_API_OPT_NOPROGRESS,        /*!< @brief Shut off the progress meter */
    HTTP_API_OPT_SECURITY_MODE,     /*!< @brief Set the security mode to HTTP_API_SECURITY_MODE_t. If not used, default value is read from config file. */
    HTTP_API_OPT_FRESH_CONNECT,     /*!< @brief Use a new tcp connection. */
    HTTP_API_OPT_FORBID_REUSE,      /*!< @brief Close the tcp connection at the end of the transfer. */

    /* For precompiled binary compatibility, add option s to the end */
    HTTP_API_OPT_CONNECTTIMEOUT_MS, /*!< @brief Set the value of the timeout for establishing TCP connections in milliseconds */
    HTTP_API_OPT_DOWNLOAD_BUFFER,   /*!< @brief Set download buffer */
    HTTP_API_OPT_DOWNLOAD_BUFFERSIZE,  /*!< @brief Set download buffer size */
    HTTP_API_OPT_TIMEOUT_MS,        /*!< @brief Maximum time in milliseconds that the transfer is allowed to take */
    HTTP_API_OPT_DELETE,            /*!< @brief delete request */
    HTTP_API_OPT_IPRESOLVE,          /*!< @brief Set this option to one of the HTTP_API_IPRESOLVE_* defines (see above) to
        tell HTTP to resolve names to those IP versions only. This only has effect on systems with support for more than one, i.e IPv4 _and_ IPv6. */
    HTTP_API_OPT_BODY_BUFFER,       /*!< @brief Sets a buffer in which the body of GET request will be copied. */
    HTTP_API_OPT_BODY_BUFFER_SIZE,  /*!< @brief Body buffer size, which is the length of the requested file. Generally, a HEAD request is sent to get the content-length before setting this option */
    HTTP_API_OPT_CAPATH,            /*!< @brief The CApath used to validate the peer certificate */
    HTTP_API_OPT_HTTPPOST,
    HTTP_API_OPT_CONNECTONLY,       /*!< @bried Stop when connected to target server */
    HTTP_API_OPT_MAX_RECV_SPEED_LARGE,  /*!< @brief When receiving data faster than CURLOPT_MAX_RECV_SPEED_LARGE bytes per second the transfer is throttled.. */
    HTTP_API_OPT_LASTVALUE          /*!< @brief Never used */

} HTTP_API_Option_t;

/*!
 * @brief
 *  Enumeration used in the HTTP_API_GetInfo() function
 */
typedef enum HTTP_API_Info_t
{
    HTTP_API_INFO_NONE = 0,                 /*!< @brief Never used */
    HTTP_API_INFO_EFFECTIVE_URL,            /*!< @brief Last used effective URL */
    HTTP_API_INFO_HEADER_SIZE,              /*!< @brief Total size in bytes of all the headers received */
    HTTP_API_INFO_FILETIME,                 /*!< @brief Remote time of the retrieved document (in number of seconds since 1 jan 1970 in the GMT/UTC time zone).  */
    HTTP_API_INFO_CONTENT_LENGTH_DOWNLOAD,  /*!< @brief Content-length of the download */
    HTTP_API_INFO_CONTENT_LENGTH_UPLOAD,    /*!< @brief Specified size of the upload */
    HTTP_API_INFO_CONTENT_TYPE,             /*!< @brief Content-type of the downloaded object */
    HTTP_API_INFO_REDIRECT_COUNT,           /*!< @brief Total number of redirections that were actually followed */
    HTTP_API_INFO_PRIVATE,                  /*!< @brief User data : pointer to the private data associated with the session handle */
    HTTP_API_INFO_HTTPAUTH_AVAIL,           /*!< @brief Authentication method(s) available */
    HTTP_API_INFO_PROXYAUTH_AVAIL,          /*!< @brief Authentication method(s) available for proxy authentication */
    HTTP_API_INFO_OS_ERRNO,                 /*!< @brief Errno variable from a connect failure */
    HTTP_API_INFO_COOKIELIST,               /*!< @brief Linked-list of all cookies  */
    HTTP_API_INFO_RESPONSE_CODE,            /*!< @brief Last http response code sent by server */
    HTTP_API_INFO_AUTHENTICATION_RESPONSE,  /*!< @brief Last authentication response sent to the server */
    HTTP_API_INFO_CURLINFO_REDIRECT_URL,    /*!< @brief Redirect URL */
    HTTP_API_INFO_LASTVALUE                 /*!< @brief Never used */
} HTTP_API_Info_t;


/*!
 * @brief
 *  Prototype of the debug callback used to obtain libcurl's traces, and type
 *  associated with it to represent the kind of data it sends.
 */

typedef enum {
  HTTP_API_DEBUG_INFO_TEXT = 0,
  HTTP_API_DEBUG_INFO_HEADER_IN,    /* Incoming headers */
  HTTP_API_DEBUG_INFO_HEADER_OUT,   /* Outgoing headers */
  HTTP_API_DEBUG_INFO_DATA_IN,      /* Incoming data */
  HTTP_API_DEBUG_INFO_DATA_OUT,     /* Outgoing data */
  HTTP_API_DEBUG_INFO_SSL_DATA_IN,  /* Incoming ssl data */
  HTTP_API_DEBUG_INFO_SSL_DATA_OUT, /* Outgoing ssl data */
  HTTP_API_DEBUG_INFO_END
} HTTP_API_DebugInfoType_t;

/*!
 * @brief
 *  HTTP_API_DebugCallback_t function prototipe.
 */
typedef int (*HTTP_API_DebugCallback_t) (HTTP_API_Handle_t *handle, HTTP_API_DebugInfoType_t type, char *info, size_t size, void *userData);




/*
 * These are the functions provided by the HTTP component.\n
 * They permit transfering data to and from a remote server using the
 * HTTP protocol.
 * Except a few multi-purpose functions, they all work using a session
 * handle as input parameter.\n
 * The basic work flow of the HTTP functions is as follows :
 * @li create a session handle (HTTP_API_SessionCreate())
 * @li specify options for the upcoming transfer (HTTP_API_Setopt())
 * @li call the synchronous transfer function (HTTP_API_Perform())
 * @li eventually reset the whole options specified (HTTP_API_Reset()),
 * specify new options and restart a transfer
 * @li release the handle (HTTP_API_SessionDestroy())
 *
 * Function are not guaranteed to be thread safe on a given session handle.\n
 * Ideally, each thread in a multiple threads environment should use
 * its own handle.
 *
 * Before any component's function can be called, the initialization
 * function of the component shall have been called (HTTP_API_Init()).
 *
 *
 */


/**  @brief Initializes the interface
  *  @retval  #HTTP_API_E_OK           Initialization succeeded
  *  @retval  #HTTP_API_E_FAILED_INIT  Initialization failed
  *
  *  Initializes the interface.
  */
SYSTEM_STATUS HTTP_API_Init(void);

/**  @brief Terminates the interface
  *  @retval  #HTTP_API_E_OK Termination succeeded
  *
  *  Terminates the interface and frees all resources.
  */
SYSTEM_STATUS HTTP_API_Term(void);



/*!
 * @brief
 *  Creates a session handle and initializes it with default values
 * @retval  NULL    the creation has failed
 * @retval  !NULL   a new handle
 * @pre     HTTP_API_Init() must have been called before.
 * @see
 *  HTTP_API_SessionDestroy()
 *
 *  A new session handle is created. It must be released at one time
 *  using the HTTP_API_SessionDestroy() function.\n
 *  The returned handle can be used for more than one transfer.
 */
extern HTTP_API_Handle_t *HTTP_API_SessionCreate(void);

/*!
 * @brief
 *      Releases a session handle
 * @param[in]  handle  a session handle allocated by HTTP_API_SessionCreate()
 * @see
 *      HTTP_API_SessionCreate()
 * @pre Session handle must have been created with HTTP_API_SessionCreate.
 *
 *      This function must be the last function to call for an HTTP session.\n
 *      It is the counter part of the HTTP_API_SessionCreate() function and must be
 *      called with the same handle as input that HTTP_API_SessionCreate() has
 *      returned. If an invalid handle is passed, it is silently ignored.\n
 *      This will effectively close all connections this handle has used and
 *      possibly has kept open until now. Don't call this function if you
 *      intend to transfer more files.
 *      When you've called this, you can safely remove all the strings you've
 *      previously told the HTTP component to use, as it won't use them
 *      anymore now.
 */
extern void HTTP_API_SessionDestroy(HTTP_API_Handle_t * handle);

/*!
 * @brief
 *  Allows the caller to specify options to a session handle
 * @param[in]  handle  a session handle
 * @param[in]  option  the option's identifier the caller wishes to specify
 * @param[in]  ...     option's parameter
 * @retval     #HTTP_API_E_OK  the option was set properly
 * @retval     #HTTP_API_E_OUT_OF_MEMORY out of memory
 *
 * @see
 *  HTTP_API_SessionCreate(), HTTP_API_Reset(), HTTP_API_GetInfo()
 *
 * @par Description
 *  HTTP_API_Setopt() is used to tell component how to behave.
 *  By using the appropriate options to HTTP_API_Setopt(), a client
 *  can change the component's behaviour.
 *  All options are set with the option followed by a parameter.
 *  That parameter can be a long, a function pointer, an object pointer
 *  or an xoff_t, depending on what the specific option expects.\n
 *  A client can only set one option in each function call.
 *  A typical application uses many HTTP_API_Setopt() calls in the
 *  setup phase.\n
 *  \n
 *  Options set with this function call are valid for all forthcoming
 *  transfers performed using this handle. The options are not in any
 *  way reset between transfers, so if a client want subsequent
 *  transfers with different options, it must change them between the
 *  transfers. It can optionally reset all options back to internal
 *  default with HTTP_API_Reset().\n
 *  \n
 *  Strings passed to the component as 'char *' arguments will not be
 *  copied by the component. Instead the client should keep them
 *  available until the component no longer needs them.
 *  Failing to do so will cause very odd behavior.
 *  The component will need them until the client calls
 *  HTTP_API_SessionDestroy() or it sets the same option again to use a
 *  different pointer.\n
 *  \n
 *  The handle is the return value from an HTTP_API_SessionCreate() call.
 *
 * @par Options
 *  The following paragraph describes all available HTTP component
 *  options (ie. the option parameter).
 *  These options can be classified in several categories :
 *  @li HTTP options
 *  @li Protocol options
 *  @li Callback options
 *  @li Network options
 *  @li Names and passwords options (authentication)
 *  @li Error options
 *  @li Connection options
 *  @li Miscellaneous options.
 *
 *  @par HTTP options
 *      - @b HTTP_API_OPT_AUTOREFERER \n
 *          Pass a non-zero parameter to enable this.
 *          When enabled, the component will automatically set
 *          the "Referer:" field in requests where it follows
 *          a "Location:" redirect
 *      - @b HTTP_API_OPT_ENCODING \n
 *          Sets the contents of the "Accept-Encoding:" header
 *          sent in an HTTP request, and enables decoding of a
 *          response when a "Content-Encoding:" header is received.
 *          Three encodings are supported:
 *              @li identity, which does nothing,
 *              @li deflate which requests the server to
 *              compress its response using the zlib
 *              algorithm,
 *              @li gzip which requests the gzip algorithm.\n
 *          If a zero-length string is set, then an
 *          "Accept-Encoding: header containing all supported
 *          encodings is sent.
 *          This is a request, not an order ; the server may or
 *          may not do it. This option must be set (to any
 *          non-NULL value) or else any unsolicited encoding
 *          done by the server is ignored.
 *      - @b HTTP_API_OPT_FOLLOWLOCATION \n
 *          A non-zero parameter tells the component to follow any
 *          "Location:" header that the server sends as part of an
 *          HTTP header.\n
 *          This means that the component will re-send the same
 *          request on the new location and follow new "Location:"
 *          headers all the way until no more such headers are
 *          returned.
 *          #HTTP_API_OPT_MAXREDIRS can be used to limit the number
 *          of redirects the component will follow.
 *      - @b HTTP_API_OPT_UNRESTRICTED_AUTH \n
 *          A non-zero parameter tells the component it can
 *          continue to send authentication (user+password) when
 *          following locations, even when hostname changed.\n
 *          This option is meaningful only when setting
 *          #HTTP_API_OPT_FOLLOWLOCATION.
 *      - @b HTTP_API_OPT_MAXREDIRS \n
 *          Pass a long. The set number will be the redirection
 *          limit. If that many redirections have been followed,
 *          the next redirect will cause an error
 *          (#HTTP_API_E_TOO_MANY_REDIRECTS).\n
 *          This option only makes sense if the
 *          #HTTP_API_OPT_FOLLOWLOCATION is used at the same time.
 *          Setting the limit to 0 will make the component
 *          refuse any redirect.
 *          Set it to -1 for an infinite number of redirects
 *          (which is the default)
 *      - @b HTTP_API_OPT_POST \n
 *          A non-zero parameter tells the component to do a
 *          regular HTTP post. This will also make the component
 *          use the a
 *          "Content-Type: application/x-www-form-urlencoded"
 *          header.\n
 *          Use the #HTTP_API_OPT_POSTFIELDS option to specify what
 *          data to post and #HTTP_API_OPT_POSTFIELDSIZE to set the
 *          data size.\n
 *          Optionally, the client can provide data to POST
 *          using the #HTTP_API_OPT_READFUNCTION and
 *          #HTTP_API_OPT_READDATA options but then the client
 *          must make sure to not set #HTTP_API_OPT_POSTFIELDS to
 *          anything but NULL. When providing data with a
 *          callback, the client must transmit it using chunked
 *          transfer-encoding or the client must set the size of
 *          the data with the #HTTP_API_OPT_POSTFIELDSIZE option.\n
 *          The client can override the default POST
 *          "Content-Type:" header by setting its own with
 *          #HTTP_API_OPT_HTTPHEADER.\n
 *          Using POST with HTTP 1.1 implies the use of a
 *          "Expect: 100-continue" header.
 *          The client can disable this header with
 *          #HTTP_API_OPT_HTTPHEADER as usual.\n
 *          If the client uses POST to a HTTP 1.1 server,
 *          the client can send data without knowing the size
 *          before starting the POST if the client uses
 *          chunked encoding. The client enables this by adding
 *          a header like "Transfer-Encoding: chunked" with
 *          #HTTP_API_OPT_HTTPHEADER. With HTTP 1.0 or without
 *          chunked transfer, the client must specify the size in
 *          the request.\n
 *          When setting #HTTP_API_OPT_POST to a non-zero value,
 *          it will automatically set #HTTP_API_OPT_NOBODY to 0.\n
 *          If the client issues a POST request and then wants
 *          to make a HEAD or GET using the same re-used handle,
 *          the client must explicitly sets the new request type
 *          using #HTTP_API_OPT_NOBODY or #HTTP_API_OPT_HTTPGET or
 *          similar.
 *      - @b HTTP_API_OPT_POSTFIELDS \n
 *          Pass a char * as parameter, which should be the
 *          full data to post in an HTTP POST operation.
 *          The client must make sure that the data is formatted
 *          the way it wants the server to receive it.
 *          The component will not convert or encode it for the
 *          client. Most web servers will assume this data to
 *          be url-encoded.
 *          This POST is a normal
 *          "application/x-www-form-urlencoded" kind (and the
 *          component will set that "Content-Type" by default
 *          when this option is used), which is the most commonly
 *          used one by HTML forms.
 *          See also the #HTTP_API_OPT_POST.
 *          Using #HTTP_API_OPT_POSTFIELDS implies #HTTP_API_OPT_POST.
 *          Using POST with HTTP 1.1 implies the use of a
 *          "Expect: 100-continue" header. The client can disable
 *          this header with #HTTP_API_OPT_HTTPHEADER as usual.
 *      - @b HTTP_API_OPT_POSTFIELDSIZE \n
 *          If the client want to post data to the server without
 *          letting the component do a strlen() to measure the
 *          data size, this option must be used. When this option
 *          is used the client can post fully binary data, which
 *          otherwise is likely to fail. If this size is set
 *          to -1, the component will use strlen() to get the
 *          size.
 *      - @b HTTP_API_OPT_POSTFIELDSIZE_LARGE \n
 *          Pass an xoff_t as parameter. Use this to set the size
 *          of the HTTP_API_OPT_POSTFIELDS data to prevent the
 *          component from doing strlen() on the data to figure
 *          out the size.
 *          This is the large file version of the
 *          #HTTP_API_OPT_POSTFIELDSIZE option.
 *      - @b HTTP_API_OPT_REFERER \n
 *          Pass a pointer to a zero terminated string as
 *          parameter. It will be used to set the "Referer:"
 *          header in the http request sent to the remote server.
 *          This can be used to fool servers or scripts.
 *          The client can also set any custom header with
 *          #HTTP_API_OPT_HTTPHEADER.
 *      - @b HTTP_API_OPT_USERAGENT \n
 *          Pass a pointer to a zero terminated string as
 *          parameter. It will be used to set the "User-Agent:"
 *          header in the http request sent to the remote server.
 *          This can be used to fool servers or scripts.
 *          The client can also set any custom header with
 *          #HTTP_API_OPT_HTTPHEADER.
 *      - @b HTTP_API_OPT_HTTPHEADER \n
 *          Pass a pointer to a linked list of HTTP headers to
 *          pass to the server in your HTTP request.
 *          The linked list should be a fully valid list of
 *          struct #HTTP_API_Slist structs properly filled in.
 *          Use HTTP_API_SlistAppend() to create the list and
 *          HTTP_API_SlistFreeAll() to clean up an entire list.
 *          If the client adds a header that is otherwise
 *          generated and used by the component internally, the
 *          added one will be used instead.
 *          If the client adds a header with no contents as in
 *          "Accept:" (no data on the right side of the colon),
 *          the internally used header will get disabled. Thus,
 *          using this option the client can add new headers,
 *          replace internal headers and remove internal headers.
 *          To add a header with no contents, make the contents
 *          be two quotes: "". The headers included in the linked
 *          list must not be CRLF-terminated, because the
 *          component adds CRLF after each header item. Failure
 *          to comply with this will result in strange bugs
 *          because the server will most likely ignore part of the
 *          headers you specified.
 *          The first line in a request (containing the method,
 *          usually a GET or POST) is not a header and can not
 *          be replaced using this option. Only the lines
 *          following the request-line are headers. Adding this
 *          method line in this list of headers will only cause
 *          your request to send an invalid header.
 *          Pass a NULL to this to reset back to no custom headers.
 *          The most commonly replaced headers have "shortcuts"
 *          in the options #HTTP_API_OPT_COOKIE,
 *          #HTTP_API_OPT_USERAGENT and #HTTP_API_OPT_REFERER.
 *      - @b HTTP_API_OPT_COOKIE \n
 *          Pass a pointer to a zero terminated string as
 *          parameter. It will be used to set a cookie in the
 *          http request. The format of the string should be
 *          @e NAME=CONTENTS, where @e NAME is the cookie name
 *          and @e CONTENTS is what the cookie should contain.
 *          If the client needs to set multiple cookies, it
 *          needs to set them all using a single option and thus
 *          it needs to concatenate them all in one single string.
 *          Set multiple cookies in one string like this:
 *          "name1=content1; name2=content2;" etc.
 *          Using this option multiple times will only make the
 *          latest string override the previously ones.
 *      - @b HTTP_API_OPT_COOKIEFILE \n
 *          Pass a pointer to a zero terminated string as
 *          parameter. It should contain the name of your file
 *          holding cookie data to read. The cookie data may be
 *          in Netscape / Mozilla cookie data format or just
 *          regular HTTP-style headers dumped to a file.
 *          Given an empty or non-existing file or by passing
 *          the empty string (""), this option will enable
 *          cookies for this handle, making it understand and
 *          parse received cookies and then use matching cookies
 *          in future request.
 *          If the client uses this option multiple times, it
 *          just adds more files to read. Subsequent files will
 *          add more cookies.
 *      - @b HTTP_API_OPT_COOKIEJAR \n
 *          Pass a file name as char *, zero terminated. This
 *          will make the component write all internally known
 *          cookies to the specified file when
 *          HTTP_API_SessionDestroy() is called. If no cookies are
 *          known, no file will be created. Using this option
 *          also enables cookies for this session, so if the
 *          client for example follows a location it will make
 *          matching cookies get sent accordingly.
 *          If the cookie jar file can not be created or written
 *          to (when the HTTP_API_SessionDestroy() is called), the
 *          component will not and can not report an error for
 *          this.
 *      - @b HTTP_API_OPT_COOKIELIST \n
 *          Pass a char * to a cookie string. Cookie can be
 *          either in Netscape / Mozilla format or just regular
 *          HTTP-style header ("Set-Cookie:" ...) format. If the
 *          component cookie engine was not enabled it will enable
 *          its cookie engine. Passing a magic string "ALL" will
 *          erase all cookies known by the component.
 *      - @b HTTP_API_OPT_HTTPGET \n
 *          Pass a long. If the long is non-zero, this forces the
 *          HTTP request to get back to GET. Usable if a POST,
 *          HEAD or PUT request has been used previously using
 *          the same handle.
 *          When setting #HTTP_API_OPT_HTTPGET to a non-zero value,
 *          it will automatically set #HTTP_API_OPT_NOBODY to 0.
 *      - @b HTTP_API_OPT_HTTP_VERSION \n
 *          Pass a long, set to one of the values described
 *          below. They force the component to use the specific
 *          HTTP versions. This is not sensible to do unless
 *          you have a good reason.
 *          - @b HTTP_API_VERSION_NONE \n
 *              The client does not care about what version the
 *              component uses. The component will use whatever it
 *              thinks fits.
 *          - @b HTTP_API_VERSION_1_0 \n
 *              Enforce HTTP 1.0 requests.
 *          - @b HTTP_API_VERSION_1_1 \n
 *              Enforce HTTP 1.1 requests.
 *      - @b HTTP_API_OPT_IGNORE_CONTENT_LENGTH \n
 *          Ignore the "Content-Length:" header. This is useful
 *          for Apache 1.x (and similar servers) which will
 *          report incorrect content length for files over
 *          2 gigabytes.
 *          If this option is used, the component will not be
 *          able to accurately report progress, and will simply
 *          stop the download when the server ends the connection.
 *  @par Protocol options
 *      - @b HTTP_API_OPT_RANGE \n
 *          Pass a char * as parameter, which should contain the
 *          specified range the client wants. It should be in
 *          the format "X-Y", where X or Y may be left out.
 *          HTTP transfers also support several intervals,
 *          separated with commas as in "X-Y,N-M". Using this
 *          kind of multiple intervals will cause the HTTP
 *          server to send the response document in pieces
 *          (using standard MIME separation techniques). Pass
 *          a NULL to this option to disable the use of ranges.
 *      - @b HTTP_API_OPT_RESUME_FROM \n
 *          Pass a long as parameter. It contains the offset in
 *          number of bytes that the client wants the transfer to
 *          start from. Set this option to 0 to make the transfer
 *          start from the beginning (effectively disabling
 *          resume).
 *      - @b HTTP_API_OPT_RESUME_FROM_LARGE \n
 *          Pass an xoff_t as parameter. It contains the offset in
 *          number of bytes that the client wants the transfer to
 *          start from.
 *      - @b HTTP_API_OPT_FILETIME \n
 *          Pass a long. If it is a non-zero value, the component
 *          will attempt to get the modification date of the
 *          remote document in this operation. This requires that
 *          the remote server sends the time or replies to a time
 *          querying command. The HTTP_API_GetInfo() function
 *          with the #HTTP_API_INFO_FILETIME argument can be
 *          used after a transfer to extract the received time
 *          (if any)
 *      - @b HTTP_API_OPT_NOBODY \n
 *          A non-zero parameter tells the component to not
 *          include the body-part in the output. This is only
 *          relevant for protocols that have separate header and
 *          body parts. On HTTP(S) servers, this will make the
 *          component do a HEAD request.
 *          To change request to GET, the client should use
 *          #HTTP_API_OPT_HTTPGET. Change request to POST with
 *          #HTTP_API_OPT_POST etc.
 *      - @b HTTP_API_OPT_INFILESIZE \n
 *          When uploading a file to a remote site, this option
 *          should be used to tell the component what the expected
 *          size of the infile is. This value should be passed as
 *          a long. See also #HTTP_API_OPT_INFILESIZE_LARGE.
 *      - @b HTTP_API_OPT_INFILESIZE_LARGE \n
 *          When uploading a file to a remote site, this option
 *          should be used to tell the component what the
 *          expected size of the infile is. This value should be
 *          passed as an xoff_t.
 *      - @b HTTP_API_OPT_UPLOAD \n
 *          A non-zero parameter tells the component to prepare
 *          for an upload. The #HTTP_API_OPT_READDATA and
 *          #HTTP_API_OPT_INFILESIZE or #HTTP_API_OPT_INFILESIZE_LARGE
 *          are also interesting for uploads. Uploading means
 *          using the PUT request unless the client tells the
 *          component otherwise.
 *          Using PUT with HTTP 1.1 implies the use of a
 *          "Expect: 100-continue" header. The client can disable
 *          this header with #HTTP_API_OPT_HTTPHEADER as usual.
 *          If the client uses PUT to a HTTP 1.1 server, the
 *          client can upload data without knowing the size
 *          before starting the transfer if the client uses
 *          chunked encoding. The client enables this by adding a
 *          header like "Transfer-Encoding: chunked" with
 *          #HTTP_API_OPT_HTTPHEADER. With HTTP 1.0 or without
 *          chunked transfer, the client must specify the size.
 *      - @b HTTP_API_OPT_MAXFILESIZE \n
 *          Pass a long as parameter. This allows the client to
 *          specify the maximum size (in bytes) of a file to
 *          download. If the file requested is larger than this
 *          value, the transfer will not start and
 *          #HTTP_API_E_FILESIZE_EXCEEDED will be returned.
 *          The file size is not always known prior to download,
 *          and for such files this option has no effect even
 *          if the file transfer ends up being larger than this
 *          given limit.
 *      - @b HTTP_API_OPT_MAXFILESIZE_LARGE \n
 *          Pass an xoff_t as parameter. This allows the client to
 *          specify the maximum size (in bytes) of a file to
 *          download. If the file requested is larger than this
 *          value, the transfer will not start and
 *          #HTTP_API_E_FILESIZE_EXCEEDED will be returned.
 *          The file size is not always known prior to download,
 *          and for such files this option has no effect even if
 *          the file transfer ends up being larger than this given
 *          limit.
 *      - @b HTTP_API_OPT_TIMECONDITION \n
 *          Pass a long as parameter. This defines how the
 *          #HTTP_API_OPT_TIMEVALUE time value is treated. The
 *          client can set this parameter to
 *          #HTTP_API_TIMECOND_IFMODSINCE or
 *          #HTTP_API_TIMECOND_IFUNMODSINCE.
 *          The last modification time of a file is not always
 *          known and in such instances this feature will have
 *          no effect even if the given time condition would have
 *          not been met.
 *      - @b HTTP_API_OPT_TIMEVALUE \n
 *          Pass a long as parameter. This should be the time in
 *          seconds since 1 jan 1970, and the time will be used
 *          in a condition as specified with
 *          #HTTP_API_OPT_TIMECONDITION.
 *  @par Callback options
 *      - @b HTTP_API_OPT_WRITEFUNCTION \n
 *          Function pointer that should match the following
 *          prototype:
 *          @e size_t
 *          @e function(
 *          @e void
 *          @e *ptr,
 *          @e size_t
 *          @e size,
 *          @e size_t
 *          @e nmemb,
 *          @e void
 *          @e *stream);\n
 *          This function gets called by the component as soon as
 *          there is data received that needs to be saved. The
 *          size of the data pointed to by @e ptr is @e size
 *          multiplied with @e nmemb, it will not be zero
 *          terminated. Return the number of bytes actually
 *          taken care of. If that amount differs from the amount
 *          passed to your function, it'll signal an error to
 *          the component and it will abort the transfer and
 *          return #HTTP_API_E_WRITE_ERROR.\n
 *          This function may be called with zero bytes data if
 *          the transferred file is empty.\n
 *          There is no default internal function : a write
 *          callback _MUST_ be supplied by the caller
 *          before performing the appropriate transfers.
 *          Set the stream argument with the #HTTP_API_OPT_WRITEDATA
 *          option.\n
 *          The callback function will be passed as much data
 *          as possible in all invokes, but the client cannot
 *          possibly makes any assumptions. It may be one byte,
 *          it may be thousands. The maximum amount of data that
 *          can be passed to the write callback is defined in
 *          the header file: #HTTP_API_MAX_WRITE_SIZE.
 *      - @b HTTP_API_OPT_WRITEDATA \n
 *          Data pointer to pass to the file write function. If
 *          the client uses the #HTTP_API_OPT_WRITEFUNCTION option,
 *          (and it has to use one !),
 *          this is the pointer the client will get as input
 *          stream
 *      - @b HTTP_API_OPT_READFUNCTION \n
 *          Function pointer that should match the following
 *          prototype:
 *          @e size_t
 *          @e function(
 *          @e void
 *          @e *ptr,
 *          @e size_t
 *          @e size,
 *          @e size_t
 *          @e nmemb,
 *          @e void
 *          @e *stream);\n
 *          This function gets called by the component as soon as
 *          it needs to read data in order to send it to the peer.
 *          The data area pointed at by the pointer @e ptr may be
 *          filled with at most @e size multiplied with @e nmemb
 *          number of bytes. Your function must return the actual
 *          number of bytes that you stored in that memory area.
 *          Returning 0 will signal end-of-file to the component
 *          and cause it to stop the current transfer.\n
 *          If the client stops the current transfer by returning
 *          0 "pre-maturely" (i.e before the server expected it,
 *          like when the client has told it will upload N bytes
 *          and it uploads less than N bytes), the client may
 *          experience that the server "hangs" waiting for the
 *          rest of the data that won't come.\n
 *          The read callback may return
 *          #HTTP_API_READFUNC_ABORT to stop the current
 *          operation immediately, resulting in a
 *          #HTTP_API_E_ABORTED_BY_CALLBACK error code
 *          from the transfer.\n
 *          The client _MUST_ provide a read callback for the
 *          appropriate transfers
 *      - @b HTTP_API_OPT_READDATA \n
 *          Data pointer to pass to the file read function. If
 *          the client uses the #HTTP_API_OPT_READFUNCTION option
 *          (and it has to use one !),
 *          this is the pointer the client will get as input
 *          stream
 *      - @b HTTP_API_OPT_IOCTLFUNCTION \n
 *          Function pointer that should match the
 *          #HTTP_API_IoctlCallback_t prototype found in the
 *          header file. This function gets called by the
 *          component when something special I/O-related needs
 *          to be done that the component can not do by itself.
 *          For now, rewinding the read data stream is the only
 *          action it can request. The rewinding of the read
 *          data stream may be necessary when doing a HTTP PUT
 *          or POST with a multi-pass authentication method.
 *      - @b HTTP_API_OPT_IOCTLDATA \n
 *          Pass a pointer that will be untouched by the
 *          component and passed as the 3rd argument in the
 *          ioctl callback set with HTTP_API_OPT_IOCTLFUNCTION.
 *      - @b HTTP_API_OPT_PROGRESSFUNCTION \n
 *          Function pointer that should match the
 *          #HTTP_API_ProgressCallback_t prototype found in the
 *          header file. This function gets called by the
 *          component instead of its internal equivalent with
 *          a frequent interval during data transfer (roughly
 *          once per second). Unknown/unused argument values
 *          passed to the callback will be set to zero (like
 *          if the client only downloads data, the upload size
 *          will remain 0). Returning a non-zero value from this
 *          callback will cause the component to abort the
 *          transfer and return #HTTP_API_E_ABORTED_BY_CALLBACK.
 *          If the client transfers data with the multi interface,
 *          this function will not be called during periods of
 *          idleness unless the client calls the appropriate
 *          function that performs transfers.
 *          #HTTP_API_OPT_NOPROGRESS must be set to 0 to make this
 *          function actually get called.
 *      - @b HTTP_API_OPT_PROGRESSDATA \n
 *          Pass a pointer that will be untouched by the component
 *          and passed as the first argument in the progress
 *          callback set with #HTTP_API_OPT_PROGRESSFUNCTION.
 *      - @b HTTP_API_OPT_NOPROGRESS  \n
 *          A parameter set to 1 tells the library to shut off the
 *          built-in progress meter completely.
 *      - @b HTTP_API_OPT_HEADERFUNCTION \n
 *          Function pointer that should match the following
 *          prototype:
 *          @e size_t
 *          @e function(
 *          @e void
 *          @e *ptr,
 *          @e size_t
 *          @e size,
 *          @e size_t
 *          @e nmemb,
 *          @e void
 *          @e *stream);.
 *          This function gets called by the component as soon
 *          as it has received header data. The header callback
 *          will be called once for each header and only complete
 *          header lines are passed on to the callback.
 *          Parsing headers should be easy enough using this.
 *          The size of the data pointed to by @e ptr is
 *          @e size multiplied with @e nmemb. Do not assume that
 *          the header line is zero terminated ! The pointer
 *          named stream is the one you set with the
 *          #HTTP_API_OPT_WRITEHEADER option. The callback function
 *          must return the number of bytes actually taken care of,
 *          or return -1 to signal error to the component (it
 *          will cause it to abort the transfer with a
 *          #HTTP_API_E_WRITE_ERROR return code).
 *          When a server sends a chunked encoded transfer, it
 *          may contain a trailer. That trailer is identical to
 *          a HTTP header and if such a trailer is received it
 *          is passed to the client using this callback as well.
 *          There are several ways to detect it being a trailer
 *          and not an ordinary header:
 *          -# it comes after the response-body
 *          -# it comes after the final header line (CR LF)
 *          -# a "Trailer:" header among the response-headers
 *          mention what header to expect in the trailer.
 *      - @b HTTP_API_OPT_WRITEHEADER \n
 *          Pass a pointer to be used to write the header part
 *          of the received data to. The client MUST use
 *          its own callback to take care of the writing.
 *          See also the #HTTP_API_OPT_HEADERFUNCTION option above
 *          on how to set a custom get-all-headers callback.
 *  @par Network options
 *      - @b HTTP_API_OPT_URL \n
 *          The actual URL to deal with. The parameter should be
 *          a char * to a zero terminated string. The string
 *          must remain present until the component no longer
 *          needs it, as it does not copy the string.
 *          If the given URL lacks the protocol part
 *          ("http://" or "ftp://" etc), it will attempt to
 *          guess which protocol to use based on the given host
 *          name. If the given protocol of the set URL is not
 *          supported, the component will return on error
 *          (#HTTP_API_E_UNSUPPORTED_PROTOCOL) when the client
 *          calls HTTP_API_Perform().
 *          @e HTTP_API_OPT_URL is the only option that must be set
 *          before HTTP_API_Perform() is called.
 *      - @b HTTP_API_OPT_PROXY \n
 *          Set HTTP proxy to use. The parameter should be a
 *          char * to a zero terminated string holding the
 *          host name or dotted IP address. To specify port number
 *          in this string, append @e :[port] to the end of the
 *          host name. The proxy string may be prefixed with
 *          @e [protocol]:// since any such prefix will be ignored.
 *          The proxy's port number may optionally be specified
 *          with the separate option #HTTP_API_OPT_PROXYPORT.
 *          When the client tells the component to use an HTTP
 *          proxy, the component will transparently convert
 *          operations to HTTP.
 *      - @b HTTP_API_OPT_PROXYPORT \n
 *          Pass a long with this option to set the proxy port
 *          to connect to unless it is specified in the proxy
 *          string #HTTP_API_OPT_PROXY.
 *      - @b HTTP_API_OPT_PROXYTYPE \n
 *          Pass a long with this option to set type of the proxy.
 *          Available options for this are #HTTP_API_PROXY_HTTP,
 *          #HTTP_API_PROXY_SOCKS4 and #HTTP_API_PROXY_SOCKS5.
 *          The HTTP type is default.
 *      - @b HTTP_API_OPT_BUFFERSIZE \n
 *          Pass a long specifying your preferred size (in bytes)
 *          for the receive buffer in the component. The main
 *          point of this would be that the write callback gets
 *          called more often and with smaller chunks. This is
 *          just treated as a request, not an order. The client
 *          can not be guaranteed to actually get the given size.
 *          This size is by default set as big as possible
 *          (the value set in the config file or #HTTP_API_MAX_WRITE_SIZE
 *          if none), so it only makes sense to use this
 *          option if the client wants it smaller.
 *      - @b HTTP_API_OPT_PORT \n
 *          Pass a long specifying what remote port number to
 *          connect to, instead of the one specified in the URL
 *          or the default port for the used protocol.
 *      - @b HTTP_API_OPT_DOWNLOAD_BUFFER \n
 *           Pass a char * with the address of a private buffer
 *           where data from HTTP body will be read directly without
 *           any memcpy (the zero memcpy is not applied when SAC is used).
 *           The size of the buffer must be set with
 *           #HTTP_API_OPT_DOWNLOAD_BUFFERSIZE. This option can be
 *           called at any moment before the download starts or from
 *           a callback funtion to set a new pointer to another buffer.
 *      - @b HTTP_API_OPT_DOWNLOAD_BUFFERSIZE \n
 *           Pass a long specifying the size of the buffer (in bytes)
 *           set with #HTTP_API_OPT_DOWNLOAD_BUFFER.
 *           NOTE: Do not confuse it with #HTTP_API_OPT_BUFFERSIZE which
 *           is used to set the preferred size of the receive buffer
 *           internal to the component.
 *
 *  @par Authentication options
 *      - @b HTTP_API_OPT_USERPWD \n
 *          Pass a char * as parameter, which should be
 *          [user name]:[password] to use for the connection.
 *          Use #HTTP_API_OPT_HTTPAUTH to decide authentication
 *          method.
 *          When using HTTP and #HTTP_API_OPT_FOLLOWLOCATION, the
 *          component might perform several requests to possibly
 *          different hosts. The component will only send this
 *          user and password information to hosts using the
 *          initial host name (unless #HTTP_API_OPT_UNRESTRICTED_AUTH
 *          is set), so if the component follows locations to
 *          other hosts it will not send the user and password to
 *          those. This is enforced to prevent accidental
 *          information leakage.
 *      - @b HTTP_API_OPT_PROXYUSERPWD \n
 *          Pass a char * as parameter, which should be
 *          [user name]:[password] to use for the connection to
 *          the HTTP proxy. Use #HTTP_API_OPT_PROXYAUTH to decide
 *          authentication method.
 *      - @b HTTP_API_OPT_HTTPAUTH \n
 *          Pass a long as parameter, which is set to a bitmask,
 *          to tell the component what authentication method(s)
 *          the client wants it to use. The available bits are
 *          listed below. If more than one bit is set, the
 *          component will first query the site to see what
 *          authentication methods it supports and then pick
 *          the best one the client allows it to use. For some
 *          methods, this will induce an extra network round-trip.
 *          Set the actual name and password with the
 *          #HTTP_API_OPT_USERPWD option.
 *          - @b HTTP_API_AUTH_BASIC \n
 *              HTTP Basic authentication. This is the default
 *              choice,
 *              and the only method that is in wide-spread use
 *              and
 *              supported virtually everywhere. This is
 *              sending the
 *              user name and password over the network in
 *              plain text,
 *              easily captured by others.
 *          - @b HTTP_API_AUTH_DIGEST \n
 *              HTTP Digest authentication. Digest
 *              authentication is
 *              defined in RFC2617 and is a more secure way
 *              to do
 *              authentication over public networks than the
 *              regular
 *              old-fashioned Basic method.
 *      - @b HTTP_API_OPT_PROXYAUTH \n
 *          Pass a long as parameter, which is set to a
 *          bitmask,
 *          to tell the component what authentication
 *          method(s)
 *          the client wants it to use for your proxy
 *          authentication. If more than one bit is set,
 *          the
 *          component will first query the site to see what
 *          authentication methods it supports and then
 *          pick
 *          the best one the client allows it to use. For
 *          some
 *          methods, this will induce an extra network
 *          round-trip.\n
 *          Set the actual name and password with the
 *          #HTTP_API_OPT_PROXYUSERPWD option. The bitmask
 *          can be
 *          constructed by or'ing together the bits listed
 *          above
 *          for the #HTTP_API_OPT_HTTPAUTH option. As of this
 *          writing, only Basic and Digest work.
 *  @par Error options
 *      - @b HTTP_API_OPT_ERRORBUFFER \n
 *          Pass a char * to a buffer that the component may store
 *          human readable error messages in. This may be more
 *          helpful than just the return code from
 *          HTTP_API_Perform(). The buffer must be at least
 *          #HTTP_API_ERROR_SIZE big.
 *          If the component does not return an error, the buffer
 *          may not have been touched. Do not rely on the contents
 *          in those cases.
 *      - @b HTTP_API_OPT_FAILONERROR \n
 *          A non-zero parameter tells the library to fail
 *          silently if the HTTP code returned is equal to or
 *          larger than 400. The default action would be to return
 *          the page normally, ignoring that code.
 *  @par Connection options
 *      - @b HTTP_API_OPT_FRESH_CONNECT \n
 *          Pass a long. Set to 1 to make the next transfer use a new (fresh) connection by force.
 *          If the connection cache is full before this connection, one of the existing connections will be closed as according to the selected or default policy.
 *          This option should be used with caution and only if you understand what it does.
 *          Set this to 0 to have libcurl attempt re-using an existing connection (default behavior).
 *      - @b HTTP_API_OPT_FORBID_REUSE \n
 *          Pass a long. Set to 1 to make the next transfer explicitly close the connection when done.
 *          Normally, libcurl keeps all connections alive when done with one transfer in case a succeeding one follows that can re-use them.
 *          This option should be used with caution and only if you understand what it does.
 *          Set to 0 to have libcurl keep the connection open for possible later re-use (default behavior).
 *  @par Miscellaneous options
 *      - @b HTTP_API_OPT_PRIVATE \n
 *          Pass a char * as parameter, pointing to data that
 *          should be associated with this handle. The pointer
 *          can subsequently be retrieved using
 *          HTTP_API_GetInfo() with the #HTTP_API_INFO_PRIVATE
 *          option. The component itself does nothing with this
 *          data.
 *      - @b HTTP_API_OPT_SECURITY_MODE \n
 *          Pass an HTTP_API_SECURITY_MODE_t as parameter.
 *          When setting the security mode to HTTP_API_SECURITY_MODE_DIGEST_SRP_SCHEME, internally
 *          the following options will be modified:
 *             - HTTP_API_OPT_HTTPAUTH will be set to HTTP_API_AUTH_NDS_DIGEST
 *             - HTTP_API_OPT_COOKIEFILE will be set to ""
 *             - HTTP_API_OPT_FOLLOWLOCATION will be set to 1
 *          So when leaving the security mode HTTP_API_SECURITY_MODE_DIGEST_SRP_SCHEME, API client should set
 *          these modified options to their previous values or reset them.
 */
extern SYSTEM_STATUS HTTP_API_Setopt(HTTP_API_Handle_t * handle, HTTP_API_Option_t option, ...);

/*!
 * @brief
 *  Re-initializes all options previously set on a specified
 *  session handle
 * @param[in]  handle  a session handle
 *
 * @pre  The handle must have ben created with HTTP_API_SessionCreate().
 * @see
 *  HTTP_API_SessionCreate(), HTTP_API_Setopt()
 *
 *  This puts back the handle to the same state as it was in when it was just
 *  created with HTTP_API_SessionCreate(). It does not change the following
 *  information kept in the handle : the live connections, the Session ID cache and
 *  the cookies.
 */
extern void HTTP_API_Reset(HTTP_API_Handle_t * handle);

/*!
 * @brief
 *  Requests internal information from a session
 * @param[in]  handle  a session handle
 * @param[in]  info    the kind of information the caller wants to retrieve
 * @param[out] ... the retrieved information
 * @retval     #HTTP_API_E_OK  the information was retrieved properly
 * @retval     #HTTP_API_E_BAD_FUNCTION_ARGUMENT  the information could not be retrieved
 *
 * @par Description
 *  Requests internal information from the session handle.\n
 *  The third argument MUST be a pointer to a long, a pointer to a char *,
 *  a pointer to a struct #HTTP_API_Slist * or a pointer to a double
 *  (as this documentation describes further down).\n
 *  The data pointed-to will be filled in accordingly and can be relied
 *  upon only if the function returns #HTTP_API_E_OK.
 *  Use this function AFTER a performed transfer if the client wants to
 *  get transfer-oriented data.
 *  The client should not free the memory returned by this function
 *  unless it is explicitly mentioned.\n
 *  \n
 *  The option parameter can be :
 *  - @b HTTP_API_INFO_EFFECTIVE_URL \n
 *      Pass a pointer to a 'char *' to receive the last used
 *      effective URL.
 *  - @b HTTP_API_INFO_HEADER_SIZE \n
 *      Pass a pointer to a long to receive the total size of all
 *      the headers received.
 *  - @b HTTP_API_INFO_PRIVATE \n
 *      Pass a pointer to a 'char *' to receive the pointer to
 *      the private data associated with the handle
 *      (set with the #HTTP_API_OPT_PRIVATE option
 *      to HTTP_API_Setopt()).
 *  - @b HTTP_API_INFO_FILETIME \n
 *      Pass a pointer to a long to receive the remote time of the
 *      retrieved document (in number of seconds since
 *      1 jan 1970 in the GMT/UTC time zone). If you get -1,
 *      it can be because of many reasons (unknown, the server
 *      hides it or the server doesn't support the command that
 *      tells document time etc.) and the time of the document
 *      is unknown.\n
 *      Note that you must tell the server to collect this information
 *      before the transfer is made, by using the
 *      #HTTP_API_OPT_FILETIME option to HTTP_API_Setopt()
 *      or you will unconditionally get a -1 back.
 *  - @b HTTP_API_INFO_REDIRECT_COUNT \n
 *      Pass a pointer to a long to receive the total number of
 *      redirections that were actually followed.
 *  - @b HTTP_API_INFO_CONTENT_LENGTH_DOWNLOAD \n
 *      Pass a pointer to a double to receive the content-length
 *      of the download. This is the value read from the
 *      Content-Length: field.
 *  - @b HTTP_API_INFO_CONTENT_LENGTH_UPLOAD \n
 *      Pass a pointer to a double to receive the specified size of
 *      the upload.
 *  - @b HTTP_API_INFO_CONTENT_TYPE \n
 *      Pass a pointer to a 'char *' to receive the content-type
 *      of the downloaded object. This is the value read from the
 *      "Content-Type:" field. If you get NULL, it means that the
 *      server didn't send a valid Content-Type header or that
 *      the protocol used doesn't support this.
 *  - @b HTTP_API_INFO_HTTPAUTH_AVAIL \n
 *      Pass a pointer to a long to receive a bitmask indicating
 *      the authentication method(s) available. The meaning of the
 *      bits is explained in the #HTTP_API_OPT_HTTPAUTH option
 *      for HTTP_API_Setopt().
 *  - @b HTTP_API_INFO_PROXYAUTH_AVAIL \n
 *      Pass a pointer to a long to receive a bitmask indicating
 *      the authentication method(s) available for your proxy
 *      authentication.
 *  - @b HTTP_API_INFO_OS_ERRNO \n
 *      Pass a pointer to a long to receive the errno variable from
 *      a connect failure.
 *  - @b HTTP_API_INFO_COOKIELIST \n
 *      Pass a pointer to a 'struct HTTP_API_Slist *' to receive a
 *      linked-list of all cookies the HTTP component knows
 *      (expired ones, too). Don't forget to call
 *      @e HTTP_API_SlistFreeAll() on the list after it has been used.
 *      If there are no cookies (cookies for the handle have not
 *      been enabled or simply none have been received)
 *      'struct HTTP_API_Slist *' will be set to point to NULL.
 *
 */
LINT_ERRORS_ONLY /* Exclude function with variable number of arguments because it is a wrapper on an open source function */
extern SYSTEM_STATUS HTTP_API_GetInfo(HTTP_API_Handle_t * handle, HTTP_API_Info_t info, ...);
LINT_RESTORE

/*!
 * @brief
 *  Performs the actual HTTP transfer
 * @param[in]
 *  handle  a session handle
 * @retval  #HTTP_API_E_OK                      The transfer was successful
 * @retval  #HTTP_API_E_INTERNAL_ERROR          Internal error
 * @retval  #HTTP_API_E_UNSUPPORTED_PROTOCOL    Unsupported protocol
 * @retval  #HTTP_API_E_URL_MALFORMAT           URL using bad/illegal format or missing URL
 * @retval  #HTTP_API_E_COULDNT_RESOLVE_PROXY   Couldn't resolve proxy name
 * @retval  #HTTP_API_E_COULDNT_RESOLVE_HOST    Couldn't resolve host name
 * @retval  #HTTP_API_E_COULDNT_CONNECT         Couldn't connect to server
 * @retval  #HTTP_API_E_PARTIAL_FILE            Transferred a partial file
 * @retval  #HTTP_API_E_HTTP_RETURNED_ERROR     HTTP response code said error
 * @retval  #HTTP_API_E_WRITE_ERROR             Failed writing received data
 * @retval  #HTTP_API_E_READ_ERROR              Failed to open/read local data
 * @retval  #HTTP_API_E_OUT_OF_MEMORY           Out of memory
 * @retval  #HTTP_API_E_OPERATION_TIMEOUTED     A timeout time was reached
 * @retval  #HTTP_API_E_HTTP_RANGE_ERROR        A range was requested but the server did not deliver it
 * @retval  #HTTP_API_E_HTTP_POST_ERROR         Internal problem setting up the POST
 * @retval  #HTTP_API_E_BAD_DOWNLOAD_RESUME     Couldn't resume download
 * @retval  #HTTP_API_E_FILE_COULDNT_READ_FILE  Couldn't read a file:// file
 * @retval  #HTTP_API_E_ABORTED_BY_CALLBACK     The operation was aborted by an application callback
 * @retval  #HTTP_API_E_BAD_FUNCTION_ARGUMENT   Function was given a bad argument
 * @retval  #HTTP_API_E_TOO_MANY_REDIRECTS      Catch endless re-direct loops
 * @retval  #HTTP_API_E_GOT_NOTHING             Server returned nothing (no headers, no data)
 * @retval  #HTTP_API_E_SEND_ERROR              Failed sending network data
 * @retval  #HTTP_API_E_RECV_ERROR              Failure in receiving network data
 * @retval  #HTTP_API_E_BAD_CONTENT_ENCODING    Unrecognized transfer encoding
 * @retval  #HTTP_API_E_FILESIZE_EXCEEDED       Maximum file size exceeded
 * @retval  #HTTP_API_E_SEND_FAIL_REWIND        Sending the data requires a rewind that failed
 *
 * @pre At least options HTTP_API_OPT_URL and HTTP_API_OPT_WRITEFUNCTION must have been set.
 *
 * @see
 *  HTTP_API_Setopt(), HTTP_API_SessionCreate()
 *
 *  This function is called after the init and all the HTTP_API_Setopt()
 *  calls are made, and will perform the transfer as described in
 *  the options. It must be called with the same handle as input as
 *  the HTTP_API_SessionCreate() call returned.\n
 *  The client can do any amount of calls to HTTP_API_Perform()
 *  while using the same handle. If the client intends to transfer more
 *  than one file, it is even encouraged to do so. The component will
 *  then attempt to re-use the same connection for the following
 *  transfers, thus making the operations faster, less CPU intense
 *  and using less network resources. Just note that the client will
 *  have to use HTTP_API_Setopt() between the invokes to set options
 *  for the following HTTP_API_Perform().\n
 *  The client must never call this function simultaneously
 *  from two places using the same handle. Let the function return
 *  first before invoking it another time. If the client wants
 *  parallel transfers, it uses several handles.
 */
extern SYSTEM_STATUS HTTP_API_Perform(HTTP_API_Handle_t * handle);

/*!
 * @brief
 *  Converts the given input string to a URL encoded string
 * @param[in]  url     the input URL string
 * @param[in]  length  its length
 * @retval     NULL  if the allocation has failed
 * @retval     other the address of an allocated string in URL encoded format
 *
 * @see
 *  HTTP_API_Unescape(), HTTP_API_Free()
 *
 *  This function will convert the given input string to a URL
 *  encoded string and return that as a new allocated string.\n
 *  All input characters that are not a-z, A-Z or 0-9 will be converted
 *  to their "URL escaped" version (%NN where NN is a two-digit
 *  hexadecimal number).\n
 *  If the @e Length argument is set to 0, HTTP_API_Escape() will
 *  use @e strlen() on the input @e URL string to find out the size.\n
 *  The client must call HTTP_API_Free() on the returned string when
 *  it has finished with it.
 */
extern char *HTTP_API_Escape(const char *url, int length);

/*!
 * @brief
 *  Converts a given URL encoded input string to a "plain string"
 * @param[in]  url     the URL encoded string to be converted
 * @param[in]  length  its length
 * @retval     NULL  if the allocation has failed
 * @retval     other the address of an allocated string in URL encoded format
 *
 * @see
 *  HTTP_API_Escape(), HTTP_API_Free()
 *
 *  This function will convert the given URL encoded input string to
 *  a "plain string" and return that as a new allocated string.
 *  All input characters that are URL encoded (%XX where XX is a
 *  two-digit hexadecimal number) will be converted to their plain text
 *  versions.\n
 *  If the @e Length argument is set to 0, HTTP_API_Unescape() will
 *  use @e strlen() on the input @e URL string to find out the size.\n
 *  The client must HTTP_API_Free() the returned string when
 *  it has finished with it.
 */
extern char *HTTP_API_Unescape(const char *url, int length);

/*!
 * @brief
 *  Reclaims memory that has been obtained through a component call
 * @param[in]  ptr the address of the memory zone to reclaim
 * @see
 *  HTTP_API_Escape(), HTTP_API_Unescape()
 *
 *  The component reclaims memory that has been obtained through
 *  a component call. Use HTTP_API_Free() instead of @e free() to
 *  avoid anomalies that can result from differences in memory
 *  management between your application and the component.
 */
extern void HTTP_API_Free(char *ptr);

/*!
 * @brief
 *  Returns the number of seconds since January 1st 1970 in the UTC
 *  time zone
 * @param[in]  dateString  a textual date string to convert
 * @param[in]  tnow        unused
 * @retval  #HTTP_API_E_INTERNAL_ERROR the string was incorrect (could not be parsed)
 * @retval  other                   number of seconds
 *
 *  This function returns the number of seconds since
 *  January 1st 1970 in the UTC time zone, for the date and time
 *  that the datestring parameter specifies. The @e tnow parameter is
 *  not used, pass a NULL there.\n
 *  \n
 *  This function returns #HTTP_API_E_INTERNAL_ERROR when it fails
 *  to parse the date string. Otherwise it returns the number of
 *  seconds as described.\n
 *  If the year is larger than 2037 on systems with 32 bit @e time_t,
 *  this function will return 0x7fffffff (since that is the
 *  largest possible signed 32 bit number).\n
 *  Having a 64 bit @e time_t is not a guarantee that dates
 *  beyond 03:14:07 UTC, January 19, 2038 will work fine.\n
 *  \n
 *  Dates recognized by the function follow at least these RFCs :
 *  @li RFC 2616 3.3.1
 *  @li RFC 1123
 *  @li RFC 1036\n
 *  @li other formats are also recognized
 */
extern time_t HTTP_API_GetDate(const char *dateString, const time_t * tnow);

/*!
 * @brief
 *  Returns a string describing the error code passed in the argument
 * @param[in]  errorNum    the error number
 * @retval     pointer     a pointer to a static zero terminated string (the string is in English)
 *
 *  The HTTP_API_Strerror() function returns a string describing
 *  the error code passed in the argument ErrorNum.
 */
extern const char *HTTP_API_Strerror(SYSTEM_STATUS errorNum);

/*!
 * @brief
 *  Appends a specified string to a linked list of strings
 * @param[in]  list    the list to which appending the new string
 * @param[in]  string  the string to append
 * @retval     NULL    if anything went wrong (unable to allocate memory for example)
 * @retval     pointer  the new list pointer after the append has taken place
 *
 * @see
 *  HTTP_API_SlistFreeAll()
 *
 *  HTTP_API_SlistAppend() appends a specified string to a linked
 *  list of strings. The existing list should be passed as the
 *  first argument while the new list is returned from this function.\n
 *  The specified string has been appended when this function returns.
 *  HTTP_API_SlistAppend() copies the string.\n
 *  The list should be freed (after usage) with HTTP_API_SlistFreeAll().
 *  The string is duplicated, which means that memory is allocated
 *  to store it.
 */
extern HTTP_API_Slist_t *HTTP_API_SlistAppend(struct HTTP_API_Slist *list, const char *string);

/*!
 * @brief
 *  Removes all traces of a previously built HTTP_API_Slist linked list
 * @param[in]  list  the list to free
 *
 *
 *  HTTP_API_SlistFreeAll  () removes all traces of a previously built
 *  HTTP_API_Slist linked list.
 */
extern void HTTP_API_SlistFreeAll(struct HTTP_API_Slist *list);


/*!
 * @brief
 *  Set default HTTP headers
 * @param[in]  handle  a session handle
 * @retval     #HTTP_API_E_OK             The option was set properly
 * @retval     #HTTP_API_E_OUT_OF_MEMORY  Out of memory
 * @retval     #HTTP_API_E_INTERNAL_ERROR Internal error
 *
 * @see
 *  HTTP_API_DefaultHeadersUnset()
 *
 *  HTTP_API_DefaultHeadersSet() sets a list of default headers retrieved from
 *  the configuration file.
 *  If the client also sets a list of custom headers (using option
 *  #HTTP_API_OPT_HTTPHEADER) before or after calling
 *  HTTP_API_DefaultHeadersSet(), there can be duplicate headers. In that case,
 *  custom headers prevail and HTTP removes the duplicate headers from the list
 *  of default headers.
 *  In case there are such duplicate headers, removing the custom
 *  restores the list of default headers.
 *
 */
extern SYSTEM_STATUS HTTP_API_DefaultHeadersSet(HTTP_API_Handle_t * handle);


/*!
 * @brief
 *  Unset default HTTP headers
 * @param[in]  handle  a session handle
 * @retval     #HTTP_API_E_OK             The option was set properly
 * @retval     #HTTP_API_E_INTERNAL_ERROR Internal error
 *
 * @see
 *  HTTP_API_DefaultHeadersSet()
 *
 *  HTTP_API_DefaultHeadersUnset() unsets the list default headers previously
 *  set by HTTP_API_DefaultHeadersSet().
 *  If a list of custom headers has been set with option
 *  #HTTP_API_OPT_HTTPHEADER, it will still be used.
 */
extern SYSTEM_STATUS HTTP_API_DefaultHeadersUnset(HTTP_API_Handle_t * handle);


/*!
 * @brief
 *  Trigger the write callback with the data that have been received since the last time the write callback was called.
 * @param[in] handle         a session handle
 * @param[in] trigger_value  value of the trigger. It can only be #HTTP_API_ACTIVATE_TRIGGER or #HTTP_API_DEACTIVATE_TRIGGER.
 *
 * @retval  #HTTP_API_E_OK                      Trigger was set correctly to the wanted value.
 * @retval  #HTTP_API_E_BAD_FUNCTION_ARGUMENT   Trigger was not set correctly due to a bad argument.
 *
 * The write callback will be called as soon the open source loops even if there was no data received.
 * The trigger is reset to #HTTP_API_DEACTIVATE_TRIGGER once the write callback is indeed called.
 * To be used only when #HTTP_API_OPT_DOWNLOAD_BUFFER option has been set.
 * A call to the #HTTP_API_Reset API will reset the trigger value to #HTTP_API_DEACTIVATE_TRIGGER (it will also reset all the other options previously set on the handle).
 * This API SHOULD NOT be called from any HTTP callbacks as it might block the thread from which it is called.
 */
extern SYSTEM_STATUS HTTP_API_TriggerWriteCallback(HTTP_API_Handle_t * handle,
                                                   int                 trigger_value);

#define HTTP_API_Formadd(X,Y,...) (HTTP_API_FORMcode)curl_formadd(X,Y,__VA_ARGS__);

/*!
 * @brief
 *  Reclaims memory that has been obtained through a HTTP_API_Formadd() call
 * @param[in]  http_post
 * @see
 *  HTTP_API_Formadd()
 */
extern void HTTP_API_FormFree(struct HTTP_API_Httppost *http_post);

/*!
 * @brief
 *  Resume a paused session.
 *   A session paused for any reason or paused when no enough data on streaming
 *   by HTTP_API_READFUNC_PAUSE, this function can be called to resume the session.
 * @param[in]  handle
 * @see
 *  HTTP_API_Formadd(), HTTP_API_READFUNC_PAUSE
 */
extern SYSTEM_STATUS HTTP_API_SessionResume(HTTP_API_Handle_t *handle);

/** @}
    * End of group belonging (HTTP_API)
    */

#endif                          /* _HTTP_API_H_ */

