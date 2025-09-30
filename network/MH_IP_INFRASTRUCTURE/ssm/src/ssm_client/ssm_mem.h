/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:


    Change History

    Date        Author      Description
    04/03/06    N. Garbett  Initial File


*************************************************************************/

#ifndef SSM_MEMCLIENT_H
#define SSM_MEMCLIENT_H

#include <stdint.h>

/** @brief malloc memory and record memory range for SSM
  * @param[in] size of memory block to malloc
  * @return pointer to memory block allocated or NULL if unsuccessful
  *
  */
void * SSM_malloc(size_t size);


/** @brief free memory block previously allocated by malloc
  * @param[in] memPtr pointer to memory block to free
  * @return Nothing
  *
  */
void SSM_free(void * memPtr);

#endif /* SSM_MEMCLIENT_H */



