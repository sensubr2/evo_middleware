/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * uplayer.cpp
 * ============================
 *
 * @Author -
 * @Created date -
 *
 * @brief This file contains mock implementations for external dependencies of uplayer.c
 */

#include "uplayerMock.h"

/* C wrapper function implementations for external dependencies */
extern "C" {

/* XDEBUG functions */
XSTATUS XDEBUG_RegisterComp(const char *comp_name, unsigned char *comp_id,
                            XBOOL enabled, XULONG default_levels,
                            const char *version_string, void *unit_test_cb)
{
    /* Return success for initialization */
    return XSTATUS_OK;
}

/* UCOS functions */
OS_EVENT* OSSemCreate(USHORT value)
{
    return GetInstance<Player_uplayerMock>().OSSemCreate((ULONG)value);
}

void OSSemPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
{
    GetInstance<Player_uplayerMock>().OSSemPend(pevent, (ULONG)timeout,
                                                  (BYTE*)err);
}

OS_STATUS OSSemPost(OS_EVENT *pevent)
{
    return (OS_STATUS)GetInstance<Player_uplayerMock>().OSSemPost(pevent);
}

/* Player notification functions */
void NotifyStopSession(ULONG context_id, BOOLEAN is_hddplay)
{
    /* No-op */
}

STATUS PLAYER_HandleFSMInput(PLAYER_SESSION_INSTANCE *session, PLAYER_INPUT player_input)
{
    /* Return success */
    return PLAYER_STATUS_OK;
}

/* Content utility functions */
STATUS CU_GetContentType(unsigned char *content_identifier, CU_CONTENT_TYPE *type)
{
    /* Return a default content type */
    if (type) *type = CU_CONTENT_TYPE_SERVICE;
    return OK;
}

STATUS CU_GetContentSource(unsigned char *content_identifier, CU_CONTENT_SOURCE *source)
{
    /* Return a default content source */
    if (source) *source = CU_CONTENT_SOURCE_LOCAL;
    return OK;
}

}


