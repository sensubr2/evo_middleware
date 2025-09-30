/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name			:  MLC2
*  Task/Module Name		:
*  File Name			:  mlc2api.h
*  Author				:
*  Originated			:
*
*  DESCRIPTION			: API for mlc
******************************************************************************/
#ifndef __MLC2_API_H__
#define __MLC2_API_H__


/******************       INCLUDES       ***********************************/
#include "mlc2types.h"


/******************       API FUNCTIONS       ******************************/
/*
* Function: mlc2_init()
* Description: initialization function. must be called exactly once.
*/
void mlc2_init(void);




/*
* Function; mlc2_memoryContextCreate
* Description: Add memory context (an initialized memory area and strategy)
* Parameters: [in]	heap - pointer to beginning of heap
*			  [in]  size - size of allocated memory area beginning at 'heap'.
*					relevant only if pStrategy is NULL
*			  [in]	pStrategy - memory handlers. If NULL, default memory strategy
*					is used
*			  [out]	outMemContext - the memory context created.
* Return value: MLC2_OK - memory added
*				MLC2_NO_RESOURCES - max number of memory contexts exceeded.
* Notifications: synchronous
*/
mlc2_status mlc2_memoryContextCreate(void* heap,
									 unsigned long size,
									 mem_handling_strategy *pStrategy,
									 mlc2_memory_handle* outMemContext);


/*
* Function; mlc2_ memoryContextDestroy
* Description: Release existing memory context.
* Preconditions: All sources opened with this memory are closed and related
*				 notifications arrived.
* Parameters: [in]	memory - handle to memory context
* Return value: void
* Notifications: synchronous
*/
void mlc2_memoryContextDestroy (mlc2_memory_handle memory);


/*
* Function: mlc2_open
* Description: Open a source and prepare for use by downloading DEM.
* NOTE: If the source location is the stream (T1, T2) the client must
*	 connect to the stream after calling this function.
* The function may be called multiple times by the same client with different
* "memory" handles and by multiple clients. In addition, different sources
* may be used with the same memory and client.
* Parameters: [in]	sourceLocator - String specifying the source of the modules.
*		   [in]	memHandle - handle to memory context to use for that carousel
*		   [in]	client - handle of client
*		   [in]	pUserData - for callback
*		   [out] outContext - handle to be used in subsequent calls.
* Return value: MLC2_OK - request will be processed.
*				MLC2_BAD_PARAMETER - sourceLocator has wrong format.
*				MLC2_NO_RESOURCE - too many contexts, or (in EN2 only) the tuner is
*				already used by another OPENTV stream.
* Notifications: MLC2_NOTIFY_SOURCE_OPEN
*				 MLC2_NOTIFY_SOURCE_OPEN_FAILED
*/
mlc2_status mlc2_open(char* sourceLocator,
					  mlc2_memory_handle memHandle,
					  mlc2_callback client,
					  void* pUserData,
					  mlc2_context_handle* outContext);


/*
* Function: mlc2_prepareClose
* Description:  Make preperations for closing a source of an mlc2_context. The memory context and client
*				handle related to this context remain valid.
* Precondition: All transactions owned by this context must be released
* Parameters:	[in]	context - context to close
*				[in]	pUserData - user data for callback
* Return value:	MLC2_OK - request will be processed
*				MLC2_RESOURCE_IN_USE - the context still has an unreleased transaction
* Notifications: MLC2_NOTIFY_SOURCE_CLOSE_READY
*/
mlc2_status mlc2_prepareClose(mlc2_context_handle context, void *pUserData );

/*
* Function: mlc2_close
* Description:  free the mlc2_context.
* Precondition: A notification of either MLC2_NOTIFY_SOURCE_CLOSE_READY or
*               MLC2_NOTIFY_SOURCE_OPEN_FAILED has arrived.
* Parameters:	[in]	context - context to close
* Return value: MLC2_OK - context is free
*               MLC2_ERROR - bad context or context cannot be freed because it is not closed
* Notifications: synchronous
*/
mlc2_status mlc2_close(mlc2_context_handle context);

