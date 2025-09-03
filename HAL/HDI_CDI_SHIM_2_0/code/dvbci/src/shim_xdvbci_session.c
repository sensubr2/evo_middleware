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
*  File Name           :  xdvbci_session.c
*  Author              :  Babu Shanmugam
*  Originated          :  26, Nov, 2007
*
*  Description         :  DVBCI session layer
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

#include "type.h"
#include "hditype.h"
#include "hdicicam.h"
#include "ucos.h"
#include "xdvbci.h"
#include "dvbcicontroller.h"
#include "shim_xdvbci_common.h"
#include "shim_xdvbci_session.h"
#include "shim_xdvbci_resource.h"
#include "shim_xdvbci_transport.h"

#include "shim_debug.h"
#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h"
#endif

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(CI_SHIM)
XDEBUG_DEFINE_FILE("shim_xdvbci_session.c", CI_SHIM)
static const char *shim_ver = "CI_SHIM 2.0";
SHIM_XDebugLog(ci,CI_SHIM)
#endif

static SESSION_LAYER_INST gSessionLayer;

#define SESSION_FIND_LAST_MEMBER(result)                            \
    do {                                                            \
        XDVBCI_SESSION_HANDLE temp = gSessionLayer.sessionHndleHead;\
        while(temp->next != NULL)                                   \
            temp = temp->next;                                      \
        result = temp;                                              \
    }while(0);      


#define SESSION_CALCULATE_SESSION_NO(result, ptr)       \
    do {                                                \
        result = ((int)ptr & 0xFFFF);                   \
    }while(0);      

#define SESSION_FIND_HANDLE_FROM_NUMBER(result, num)                                        \
    do {                                                                                    \
        uint16_t start = (uint16_t)((int)gSessionLayer.sessionChunk & 0xFFFF);              \
        if((num > start) && (num < gSessionLayer.chunkMidSize)){                            \
            result = (XDVBCI_SESSION_HANDLE)((start << 16) | num);                          \
        }                                                                                   \
        else {                                                                              \
            result = (XDVBCI_SESSION_HANDLE)                                                \
        (((((int)gSessionLayer.sessionChunk + gSessionLayer.chunkMidSize) & 0xFFFF) << 16) | num);  \
        }                                                                                   \
    }while(0);      

