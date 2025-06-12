/**
 * @file    utils_raw_socket_wnd.c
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
#include <nds/xnet.h>
#include <nds/xrawsock.h>

/* private include */
#include <utils_priv_int.h>


/********************************************************************************/
/*** P U B L I C  I N T E R F A C E ****************************************/
/********************************************************************************/


/*!
 *@brief
 *  xnet_create_raw_socket creates a raw network socket that bypasses the TCP/IP stack.
 * Prerequisites: The API library has been initialised.
 * Parameter    Type                 Direction    Description
 * ifName       XNetIfName           Input        The name of the interface associated with the
 *                                                raw socket.
 * flags        uint32_t             Input        The POSIX flags to be applied to the socket.
 *                                                This value shall be zero or O_NONBLOCK.
 * socketFilter XNetFilterSettings*  Input        A pointer to the filter parameters to be
 *                                                applied to incoming packets on this socket.
 */
int xnet_create_raw_socket(
		const XNetIfName ifName,
		const uint32_t flags,
		const XNetFilterSettings *const sockFilter)
{

	OSI_UTILITIES_INFO(("The implementation has been stubbed for STBS.Success will be returned for all cases."));
	return 0;
}

/*!
 *@brief
 *  xnet_close_raw_socket closes a raw socket and release any resources.
 * Prerequisites : The API library has been initialised. The socket has previously been created
 * by a call to xnet_create_raw_socket.
 * Parameter    Type                  Direction   Description
 * socket       int                   Input       The raw socket to be closed.
 */
void xnet_close_raw_socket(const int socket)
{
	OSI_UTILITIES_INFO(("The implementation has been stubbed for STBS.Success will be returned for all cases."));
}

