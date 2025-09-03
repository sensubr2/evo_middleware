/*****************************************************************************
*  Copyright (c) 2007  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  DVB-CI implementation
*  File Name           :  xdvbci_transport.c
*  Author              :  Babu Shanmugam
*  Originated          :  26, Nov, 2007
*
*  Description         :  DVB-CI command interface transport layer
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#define CDI_IOCTL_DEFINITIONS "ioctl_magic.h"

#include "signal.h"
#include "fcntl.h"
#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "unistd.h"
#include "errno.h"
#include "poll.h"

#include "type.h"
#include "hditype.h"
#include "hdicicam.h"
#include "ucos.h"
#include "xdvbci.h"
#include "dvbcicontroller.h"
#include "shim_xdvbci_common.h"
#include "shim_xdvbci_transport.h"
#include "shim_xdvbci_session.h"
#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h"
#endif

 #ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(CI_SHIM)
XDEBUG_DEFINE_FILE("shim_xdvbci_transport.c", CI_SHIM)
static const char *shim_ver = "CI_SHIM 2.0";
SHIM_XDebugLog(ci,CI_SHIM)
#endif

static TRSPT_LAYER_INST gTrsptLayer;


#define TRSPT_SEARCH_LIST(member, value, result) \
    do {                                         \
        XDVBCI_TRSPT_HANDLE temp = gTrsptLayer.gTrsptListHead; \
        while(temp != NULL)                     \
        {                                       \
            if(temp->member == value)           \
            {                                   \
                result = temp;                  \
                break;                          \
            }                                   \
            else                                \
            {                                   \
                result = NULL;                  \
            }                                   \
            temp = temp->next;                  \
        }                                       \
    }while(0);


#define TRSPT_FIND_LAST_MEMBER(result)          \
    do {                                        \
        XDVBCI_TRSPT_HANDLE temp = gTrsptLayer.gTrsptListHead; \
        while(temp->next != NULL)               \
            temp = temp->next;                  \
        result = temp;                          \
    }while(0);      


#define TRSPT_GET_TIMESTAMP(result)             \
    do {                                        \
        struct timeval time;                    \
        gettimeofday(&time, NULL);              \
        result = (time.tv_sec * 1000 + time.tv_usec/1000);  \
    }while(0);


#define TRSPT_GET_FREE_ID(result)                               \
    do {                                                        \
        uint8_t *temp = &(gTrsptLayer.gtransportIDIndex[1]);    \
        result = 1;                                             \
        while((*temp == TRUE) && (result < 255))                \
        {                                                       \
            temp++;                                             \
            result++;                                           \
        }                                                       \
    }while(0);


static CI_STATUS    xdvbci_setupDVBCIDevice(int deviceNo, XDVBCI_DEVICE_INST *dvbciDevice);
static CI_STATUS    xdvbci_TrsptDataSend_priv(char *pData, size_t size, XDVBCI_DEVICE_INST dvbciDevice);
static CI_STATUS    xdvbci_TrsptDataReceive(uint8_t slotNumber);
static void         xdvbci_TrsptActionCallback(char *pData, int *dataSize);
static void         xdvbci_TrsptActionModuleInserted(int deviceNo, XDVBCI_DEVICE_INST *dvbciDevice);
XDVBCI_TRSPT_HANDLE xdvbci_CreateTrsptConnection(int32_t sessionHandle,
                                                 uint8_t bOnRequest, uint8_t slotNumber);
static void      xdvbci_task(void *pd);

CI_STATUS xdvbci_trsptInit(void)
{
    CI_STATUS retval = 0;
    OS_STATUS OSErr  = 0;
    uint8_t   uLoop  = 0;

    CI_TRSPT(CI_NTRY, "\n");
    
    /*On the safer side, lets initialise the first transport 
     *connection handle here, since this is maintained globally.
     */
    gTrsptLayer.gTrsptListHead = (XDVBCI_TRSPT_HANDLE)malloc(sizeof(struct __xdvbci_transport_inst));
    if(gTrsptLayer.gTrsptListHead != NULL)
    {
        memset(gTrsptLayer.gTrsptListHead, 0, sizeof(XDVBCI_TRSPT_INST));
        CI_TRSPT(CI_MSG, "Malloc for gTrsptHndle SUCCESS\n");
    }
    else
    {
        CI_TRSPT(CI_ERR, "Malloc for gTrsptHndle FAILED!!\n");
        CI_TRSPT(CI_XIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    gTrsptLayer.gpDVBCItrsptSem = OSSemCreate(1);
    if(gTrsptLayer.gpDVBCItrsptSem == NULL)
    {
        /*semaphore not created*/
        CI_TRSPT(CI_ERR, "TRANSPORT module Semaphore created FAILED!!\n");
        CI_TRSPT(CI_XIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    while(uLoop < MAX_NUMBER_SLOTS)
    {
        retval = xdvbci_setupDVBCIDevice(uLoop, &(gTrsptLayer.dvbciDevice[uLoop]));
        if(retval != CI_STATUS_OK)
        {
            CI_TRSPT(CI_ERR, "xdvbci_setupDVBCIDevice FAILED!!\n");
            CI_TRSPT(CI_XIT, "returning NOT_OK\n");
            return CI_STATUS_NOT_OK;
        }
        uLoop++;
    }

    OSErr = OSAddTask ( xdvbci_task,
                      XDVBCI_TASK_PRIORITY,
                      NULL,
                      0);
    if(OSErr != OS_NO_ERR)
    {
        CI_TRSPT(CI_ERR, "xdvbci_task creation FAILED!!\n");
        CI_TRSPT(CI_XIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    CI_TRSPT(CI_XIT, "returning OK\n");
    return CI_STATUS_OK;
}

static CI_STATUS xdvbci_setupDVBCIDevice(int deviceNo, XDVBCI_DEVICE_INST *dvbciDevice)
{
    int             retval = 0;
    char            *devicePath = NULL;
    uint8_t         OSErr = 0;
    uint32_t        capsExVersions = 0;
    DVBCICapsV0     capsV0;
    DVBCICapsEx     capsEX;
    ConnectionName  connName;
    int             eventMask = 0;
    uint8_t         ModuleStatus;

    CI_TRSPT(CI_NTRY, "deviceNo = %d\n", deviceNo);

    OSSemPend(gTrsptLayer.gpDVBCItrsptSem, 0, &OSErr);
    if(OSErr != OS_NO_ERR)
    {
        CI_TRSPT(CI_ERR, "Semaphore pending FAILED!!, errcode = %d\n", OSErr);
        CI_TRSPT(CI_XIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    sprintf(devicePath, "%s%u", DVBCI_DEVICE_PATH, deviceNo);
    dvbciDevice->deviceFD = open(devicePath, O_RDWR);
    if(dvbciDevice->deviceFD <= 0)
    {
        /*DVBCI open failed*/
        CI_TRSPT(CI_ERR, "DVBCI open FAILED, errno = %d\n", errno);
        OSSemPost(gTrsptLayer.gpDVBCItrsptSem);
        CI_TRSPT(CI_XIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    dvbciDevice->deviceState = DVBCI_OPENED;

    retval = ioctl(dvbciDevice->deviceFD, DVBCI_GET_CAPS_EX_VERSIONS, &capsExVersions);
    if(retval == -1)
    {
        CI_TRSPT(CI_ERR, "DVBCI_GET_CAPS_EX_VERSIONS FAILED, errno = %d\n", errno);
        OSSemPost(gTrsptLayer.gpDVBCItrsptSem);
        CI_TRSPT(CI_XIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    if(!(capsExVersions & DVBCI_CAP_V0))
    {
        CI_TRSPT(CI_ERR, "DVBCI_CAP_V0 is Supported\n");
        OSSemPost(gTrsptLayer.gpDVBCItrsptSem);
        CI_TRSPT(CI_XIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    capsEX.capability       = (void *)&capsV0;
    capsEX.capabilitySize   = sizeof(DVBCICapsV0);
    capsEX.version          = DVBCI_CAP_V0;
    retval = ioctl(dvbciDevice->deviceFD, DVBCI_GET_CAPS_EX, &capsEX);
    if(retval == -1)
    {
        CI_TRSPT(CI_ERR, "DVBCI_GET_CAPS_EX FAILED, errno = %d\n", errno);
        OSSemPost(gTrsptLayer.gpDVBCItrsptSem);
        CI_TRSPT(CI_XIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    if(capsV0.numSourceConnections == 0)
    {
        /*the device cannot be attached at all*/
        CI_TRSPT(CI_ERR, "DVBCI numSourceConnections is ZERO, errno = %d\n", errno);
        OSSemPost(gTrsptLayer.gpDVBCItrsptSem);
        CI_TRSPT(CI_XIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    connName.connectionIndex = 0; /* lets go by the first connection only
                                   * NEED VERIFICATION
                                   */
    retval = ioctl(dvbciDevice->deviceFD, DVBCI_GET_SOURCE_CONNECTION_NAME, &connName);
    if((retval == -1) || (connName.device.name == NULL))
    {
        /*FAILED even if the connection device name is NULL*/
        CI_TRSPT(CI_ERR, "DVBCI_GET_SOURCE_CONNECTION_NAME FAILED, errno = %d\n", errno);
        OSSemPost(gTrsptLayer.gpDVBCItrsptSem);
        CI_TRSPT(CI_XIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    dvbciDevice->sourceName = connName.device;

    /*Subscribe for all the events*/
    eventMask = DVBCI_EVENT_MODULE_INSERTED |
                DVBCI_EVENT_MODULE_REMOVED |
                DVBCI_EVENT_ERROR |
                DVBCI_EVENT_TIMEDOUT |
                DVBCI_EVENT_IIR ;
    retval = ioctl(dvbciDevice->deviceFD, DVBCI_SUBSCRIBE_EVENTS, eventMask);
    if(retval == -1)
    {
        CI_TRSPT(CI_ERR, "DVBCI_SUBSCRIBE_EVENTS FAILED, errno = %d\n", errno);
        OSSemPost(gTrsptLayer.gpDVBCItrsptSem);
        CI_TRSPT(CI_XIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    retval = ioctl(dvbciDevice->deviceFD, DVBCI_GET_MODULE_STATUS, &ModuleStatus);
    if(retval == -1)
    {
        CI_TRSPT(CI_ERR, "DVBCI_GET_MODULE_STATUS FAILED, errno = %d\n", errno);
        OSSemPost(gTrsptLayer.gpDVBCItrsptSem);
        CI_TRSPT(CI_XIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    dvbciDevice->deviceState = DVBCI_WORKING;
    dvbciDevice->slotNum     = deviceNo;

    
    switch(ModuleStatus)
    {
        case DVBCI_STATUS_MODULE_REMOVED:
            dvbciDevice->deviceState = DVBCI_REMOVED;
            break;
        case DVBCI_STATUS_MODULE_INSERTED:
        case DVBCI_STATUS_MODULE_READY:
            dvbciDevice->deviceState = DVBCI_INSERTED;
            break;
        case DVBCI_STATUS_MODULE_INSERTED_NOT_COMPLIANT:
            CI_TRSPT(CI_ERR, "Inserted MODULE is not DVB compliant\n");
            OSSemPost(gTrsptLayer.gpDVBCItrsptSem);
            /*We have to confirm the return status here*/
            CI_TRSPT(CI_XIT, "returning NOT_OK\n");
            return CI_STATUS_NOT_OK;
        default:
            CI_TRSPT(CI_ERR, "Invalid module status returned\n");
            OSSemPost(gTrsptLayer.gpDVBCItrsptSem);
            CI_TRSPT(CI_XIT, "returning NOT_OK\n");
            return CI_STATUS_NOT_OK;
    } 

    if(dvbciDevice->deviceState == DVBCI_INSERTED)
    {
        xdvbci_TrsptActionModuleInserted(deviceNo, dvbciDevice);
    }

    /*The DVBCI device setup is SUCCESSFULL*/
    OSSemPost(gTrsptLayer.gpDVBCItrsptSem);

    CI_TRSPT(CI_XIT, "returning OK\n");
    return CI_STATUS_OK;
}/* end xdvbci_setupDVBCIDevice */
                    


static void xdvbci_TrsptActionModuleInserted(int deviceNo, XDVBCI_DEVICE_INST *dvbciDevice)
{
    int             retval = 0;
    size_t          bufferSize = 0;

    /*No need of semaphores, because only one thread is going to call this*/
    CI_TRSPT(CI_NTRY, "deviceNo = %d\n", deviceNo);

    retval = ioctl(dvbciDevice->deviceFD, DVBCI_ATTACH_SOURCE, &dvbciDevice->sourceName);
    if(retval == -1)
    {
        CI_TRSPT(CI_ERR, "DVBCI_ATTACH_SOURCE FAILED, errno = %d\n", errno);
        dvbciDevice->deviceState = DVBCI_NOT_READY; /*we have to attach it again*/
        OSSemPost(gTrsptLayer.gpDVBCItrsptSem);
        CI_TRSPT(CI_XIT, "returning on failure\n");
        return;
    }

    bufferSize = 64 * 1024; /*The max possible as mentioned in EN50221*/
    retval = ioctl(dvbciDevice->deviceFD, DVBCI_RESET, &bufferSize);
    if(retval == -1)
    {
        CI_TRSPT(CI_ERR, "DVBCI_RESET FAILED, errno = %d\n", errno);
        OSSemPost(gTrsptLayer.gpDVBCItrsptSem);
        CI_TRSPT(CI_XIT, "returning on failure\n");
        return;
    }

    if((bufferSize < 16) || (bufferSize > 64 * 1024))
    {
        /*buffer size is not in limit as mentioned by EN50221*/
        CI_TRSPT(CI_ERR, "DVBCI_RESET FAILED, errno = %d\n", errno);
        OSSemPost(gTrsptLayer.gpDVBCItrsptSem);
        CI_TRSPT(CI_XIT, "returning on failure\n");
        return;
    }

    dvbciDevice->bufferSize     = bufferSize;
    dvbciDevice->deviceState    = DVBCI_READY;

    CI_TRSPT(CI_XIT, "returning on success\n");
    return;
}


XDVBCI_TRSPT_HANDLE xdvbci_CreateTrsptConnection(int32_t sessionHandle,
                                                 uint8_t bOnRequest, uint8_t slotNumber)
{
    XDVBCI_TRSPT_HANDLE tempHndle = NULL;
    uint8_t             OSErr = 0;
    uint8_t             old_tc_id = 0, new_tc_id = 0, tc_id = 0;

    CI_TRSPT(CI_NTRY, "sessionHndle = %d, bOnRequest = %d, slotNumber = %d\n", 
            sessionHandle, bOnRequest, slotNumber);

    OSSemPend(gTrsptLayer.gpDVBCItrsptSem, 0, &OSErr);
    if(OSErr != OS_NO_ERR)
    {
        CI_TRSPT(CI_ERR, "Semaphore pending FAILED!!, errcode = %d\n", OSErr);
        CI_TRSPT(CI_XIT, "returning NULL\n");
        return NULL;
    }

    TRSPT_SEARCH_LIST(session_handle, sessionHandle, tempHndle);
    
    if((!tempHndle) && (bOnRequest))
    {
        /*Application requesting for a trasport connection with '
         *worng old tc_id
         */
        CI_TRSPT(CI_MSG, "Invalid TRANSPORT ID\n");
    }

    if(tempHndle)
        old_tc_id = tempHndle->transport_id;

    if((tempHndle != NULL) && !bOnRequest)
    {
        /*Multiple sessions with same resourceID can have the same transport connection.
         *If the module needs another transport connection we can create it
         */
        CI_TRSPT(CI_MSG, "The session handle request for the new \
            transport connection already exists\n");
        OSSemPost(gTrsptLayer.gpDVBCItrsptSem);
        CI_TRSPT(CI_XIT, "returning %p\n", tempHndle);
        return tempHndle;
    }

    if((bOnRequest) || /*Means a module is requesting a new transport connection
                        *That transport connection will be communication with
                        *the same session handle
                        */
        ((tempHndle == NULL) && !bOnRequest)) /*Means a new session is requesting*/
    {
        XDVBCI_TRSPT_HANDLE lastHndle;

        TRSPT_FIND_LAST_MEMBER(lastHndle);

        if(lastHndle->transport_id == 0) /*the glabal Hndle*/
        {
            tempHndle = lastHndle;
        }
        else
        {
            tempHndle = (XDVBCI_TRSPT_HANDLE)malloc(sizeof(struct __xdvbci_transport_inst));
            if(tempHndle == NULL)
            {
                CI_TRSPT(CI_ERR, "malloc for new TC FAILED, errno = %d\n", errno);
                OSSemPost(gTrsptLayer.gpDVBCItrsptSem);
                CI_TRSPT(CI_XIT, "returning NULL\n");
                return NULL;
            }
        }

        if(gTrsptLayer.numTransportConnections == 255)
        {
            /*No transport connection available, so send ERROR tag
             *to the module(s) and return NOT_OK
             */
            char dataToSend[4];

            dataToSend[0] = Tt_c_error;
            dataToSend[1] = ((0 << 7) | (0x2));
            dataToSend[2] = old_tc_id;
            dataToSend[3] = ERROR_CODE_NO_TRANSPORT_CONNECTIONS;

            xdvbci_TrsptDataSend_priv(dataToSend, 4 /*size*/, gTrsptLayer.dvbciDevice[slotNumber]);

            CI_TRSPT(CI_ERR, "malloc for new TC FAILED, errno = %d\n", errno);
            OSSemPost(gTrsptLayer.gpDVBCItrsptSem);
            CI_TRSPT(CI_XIT, "returning NULL\n");
            return NULL;
        }

        gTrsptLayer.numTransportConnections++;

        /*Update the linked list carefully*/
        lastHndle->next = tempHndle;
        tempHndle->prev = lastHndle;
        tempHndle->next = NULL;
        tempHndle->slot_no        = slotNumber;
        tempHndle->session_handle = sessionHandle;

        TRSPT_GET_FREE_ID(tc_id)
        tempHndle->transport_id   = tc_id;
        new_tc_id                 = tc_id;
        gTrsptLayer.gtransportIDIndex[tc_id]  = TRUE;

        if(bOnRequest)
        {
            /*Tnew_t_c has to be sent only when 
             *the request has been obtained
             */
            char dataToSend[4];

            dataToSend[0] = Tnew_t_c;
            dataToSend[1] = ((0 << 7) | (0x2));
            dataToSend[2] = old_tc_id;
            dataToSend[3] = new_tc_id;

            xdvbci_TrsptDataSend_priv(dataToSend, 4 /*size*/, gTrsptLayer.dvbciDevice[slotNumber]);
        }

        {
            /*Though we make it in braces the drivers 
             *will copy the data in this pointer
             */
            char dataToSend[3];

            dataToSend[0] = Tcreate_t_c;
            dataToSend[1] = ((0 << 7) | (0x1));
            dataToSend[2] = new_tc_id;

            xdvbci_TrsptDataSend_priv(dataToSend, 3 /*size*/, gTrsptLayer.dvbciDevice[slotNumber]);
            /*update the creation timestamp*/
            TRSPT_GET_TIMESTAMP(tempHndle->creationTimestamp);
            tempHndle->sizeDataGathered         = 0;
            tempHndle->dataInfo.firstNode   = NULL;
            tempHndle->dataInfo.numNodes        = 0;
            
        }
        
        /*Time stamp will be updated at the time of sending a reply*/
    }

    /*The transport connection is opened SUCCESSFULLY*/
    OSSemPost(gTrsptLayer.gpDVBCItrsptSem);

    CI_TRSPT(CI_XIT, "returning %p\n", tempHndle);
    return tempHndle;
}/*end xdvbci_CreateTrsptConnection*/



CI_STATUS xdvbci_DeleteTrsptConnection(XDVBCI_TRSPT_HANDLE *trsptHandlePtr,
                                        uint8_t bOnRequest, uint8_t slotNumber)
{
    XDVBCI_TRSPT_HANDLE prev = NULL;
    XDVBCI_TRSPT_HANDLE next = NULL;
    XDVBCI_TRSPT_HANDLE trsptHandle = *trsptHandlePtr;
    uint8_t            OSErr = 0;

    CI_TRSPT(CI_NTRY, "bOnRequest = %d, slotNumber = %d\n", 
            bOnRequest, slotNumber);

    OSSemPend(gTrsptLayer.gpDVBCItrsptSem, 0, &OSErr);
    if(OSErr != OS_NO_ERR)
    {
        CI_TRSPT(CI_ERR, "Semaphore pending FAILED!!, errcode = %d\n", OSErr);
        CI_TRSPT(CI_XIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    prev = trsptHandle->prev;
    next = trsptHandle->next;

    /*Since this is going to be freed, the linked list is updated*/
    prev->next = next->prev;

    if(bOnRequest)
    {
        /*This is to notify the session about the transport stream close
         *because the call is made on request by the module
         */
        xdvbci_NotifySessionTrsptClosed(trsptHandle);
    }

    gTrsptLayer.gtransportIDIndex[trsptHandle->transport_id] = FALSE;

    if(!bOnRequest)
    {
        /*This call is not on request, we may close the 
         *connection on some error.
         */
        char dataToSend[3];

        dataToSend[0] = Tdelete_t_c;
        dataToSend[1] = ((0 << 7) | (0x1);
        dataToSend[2] = trsptHandle->transport_id;

        xdvbci_TrsptDataSend_priv(dataToSend, 3 /*size*/, gTrsptLayer.dvbciDevice[slotNumber]);

        /*The deletion timestamp seems to be not
         *needed. Because on timeout we are already
         *doing the things what we have to do at that time
         */
    }
    else
    {
        /*This call is on request, so we have to send
         *a acknowledgement saying we had deleted it
         */
        char dataToSend[3];

        dataToSend[0] = Td_t_c_reply;
        dataToSend[1] = ((0 << 7) | (0x1));
        dataToSend[2] = trsptHandle->transport_id;

        xdvbci_TrsptDataSend_priv(dataToSend, 3 /*size*/, gTrsptLayer.dvbciDevice[slotNumber]);
    }

    /*free this handle*/
    free(trsptHandle);

    gTrsptLayer.numTransportConnections--;
    
    OSSemPost(gTrsptLayer.gpDVBCItrsptSem);

    CI_TRSPT(CI_XIT, "returning OK\n");    
    return CI_STATUS_OK;    
}/* end xdvbci_DeleteTrsptConnection */



CI_STATUS xdvbci_TrsptDataSendFromSession(XDVBCI_TRSPT_HANDLE trsptHandle, 
                                      char                *pData,
                                      size_t              size)
{
    uint8_t tc_id = 0;
    uint8_t OSErr = 0;
    int     numberBytesLenghtField;
    uint8_t length_fld[3]; /*Max 3*/
    uint8_t slotNumber = 0;

    CI_TRSPT(CI_NTRY, "size = %d\n", size);

    OSSemPend(gTrsptLayer.gpDVBCItrsptSem, 0, &OSErr);
    if(OSErr != OS_NO_ERR)
    {
        CI_TRSPT(CI_ERR, "Semaphore pending FAILED!!, errcode = %d\n", OSErr);
        CI_TRSPT(CI_XIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    tc_id       = trsptHandle->transport_id;
    slotNumber  = trsptHandle->slot_no;
    
    numberBytesLenghtField = code_length_field(size, length_fld);
    
    if((size + numberBytesLenghtField) < gTrsptLayer.dvbciDevice[slotNumber].bufferSize)
    {
        /*The size of the buffer negotiated with the
         *driver is greater than the passed size
         */
        char    dataToSend[(1 + numberBytesLenghtField + size)];
        int     temp            = numberBytesLenghtField;
        size_t  sizeDataToSend  = 0;
        
        dataToSend[0] = Tdata_last;
        sizeDataToSend++;
        while(temp > 0)
        {
            dataToSend[temp] = length_fld[(temp - 1)];
            temp--;
            sizeDataToSend++;
        }

        dataToSend[numberBytesLenghtField] = tc_id;
        sizeDataToSend++;
        
        memcpy(&dataToSend[numberBytesLenghtField + 1], pData, size);
        sizeDataToSend += size;

        /*Post the semaphore as we have finished the process*/
        OSSemPost(gTrsptLayer.gpDVBCItrsptSem);
        xdvbci_TrsptDataSend_priv(dataToSend, sizeDataToSend, gTrsptLayer.dvbciDevice[slotNumber]);
    }
    else
    {
        int     numBytesRemaining = size;
        int     bufferSizeLengthField = 0;;
        uint8_t pbufferSizeLengthFld[3]; /*Max 3*/
        int     numBytesCoded = gTrsptLayer.dvbciDevice[slotNumber].bufferSize;
        char    *pDataTemp = pData;
        int     deviceBufferSize = gTrsptLayer.dvbciDevice[slotNumber].bufferSize;
        
        bufferSizeLengthField = code_length_field(numBytesCoded, 
                                                     pbufferSizeLengthFld);
        
        while(((numBytesRemaining + bufferSizeLengthField) > 
            gTrsptLayer.dvbciDevice[slotNumber].bufferSize) || 
              (numBytesRemaining > 0))
        {
            char    dataToSend[(1 + bufferSizeLengthField + deviceBufferSize)];
            int     temp            = bufferSizeLengthField;
            size_t  sizeDataToSend  = 0;

            if((numBytesRemaining < gTrsptLayer.dvbciDevice[slotNumber].bufferSize))
            {
                /*This is the last packet in the DATA sent*/
                dataToSend[0] = Tdata_last;
                numBytesCoded = numBytesRemaining;
                numBytesRemaining -= numBytesCoded;
            }
            else
            {
                /*Still we have more data*/
                dataToSend[0] = Tdata_more;
                numBytesCoded = gTrsptLayer.dvbciDevice[slotNumber].bufferSize;
                numBytesRemaining -= numBytesCoded;
            }

            bufferSizeLengthField = code_length_field(numBytesCoded, 
                                                     pbufferSizeLengthFld);
            
            sizeDataToSend++;
            while(temp > 0)
            {
                dataToSend[temp] = pbufferSizeLengthFld[(temp - 1)];
                temp--;
                sizeDataToSend++;
            }

            dataToSend[bufferSizeLengthField] = tc_id;
            sizeDataToSend++;
            
            memcpy(&dataToSend[bufferSizeLengthField + 1], pDataTemp, numBytesCoded);
            /*Update the DATA array also, since we are splitting it into */
            pDataTemp       += numBytesCoded;
            sizeDataToSend  += numBytesCoded;

            /*Post the semaphore as we have finished the process*/
            OSSemPost(gTrsptLayer.gpDVBCItrsptSem);
            xdvbci_TrsptDataSend_priv(dataToSend, sizeDataToSend, gTrsptLayer.dvbciDevice[slotNumber]);

        }
    }

    CI_TRSPT(CI_XIT, "returning OK\n");
    return CI_STATUS_OK;
}/* end xdvbci_TrsptDataSend */



static CI_STATUS xdvbci_TrsptDataSend_priv(char *pData, size_t size, XDVBCI_DEVICE_INST dvbciDevice)
{
    uint8_t OSErr = 0;
    int numBytesWritten = 0;

    CI_TRSPT(CI_NTRY, "size = %d\n", size);

    /*Reason for having this in a seperate function is 
     *to maintain a unique place to write into 
     *device protected with semaphore restricting 
     *the access to single thread at a time
     */
    OSSemPend(gTrsptLayer.gpDVBCItrsptSem, 0, &OSErr);
    if(OSErr != OS_NO_ERR)
    {
        CI_TRSPT(CI_ERR, "Semaphore pending FAILED!!, errcode = %d\n", OSErr);
        CI_TRSPT(CI_XIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    /*We need to check the state of the dvbci device
     *we are not doing it now because we can assume
     *that the device will go to the proper state on the
     *transport connection initialisation itself
     */

    numBytesWritten = write(dvbciDevice.deviceFD, pData, size);
    if(numBytesWritten != size)
    {
        CI_TRSPT(CI_ERR, "write failed, bytes are not equal, errno = %d\n",
                            errno);
        OSSemPost(gTrsptLayer.gpDVBCItrsptSem);
        CI_TRSPT(CI_XIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    OSSemPost(gTrsptLayer.gpDVBCItrsptSem);

    CI_TRSPT(CI_XIT, "returning OK\n");
    return CI_STATUS_OK;
}/* end xdvbci_TrsptDataSend_priv */



static CI_STATUS xdvbci_TrsptDataReceive(uint8_t slotNumber)
{
    uint8_t OSErr = 0;
    int     numBytesRead = 0, tempNumBytesRead = 0;
    size_t  bufferSize = gTrsptLayer.dvbciDevice[slotNumber].bufferSize;
    char    pData[bufferSize];
    char    *pTempData;

    CI_TRSPT(CI_NTRY, "slotNumber = %d\n", slotNumber);

    OSSemPend(gTrsptLayer.gpDVBCItrsptSem, 0, &OSErr);
    if(OSErr != OS_NO_ERR)
    {
        CI_TRSPT(CI_ERR, "Semaphore pending FAILED!!, errcode = %d\n", OSErr);
        CI_TRSPT(CI_XIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    /*We dont know how much size to read. So read the entire buffer.
     *The array is also a big size. This is anyway a stack variable
     *The pointer of this array will be sent to the upper layers,
     *So this is the only memory allocated for the data process, the
     *other layer uses the pointers alone. Should OPTIMISE this!
     */
    numBytesRead = read(gTrsptLayer.dvbciDevice[slotNumber].deviceFD, 
                        pData, gTrsptLayer.dvbciDevice[slotNumber].bufferSize);
    if(numBytesRead == -1) /*we would be getting a size not equal to the req read size*/
    {
        CI_TRSPT(CI_ERR, "read failed, bytes are not equal, errno = %d\n",
                            errno);
        OSSemPost(gTrsptLayer.gpDVBCItrsptSem);
        CI_TRSPT(CI_XIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    /*Just taking temp variables, to maintain safety*/
    tempNumBytesRead = numBytesRead;
    pTempData        = pData;
    while(tempNumBytesRead > 0)
    {
        xdvbci_TrsptActionCallback(pTempData, &tempNumBytesRead);
    }

    OSSemPost(gTrsptLayer.gpDVBCItrsptSem);
    CI_TRSPT(CI_XIT, "returning OK\n");
    return CI_STATUS_OK;
}/* end xdvbci_TrsptDataReceive */



static void xdvbci_TrsptActionCallback(char *pData, int *dataSize)
{
    switch(pData[0])
    {
        case TSB:
        {
            uint8_t             tc_id = 0;
            XDVBCI_TRSPT_HANDLE tempHndle;

            ++pData;
            --(*dataSize);

            /*This will comprise 4 bytes including the tag value*/
            if(*(pData) != 0x2)
            {
                /*Dont return NOT_OK, this is just a CAUTION message*/
                CI_TRSPT(CI_ERR, "The TSB data is with length more than 2\n");
            }
            ++pData;
            --(*dataSize);

            tc_id = *(pData);
            ++pData;
            --(*dataSize);

            TRSPT_SEARCH_LIST(transport_id, tc_id, tempHndle);

            if(tempHndle == NULL)
            {
                /*This should not happen, but dont return NOT_OK, just break*/
                CI_TRSPT(CI_ERR, "TRSPT handle is not FOUND, illegal tc_id\n");
                break;
            }
            else
            {
                uint8_t statusData = *(pData), res;

                ++pData;
                --(*dataSize);
                PARSE_1_BIT(res, statusData, 7)
                if(res)
                {
                    /*Means the module is trying to send some data*/
                    char dataToSend[3];

                    dataToSend[0] = TRCV;
                    dataToSend[1] = ((0 << 7) | 0x1);
                    dataToSend[2] = tc_id;

                    tempHndle->receive_flag = TRUE;
                }
            }
            break;
        }/* end case TSB: */
        case Tc_t_c_reply:
        {
            XDVBCI_TRSPT_HANDLE tempHndle;
            uint32_t            endTimeStamp = 0;

            ++pData;
            --(*dataSize);
            if(*(pData) != 0x1)
            {
                /*Dont return NOT_OK, this is just a CAUTION message*/
                CI_TRSPT(CI_ERR, "The TSB data is with length more than 2\n");
            }
            ++pData;
            --(*dataSize);

            TRSPT_SEARCH_LIST(transport_id, *(pData), tempHndle);
            ++pData;
            --(*dataSize);

            TRSPT_GET_TIMESTAMP(endTimeStamp);

            if(((endTimeStamp - tempHndle->creationTimestamp) > MAXIMUM_CREATION_TIMEOUT) &&
                (tempHndle->creationTimestamp > 0))
            {
                /*The reply is coming very late, so delete the TC
                 *CONFIRM IT
                 */
                xdvbci_DeleteTrsptConnection(&tempHndle, TRUE, tempHndle->slot_no);
                break;
            }
            else
            {
                /*The reply had come within the timeout limit*/
                tempHndle->creationTimestamp = 0;
            }
            break;
        }/* case Tc_t_c_reply: */
        case Tdelete_t_c:
        {
            /*The module has requested to delete the TC*/
            XDVBCI_TRSPT_HANDLE tempHndle;

            ++pData;
            --(*dataSize);
            if(*(pData) != 0x1)
            {
                /*Dont return NOT_OK, this is just a CAUTION message*/
                CI_TRSPT(CI_ERR, "The TSB data is with length more than 2\n");
            }
            ++pData;
            --(*dataSize);

            TRSPT_SEARCH_LIST(transport_id, *(pData), tempHndle);
            ++pData;
            --(*dataSize);

            xdvbci_DeleteTrsptConnection(&tempHndle, TRUE, tempHndle->slot_no);
            break;
        }
        case Td_t_c_reply:
        {
            /*Right now we are not doing anything here,
             *since we are not keeping track of the deletion
             *We will delete the transport connection as soon 
             *we send the delete_t_c tag and wont expect a reply
             */
             pData += 3;
             *dataSize -=3;
             
             break;
        }
        case Trequest_t_c:
        {
            /*The module is requesting for a new trspt connection*/
            XDVBCI_TRSPT_HANDLE tempHndle;

            ++pData;
            --(*dataSize);
            if(*(pData) != 0x1)
            {
                /*Dont return NOT_OK, this is just a CAUTION message*/
                CI_TRSPT(CI_ERR, "The TSB data is with length more than 2\n");
            }
            ++pData;
            --(*dataSize);

            TRSPT_SEARCH_LIST(transport_id, *(pData), tempHndle);
            ++pData;
            --(*dataSize);

            xdvbci_CreateTrsptConnection(tempHndle->session_handle, TRUE, tempHndle->slot_no);

            break;
        }
        case Tdata_last:
        {
            XDVBCI_TRSPT_HANDLE tempHndle;
            size_t              lengthValue = 0;

            ++pData;
            --(*dataSize);

            lengthValue = length_field(pData);

            if(lengthValue < 128)
            {   
                ++pData;
                --(*dataSize);
            }
            else if (lengthValue < 256)
            {
                pData += 2;
                dataSize -= 2;
            }
            else
            {
                pData += 3;
                dataSize -= 3;
            }
            
            TRSPT_SEARCH_LIST(transport_id, *(pData), tempHndle);
            ++pData;
            --(*dataSize);

            tempHndle->sizeDataGathered += (lengthValue - 1); /* -1 is for the TC_ID*/

            {
                char dataReceived[tempHndle->sizeDataGathered];
                char *tempDataReceived = dataReceived;              
                if(tempHndle->dataInfo.numNodes)
                {
                    TRSPT_DATA_NODE *tempNode = tempHndle->dataInfo.firstNode;

                    while(tempNode->next)
                    {
                        memcpy(tempDataReceived, tempNode->pData, tempNode->dataSize);
                        tempDataReceived += tempNode->dataSize;
                        tempNode = tempNode->next;
                    }
                    /*The last node*/
                    memcpy(tempDataReceived, tempNode->pData, tempNode->dataSize);
                    tempDataReceived += tempNode->dataSize;
                }
                /*The dataLast, since we will not update that in the node list*/
                memcpy(tempDataReceived, pData, lengthValue - 1);
                pData += (lengthValue - 1);
                dataSize -= (lengthValue - 1);
                
                xdvbci_trsptPostDataToSession(dataReceived, tempHndle->sizeDataGathered, tempHndle);

                /*When this call is returned, it means, 
                 *the session had finished processing
                 *So free the NODES and the data buffers
                 */
                if(tempHndle->dataInfo.numNodes)
                {
                    /*Lets keep track on pointer next rather than the numNodes.*/ 
                    while(tempHndle->dataInfo.firstNode->next != NULL)
                    {
                        TRSPT_DATA_NODE *tempNode = NULL;

                        tempNode = tempHndle->dataInfo.firstNode;

                        /*Free the data alloted, and the node*/
                        free(tempNode->pData);
                        free(tempNode);
                        tempHndle->dataInfo.firstNode = tempHndle->dataInfo.firstNode->next;
                        tempHndle->dataInfo.numNodes--;
                    }
                    /*The last node*/
                    free(tempHndle->dataInfo.firstNode->pData);
                    free(tempHndle->dataInfo.firstNode);
                    tempHndle->dataInfo.firstNode = NULL;
                    tempHndle->dataInfo.numNodes  = 0;
                    tempHndle->sizeDataGathered   = 0;
                }
            }
            break;
        }/*end case Tdata_last:*/
        case Tdata_more:
        {
            XDVBCI_TRSPT_HANDLE tempHndle;
            size_t              lengthValue = 0;
            TRSPT_DATA_NODE     *tempNode = NULL, *nodeAllocated = NULL;
            
            ++pData;
            --(*dataSize);

            lengthValue = length_field(pData);

            if(lengthValue < 128)
            {   
                ++pData;
                --(*dataSize);
            }
            else if (lengthValue < 256)
            {
                pData += 2;
                *dataSize -= 2;
            }
            else
            {
                pData += 3;
                *dataSize -= 3;
            }

            
            TRSPT_SEARCH_LIST(transport_id, *(pData), tempHndle);
            ++pData;
            --(*dataSize);

            tempNode = tempHndle->dataInfo.firstNode;
            if(!tempNode) /*When it is NULL this is the first NODE*/
            {
                while(tempNode->next)
                {
                    tempNode = tempNode->next;
                }
                nodeAllocated = tempNode->next = (TRSPT_DATA_NODE *)malloc(sizeof(TRSPT_DATA_NODE));
            }
            else
            {
                nodeAllocated = tempHndle->dataInfo.firstNode = 
                    (TRSPT_DATA_NODE *)malloc(sizeof(TRSPT_DATA_NODE));
            }

            if(!nodeAllocated)
            {
                /*Lets keep track on pointer next rather than the numNodes.*/
                if(tempHndle->dataInfo.numNodes)
                {
                    while(tempHndle->dataInfo.firstNode->next != NULL)
                    {
                        TRSPT_DATA_NODE *tempNode = NULL;

                        tempNode = tempHndle->dataInfo.firstNode;

                        /*Free the data alloted, and the node*/
                        free(tempNode->pData);
                        free(tempNode);
                        tempHndle->dataInfo.firstNode = tempHndle->dataInfo.firstNode->next;
                        tempHndle->dataInfo.numNodes--;
                    }
                    /*The last node*/
                    free(tempHndle->dataInfo.firstNode->pData);
                    free(tempHndle->dataInfo.firstNode);
                    tempHndle->dataInfo.firstNode = NULL;
                    tempHndle->dataInfo.numNodes  = 0;
                    tempHndle->sizeDataGathered   = 0;
                }
                break;
            }
            else
            {
                tempHndle->dataInfo.numNodes++;
                nodeAllocated->next     = NULL;
                nodeAllocated->pData    = NULL;
                nodeAllocated->dataSize = 0;

                /*Allocate memory for the data*/
                nodeAllocated->pData = (char *)malloc((lengthValue - 1));
                if(!nodeAllocated->pData)
                {
                    /*free the node, in case the previous malloc fails*/
                    free(nodeAllocated);
                    if(!tempNode)
                    {
                        tempNode->next = NULL;
                    }
                    else
                    {
                        tempHndle->dataInfo.firstNode = NULL;
                        tempHndle->dataInfo.numNodes--;
                    }
                    break;
                }
                else
                {
                    /*Data memory is allocated, so copy the data and update the structures*/
                    memcpy(nodeAllocated->pData, pData, (lengthValue - 1));
                    pData    += (lengthValue - 1);
                    dataSize -= (lengthValue - 1);

                    tempHndle->sizeDataGathered += (lengthValue - 1);
                    nodeAllocated->dataSize     =  (lengthValue - 1);
                }
            }
            break;
        }/*end case Tdata_more:*/
    }

    return;
}/* end xdvbci_TrsptActionCallback */



static void xdvbci_task(void *data)
{
    struct pollfd fds[MAX_NUMBER_SLOTS];
    int retval = 0;
    uint8_t uLoop = 0, slotNumber = 0;;

    while(uLoop < MAX_NUMBER_SLOTS)
    {
        fds[uLoop].fd       = gTrsptLayer.dvbciDevice[uLoop].deviceFD;
        fds[uLoop].events   = POLLIN | POLLPRI;
        fds[uLoop].revents = 0;
        uLoop++;
    }
    
    while(1)
    {
        retval = poll(fds, 1, -1 /*Check on this, no harm though, with -1*/);
        if(retval > 0)
        {
            uLoop = 0;
            while(uLoop < MAX_NUMBER_SLOTS)
            {
                if(fds[uLoop].revents & POLLPRI)
                {
                    slotNumber = uLoop;
                    /*Poll woken for priority messages, lets get the events*/
                    int eventMask = 0;

                    retval = ioctl(gTrsptLayer.dvbciDevice[uLoop].deviceFD, DVBCI_GET_EVENTS, &eventMask);
                    if(retval == -1)
                    {
                        CI_TRSPT(CI_ERR, "DVBCI_GET_EVENTS FAILED!!\n");
                    }
                    else
                    {
                        if(eventMask & DVBCI_EVENT_MODULE_INSERTED)
                        {
                            XDVBCI_TRSPT_HANDLE trsptHndle = NULL;
                            XDVBCIEvent         eventData;
                            
                            xdvbci_TrsptActionModuleInserted(slotNumber, 
                                &(gTrsptLayer.dvbciDevice[slotNumber]));
                            /*Open a default transport connection to the new slot*/
                            trsptHndle = xdvbci_CreateTrsptConnection(0, FALSE, slotNumber);

                            eventData.APDU_data_length = 0;
                            eventData.event             = XDVBCI_EVENT_MODULE_INSERTED;
                            eventData.session_handle    = 0;
                            eventData.slot_handle       = (int32_t)(&(gTrsptLayer.dvbciDevice[slotNumber]));
                            xdvbciResourceActionCallback(slotNumber);
                        }
                        if(eventMask & DVBCI_EVENT_MODULE_REMOVED)
                        {
                            /*Should we do anything here?*/
                            XDVBCI_TRSPT_HANDLE tempHndle = gTrsptLayer.gTrsptListHead;
                            XDVBCIEvent         eventData;

                            /*We are posting the slot handle as the first transport
                             *connection opened, and while removing also we will
                             *search by the first occurence of the slot number
                             */
                            TRSPT_SEARCH_LIST(slot_no, slotNumber, tempHndle);
                            eventData.APDU_data_length = 0;
                            eventData.event             = XDVBCI_EVENT_MODULE_REMOVED;
                            eventData.session_handle    = 0;
                            eventData.slot_handle       = (int32_t)(&(gTrsptLayer.dvbciDevice[slotNumber]));
                            xdvbciResourceActionCallback(slotNumber);

                            /*Free all the transport connections to this slot*/
                            tempHndle = gTrsptLayer.gTrsptListHead;
                            while(tempHndle != NULL)
                            {
                                XDVBCI_TRSPT_HANDLE freeHndle = tempHndle;
                                if(tempHndle->slot_no == slotNumber)
                                {
                                    tempHndle = freeHndle->next;
                                    xdvbci_DeleteTrsptConnection(&freeHndle, FALSE, slotNumber);
                                }
                                else
                                    tempHndle = tempHndle->next;
                            }
                            gTrsptLayer.dvbciDevice[slotNumber].deviceState = DVBCI_REMOVED;
                        }
                        if((eventMask & DVBCI_EVENT_ERROR) ||
                          (eventMask & DVBCI_EVENT_TIMEDOUT) ||
                          (eventMask & DVBCI_EVENT_IIR))
                        {
                            /*These events had occured it means
                             *the device was already in the ready state
                             */
                            int     retval = 0;
                            size_t  bufferSize = 0;
                            
                            gTrsptLayer.dvbciDevice[uLoop].deviceState = DVBCI_ATTACHED;
                            bufferSize = 64 * 1024; /*The max possible as mentioned in EN50221*/
                            retval = ioctl(gTrsptLayer.dvbciDevice[uLoop].deviceFD, 
                                DVBCI_RESET, bufferSize);
                            if(retval == -1)
                            {
                                CI_TRSPT(CI_ERR, "DVBCI_RESET FAILED, errno = %d\n", errno);
                            }

                            if((bufferSize < 16) || (bufferSize > 64 * 1024))
                            {
                                /*buffer size is not in limit as mentioned by EN50221*/
                                CI_TRSPT(CI_ERR, "Buffer size is NOT in limit\n");
                            }
                            else
                            {
                                /*Update the state only when the buffersize is correct*/
                                gTrsptLayer.dvbciDevice[uLoop].bufferSize   = bufferSize;
                                gTrsptLayer.dvbciDevice[uLoop].deviceState  = DVBCI_READY;
                            }
                        }
                    }/*end else of GET_EVENTS*/
                }
                else if(fds[uLoop].revents & POLLIN)
                {
                    /*The device is interested in sending some messages to us*/
                    CI_STATUS status = CI_STATUS_OK;
                    
                    status = xdvbci_TrsptDataReceive(slotNumber);
                    if(status == CI_STATUS_NOT_OK)
                    {
                        CI_TRSPT(CI_ERR, "xdvbci_TrsptDataReceive, FAILED!!\n");
                    }
                }
                uLoop++;
            }

        }/*end if(pollretval > 0)*/
    }/*end while(1)*/
}


int32_t xdvbci_TrsptGetSlotHndleFromNum(uint8_t slot_no)
{
    return ((int32_t)(&(gTrsptLayer.dvbciDevice[slot_no])));
}


uint8_t xdvbci_TrsptGetSlotNumFromHndle(int32_t slotHndle)
{
    XDVBCI_DEVICE_INST *dvbciDevice = (XDVBCI_DEVICE_INST *)slotHndle;

    return dvbciDevice->slotNum;
}

