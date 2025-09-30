/*
Copyright (c) NDS Limited 2005
 
P R O P R I E T A R Y & C O N F I D E N T I A L
 
The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <pthread.h>
#include <unistd.h>
#include "mock_UPNP.h"
#include "Automated.h"

/******************************************************************************
 * Details for UpnpResolveURL
 *****************************************************************************/
static FUNC_TYPE_UpnpResolveURL f_UpnpResolveURL = NULL;
void Register_Mock_UpnpResolveURL(FUNC_TYPE_UpnpResolveURL fn_ptr)
{
    f_UpnpResolveURL = fn_ptr;
}

int UpnpResolveURL(IN const char *BaseURL,
                               IN const char *RelURL,
                               OUT char *AbsURL)
{
    if (NULL == f_UpnpResolveURL)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpResolveURL)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpResolveURL(BaseURL,
                                RelURL,
                                AbsURL);
    }
}

/******************************************************************************
 * Details for UpnpMakeAction
 *****************************************************************************/
static FUNC_TYPE_UpnpMakeAction f_UpnpMakeAction = NULL;
void Register_Mock_UpnpMakeAction(FUNC_TYPE_UpnpMakeAction fn_ptr)
{
    f_UpnpMakeAction = fn_ptr;
}

SYSTEMUTIL_XML_Document_t UpnpMakeAction(IN const char *ActionName,
                                           IN const char *ServType,
                                           IN int NumArg,
                                           IN const char *Arg,
                                           IN ...)
{
    va_list ap;
    va_start(ap, Arg);
    if (NULL == f_UpnpMakeAction)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpMakeAction)!");
        return(SYSTEMUTIL_XML_Document_t)(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpMakeAction(ActionName,
                                ServType,
                                NumArg,
                                Arg,
                                ap);
    }
    va_end(ap);
}

/******************************************************************************
 * Details for UpnpAddToAction
 *****************************************************************************/
static FUNC_TYPE_UpnpAddToAction f_UpnpAddToAction = NULL;
void Register_Mock_UpnpAddToAction(FUNC_TYPE_UpnpAddToAction fn_ptr)
{
    f_UpnpAddToAction = fn_ptr;
}

int UpnpAddToAction(IN OUT SYSTEMUTIL_XML_Document_t *ActionDoc,
                                IN const char *ActionName,
                                IN const char *ServType,
                                IN const char *ArgName,
                                IN const char *ArgVal)
{
    if (NULL == f_UpnpAddToAction)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpAddToAction)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpAddToAction(ActionDoc,
                                 ActionName,
                                 ServType,
                                 ArgName,
                                 ArgVal);
    }
}

/******************************************************************************
 * Details for UpnpMakeActionResponse
 *****************************************************************************/
static FUNC_TYPE_UpnpMakeActionResponse f_UpnpMakeActionResponse = NULL;
void Register_Mock_UpnpMakeActionResponse(FUNC_TYPE_UpnpMakeActionResponse fn_ptr)
{
    f_UpnpMakeActionResponse = fn_ptr;
}

SYSTEMUTIL_XML_Document_t UpnpMakeActionResponse(IN const char *ActionName,
                                                   IN const char *ServType,
                                                   IN int NumArg,
                                                   IN const char *Arg,
                                                   IN ...)
{
    va_list ap;
    va_start(ap, Arg);
    if (NULL == f_UpnpMakeActionResponse)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpMakeActionResponse)!");
        return(SYSTEMUTIL_XML_Document_t)(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpMakeActionResponse(ActionName,
                                        ServType,
                                        NumArg,
                                        Arg,
                                        ap);
    }
    va_end(ap);
}

/******************************************************************************
 * Details for UpnpAddToActionResponse
 *****************************************************************************/
static FUNC_TYPE_UpnpAddToActionResponse f_UpnpAddToActionResponse = NULL;
void Register_Mock_UpnpAddToActionResponse(FUNC_TYPE_UpnpAddToActionResponse fn_ptr)
{
    f_UpnpAddToActionResponse = fn_ptr;
}

int UpnpAddToActionResponse(IN OUT SYSTEMUTIL_XML_Document_t *ActionResponse,
                                        IN const char *ActionName,
                                        IN const char *ServType,
                                        IN const char *ArgName,
                                        IN const char *ArgVal)
{
    if (NULL == f_UpnpAddToActionResponse)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpAddToActionResponse)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpAddToActionResponse(ActionResponse,
                                         ActionName,
                                         ServType,
                                         ArgName,
                                         ArgVal);
    }
}

/******************************************************************************
 * Details for UpnpAddToPropertySet
 *****************************************************************************/
static FUNC_TYPE_UpnpAddToPropertySet f_UpnpAddToPropertySet = NULL;
void Register_Mock_UpnpAddToPropertySet(FUNC_TYPE_UpnpAddToPropertySet fn_ptr)
{
    f_UpnpAddToPropertySet = fn_ptr;
}

int UpnpAddToPropertySet(IN OUT SYSTEMUTIL_XML_Document_t *PropSet,
                                     IN const char *ArgName,
                                     IN const char *ArgVal)
{
    if (NULL == f_UpnpAddToPropertySet)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpAddToPropertySet)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpAddToPropertySet(PropSet,
                                      ArgName,
                                      ArgVal);
    }
}

/******************************************************************************
 * Details for UpnpCreatePropertySet
 *****************************************************************************/
static FUNC_TYPE_UpnpCreatePropertySet f_UpnpCreatePropertySet = NULL;
void Register_Mock_UpnpCreatePropertySet(FUNC_TYPE_UpnpCreatePropertySet fn_ptr)
{
    f_UpnpCreatePropertySet = fn_ptr;
}

SYSTEMUTIL_XML_Document_t UpnpCreatePropertySet(IN int NumArg,
                                                  IN const char *Arg,
                                                  IN ...)
{
    va_list ap;
    va_start(ap, Arg);
    if (NULL == f_UpnpCreatePropertySet)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpCreatePropertySet)!");
        return(SYSTEMUTIL_XML_Document_t)(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpCreatePropertySet(NumArg,
                                       Arg,
                                       ap);
    }
    va_end(ap);
}

/******************************************************************************
 * Details for UpnpGetErrorMessage
 *****************************************************************************/
static FUNC_TYPE_UpnpGetErrorMessage f_UpnpGetErrorMessage = NULL;
void Register_Mock_UpnpGetErrorMessage(FUNC_TYPE_UpnpGetErrorMessage fn_ptr)
{
    f_UpnpGetErrorMessage = fn_ptr;
}

const char * UpnpGetErrorMessage(int errorcode)
{
    if (NULL == f_UpnpGetErrorMessage)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpGetErrorMessage)!");
        return(const char *)(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpGetErrorMessage(errorcode);
    }
}

/******************************************************************************
 * Common
 *****************************************************************************/
void UnRegister_Mocks_upnptools(void)
{
    f_UpnpResolveURL = NULL;
    f_UpnpMakeAction = NULL;
    f_UpnpAddToAction = NULL;
    f_UpnpMakeActionResponse = NULL;
    f_UpnpAddToActionResponse = NULL;
    f_UpnpAddToPropertySet = NULL;
    f_UpnpCreatePropertySet = NULL;
    f_UpnpGetErrorMessage = NULL;
}

