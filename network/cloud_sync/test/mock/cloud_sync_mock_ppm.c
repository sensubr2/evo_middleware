/****************************************************
 *  apippm.c
 *  Created on: 07-Jul-2014 3:22:54 PM
 *  Implementation of the Class apippm
 *  Original author: shrinivask
 ****************************************************/

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include "type.h"

#include "apippm.h"
#include "ppm_helper.h"

PPM_API_STATUS PPM_Init()
{
    return PPM_API_STATUS_OK;
}

PPM_API_STATUS PPM_API_RegisterClient(const char *client_name,
                                      PPM_API_CLIENT_HANDLE *client_handle)
{
    *client_handle = 0xF00D;
    return PPM_API_STATUS_OK;
}

PPM_API_STATUS PPM_API_UnRegisterClient(PPM_API_CLIENT_HANDLE client_handle)
{
    return PPM_API_STATUS_OK;
}
PPM_API_STATUS PPM_API_RegisterNotificationListener(PPM_API_CLIENT_HANDLE client_handle,
                                                    PPM_API_NOTIFICATION_LISTENER ppm_listener)
{
    return PPM_API_STATUS_OK;
}
