/*<<<<<<<<<<<<<<<<<<<<<<<<< NSL  STUB  >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/

#include "xtt333.h"

/*===========================================================================*/
NSL_STATUS NSL_StartNetworkService (char                   *component,
                                   NSL_FN_NewNodeNotify   fnNewNodeNotify,
                                   NSL_FN_ConnOpenNotify  fnConnOpenNotify,
                                   NSL_FN_ConnCloseNotify	fnConnCloseNotify,
                                   NSL_FN_ReceiveNotify   fnReceiveNotify,
                                   unsigned int           *pComponentHandle)
{
    return NSL_Ok;
}

/*===========================================================================*/
NSL_STATUS NSL_Send (int     handle,
                    char   *data,
                    int     length)
{
    return NSL_Ok;
}

/*===========================================================================*/
NSL_STATUS NSL_OpenConnection (int         componentHandle,
                              char       *node,
                              char       *component,
                              char       *activity,
                              NSL_BOOL    blocking,
                              int         tag,
                              int        *phandle)
{
    return NSL_Ok;
}

/*===========================================================================*/
NSL_STATUS NSL_CloseConnection (int     handle)
{
    return NSL_Ok;
}


/*===========================================================================*/
NSL_STATUS NSL_NodeName (char **node)
{
    *node = "";
    return NSL_Ok;
}


/*===========================================================================*/
NSL_STATUS NSL_SendTo (char   *node,
                char   *component,
                char   *data,
                int     length)
{
    return NSL_Ok;
}

/*===========================================================================*/
NSL_STATUS NSL_RequestNodeList (char       *component,
                         char       *pNodeList,
                         int        *listLength)
{
    listLength = 0;
    return NSL_Ok;
}
