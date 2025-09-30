/**
 * @file        http_sysinit.h
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2006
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
 * @project             $project $
 * @component           $component $
 * @interface           $filename$
 * @identifier          $id   $
 * @creation            $date $
 * @author              $author $
 * @version             $revision $
 * @modification        $author:$$date:$$modtime:$
 *
 * @brief       SYSINIT runlevel transition handler for HTTP component
 */
#ifndef _HTTP_SYSINIT_H
#define _HTTP_SYSINIT_H

#include "sysinit_api.h"

/**
 * @struct _HTTP_tStateTransitionDescriptor_t
 * 
 * SYSINIT state transition descriptor
 */
typedef struct _HTTP_tStateTransitionDescriptor_t
{
    char *pStateTransitionDescription;
    SYSINIT_RunLevelRequest FromState;
    SYSINIT_RunLevelRequest ToState;
} HTTP_tStateTransition_t;

#endif
