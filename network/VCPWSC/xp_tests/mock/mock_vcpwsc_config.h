
#include <np.h>
#ifndef __NPM_DEPENDENCIE_H__
#define __NPM_DEPENDENCIE_H__


/* CMCF Includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"

/* General includes */
#include "type.h"

/* CiscoSafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include <safe_lib.h>
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

#include "vcpwsc_api.h"
#include "vcpwsc_cfg.h"

static SYSTEM_STATUS NPM_SYSTEMCONFIG_Init(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = SYSTEM_STATUS_OK;
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                              "SYSTEMCONFIG_Init",
                                                              &return_value,
                                                              sizeof(return_value))))
       {
           NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
       }
       return return_value;
}

static SYSTEM_STATUS NPM_SYSTEMCONFIG_Term(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = SYSTEM_STATUS_OK;
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                              "SYSTEMCONFIG_Term",
                                                              &return_value,
                                                              sizeof(return_value))))
       {
           NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
       }
       return return_value;
}

static SYSTEM_STATUS NPM_SYSTEMCONFIG_OpenFile(const char *filename,
                                    SYSTEMCONFIG_HANDLE *handle)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = SYSTEMCONFIG_STATUS_NOT_OK;
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                              "SYSTEMCONFIG_OpenFile",
                                                              &return_value,
                                                              sizeof(return_value))))
        {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
        }
           return return_value;
}

static SYSTEM_STATUS NPM_SYSTEMCONFIG_CloseFile(SYSTEMCONFIG_HANDLE handle)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = SYSTEMCONFIG_STATUS_NOT_OK;
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                              "SYSTEMCONFIG_CloseFile",
                                                              &return_value,
                                                              sizeof(return_value))))
       {
           NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
       }
               return return_value;
}

#endif
