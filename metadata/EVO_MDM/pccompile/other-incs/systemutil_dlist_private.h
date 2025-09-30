/**
 * @verbatim
 *
 * Copyright (c) NDS Limited 2005-2008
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
 * @brief   Thread wrapper API    
 */

#ifndef _SYSTEMUTIL_DLIST_PRIVATE_H_
#define _SYSTEMUTIL_DLIST_PRIVATE_H_

#ifdef CDI
#include <pthread.h>
#include <sched.h>
#include <limits.h>
#include <semaphore.h>
#endif
#include <time.h>

#include "systemutil_common.h"
#include "system_common.h"
#include "systemutil_ctx.h"

#ifdef __cplusplus
extern  "C"
{
#endif

/*****************************************************************************/
/*** D E F I N E S (private) *************************************************/
/*****************************************************************************/

/* backward compatibility */
#define SYSTEMUTIL_DLIST_List_TAG SYSTEMUTIL_DLIST_ListTag
#define SYSTEMUTIL_DLIST_ListNode_TAG SYSTEMUTIL_DLIST_ListNodeTag

/*****************************************************************************/
/*** T Y P E D E F S *********************************************************/
/*****************************************************************************/

/**
 * @struct SYSTEMUTIL_DLIST_ListNode_t
 */
struct SYSTEMUTIL_DLIST_ListNodeTag
{
    uint32_t magic;
    struct SYSTEMUTIL_DLIST_ListNode_TAG * ptListNodeNext;
    struct SYSTEMUTIL_DLIST_ListNode_TAG * ptListNodePrev;
    void   *pvListNodeData;
    SYSTEMUTIL_CTX_Context ctx;
};




#ifdef __cplusplus
};
#endif

#endif         /* _SYSTEMUTIL_DLIST_PRIVATE_H_ */