/*
* Function: mlc2_loadModules
*
* Description:	Starts a transaction. After the transaction is loaded,
*				the MLC will notify the caller when the transaction is superseded
*				(i.e. changed in the DEM). The MLC will not issue such notification
*				where the transaction was released using the mlc2_releaseModules function.
*				This call must be followed by mlc2_releaseTransaction().
*
* Preconditions:
*		1.	The source belonging to the context is open (i.e.
*			MLC2_NOTIFY_SOURCE_OPEN notification arrived)
*		2.	None of the modules in the transaction was requested in another
*			transaction with different context. (A module may, however, be a part of
*			more than one transaction if they share the same context).
*
* Parameters:	[in]	context - context of this transaction
*				[in]	pModules - the modules to load
*				[in]	cb - callback function for this transaction
*				[in]	pUserData - to be used when the callback function is called.
*				[out]	outTransaction - transaction handle
*
* Return value:	MLC2_OK
*				MLC2_ERROR - for one of the following reasons:
*					Context is not a valid handle
*					Context is not open
*					One of the modules was already requested in another transaction with
*					different memory.
*
* Notifications:	MLC2_NOTIFY_TRANSACTION_LOADED
*					MLC2_NOTIFY_TRANSACTION_LOAD_FAILED
*					MLC2_NOTIFY_INSUFFICIENT_MEMORY
*					MLC2_NOTIFY_MODULE_GONE
*			If the modules were successfully loaded, the user will be further notified when
*			the transaction is superseded. A transaction will be considered as superseded
*			also when one of the modules is gone. The notification type will then be:
*			MLC2_NOTIFY_TRANSACTION_SUPERSEDED
*/
mlc2_status mlc2_loadModules(mlc2_context_handle context,
							 mlc2_modules_list *pModules,
							 mlc2_callback cb,
							 void *pUserData,
							 mlc2_tx_handle *outTransaction);



/*
* Function:		Mlc2_releaseTransaction
*
* Description:	Release the modules in a transaction, or stops the transaction if not
*				yet loaded.
*				The MLC will not send TRANSACTION_SUPERSEDED messages regarding the
*				transaction after this call, but the user should take care of such
*				messages that are already in the message queue.
*
* Parameters:	[in]	transaction - handle of the transaction
*
* Return value: NONE
*
* Notifications: synchronous
*/
void mlc2_releaseTransaction (mlc2_tx_handle transaction);



/*
* Function: mlc2_isModuleGone
*
* Description:	In case MLC2_NOTIFY_MODULE_GONE was received, TRUE means that this module
*				did not exist in the DEM when the MLC tried to load the transaction.
*				In case the transaction succeeded, there is no point in calling this
*				function, until  MLC2_NOTIFY_TRANSACTION_SUPERSEDED is received.
*				After this happens, TRUE means that the module disappeared from the DEM.
*
* Parameters:	[in]	transaction - the transaction to which the module belongs
*				[in]	modName	 - name of the module
*
* Return value:	TRUE if gone, FALSE if not.
*
* Notifications: synchronous
*/
mlc2_bool mlc2_txIsModuleGone(mlc2_tx_handle transaction, char *modName);



/*
* Desctiption:	mlc2_txGetModuleData
*
* Return pointer to data and the size of the loaded module version.
* Parameters:	[in]	transaction - the transaction to which the module belongs
*				[in]	modName	 - name of the module
*				[out]	outData	 - pointer to the module's data
*				[out]	outSize	- size of the module
*
* Return value:	NONE
*
* Notifications: synchronous
*/
void mlc2_txGetModuleData (mlc2_tx_handle transaction,
						   char *modName,
						   void **outData,
						   unsigned long *outSize);


/*
* Description: mlc2_txGetModuleDemFlags
*
* Return DEM flags of the loaded module.
*
* Parameters:	[in]	transaction - the transaction to which the module belongs
*				[in]	modName	 - name of the module
*				[out]	outFlags	- DEM flags
*
* Return value:	NONE
*
* Notifications: synchronous
*/
void mlc2_txGetModuleDemFlags(mlc2_tx_handle transaction, char *modName, unsigned long *outFlags);


/*
* Description: mlc2_ txGetModuleDirFlags
*
* Return directory flags of the loaded module.
*
* Parameters:	[in]	transaction - the transaction to which the module belongs
*				[in]	modName	 - name of the module
*				[out]	outFlags	- directory flags
*
* Return value: NONE
*
* Notifications: synchronous
*/
void mlc2_txGetModuleDirFlags (mlc2_tx_handle transaction, char *modName, unsigned long *outFlags);




#endif