#define SESSION_SEARCH_LIST(member, value, result)      \
    do {                                        \
        XDVBCI_SESSION_HANDLE temp = gSessionLayer.sessionHndleHead; \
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

#define CODE_RESOURCE_ID_TO_BYTES(resourceID, ptr)                  \
    do {                                                            \
        *ptr = (resourceID & 0xFF000000) >> 24;                     \
        *(ptr+1) = (resourceID & 0x00FF0000) >> 16;                 \
        *(ptr+2) = (resourceID & 0x0000FF00) >> 8;                  \
        *(ptr+3) = (resourceID & 0x000000FF);                       \
    }while(0);      


CI_STATUS xdvbci_SessionInit(void)
{
    /* Initialise the head of the session linked list*/
    CI_SESSN(CI_NTRY, "\n");
    
    gSessionLayer.sessionHndleHead = 
                    (XDVBCI_SESSION_HANDLE)malloc(sizeof(struct __xdvbci_session_inst));
    if(gSessionLayer.sessionHndleHead)
    {
        memset(gSessionLayer.sessionHndleHead, 0, sizeof(struct __xdvbci_session_inst));
    }
    else
    {
        CI_SESSN(CI_ERR, "Memory allocation for the head of the session Hndle FAILED!!n");
        CI_SESSN(CI_XIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    gSessionLayer.sessionChunk = 
                    (uint8_t *)malloc(sizeof(64*1024));
    if(gSessionLayer.sessionChunk)
    {
        uint8_t *midPtr = NULL;
        
        memset(gSessionLayer.sessionChunk, 0, sizeof(64*1024));
        midPtr = 
            (uint8_t *)((((int)gSessionLayer.sessionChunk & 0xFFFF0000) + (0x1 << 16))  | 0x0);
        gSessionLayer.chunkMidSize = (midPtr - gSessionLayer.sessionChunk);
    }
    else
    {
        CI_SESSN(CI_ERR, "Memory allocation for the session chunk FAILED!!n");
        CI_SESSN(CI_XIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }
    
    gSessionLayer.gpDVBCISessionSem = OSSemCreate(1);
    if(gSessionLayer.gpDVBCISessionSem == NULL)
    {
        /*semaphore not created*/
        CI_SESSN(CI_ERR, "SESSION module Semaphore created FAILED!!\n");
        CI_SESSN(CI_XIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    CI_SESSN(CI_XIT, "returning OK\n");
    return CI_STATUS_OK;
}


XDVBCI_SESSION_HANDLE xdvbci_session_create(int32_t trsptHndle, 
                                            uint32_t resourceID,
                                            uint8_t  slotNum)
{
    /*Just do a malloc and update the datastructure*/
    uint8_t                 OSErr = 0;
    XDVBCI_SESSION_HANDLE   tempHndle = NULL, newHndle = NULL, resIDMatchHndle = NULL;

    CI_SESSN(CI_NTRY, "trspHndle = %d, rsrce-id = %d, slotNum = %d\n", 
            trsptHndle, resourceID, slotNum);
    
    if((resourceID != RESOURCE_IDENTIFIER_RESOURCE_MANAGER) &&
       (resourceID != RESOURCE_IDENTIFIER_APP_INFO) &&  
       (resourceID != RESOURCE_IDENTIFIER_CA_SUPPORT) &&
       (resourceID != RESOURCE_IDENTIFIER_HOST_CTRL) &&
       (resourceID != RESOURCE_IDENTIFIER_DATE_TIME) &&
       (resourceID != RESOURCE_IDENTIFIER_MMI))
    {
        CI_SESSN(CI_ERR, "The resource ID is not supported!!\n");
        CI_SESSN(CI_XIT, "returning NULL\n");
        return NULL;
    }

    OSSemPend(gSessionLayer.gpDVBCISessionSem, 0, &OSErr);
    if(OSErr != OS_NO_ERR)
    {
        CI_SESSN(CI_ERR, "Semaphore pending FAILED!!, errcode = %d\n", OSErr);
        CI_SESSN(CI_XIT, "returning NULL\n");
        return NULL;
    }

    if(gSessionLayer.sessionHndleHead)
        SESSION_FIND_LAST_MEMBER(tempHndle);

    
    newHndle = (XDVBCI_SESSION_HANDLE)(gSessionLayer.sessionChunk + gSessionLayer.numSessions*16);
    if(!newHndle)
    {
        OSSemPost(gSessionLayer.gpDVBCISessionSem);
        CI_SESSN(CI_ERR, "malloc for new session handle FAILED!!\n");
        CI_SESSN(CI_XIT, "returning NULL\n");
        return NULL;
    }

    if(tempHndle == NULL)
    {
        gSessionLayer.sessionHndleHead = newHndle;
        newHndle->prev = NULL;
    }
    else
    {
        tempHndle->next = newHndle;
        newHndle->prev  = tempHndle;
    }

    newHndle->resourceIdentifier = resourceID;

    if(!trsptHndle)
    {
        /*This means the session request came from the resource layer
         *In this we need to associate a trspt connection to the session hndle
         *Find a session handle in this list with the same resource ID as requested
         *if not found, pass the new hndle. The transport connection manages appropriately
         */
        SESSION_SEARCH_LIST(resourceIdentifier, resourceID, resIDMatchHndle);

        if(resIDMatchHndle == NULL)
            trsptHndle = xdvbci_CreateTrsptConnection(newHndle, FALSE, slotNum);
        else
            trsptHndle = xdvbci_CreateTrsptConnection(resIDMatchHndle, FALSE, slotNum);
    }

    
    newHndle->trsptHndle         = trsptHndle;

    gSessionLayer.numSessions++;

    OSSemPost(gSessionLayer.gpDVBCISessionSem);
    CI_SESSN(CI_XIT, "Finished successfully!!, new hndle = %p\n", newHndle);
    return newHndle;
}/* end xdvbci_session_create */


CI_STATUS xdvbci_session_delete(uint16_t sessionNum)
{
    XDVBCI_SESSION_HANDLE sessionHndle = NULL;
    XDVBCI_SESSION_HANDLE nextMem, prevMem;
    uint8_t               OSErr = 0;

    CI_SESSN(CI_NTRY, "sessionNum = %d\n", sessionNum);
    
    /*Free the structure and update the linked list*/
    SESSION_FIND_HANDLE_FROM_NUMBER(sessionHndle, sessionNum);

    OSSemPend(gSessionLayer.gpDVBCISessionSem, 0, &OSErr);
    if(OSErr != OS_NO_ERR)
    {
        CI_SESSN(CI_ERR, "Semaphore pending FAILED!!, errcode = %d\n", OSErr);
        CI_SESSN(CI_XIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    nextMem = sessionHndle->next;
    prevMem = sessionHndle->prev;

    if(!prevMem)
    {
        /*Means this is the first in the list*/
        gSessionLayer.sessionHndleHead = nextMem;
    }
    else
    {
        prevMem->next = sessionHndle->next;
        if(nextMem)
            nextMem->prev = prevMem;
    }

    memset(sessionHndle, 0, sizeof(XDVBCI_SESSION_INST));

    OSSemPost(gSessionLayer.gpDVBCISessionSem);
    CI_SESSN(CI_XIT, "Finished successfully!!, returning OK\n");
    return CI_STATUS_OK;
}/* end xdvbci_session_close */



CI_STATUS xdvbci_SessionDataSendFromRsrceLayer(uint32_t sessionNum, uint8_t *data, size_t dataSize)
{
    /*This function is to send the data that the resource layer 
     *needs to send to the applcaition
     */

    /*The additional 4 bytes is to code the session_nb tag*/
    uint8_t spduData[dataSize + 4];
    uint8_t OSErr = 0;
    CI_STATUS             status = CI_STATUS_OK;
    XDVBCI_SESSION_HANDLE sessionHndle = NULL;

    CI_SESSN(CI_NTRY, "sessionNum = %d, datasize = %d\n",
            sessionNum, dataSize);

    OSSemPend(gSessionLayer.gpDVBCISessionSem, 0, &OSErr);
    if(OSErr != OS_NO_ERR)
    {
        CI_SESSN(CI_ERR, "Semaphore pending FAILED!!, errcode = %d\n", OSErr);
        CI_SESSN(CI_XIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    SESSION_FIND_HANDLE_FROM_NUMBER(sessionHndle, sessionNum);
    
    spduData[0] = Tsession_number;

    code_length_field(2, &spduData[1]);

    spduData[2] = ((sessionNum & 0xFF00) >> 8);
    spduData[3] = sessionNum & 0xFF;
    
    memcpy(&spduData[4], data, (dataSize));

    status = xdvbci_TrsptDataSendFromSession(sessionHndle->trsptHndle, spduData, (dataSize + 4));
    if(status != CI_STATUS_OK)
    {
        OSSemPost(gSessionLayer.gpDVBCISessionSem);
        CI_SESSN(CI_ERR, "xdvbci_TrsptDataSendFromSession FAILED!!\n");
        CI_SESSN(CI_XIT, "returning NOT_OK\n");
        return CI_STATUS_NOT_OK;
    }

    OSSemPost(gSessionLayer.gpDVBCISessionSem);
    CI_SESSN(CI_XIT, "Finished successfully!!, returning OK\n");
    return CI_STATUS_OK;
}/* end xdvbci_SessionDataSendFromRsrceLayer */


void xdvbci_NotifySessionTrsptClosed(int32_t trsptHandle)
{
    /*If the session handle is not there in the list
     *then its OK, else call the xdvbci_session_close()
     */
    uint16_t sessionNum = 0;
    CI_STATUS status = CI_STATUS_OK;
    XDVBCI_SESSION_HANDLE sessionHndle = NULL;

    CI_SESSN(CI_NTRY, "trsptHndle = %d\n", trsptHandle);
    
    if(!trsptHandle)
    {
        CI_SESSN(CI_ERR, "session_handle is NULL\n");
        CI_SESSN(CI_XIT, "returning\n");
        return;
    }

    SESSION_SEARCH_LIST(trsptHndle, trsptHandle, sessionHndle);
    while(sessionHndle != NULL)
    {
        SESSION_CALCULATE_SESSION_NO(sessionNum, sessionHndle);

        status = xdvbci_session_delete(sessionNum);
        if(status != CI_STATUS_OK)
        {
            CI_SESSN(CI_ERR, "xdvbci_session_delete FAILED!!\n");
            CI_SESSN(CI_XIT, "returning\n");
            return;
        }

        SESSION_SEARCH_LIST(trsptHndle, trsptHandle, sessionHndle);

    }

    CI_SESSN(CI_XIT, "returning\n");
    return;
}/* end xdvbci_NotifySessionTrsptClosed */


CI_STATUS xdvbci_trsptPostDataToSession(char *pData, size_t dataSize, int32_t trsptHndle)
{
    /*Check for the all the cases that the application might request*/

    XDVBCIEvent             eventData;
    XDVBCI_SESSION_HANDLE   sessionHndle;
    XDVBCI_TRSPT_HANDLE     exactTrsptHandle = (XDVBCI_TRSPT_HANDLE)trsptHndle;
    uint8_t                 slotNum = 0;

    CI_SESSN(CI_NTRY, "trsptHndle = %d, dataSize = %d\n", 
                trsptHndle, dataSize);

    slotNum = exactTrsptHandle->slot_no;
    eventData.slot_handle    = xdvbci_TrsptGetSlotHndleFromNum(slotNum);

    while(dataSize != 0)
    {
        switch(*pData)
        {
            case Topen_session_request:
            {
                int resourceID = 0;
                
                /*Notify the resource layer that there is a session request*/
                eventData.APDU_data_length = 0;
                eventData.event            = XDVBCI_EVENT_SESSION_REQUESTED;

                CODE_RESOURCE_ID_TO_BYTES(resourceID, (pData + 2));

                sessionHndle = xdvbci_session_create(trsptHndle, resourceID, exactTrsptHandle->slot_no);

                eventData.session_handle = (int32_t)sessionHndle;
                CODE_RESOURCE_ID_TO_BYTES(sessionHndle->resourceIdentifier, eventData.resource_id);

                /*When the xdvbci_session_accept is not success, delete the session*/
                xdvbciResourceActionCallback(eventData);

                pData    += 6;
                dataSize -= 6;
                break;
            }
            case Tcreate_session_response:
            {
                uint16_t sessionNum;

                /*Nothing to be done here, we assume that session will be
                 *created as and when requested.
                 */
                sessionNum = ((*(pData + 2) << 7) | *(pData + 8));
                SESSION_FIND_HANDLE_FROM_NUMBER(sessionHndle, sessionNum);
                
                pData    += 9;
                dataSize -= 9;
                break;
            }
            case Tclose_session_request:
            {
                uint16_t sessionNum;
                uint8_t  spduData[5];
                
                /*Notify the resource layer that there is a session request*/
                eventData.APDU_data_length = 0;
                eventData.event            = XDVBCI_EVENT_SESSION_CLOSED;

                sessionNum = ((*(pData + 2) << 8) | *(pData + 3));

                SESSION_FIND_HANDLE_FROM_NUMBER(sessionHndle, sessionNum);

                eventData.session_handle = (int32_t)sessionHndle;
                CODE_RESOURCE_ID_TO_BYTES(sessionHndle->resourceIdentifier, eventData.resource_id);
                xdvbciResourceActionCallback(eventData);
                
                xdvbci_session_delete(sessionNum);

                spduData[0] = Tclose_session_response;

                code_length_field(3, &(spduData[1]));

                spduData[2] = SESSION_CLOSE_OK;
                spduData[3] = (sessionNum & 0xFF00) >> 8;
                spduData[4] = (sessionNum & 0x00FF);

                xdvbci_TrsptDataSendFromSession(trsptHndle, spduData, 5);

                pData    += 4;
                dataSize -= 4;

                break;
            }
            case Tclose_session_response:
            {
                uint16_t sessionNum;

                /*Nothing to be done here, we assume that session will be
                 *closed as and when requested.
                 */
                sessionNum = ((*(pData + 3) << 8) | *(pData + 4));
                SESSION_FIND_HANDLE_FROM_NUMBER(sessionHndle, sessionNum);

                pData    += 5;
                dataSize -= 5;

                break;
            }
            case Tsession_number:
            {
                /*this is a dummy tag when the CAM doesnt have any spdu but have APDUs*/
                uint16_t sessionNum;

                sessionNum = ((*(pData + 2) << 8) | *(pData + 3));
                SESSION_FIND_HANDLE_FROM_NUMBER(sessionHndle, sessionNum);

                pData    += 4;
                dataSize -= 4;  

                break;
            }
            default:
            {
                /*Means this is the APDU*/

                /*The session handle must have been updated earlier only*/
                eventData.session_handle = (int32_t)sessionHndle;
                CODE_RESOURCE_ID_TO_BYTES(sessionHndle->resourceIdentifier, eventData.resource_id);
                eventData.event          = XDVBCI_EVENT_APDU_RECEIVED;
                eventData.APDU_data_length = dataSize;

                gSessionLayer.dataReceived = pData;
                gSessionLayer.sizeDataReceived = dataSize;
                xdvbciResourceActionCallback(eventData);

                dataSize = 0;
                pData    += dataSize;
            }
        }
    }

    CI_SESSN(CI_XIT, "returning OK\n");
    return CI_STATUS_OK;
}/* end xdvbci_trsptPostDataToSession */


int32_t xdvbci_session_open(const int32_t slot_handle, const XDVBCIResourceId resource_id)
{
    uint32_t                resourceID = 0;
    uint8_t                 spduData[8], slotNum = 0;
    XDVBCI_SESSION_HANDLE   sessionHndle = NULL;
    uint16_t                sessionNum = 0;
    CI_STATUS               status = CI_STATUS_OK;
    int32_t                 trsptHndle;

    CI_SESSN(CI_NTRY, "slotHndle = %d\n", 
                slot_handle);
    
    resourceID = ((resource_id[0] << 24) |
                    (resource_id[1] << 16) |
                    (resource_id[2] << 8) |
                    (resource_id[3]));

    slotNum = xdvbci_TrsptGetSlotNumFromHndle(slot_handle);
    sessionHndle = xdvbci_session_create(0, resourceID, slotNum);
    if(sessionHndle == NULL)
    {
        CI_SESSN(CI_ERR, "xdvbci_session_create FAILED!!\n");
        CI_SESSN(CI_XIT, "returning -1\n");
        return -1;
    }

    spduData[0] = Tcreate_session;

    code_length_field(6, &(spduData[1]));

    spduData[2] = resource_id[0];
    spduData[3] = resource_id[1];
    spduData[4] = resource_id[2];
    spduData[5] = resource_id[3];

    SESSION_CALCULATE_SESSION_NO(sessionNum, sessionHndle);

    spduData[6] = (sessionNum & 0xFF00) >> 8;
    spduData[7] = (sessionNum & 0xFF);

    status = xdvbci_TrsptDataSendFromSession(slot_handle, spduData, 8);
    if(status != CI_STATUS_OK)
    {
        CI_SESSN(CI_ERR, "xdvbci_TrsptDataSendFromSession FAILED!!\n");
        CI_SESSN(CI_XIT, "returning -1\n");
        return -1;
    }

    CI_SESSN(CI_XIT, "returning %d\n", sessionHndle);
    return ((int32_t)sessionHndle);
}


void xdvbci_session_close(const int32_t slot_handle, const int32_t session_handle)
{
    uint8_t                 spduData[4];
    XDVBCI_SESSION_HANDLE   sessionHndle = NULL;
    uint16_t                sessionNum = 0;
    CI_STATUS               status = CI_STATUS_OK;

    CI_SESSN(CI_NTRY, "slotHndle = %d, session_handle = %d\n", 
                slot_handle, session_handle);

    SESSION_CALCULATE_SESSION_NO(sessionNum, sessionHndle);

    status = xdvbci_session_delete(sessionNum);
    if(status != CI_STATUS_OK)
    {
        CI_SESSN(CI_ERR, "xdvbci_session_delete FAILED!!\n");
        CI_SESSN(CI_XIT, "returning\n");
        return;
    }

    spduData[0] = Tclose_session_request;

    code_length_field(2, &(spduData[1]));

    spduData[2] = (sessionNum & 0xFF00) >> 8;
    spduData[3] = (sessionNum & 0xFF);

    status = xdvbci_TrsptDataSendFromSession(slot_handle, spduData, 3);
    if(status != CI_STATUS_OK)
    {
        CI_SESSN(CI_ERR, "xdvbci_TrsptDataSendFromSession FAILED!!\n");
        CI_SESSN(CI_XIT, "returning\n");
        return;
    }

    CI_SESSN(CI_XIT, "returning \n");
    return;
}


int32_t xdvbci_session_accept(const int32_t slot_handle, const int32_t session_handle, const uint8_t decision)
{
    uint16_t sessionNum = 0;
    CI_STATUS status = CI_STATUS_OK;

    CI_SESSN(CI_NTRY, "slotHndle = %d, session_handle = %d, decision = %d\n", 
                slot_handle, session_handle, decision);
    
    if(decision == XDVBCI_SESSION_ACCEPT)
    {
        /*as we had already opened a session we can return 0*/
        CI_SESSN(CI_XIT, "returning 0\n");
        return 0;
    }

    SESSION_CALCULATE_SESSION_NO(sessionNum, session_handle);

    status = xdvbci_session_delete(sessionNum);
    if(status != CI_STATUS_OK)
    {
        CI_SESSN(CI_ERR, "xdvbci_TrsptDataSendFromSession FAILED!!\n");
        CI_SESSN(CI_XIT, "returning -1\n");
        return -1;
    }

    CI_SESSN(CI_XIT, "returning 0\n");
    return 0;
}

/* APDU Handling functions */
int32_t xdvbci_apdu_send(const int32_t slot_handle,
                                const int32_t session_handle,
                                const int32_t length,
                                const uint8_t *data)
{
    uint16_t sessionNum = 0;
    CI_STATUS status = CI_STATUS_OK;

    CI_SESSN(CI_NTRY, "slotHndle = %d, session_handle = %d, length = %d\n", 
                slot_handle, session_handle, length);
    
    SESSION_CALCULATE_SESSION_NO(sessionNum, session_handle);
    status = xdvbci_SessionDataSendFromRsrceLayer(sessionNum, data, length);

    if(status != CI_STATUS_OK)
    {
        CI_SESSN(CI_ERR, "xdvbci_SessionDataSendFromRsrceLayer FAILED!!\n");
        CI_SESSN(CI_XIT, "returning -1\n");
        return -1;
    }

    CI_SESSN(CI_XIT, "returning 0\n");
    return 0;
}


int32_t xdvbci_apdu_receive(const int32_t slot_handle,
                                   int32_t *session_handle,
                                   int32_t *length,
                                   uint8_t *data)
{
    /*We just need to copy the data to the passed data*/
    memcpy(data, gSessionLayer.dataReceived, gSessionLayer.sizeDataReceived);
    return 0;
}

