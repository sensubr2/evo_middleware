/*****************************************************************************\
Copyright (C) 2007  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Purpose:
	@file                    FLM.h
	@author                  Yukelson Dmitry
	@date                    8 Mar 2007
	@brief                   File Loader Manager

	@class               FLM Manager
	@brief               The following interface defines file acquisition abstraction
						 layer to make a client less sensitive to the following
						 variable points:
						 1. The content server can be implemented on different
							 file transfer protocols like HTTP/FTP/TFTP etc
						 2. The interfaces to the HTTP (or HTTP extension) can
							 be totally different in the different stack provides.
						 The following list of restrictions shall be taken into account:
						 1. Acquisition protocol shall realize a pull mode,
							 a client calls to a "read interface" when the next
							 portion of data is needed and a buffer to receive the data
							 should be provided by the client
						 2. Any usage of semaphores or mutexes in the interface calls is
							 prohibited
						 3. One asynchronous call at a time per FLM handle. FLM_Close is
							 an exception from this rule.
*/

#ifndef __FLM_H__
#define __FLM_H__


#ifdef __cplusplus
extern "C" {
#endif


typedef enum _FLM_STATUS {
	E_FLM_OK,
	E_FLM_EOF,
	E_FLM_INTERNAL_ERROR,
	E_FLM_ERROR,
	E_FLM_OBJ_POOL_IS_FULL,
	E_FLM_OBJ_NOT_FOUND,
	E_FLM_EVENT_REG_ERROR,
	E_FLM_HANDLE_NOT_FOUND,
	E_FLM_ERROR_TOO_MANY_OPT_VALUES,
	E_FLM_NOT_IMPLEMENTED,
	E_FLM_READ_EOF,
	E_FLM_HTTP_ERROR,
	E_FLM_ERROR_URL_NOT_SET,
	E_FLM_HTTP_ERROR_CREATING_HEADER,
	E_FLM_HTTP_ERROR_ADDING_HEADER_VALUE,
	E_FLM_RST,
	E_FLM_READ_ABORTED,
	E_FLM_TIMED_OUT
} FLM_STATUS;

/** Data types */
typedef unsigned long FLM_size_t;
typedef unsigned long FLM_Handle;


	/** @brief FLM_UNVALID_HANDLE */
	#define FLM_UNVALID_HANDLE ((FLM_Handle)-1)

	/*! Max number of options that can be set in a FLM_OPTION_VALUE_LIST */
	#define MAX_FLM_OPT_SIZE 8
	/*! Max number of information variables that can be set in a FLM_INFO_VALUE_LIST */
	#define MAX_FLM_INFO_SIZE 8
	/*! Max range length */
	#define MAX_RANGE_LENGTH 64 /* 2^64 => 21 digits in decimal, thus 21+1+21=43, but we reserve 64 in any case */

	typedef enum _FLM_OPTION {
		/** NETWORK OPTIONS */
		/** @brief The actual URL to deal with. The parameter should be a char* to a zero terminated string */
		E_FLM_OPT_URL,
		/** Set HTTP proxy to use. The parameter should be a char* to a zero terminated string
		holding the host name or dotted IP address. Proxy port can be attached */
		E_FLM_OPT_PROXY,

		/** NAMES and PASSWORDS OPTIONS (Authentication) */
		/** @brief Set user name ant psw for the transfer. The parameter should be a char* to a zero terminated string,
		holding the [user name]:[password] to use for the connection */
		E_FLM_OPT_USERPWD,

		/** HTTP OPTIONS */
		/** @brief Set HTTP PUT mode for data transfer */
		E_FLM_OPT_PUT,
		/** @brief Set HTTP POST mode for data transfer */
		E_FLM_OPT_POST,

		/** FTP OPTIONS */
		/** @brief Set the IP address to use for the ftp PORT instruction. Pass a pointer to a zero terminated
		string as parameter. */
		E_FLM_OPT_FTPPORT,
		/** @brief Set passive FTP downloads mode. The parameter should a long. */
		E_FLM_OPT_FTP_USE_EPSV,

		/** PROTOCOL OPTIONS */
		/** @brief Specify range you want. The parameter should be a char* to a zero terminated string .
		It should be in the format "X-Y", where X or Y may be left out. */
		E_FLM_OPT_RANGE,
		/** @brief Specify the offset in number of bytes that you want the transfer to start from. Pass a long as parameter. */
		E_FLM_OPT_RESUME_FROM,

		/** CONNECTION OPTIONS */
		/** @brief To set HTTP idle timeout,Time by which we should get initial few bytes of data from server.
		Specify the maximum time in seconds that you allow to the transfer operation to take.
		Pass a long as parameter. */
		E_FLM_OPT_TIMEOUT,
		/** @brief To set HTTP connection timeout,i.e. Time by which we should be successfully connected to server.
		Specify the maximum time in seconds that you allow the connection to the server to take.
		Pass a long as parameter. */
		E_FLM_OPT_CONNECTTIMEOUT,

		/** OPTIONS for DLNA playback from home network */
		/** @brief Specify the additional http header to be added to http requests.
		The parameter should be a char* to a zero terminated string */
		E_FLM_OPT_ADDLN_HTTP_HDR,
		/** @brief Specify whether FLM should return partial data in case of an error.
		Pass a XBOOL * as a parameter */
		E_FLM_OPT_CHUNK_REQD_DURING_ERROR,
		/** @brief This is used as an absolute timeout while acquiring a particular object using HTTP Stack. 
		i.e, this is the timeout to acquire the entire object from request to result.
		Specify the maximum time in seconds that is to acquire the entire object from request to result.
		Pass a long as parameter. */
		E_FLM_OPT_OBJ_ACQ_TIMEOUT,		

		/* @brief this is the new option to be added in FLM_OPTION which can be set by calling FLM_SetOpt. 
		When this property is set, the http request that will be sent will be of type HEAD.
		If this option is not set, the default behavior of http client is to send GET request for acquiring the object. 
		The HEAD request needs to be sent to get the content length of the object initially before actually starting 
		the complete object download  so that MS/AVCU can later accordingly set the range. 
		Pass a XBOOL as a parameter */
		E_FLM_OPT_HEAD,

		/* @brief this option is used to tell Http to do auto redirection for redirected URL.
		When FLM_SetOpt() is called with this option the number of redirections for one URL also needs to be set.
		Currently max of 5 redirections per URL is supported.*/
        E_FLM_OPT_AUTO_REDIRECTION, 
		
		/*FLM sessio type, this will help flm to differentiate between ABR, PDL streaming etc*/
        E_FLM_SESSION_TYPE 
	} FLM_OPTION;

       /**	@brief different type of FLM sessions */
	typedef enum _FLM_TYPE {
	    FLM_SESSION_TYPE_PDL,
	    FLM_SESSION_TYPE_ABR_RECORD,
	    FLM_SESSION_TYPE_ABR_PLAY,
	    FLM_SESSION_TYPE_ABR_PLAY_RECORD,
	    FLM_SESSION_TYPE_TS_STREAMING,
	    FLM_SESSION_TYPE_NON_TS_SREAMING,
	    FLM_SESSION_TYPE_INVALID = 0xFF   /*Final value, not to be used, just for initialization etc*/
	}FLM_SESSION_TYPE;

	
	/**	@brief A structure for pairing an option and its value */
	typedef struct _FLM_OPTION_VALUE {
		FLM_OPTION          opt; /*!< @brief Option */
		void*               value; /*!< @brief Value. This parameter can be either a pointer to a null
								   terminated string or a long. See also #FLM_OPTION. {SIZECONST(1)} */
	} FLM_OPTION_VALUE;

	/**	@brief A list of <option, value> pairs */
	typedef struct _FLM_OPTION_VALUE_LIST {
		/*! @brief List {SIZEPARAM(count) SIZECONST(MAX_FLM_OPT_SIZE)} */
		FLM_OPTION_VALUE*   optValues;
		/*! @brief List size */
		int                 count;
	} FLM_OPTION_VALUE_LIST;

	typedef enum _FLM_INFO {
		E_FLM_INFO_UNDEF = 0,

		/** @brief Pass a pointer to a long to receive the last received HTTP or FTP code. */
		E_FLM_INFO_RESPONSE_CODE,
		/** @brief Pass a pointer to a long to receive the remote time of data in seconds */
		E_FLM_INFO_FILETIME,
		/* @brief Pass a pointer to a double to receive the total time in seconds for the transfer */
		E_FLM_INFO_TOTAL_TIME,
		/** @brief Pass a pointer to a double to receive the total amount of bytes that were uploaded. */
		E_FLM_INFO_SIZE_UPLOAD,
		/** @brief Pass a pointer to a double to receive the total amount of bytes that were downloaded. */
		E_FLM_INFO_SIZE_DOWNLOAD,
		/** @brief Pass a pointer to a long to receive the total size of all the headers received. */
		E_FLM_INFO_HEADER_SIZE,
		/** @brief Pass a pointer to a long to receive the total size of the issued requests */
		E_FLM_INFO_REQUEST_SIZE,
		/** @brief Pass a pointer to a double to receive the content-length of the download. */
		E_FLM_INFO_CONTENT_LENGTH_DOWNLOAD,
		/** @brief Pass a pointer to a double to receive the specified size of the upload. */
		E_FLM_INFO_CONTENT_LENGTH_UPLOAD,
		/** @brief Pass a pointer to a char* to receive the content-type of the downloaded object. */
		E_FLM_INFO_CONTENT_TYPE,
		/** @brief Pass a pointer to a char* to receive the redirected URL. */
		E_FLM_INFO_REDIRECTED_URL,

		E_FLM_INFO_LAST
	} FLM_INFO;

	/*! @brief Pairs of <info type, info value> */
	typedef struct _FLM_INFO_VALUE {
		FLM_INFO            info; /*!< @brief info type */
		void*               value; /*!< @brief info value */
	} FLM_INFO_VALUE;

	/*! @brief A list of FLM_INFO_VALUE pairs */
	typedef struct _FLM_INFO_VALUE_LIST {
		FLM_INFO_VALUE*     infoValues; /*!< @brief Pairs' set */
		int                 count; /*!< @brief Size of set */
	} FLM_INFO_VALUE_LIST;


	/*! @brief forward declaration */
	typedef struct _FLM_CallbackObject   FLM_CallbackObject;

	/**
	*  @brief         : Callback for FLM_Open interface. The callback is called by the manager
	*                   when the operation is completed. The transfer handle
	*                   should be updated by the new value in the cb object struct. In case the
	*                   error happens the handle is set to -1. {ASYNC}
	*
	*  @param[in]   cb      callback object passed to the open interface.
	*  @param[in]   stat    operation error code
	*
	*/
	typedef void (*FLM_NFY_Open)        (FLM_CallbackObject* cb, FLM_STATUS stat);

	/**
	*  @brief         : Callback for FLM_Close interface. The callback is called by the manager
	*                   when the operation is completed {ASYNC}
	*
	*  @param[in]   cb      callback object passed to the open interface for the specified handle
	*  @param[in]   stat    operation error code
	*
	*/
	typedef void (*FLM_NFY_Close)       (FLM_CallbackObject* cb, FLM_STATUS stat);

	/**
	*  @brief         : Callback for FLM_ReadData interface. The callback is called by the manager
	*                   when the operation is completed. {ASYNC}
	*
	*  @param[in]   cb      callback object passed to the open interface for the specified handle
	*  @param[in]   size    actual number of stored bytes
	*  @param[in]   stat    operation error code or end of file
	*
	*/
	typedef void (*FLM_NFY_ReadData)    (FLM_CallbackObject* cb, FLM_size_t size, FLM_STATUS status);

	/**
	*  @brief         : Callback for FLM_ReadHeader interface. The callback is called by the manager
	*                   when the operation is completed. The buffer should be big enough
	*                   to store the whole header. Otherwise, the error code will be returned and the
	*                   size parameter will has the actual buffer size is needed. {ASYNC}
	*
	*  @param[in]   cb      callback object passed to the open interface for the specified handle
	*  @param[in]   size    actual number of stored bytes
	*  @param[in]   stat    operation error code
	*
	*/
	typedef void (*FLM_NFY_ReadHeader)  (FLM_CallbackObject* cb, FLM_size_t size, FLM_STATUS status);

	/**
	*  @brief         : Callback for FLM_WriteData interface. The callback is called by the manager
	*                   when the is completed. {ASYNC}
	*
	*  @param[in]   cb      callback object passed to the open interface for the specified handle
	*  @param[in]   size    actual number written bytes
	*  @param[in]   stat    operation error code
	*
	*/
	typedef void (*FLM_NFY_WriteData)   (FLM_CallbackObject* cb, FLM_size_t size, FLM_STATUS status);

	/**
	*  @brief         : Callback for FLM_WriteHeader interface. The callback is called by the manager
	*                   when the operation is completed. {ASYNC}
	*
	*  @param[in]   cb      callback object passed to the open interface for the specified handle
	*  @param[in]   size    actual number written bytes
	*  @param[in]   stat    operation error code
	*
	*/
	typedef void (*FLM_NFY_WriteHeader) (FLM_CallbackObject* cb, FLM_size_t size, FLM_STATUS status);

	/**
	*  @brief         : Callback for FLM_SetOpt interface. The callback is called by the manager
	*                   when the operation is completed. {ASYNC}
	*
	*  @param[in]   cb      callback object passed to the open interface for the specified handle
	*  @param[in]   stat    operation error code
	*
	*/
	typedef void (*FLM_NFY_SetOpt)      (FLM_CallbackObject* cb, FLM_STATUS stat);

	/**
	*  @brief         : Callback for FLM_GetInfo interface. The callback is called by the manager
	*                   when the operation is completed. {ASYNC}
	*
	*  @param[in]   cb      callback object passed to the open interface for the specified handle
	*  @param[in]   stat    operation error code
	*
	*/
	typedef void (*FLM_NFY_GetInfo)     (FLM_CallbackObject* cb, FLM_STATUS stat);

	/**
	*  @brief         : The callback is called by the manager when an error occurred. For example:
	*                   connection is lost between two read calls. {ASYNC}
	*
	*  @param[in]   cb      callback object passed to the open interface for the specified handle
	*  @param[in]   stat    general error code
	*
	*/
	typedef void (*FLM_NFY_Error)       (FLM_CallbackObject* cb, FLM_STATUS stat);

    /**
    *  @brief         : Callback for FLM_Abort() interface. The callback is called by the manager
    *                   when the operation is completed. {ASYNC}
    *
    *  @param[in]   cb      callback object passed to the open interface for the specified handle
    *  @param[in]   stat    operation error code
    *
    */
    typedef void (*FLM_NFY_Abort)       (FLM_CallbackObject* cb, FLM_STATUS stat);

    /**
    *  @brief         : Callback for FLM_Suspend() interface. The callback is called by the manager
    *                   when the operation is completed. {ASYNC}. A pending read callback will not be called 
	*                   when this callback is called. The client must consider the read operation as 
	*                   completed when this callback returns.
    *
    *  @param[in]   cb      callback object passed to the open interface for the specified handle
    *  @param[in]   stat    operation error code
    *
    */
    typedef void (*FLM_NFY_Suspend)     (FLM_CallbackObject* cb, FLM_size_t size, FLM_STATUS status);

	/*! @brief Callback virtual table */
	typedef struct _FLM_CallbackVft {
		FLM_NFY_Open            nfyOpen; /*!< @brief #FLM_NFY_Open */
		FLM_NFY_Close           nfyClose; /*!< @brief #FLM_NFY_Close */
		FLM_NFY_ReadData        nfyReadData; /*!< @brief #FLM_NFY_ReadData */
		FLM_NFY_ReadHeader      nfyReadHeader; /*!< @brief #FLM_NFY_ReadHeader */
		FLM_NFY_WriteData       nfyWriteData; /*!< @brief #FLM_NFY_WriteData */
		FLM_NFY_WriteHeader     nfyWriteHeader; /*!< @brief #FLM_NFY_WriteHeader */
		FLM_NFY_SetOpt          nfySetOpt; /*!< @brief #FLM_NFY_SetOpt */
		FLM_NFY_GetInfo         nfyGetInfo; /*!< @brief #FLM_NFY_GetInfo */
		FLM_NFY_Error           nfyError; /*!< @brief #FLM_NFY_Error */
        FLM_NFY_Abort           nfyAbort; /*!< @brief #FLM_Abort */
        FLM_NFY_Suspend         nfySuspend; /*!< @brief #FLM_Suspend */
	} FLM_CallbackVft;


	/*! @brief Callback object */
	struct _FLM_CallbackObject {

		/** @brief Virtual function table */ 
		FLM_CallbackVft		vft;
		/** @brief Handle to the corresponding FLM object */
		FLM_Handle          handle;
		/** @brief Reference to the private data - to the caller data struct */
		void*               privateData;
	};

	/* Interface */
	/**
	*  @brief   : Initializes the FLM component: opens queue, creates task,
	*				initializes and runs the FLM
	*
	*  @param[in]   priority	task priority
	*  @param[in]   stackSize	task stack size
	*
	*  @return      returns 0 if the operation completed successfully,
	*               otherwise error reason.
	*/
	FLM_STATUS FLM_Run(int priority, unsigned long stackSize);

	/**
	*  @brief  : Initializes the FLM component.
	*
	*  @return      FLM_STATUS - returns FLM_OK if the operation completed successfully,
	*               otherwise error reason.
	*/
	FLM_STATUS FLM_Init(void);

	/**
	*  @brief   : Performs clean up of the FLM component
	*
	*  @return      FLM_STATUS - returns FLM_OK if the operation completed successfully,
	*               otherwise error reason.
	*/
	FLM_STATUS FLM_Shutdown(void);

	/**
	*  @brief  : Open the new instance of FLM object.
	*                   The interface is asynchronous. The FLM_NFY_Open callback is called on the
	*                   operation completion.
	*
	*  @param[in, out]   cb  A new instance of the callback object has to be provided to the call.
	*                   the handle value shold be set to INVALID VALUE (-1). The reference
	*                   to the cb object is stored by the menager and used to identify callback
	*                   context. If the client is not interested in implementing some callback(s),
	*                   the NULL value should be provied. Thus it can be release only after the
	*                   notification on the close transfer call is received.
	*
	*  @return      FLM_STATUS - returns FLM_OK if the operation completed successfully,
	*               otherwise error reason.
	*/
	FLM_STATUS FLM_Open(FLM_CallbackObject* cb);

	/**
	*  @brief  : Terminates the transfer process and destroys the object.
	*                   The interface is asynchronous. The FLM_NFY_Close callback is called on the
	*                   operation completion.
	*
	*  @param[in]   handle  handle to the FLM object
	*
	*  @return      FLM_STATUS - returns FLM_OK if the operation completed successfully,
	*               otherwise error reason.
	*/
	FLM_STATUS FLM_Close(FLM_Handle handle);

	/**
	*  @brief  : Set transfer option for the FLM object. The option list can be released
	*                   only after the notification is received.
	*                   The interface is asynchronous. The FLM_NFY_SetOpt callback is called on the
	*                   operation completion.
	*
	*  @param[in]   handle  handle to the FLM object
	*  @param[in]   optList list of option-value pairs
	*
	*  @return      FLM_STATUS - returns FLM_OK if the operation completed successfully,
	*               otherwise error reason.
	*/
	FLM_STATUS FLM_SetOpt(FLM_Handle handle, FLM_OPTION_VALUE_LIST* optList);

	/**
	*  @brief  : Request internal information from the FLM object. The values are ready only after the
	*                   operation notification is received. The info list can be released
	*                   only after the notification is received.
	*                   The interface is asynchronous. The FLM_NFY_GetInfo callback is called on the
	*                   operation completion.
	*
	*  @param[in]   handle  handle to the FLM object
	*  @param[in]   infoList list of info-value pairs
	*
	*  @return      FLM_STATUS - returns FLM_OK if the operation completed successfully,
	*               otherwise error reason.
	*/
	FLM_STATUS FLM_GetInfo(FLM_Handle handle, FLM_INFO_VALUE_LIST* infoList);

	/**
	*  @brief  : Request for reading the from the data section.
	*                   The interface is asynchronous. The FLM_NFY_ReadData callback is called on the
	*                   operation completion.
	*
	*  @param[in]   handle  handle to the FLM object
	*  @param[in]   buf     buffer to receive the data
	*  @param[in]   length  buffer's length
	*
	*  @return      FLM_STATUS - returns FLM_OK if the operation completed successfully,
	*               otherwise error reason.
	*/
	FLM_STATUS FLM_ReadData(FLM_Handle handle, char* buf, FLM_size_t length);

	/**
	*  @brief  : Request for suspending reading the from the data section.
	*                   The interface is asynchronous. The FLM_NFY_Suspend callback is called on the
	*                   operation completion.
	*
	*  @param[in]   handle  handle to the FLM object
	*
	*  @return      FLM_STATUS - returns FLM_OK if the operation completed successfully,
	*               otherwise error reason.
	*/
	FLM_STATUS FLM_Suspend(FLM_Handle handle);


	/**
	*  @brief  : Request for reading the from the header section.
	*                   The interface is asynchronous. The FLM_NFY_ReadHeader callback is called on the
	*                   operation completion.
	*
	*  @param[in]   handle  handle to the FLM object
	*  @param[in]   buf     buffer to receive the header
	*  @param[in]   length  buffer's length
	*
	*  @return      FLM_STATUS - returns FLM_OK if the operation completed successfully,
	*               otherwise error reason.
	*/
	FLM_STATUS FLM_ReadHeader(FLM_Handle handle, char* buf, FLM_size_t length);

	/**
	*  @brief  : Request for writing the to the data section.
	*                   The interface is asynchronous. The FLM_NFY_WriteData callback is called on the
	*                   operation completion.
	*
	*  @param[in]   handle  handle to the FLM object
	*  @param[in]   buf     buffer to write
	*  @param[in]   length  buffer's length
	*
	*  @return      FLM_STATUS - returns FLM_OK if the operation completed successfully,
	*               otherwise error reason.
	*/
	FLM_STATUS FLM_WriteData(FLM_Handle handle, char* buf, FLM_size_t length);

	/**
	*  @brief  : Request for writing the to the header.
	*                   The interface is asynchronous. The FLM_NFY_WriteHeader callback is called on the
	*                   operation completion.
	*
	*  @param[in]   handle  handle to the FLM object
	*  @param[in]   buf     buffer to write
	*  @param[in]   length  buffer's length
	*
	*  @return      FLM_STATUS - returns FLM_OK if the operation completed successfully,
	*               otherwise error reason.
	*/
	FLM_STATUS FLM_WriteHeader(FLM_Handle handle, char* buf, FLM_size_t length);

	/**
	*  @brief  :   Gives the extended error code. Client can query this fn for any error
    *              reported by FLM. If FLM has a valid error code, it will return that,
    *              in all other cases, client will get XSTATUS_IP_ERR_INTERNAL.
	*
    *  @param[in]   handle  handle to the FLM object,
    *               XSTATUS *extended_err - ptr where extended error code will be copied.
    *               Client should provide a valid (non NULL)ptr.
	*
    *  @return     FLM_STATUS - returns FLM_OK if the operation completed successfully,
    *               otherwise error reason.
	*/
	FLM_STATUS FLM_GetExtendedErrorCode(FLM_Handle handle, XSTATUS *extended_err);

    /**
    *  @brief  : Request for aborting the object acquisition.
    *            FLM will notify with nfyAbort.
    *            The client can get any possible notifications from FLM
    *            before FLM notifies nfyAbort.
    *            Once the client gets nfyAbort, it should call
    *            FLM_Close().
    *
    *  @param[in]   handle  handle to the FLM object
    *
    *  @return      FLM_STATUS - returns FLM_OK if the operation completed successfully,
    *               otherwise error reason.
    */
    FLM_STATUS FLM_Abort(FLM_Handle handle);


#ifdef __cplusplus
}
#endif

#endif
