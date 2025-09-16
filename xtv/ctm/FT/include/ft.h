#ifndef __FT_H__
#define __FT_H__

/**
*  @file                 ft.h
*  @author               Yukelson Dmitry
*  @date                 30 Nov 2006
*  @brief description    The interface to the File Transfer conponent
*/

#include <xtvtypes.h>
#include "ft_types.h"
#include "ft_status.h"
#include "ct_types.h"

/** 
	File Transfer is a component that is responsible for data transfer to and from the STB. 
*/

#ifdef __cplusplus
extern "C" {
#endif 

	typedef struct _FT_ProgressListener FT_ProgressListener;

	/**
	*  @class				: FT_ProgressListener
	*  @brief description	: File Transfer ProgressListener is an interface to be 
	*					realized by FT clients that want to receive notifications 
	*					on data transfer progress and status change.
	*/
	typedef struct _FT_ProgressListener {
		/**
		*  Description  : callback, notifies on transfer progress with predefined granularity
		*
		*  @param[in]   self           pointer to the listener instance
		*  @param[in]   handle         handle to the transfer object for which the
		*                              notification is sent
		*  @param[in]   event          code of the event that triggered current notification
		*  @param[in]   byteCount      total byte count processed in current request at current notification
		*/
		void(*FT_Notify)(FT_ProgressListener* self, FT_TransferHandle handle,
			FT_TriggerEvent event, CT_size_t byteCount);
	} FT_ProgressListener;

	/**
	*  Public Methods
	*/

	/**
	*  Description   : Initializes the FT component: opens queue, creates task,
	*				initializes and starts the FT
	*
	*  @param[in]   priority	task priority
	*  @param[in]   stackSize	task stack size
	*
	*  @param[in]	queue		Pointer to the message queue
	*
	*  @return      returns 0 if the operation completed successfully,
	*               otherwise error reason.
	*/
	int FT_Run(int priority);

	/**
	*  Description   : Performs clean up of the FT component
	*
	*  @return      returns 0 if the operation completed successfully,
	*               otherwise error reason.
	*/
	int FT_Shutdown();

	/**
	*  Description  : Constructs a new transfer object.
	*
	*  @param[out]  transfer	handle to the new transfer object.
	*
	*  @return      FT_STATUS - returns FT_OK if the operation completed successfully,
	*               otherwise error reason.
	*/
	FT_STATUS FT_TransferCreate(FT_TransferHandle* transfer);

	/**
	*  Description  : Starts the transfer process.
	*
	*  @param[in]   transfer	handle to the transfer object
	*  @param[in]   source		handle to the transfer source object
	*  @param[in]   sink		handle to the transfer sink object
	*  @param[in]   xconnection handle to XConnection object
	*
	*  @return      FT_STATUS - returns FT_OK if the operation completed successfully,
	*               otherwise error reason.
	*/
	FT_STATUS FT_TransferOpen(FT_TransferHandle transfer, FT_SourceHandle source, 
		FT_SinkHandle sink, XCONNECTION xconnection);

	/**
	*  Description  : Terminates the transfer process and destroys the object
	*
	*  @param[in]   transfer	handle to the transfer object
	*
	*  @return      FT_STATUS - returns FT_OK if the operation completed successfully,
	*               otherwise error reason.
	*/
	FT_STATUS FT_TransferClose(FT_TransferHandle transfer);

	/**
	*  Description  : Terminates the transfer progress
	*
	*  @param[in]   transfer	handle to the transfer object
	*
	*  @return      FT_STATUS - returns FT_OK if the operation completed successfully,
	*               otherwise error reason.
	*/
	FT_STATUS FT_TransferStop(FT_TransferHandle transfer);

	/**
	*  Description  : Controls progress notification granularity. 
	*  Multiple listeners can be added to the transfer. The listener object address is a primary identifier. 
	*
	*  @param[in]   transfer          handle to the transfer object
	*  @param[in]   listener          client listener object.
	*  @param[in]   byteThreshold     progress notify granularity in bytes
	*  @param[in]   minTimeInterval   min time in msec that shall pass between notifications,
	*                                 to avoid overloading system
	*  @param[in]   maxTimeInterval   max time in msec that shall pass between notifications,
	*                                 so that notifications are sent even when there is no progress
	*
	*  @return      FT_STATUS - returns FT_OK if the operation completed successfully,
	*               otherwise error reason.
	*/
	FT_STATUS FT_TransferSetProgressListener(FT_TransferHandle transfer,
		FT_ProgressListener* listener, unsigned int byteThreshold,
		unsigned int minTimeInterval, unsigned int maxTimeInterval);

	/**
	*  Description  : Returns error code for the last error event.
	*  To obtain relevant error code this function should be called in the context of
	*  the callback function in case of event type being FT_EV_ERROR.
	*
	*  @param[in]   hanlde		  handle to the FT transfer object
	*  @param[out]  errorCode     last error code
	*
	*  @return      FT_STATUS - returns FT_OK if the operation completed successfully,
	*               otherwise error reason.
	*/
	FT_STATUS FT_TransferGetLastError(FT_TransferHandle handle, FT_STATUS* errorCode);

	/**
	*  Description  : Constructs a new url source object.
	*
	*  @param[in]   url			location of the transfer source file
	*  @param[in]   offset		start read position of the data inside of the source file
	*  @param[in]   length		length  of the data to upload/download
	*  @param[out]  source		handle to the new source object.
	*
	*  @return      FT_STATUS - returns FT_OK if the operation completed successfully,
	*               otherwise error reason.
	*/
	FT_STATUS FT_CreateUrlSource(const char* url, XI64 offset, 
		XI64 length, FT_SourceHandle* source);

	/**
	*  Description  : Constructs a new url sink object.
	*
	*  @param[in]   url			location of the transfer destination file
	*  @param[in]   offset		start write position of the data inside of the destination file
	*  @param[in]   fsType		file system type (content or metadata)
	*  @param[out]  sink		handle to the new sink object.
	*
	*  @return      FT_STATUS - returns FT_OK if the operation completed successfully,
	*               otherwise error reason.
	*/
	FT_STATUS FT_CreateUrlSink(const char* url, XI64 offset,
		SinkFS fsType, FT_SinkHandle* sink);

#ifdef __cplusplus
}
#endif	

#endif


