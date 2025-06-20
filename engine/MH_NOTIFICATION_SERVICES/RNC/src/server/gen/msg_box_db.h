/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef _MSG_BOX_DB_H_
#define _MSG_BOX_DB_H_

#include <stdbool.h>
#include "rnc_msg.h"
#include "asn1_plugin.h"

/** @cond PRIVATE_API */

/** @brief TMC message structure save the message information. */
typedef struct RNC_MSGBOX_MSG_TAG
{
    /* For fixing Warning Type -[-Wint-to-pointer-cast] */
    #ifdef  ENABLE_LP64_SUPPORT
    uintptr_t            function_id;
    uintptr_t            message_id;
	#else
	uint32_t            function_id;
    uint32_t            message_id;
	#endif /* ENABLE_LP64_SUPPORT */
    uint8_t             *msg_body_p;/*!< @brief pointer to message body*/
    uint32_t            body_size;
    SYSTEMTIME_TIMEDATE initiation;
    SYSTEMTIME_TIMEDATE expiration;
    uint16_t            initiation_millisecond;
}RNC_MSGBOX_MSG;

typedef struct RNC_MSGBOX_DB_Imp_Tag{
/*===========================================================================*/
/**  @brief Add message to the MSG_BOX.
 *
  *  @param[in] msg - a refernce to RNC_MSGBOX_MSG structure. 
  *                   The structure should be allocated dynamically,
  *                   also the msg_body is a reference to the message body allocated dynamically by the caller. 
  *  
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
    RNC_MSG_STAT (*addMessage) (RNC_MSGBOX_MSG *msg);

/*===========================================================================*/
/**  @brief Get the message body size for a given message handle. 
  *
  *  @param[in] msg_h - a handle to the message, returned by the listener #RNC_MSG_EVENT_LISTENER_CB. 
  *  @param[out] body_size - the message body length.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  *  @retval    #RNC_MSG_STATUS_INVALID_HANDLE if no message is related to this handle.
  */
/*===========================================================================*/
    RNC_MSG_STAT (*getBodySize) (RNC_MSG_H msg_h, uint32_t *body_size);

/*===========================================================================*/
/**  @brief Copy the message body to the buffer allocated byn the user for a given message handle. 
  *
  *  @param[in] msg_h - a handle to the message, returned by the listener #RNC_MSG_EVENT_LISTENER_CB. 
  *  @param[in,out] size - the user gives the number of bytes allocated, return the number of bytes copyied by TMC.
  *  @param[out] buffer - pointer to a buffer allocated by the client to be copied by TMC.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  *  @retval    #RNC_MSG_STATUS_INVALID_HANDLE if no message is related to this handle.
  */
/*===========================================================================*/
    RNC_MSG_STAT (*copyBodyToBuf) (RNC_MSG_H msg_h, int *size , uint8_t *buffer);

/*===========================================================================*/
/**  @brief Get the message id for a given message handle.
  *
  *  @param[in] msg_h - event handle, returned by the listener @seRNC_MSG_EVENT_LISTENER_CB().
  *  @param[out] msg_id - return the message id.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  *  @retval    #RNC_MSG_STATUS_INVALID_HANDLE if no message is related to this handle.
  */
/*===========================================================================*/
    RNC_MSG_STAT (*getMessageId) (RNC_MSG_H msg_h, uint32_t *msg_id);

/*===========================================================================*/
/**  @brief Free all the data related the a given message handle.
  *
  *  @param[in] msg_h - event handle, returned by the listener @seRNC_MSG_EVENT_LISTENER_CB().
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  *  @retval    #RNC_MSG_STATUS_INVALID_HANDLE if no message is related to this handle.
  */
/*===========================================================================*/
    RNC_MSG_STAT (*freeHandle) (RNC_MSG_H msg_h);

/*===========================================================================*/
/**  @brief Notifies the DB module that a client has been registered with a given functionID
  *
  *  @param[in] function_id - the functionID of newly registered client
  *
  */
/*===========================================================================*/
    void (*notifyClientRegistered) (uint32_t function_id);

    /*===========================================================================*/
    /**  @brief Get oldest message for a given function ID.
      *
      *  @param[in] function_id - the functionID
      *  @param[out] msg_h - returned message handle, will be returned RNC_MSG_H_ILLEGAL if no messages.
      *
      *  @retval    #RNC_MSG_STATUS_OK If successful
      *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
      *  @retval    #RNC_MSG_STATUS_INVALID_HANDLE if no message is related to this handle.
      */
    /*===========================================================================*/
        RNC_MSG_STAT (*retriveOldestMessage) (uint32_t function_id, RNC_MSG_H *msg_h);

    /*===========================================================================*/
    /**  @brief Time available.
      *
      */
    /*===========================================================================*/
        void (*timeAvailable ) (void);

    /*===========================================================================*/
    /**  @brief Get Total number of messages for a given target ID.
      *
      *  @param[in] function_id – a target ID .
      *  @param[out] num_msgs – Number of messages.
      *
      *  @retval    #RNC_MSG_STATUS_OK If successful
      *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
      */
    /*===========================================================================*/
        RNC_MSG_STAT (*getNumMessagesBy) (TMS_MSG_TARGET_ID function_id, uint32_t *num_msgs);

    /*===========================================================================*/
    /**  @brief Get the message read status for a given message handle.
      *
      *  @param[in] msg_h - message handle.
      *  @param[out] read_status - return the message read status.
      *
      *  @retval    #RNC_MSG_STATUS_OK If successful
      *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
      *  @retval    #RNC_MSG_STATUS_INVALID_HANDLE if no message is related to this handle.
      */
    /*===========================================================================*/
        RNC_MSG_STAT (*getMessageReadStatus) (RNC_MSG_H msg_h, bool *read_status);

    /*===========================================================================*/
    /**  @brief Mark the given message as unread .
      *
      *  @param[in] msg_h - message handle.
      *  @param[in] read_status – read status to be set
      *
      *  @retval    #RNC_MSG_STATUS_OK If successful
      *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
      *  @retval    #RNC_MSG_STATUS_INVALID_HANDLE if no message is related to this handle.
      */
    /*===========================================================================*/
        RNC_MSG_STAT (*setMessageReadStatus) (RNC_MSG_H msg_h, bool read_status);

    /*===========================================================================*/
    /**  @brief Retrieve a number of messages for a given target ID.
     *
     *  This function loop though the messages matching the function Id, all messages for the function ID are returned
     *
     *  @param[in] function_id – a target ID .
     *  @param[in][out] msg_list - pointer to an array of message handles that has been allocated by the caller.
     *  @param[in][out] num_msgs – Size of the allocated array, number of messages returned, will be set to zero in case of error.
     *  @param[in] from – Index to start retrieving from, shall be within 0 and NumMessages-1.
     *  @see RNC_MSG_GetNumMessagesBy
     *
     *  @retval    #RNC_MSG_STATUS_OK If successful
     *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
     */
    /*===========================================================================*/
        RNC_MSG_STAT (*retrieveMessagesBy) (TMS_MSG_TARGET_ID function_id, RNC_MSG_H *msg_list, uint32_t *num_msgs, uint32_t from);

    /*===========================================================================*/
    /**  @brief Get the message initiation for a given message handle.
      *
      *  @param[in] msg_h - message handle.
      *  @param[out] date - return the message initiation.
      *
      *  @retval    #RNC_MSG_STATUS_OK If successful
      *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
      *  @retval    #RNC_MSG_STATUS_INVALID_HANDLE if no message is related to this handle.
      */
    /*===========================================================================*/
       RNC_MSG_STAT (*getMessageInitiation) (RNC_MSG_H msg_h, SYSTEMTIME_TIMEDATE *date);

       /*===========================================================================*/
       /**  @brief Add IP client CPEID for forwarding.
         *
         *  @param[in] CPEID - CPEID.
         *  @param[in] expiration - forwarding expiration time.
         *
         *  @retval    #RNC_MSG_STATUS_OK If successful
         *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
         */
          /*===========================================================================*/
          RNC_MSG_STAT (*addIPclient4Forwarding) (uint32_t CPEID, SYSTEMTIME_TIMEDATE expiration);

          /*===========================================================================*/
          /**  @brief Remove IP client CPEID from forwarding.
            *
            *  @param[in] CPEID - CPEID.
            *
            *  @retval    #RNC_MSG_STATUS_OK If successful
            *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
            */
             /*===========================================================================*/
             RNC_MSG_STAT (*removeIPclientFromForwarding) (uint32_t CPEID);
           /*===========================================================================*/
           /**  @brief Get all IP clients CPEID for forwarding.
             *
             *  @param[in] pCPEID_list - buffer for CPEIDs. Min len -- 8*sizeof(uint32_t)
             *  @param[in/out] numCPEIDs - number of CPEIDs. Recommended minimal numCPEIDs -- 8
             *
             *  @retval    #RNC_MSG_STATUS_OK If successful
             *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
             */
              /*===========================================================================*/
              RNC_MSG_STAT (*getAllIPclient4Forwarding) (uint32_t *pCPEID_list, uint8_t *numCPEIDs);
/*===========================================================================*/
/**  @brief internal init 
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  *  @retval    #RNC_MSG_STATUS_INVALID_HANDLE if no message is related to this handle.
  */
/*===========================================================================*/
    RNC_MSG_STAT (*_init) (void);

/*===========================================================================*/
/**  @brief internal terminate 
  *
  */
/*===========================================================================*/
    RNC_MSG_STAT (*_term) (void);
} RNC_MSGBOX_DB_Imp;
  
/*===========================================================================*/
/**  @brief Initialize the TMC MSGBOX module.
  *
  *  @retval    #RNC_STATUS_OK If successful 
  *  @retval    #RNC_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSGBOX_DB_Init(void);

/*===========================================================================*/
/**  @brief Terminate the TMC MSGBOX module.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSGBOX_DB_Term(void);

/*===========================================================================*/
/**  @brief Provides the MBOX DB implementation object
  *
  *  @return reference to MBOX DB Implementaion 
  */
/*===========================================================================*/
const RNC_MSGBOX_DB_Imp* RNC_MSGBOX_DB_GetImp(void);

/*===========================================================================*/
/**  @brief Internal Function - returns RAM imp
  *
  *  @return reference to MBOX DB Implementaion 
  */
/*===========================================================================*/
const RNC_MSGBOX_DB_Imp* _RNC_MSGBOX_DB_GetRAMImp(void);

/*===========================================================================*/
/**  @brief Internal Function - returns DBE imp
  *
  *  @return reference to MBOX DB Implementaion 
  */
/*===========================================================================*/
const RNC_MSGBOX_DB_Imp* _RNC_MSGBOX_DB_GetDBEImp(void);


#endif /*_MSG_BOX_DB_H_*/
