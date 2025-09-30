/**
 * @file    utils_xpthread_wnd.c
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2012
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


/********************************************************************************/
/*** P U B L I C  I N T E R F A C E ****************************************/
/********************************************************************************/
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

	OSI_UTILITIES_INFO(("The implementation has been stubbed for STBS.Success will be returned for all cases."));
	return 0;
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

	OSI_UTILITIES_INFO(("The implementation has been stubbed for STBS.Success will be returned for all cases."));
	return 0;
}

/*!
 *@brief
 *  xpthread_cond_setname sets the name string for the condition variable.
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

	OSI_UTILITIES_INFO(("The implementation has been stubbed for STBS.Success will be returned for all cases."));
	return 0;
}


