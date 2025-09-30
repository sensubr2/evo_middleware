
/*
    Copyright (c) NDS Limited 2007
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef SSL_COMMON_H_
#define SSL_COMMON_H_

/** 
 * @mainpage SSL - SSL
 * 
 * SSL Common Header File
 *
 *
 *
 * @author Guy HERMANN
 * @version 1.0.0
 * @date 2007/10/10
 *
 * The Memory Manager (MEMMAN) is in charge of memory management. It is a
 * library called by the other components to create pools and request memory
 * blocks within these pools. A default memory pool is also available.
 * Three types of allocations are provided within any pool:
 * <ul>
 * <li> Static block allocations: these are equivalent to the allocation
 *      functions provided by a standard libC
 * <li> Fixed-size element allocators: these allow to pre-allocate frames
 *      of fixed size elements. A pre-allocated frame is expandable, i.e. it can
 *      be automatically extended when no more elements are available.
 * <li> Moveable blocks: these are referred to by a handle, and can be
 *      defragmented. This is very useful for handling objects which have
 *      very different life cycles.
 * </ul>
 * The Memory Manager also provides some monitoring and debugging features.
 *
 */

/** @addtogroup SSL_GROUP
  * The following component interface belongs to group MEMMAN_GROUP as described in the system architecture document
  *  @{
  */

#include "system_common.h"
#include <ssl.h>


#define SSL_API_ID (1)
/*!< @brief SSL_API_ID identifier. */

/** @brief Success or failure status of SSL_API methods. */

#define SSL_API_STATUS_OK           SYSTEM_MAKE_COMPONENT_STATUS(72, 1, 0,   0)
/*!< @brief Success status for SSL_API. */

#define SSL_API_STATUS_FAILURE      SYSTEM_MAKE_COMPONENT_STATUS(72, 1, 2, 1)


/** @} 
    * End of group belonging
    */

#endif /*  */

