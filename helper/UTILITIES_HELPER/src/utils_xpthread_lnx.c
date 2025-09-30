/**
 * @file    utils_xpthread_lnx.c
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2013
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 * @project         $project $
 * @component       $component $
 * @interface       $filename$
 * @identifier      $id   $
 * @creation        $date $
 * @author          $author $
 * @version         $revision $
 * @modification    $author:$$date:$$modtime:$
 *
 * @brief
 *
 */

/* helpers include */
#include <nds/xpthread.h>

/* private include */
#include <utils_priv_int.h>


#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <sys/prctl.h>
#include <pthread.h>
#include <stdlib.h>
#include <dlfcn.h>


/*Thread names can be atmost 16 characters long*/
#define MAX_NAME_LENGTH 16
#define LIB_PATH  "/lib/libpthread.so.0"


/**@name DEFINITIONS FOR FUNCTION RETURN VALUES
 * Definitions for function return values
 */
/*@{*/
#define SUCCESS 0
#define FAILURE -1
/*@}*/

/*!
 *@brief
 *  xpthread_setname sets the name string for the pthread.
 * Prerequisites: The API library has been initialised.
 * Parameter    Type                 Direction     Description
 * thread       pthread_t             Input        Pointer to the thread ID of the thread to name
 * 
 * threadName   char            	  Input        A NULL terminated ASCII string specifying the
 *                                                 name of the thread.
 */

	int32_t  
xpthread_setname( pthread_t *thread, const char *threadName)
{
	size_t length;
	void *handle; 
	int (*setname) (pthread_t thread, const char * name);
	char *error;	
	OSI_UTILITIES_ENTER();      

	length = strlen (threadName);
	if (length >= MAX_NAME_LENGTH){
		errno = ERANGE;
		OSI_UTILITIES_ERROR(("The thread name is more than 16 characters long \n"));
		OSI_UTILITIES_EXIT(FAILURE);
	}

	handle = dlopen(LIB_PATH, RTLD_LAZY);
	if (!handle) {
		OSI_UTILITIES_ERROR(("Error opening the pthread library\n"));
		dlclose(handle);
	}
	else{
		dlerror(); 
		setname = dlsym(handle, "pthread_setname_np");

		if ((error = dlerror()) != NULL){
			OSI_UTILITIES_INFO(("pthread_setname_np() is not supported by libpthread \n"));
			errno = ENOTSUP;
			dlclose(handle);
		}
		else{
			OSI_UTILITIES_INFO(("xpthread_setname_np returned : %d\n", (*setname)(*thread,threadName)));
			dlclose(handle);
			OSI_UTILITIES_EXIT(SUCCESS);
		}
	}

	/*If the API is called in thread context rename it else return error*/
	if (*thread == pthread_self()) {
		return prctl (PR_SET_NAME, threadName) ? -1 : 0;
	}

	else{
		OSI_UTILITIES_ERROR(("The API is not called in thread context \n"));
		OSI_UTILITIES_EXIT(FAILURE);
	}
}

/*!
 *@brief
 *  xpthread_mutex_setname sets the name string for the mutex variable.
 * Prerequisites: The API library has been initialised.
 * Parameter    Type                 Direction     Description
 * mutex       pthread_mutex_t       Input         Pointer to the mutex ID of the mutex to name
 * 
 * mutexName    char           	     Input         A NULL terminated ASCII string specifying the
 *                                                 name of the mutex.
 */
	int32_t  
xpthread_mutex_setname( pthread_mutex_t *mutex, const char *mutexName)
{
	size_t length;
	void *handle; 
	int (*setname) (pthread_mutex_t *mutex, const char * name);
	char *error;	
	OSI_UTILITIES_ENTER();      

	length = strlen (mutexName);
	if (length >= MAX_NAME_LENGTH){
		errno = ERANGE;
		OSI_UTILITIES_ERROR(("The mutex name is more than 15 characters long \n"));
		OSI_UTILITIES_EXIT(FAILURE);
	}

	handle = dlopen(LIB_PATH, RTLD_LAZY);
	if (!handle) {
		OSI_UTILITIES_ERROR(("Error opening the pthread library\n"));
		dlclose(handle);
		OSI_UTILITIES_EXIT(FAILURE);
	}
	else{
		dlerror();
		setname = dlsym(handle, "pthread_mutex_setname_np");

		if ((error = dlerror()) != NULL){
			OSI_UTILITIES_INFO(("pthread_mutex_setname_np() is not supported by libpthread \n"));
			errno = ENOTSUP;
			dlclose(handle);
			OSI_UTILITIES_EXIT(FAILURE);
		}
		else{
			OSI_UTILITIES_INFO(("xpthread_cond_setname_np returned : %d\n", (*setname)(mutex,mutexName)));
			dlclose(handle);
			OSI_UTILITIES_EXIT(SUCCESS);
		}
	}
}

/*!
 *@brief
 *  xpthread_cond_setname sets the name string for the cond variable.
 * Prerequisites: The API library has been initialised.
 * Parameter    Type                 Direction     Description
 * cond       pthread_cond_t       Input         Pointer to the cond ID of the cond to name
 * 
 * condName    char           	     Input         A NULL terminated ASCII string specifying the
 *                                                 name of the cond.
 */
	int32_t  
xpthread_cond_setname( pthread_cond_t *cond, const char *condName)
{
	size_t length;
	void *handle; 
	int (*setname) (pthread_cond_t *cond, const char * name);
	char *error;	
	OSI_UTILITIES_ENTER();      

	length = strlen (condName);
	if (length >= MAX_NAME_LENGTH){
		errno = ERANGE;
		OSI_UTILITIES_ERROR(("The cond name is more than 15 characters long \n"));
		OSI_UTILITIES_EXIT(FAILURE);
	}

	handle = dlopen(LIB_PATH, RTLD_LAZY);
	if (!handle) {
		OSI_UTILITIES_ERROR(("Error opening the pthread library\n"));
		dlclose(handle);
		OSI_UTILITIES_EXIT(FAILURE);
	}
	else{
		dlerror();
		setname = dlsym(handle, "pthread_cond_setname_np");

		if ((error = dlerror()) != NULL){
			OSI_UTILITIES_INFO(("pthread_cond_setname_np() is not supported by libpthread \n"));
			errno = ENOTSUP;
			dlclose(handle);
			OSI_UTILITIES_EXIT(FAILURE);
		}
		else{
			OSI_UTILITIES_INFO(("xpthread_cond_setname_np returned : %d\n", (*setname)(cond,condName)));
			dlclose(handle);
			OSI_UTILITIES_EXIT(SUCCESS);
		}
	}
}

