/**
 *  Copyright (c) Synamedia Limited 2020
 *
 *  P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  Synamedia Limited and may not be used except in accordance with the terms
 *  of the licence that you have entered into with Synamedia Limited.
 *  Use of this material without an express license from Synamedia Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 */


/*
 *================
 * AFMOsUtils.cpp
 *================
 * This module provides common OS utility functionality such as Message Queue
 * across Application Framework Manager Interfaces / Modules.
 */


#include <fcntl.h>           /* For O_* constants */
#include <sys/stat.h>        /* For mode constants */
#include <errno.h>
#include <string.h>
#include <sched.h>
#include <pthread.h>

#include <QDebug>
#include "cmaflogger.h"
#include "AFMOsUtils.h"
#include "ipcutil.h"
#include "ucos.h"

extern int errno;

using namespace cmaf_appframeworkmgr;

// Static Message Queue Names of each server
static const char gMsgQueueName[AFM_MAX_MSQ_INDEX][AFM_MAX_MSGQ_NAME_SIZE] = {"/AFM_TASK_MSG_QUEUE", \
                                                                              "/AFM_SETTINGS_TASK_MSG_QUEUE", \
                                                                              "/AFM_KEY_TASK_MSG_QUEUE"};
bool AFMOsUtils :: m_isIpcInitialized = false;

AFMOsUtils::AFMOsUtils()
{
    // Scheduling Policy is set to SCHEDULE ROUND ROBIN as Default
    m_schedPolicy = SCHED_RR;
}

AFMOsUtils::~AFMOsUtils()
{
}

/**
 * @brief initIPCUtil() - IPC Init for used across AppFrameworkManager components
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMOsUtils::initIPCUtil(void)
{
    SYSTEM_STATUS   ipcStatus       = IPCUTIL_STATUS_ERROR;
    eAFM_Status     retStatus       = AFM_STATUS_FAILED;

    /* afmKeyClientIpcInit is already initialized, then it will return SUCCESS */
    if(!m_isIpcInitialized)
    {
        OSInit();
     /**
         * Only IPCUtil_Init call is available in Evo MW but there is no api for IPCutil_Terminate
         * So IPCUtil_Init configuration and corresponding memory will automatically free while kill the process.
         */
        ipcStatus = IPCUtil_Init((uint8_t *)AFM_PROCESS_NAME);
        if(IPCUTIL_STATUS_OK == ipcStatus)
        {
            m_isIpcInitialized = true;
            retStatus = AFM_STATUS_SUCCESS;
        }
        else
        {
            m_isIpcInitialized = false;
            qWarning() << "initIPCUtil :: IPCUtil_Init Call is FAILED with IPC status : "<< ipcStatus;
        }
    }

    qDebug() << "initIPCUtil return with status : " << retStatus;
    return retStatus;
}

/**
  * @brief threadCreate, creates thread.
  * @param threadPrio - Priority of the Thread to be created.
  * @param threadName - name of the Thread to be created.
  * @param startRoutine - start Routine of the Thread to be created.
  * @param threadArg - Arguments passed to the Thread to be created.
  * @param threadId - Output Param - Thread Id on Success.
  * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
  */
eAFM_Status AFMOsUtils::threadCreate (int threadPrio,
                                            const char *threadName,
                                            void *(*startRoutine) (void *arg),
                                            void *threadArg, pthread_t *threadId)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;  // Return Status of Thread Create
    int apiStatus = 0;  // Pthread API Status
    int prioMin = 0;    // Minimum Thread Priority
    int prioMax = 0;    // Maximum Thread Priority
    pthread_attr_t threadAttr;          //Thread Attributes
    struct sched_param schedParam;      //Thread Schedule parameters
    bool isthreadAttrInit = false;      //Thread Attribute init Status
    char taskName[AFM_MAX_TASK_NAME_SIZE];  //Task Name

    memset(&taskName, 0, (AFM_MAX_TASK_NAME_SIZE * sizeof(char)));

    do
    {
        // Validate Input Parameters
        if (NULL == threadName)
        {
            qWarning() << "Invalid Thread Name";
            break;
        }

        qTrace() << "Thread Name for creation:" << threadName;
        if (NULL == startRoutine)
        {
            qWarning() << "Invalid Startup Routine";
            break;
        }

        if (NULL == threadId)
        {
            qWarning() << "Invalid Thread Id";
            break;
        }

        if (NULL == threadArg)
        {
            qInfo() << "Thread Arg is not used";
        }

        //Initialize Thread Attributes
        apiStatus = pthread_attr_init(&threadAttr);
        if (0 != apiStatus)
        {
            qWarning() << "Thread Attr Init FAILED!! errno[" << errno << "]:"
                       << strerror(errno);
            break;
        }

        qDebug() << "Thread Attribute Init Success for " << threadName;
        //Update Thread Attribute Initialized Status
        isthreadAttrInit = true;

        //Set Sched Policy
        apiStatus = pthread_attr_setschedpolicy(&threadAttr, m_schedPolicy);
        if (0 != apiStatus)
        {
            qWarning() << "Set Sched Policy to " << m_schedPolicy
                       << " FAILED!! errno[" << errno << "]:" << strerror(errno);
            break;
        }

        qDebug() << "Thread Set Sched Policy:" << m_schedPolicy << " Success for " << threadName;
        //Get Current Sched Param
        apiStatus = pthread_attr_getschedparam(&threadAttr, &schedParam);
        if (0 != apiStatus)
        {
            qWarning() << "Get Sched Parameters FAILED!! errno[" << errno << "]:"
                       << strerror(errno);
            break;
        }

        qDebug() << "Get Sched Params Success for " << threadName;
        //Get Priority for Current Sched Policy
        if ((SCHED_RR == m_schedPolicy) || (SCHED_FIFO == m_schedPolicy))
        {
            prioMin = sched_get_priority_min(m_schedPolicy);
            if (-1 == prioMin)
            {
                qWarning() << "Get Minimum Allowed Thread Priority FAILED!! errno["
                           << errno << "]:" << strerror(errno);
                break;
            }

            qDebug() << "Get Min Allowed Thread Priority:" << prioMin << " Success for " << threadName;
            prioMax = sched_get_priority_max(m_schedPolicy);
            if (-1 == prioMax)
            {
                qWarning() << "Get Maximum Allowed Thread Priority FAILED!! errno["
                           << errno << "]:" << strerror(errno);
                break;
            }

            qDebug() << "Get Max Allowed Thread Priority:" << prioMax << " Success for " << threadName;
            if ((prioMin > threadPrio) || (prioMax < threadPrio))
            {
                qWarning() << "Given Thread Priority:" << threadPrio
                           << " is out of valid Range. Min:" << prioMin << " & Max:" << prioMax;
                break;
            }

            schedParam.sched_priority = threadPrio;
            //Set Current Sched Priority
            apiStatus = pthread_attr_setschedparam(&threadAttr, &schedParam);
            if (0 != apiStatus)
            {
                qWarning() << "Set Sched Priority FAILED!! errno[" << errno << "]:" << strerror(errno);
                break;
            }

            qDebug() << "Set Thread Priority Success for " << threadName;
        }

        //Set EXPLICIT Sched to Attributes
        apiStatus = pthread_attr_setinheritsched(&threadAttr, PTHREAD_EXPLICIT_SCHED);
        if (0 != apiStatus)
        {
            qWarning() << "Set Sched Explicit Attributes FAILED!! errno["
                       << errno << "]:" << strerror(errno);
            break;
        }

        qDebug() << "Thread Sched Params Successfully set for " << threadName;
        //Create Thread as requested.
        apiStatus = pthread_create(threadId, &threadAttr, startRoutine, threadArg);
        if (0 != apiStatus)
        {
            qCritical() << "Thread Create FAILED!! errno[" << errno << "]:" << strerror(errno);
            break;
        }

        qDebug() << "Thread Creation Success for " << threadName;

        /* pthread_setname_np API supports Thread Name of size 16 characters including (\0).
           So copying only 16 characters to another temporary buffer */
        strncpy(taskName, threadName, (AFM_MAX_TASK_NAME_SIZE-1));
        taskName[AFM_MAX_TASK_NAME_SIZE-1] = '\0';

        //Set Thread Name
        apiStatus = pthread_setname_np(*threadId, taskName);
        if (0 != apiStatus)
        {
            qWarning() << "Failed to Set Thread Name!! errno[" << errno << "]:" << strerror(errno);
        }

        qDebug() << "Thread Name Set Successfully for " << taskName;
        retStatus = AFM_STATUS_SUCCESS;
    } while (0);

    //Destroy Thread Attributes on exit
    if (true == isthreadAttrInit)
    {
        apiStatus = pthread_attr_destroy(&threadAttr);
        if (0 != apiStatus)
        {
            qDebug() << "Failed to Cleanup Thread Attributes!! errno["
                     << errno << "]:" << strerror(errno);
        }
    }

    return retStatus;
}


/**
 * @brief threadDestroy, destroys the specified Thread.
 * @param threadId - Thread Id which needs to be destroyed.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMOsUtils::threadDestroy (pthread_t *threadId,
                                            const char *threadName)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;  // Return Status of Thread Destroy
    int apiStatus = 0;  // Pthread API Status

    // Validate Input Parameters
    if (NULL == threadName)
    {
        qInfo() << "Invalid Thread Name";
    }

    if (NULL == threadId)
    {
        qWarning() << "Invalid Thread Id";
    }
    else
    {
        apiStatus = pthread_cancel(*threadId);
        if (0 == apiStatus)
        {
            retStatus = AFM_STATUS_SUCCESS;
            qDebug() << "Thread Cancel Success for "
                     << ((NULL != threadName) ? threadName : "UNKNOWN");
        }
        else
        {
            qWarning() << "Thread Cancel Failed for " << ((NULL != threadName) ? threadName : "UNKNOWN")
                       << " errno[" << errno << "]:" << strerror(errno);
        }
    }
    return retStatus;
}


/**
 * @brief msgQueueCreate, creates Message Queue that is used across App Framework Mgr.
 * @param msgQSvrIdx - Server Index for which Message Queue will be created.
 * @return Returns Message Queue Descriptor on Success & (mqd_t)-1 on failure.
 */
mqd_t AFMOsUtils::msgQueueCreate (eAFM_MsgQServerIndex msgQSvrIdx)
{
    mqd_t mqDes = (mqd_t) -1;  // Msq Queue Descriptor
    mode_t mode = S_IRUSR | S_IWUSR;    // Permission set for new Msg Queue
    int oFlags = O_WRONLY | O_CREAT | O_EXCL;   // Operation Flags
    struct mq_attr mqAttr;  // Message Queue Attributes

    qTrace() << "Message Queue Index:" << msgQSvrIdx;

    if ((AFM_TASK_MSQ_INDEX <= msgQSvrIdx) && (AFM_MAX_MSQ_INDEX > msgQSvrIdx))
    {
        // Set Message Queue Attributes
        mqAttr.mq_maxmsg = AFM_MAX_MSGQ_COUNT;
        mqAttr.mq_msgsize = AFM_MAX_MSGQ_BUF_SIZE;

        qDebug() << "MsgQName:" << gMsgQueueName[msgQSvrIdx]
                 << " oFlags:" << hex << oFlags
                 << " Mode:" << hex << mode;

        // Create Message Queue
        mqDes = mq_open((const char*)gMsgQueueName[msgQSvrIdx], oFlags, mode, &mqAttr);
        if ((mqd_t) -1 != mqDes)
        {
            qDebug() << "Message Queue Creation Success for Index: " << msgQSvrIdx
                     << "[" << mqDes << "]";
        }
        else
        {
            qWarning() << "Message Queue Creation Failed for Index: " << msgQSvrIdx
                       << "errno=" << errno << ":" << strerror(errno);
        }
    }
    else
    {
        qWarning() << "Message Queue Index:" << msgQSvrIdx << " is out of Range Min:"
                   << AFM_TASK_MSQ_INDEX << " & Max: " << AFM_MAX_MSQ_INDEX;
    }
    return mqDes;
}


/**
 * @brief msgQueueDestroy, destroys Message Queue that is used across App Framework Mgr.
 * @param msgQSvrIdx - Server Index for which Message Queue will be destroyed.
 * @param msgQDes - Pointer to Message Queue Descriptor to be destroyed.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMOsUtils::msgQueueDestroy (eAFM_MsgQServerIndex msgQSvrIdx,
                                                mqd_t *msgQDes)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;  // Return Status of Message Queue Destroy
    mqd_t mqDes = 0;  // Msq Queue Descriptor

    qTrace() << "Message Queue Index:" << msgQSvrIdx;

    //Validate the Message Queue Index
    if ((AFM_TASK_MSQ_INDEX <= msgQSvrIdx) && (AFM_MAX_MSQ_INDEX > msgQSvrIdx))
    {
        //Check if already Closed
        if ((NULL != msgQDes) && ((mqd_t) -1 != *msgQDes))
        {
            //Close the Message Queue
            mqDes = mq_close(*msgQDes);

            if ((mqd_t)0 == mqDes)
            {
                qDebug() << "Message Queue Close Success for Index: " << msgQSvrIdx
                         << "[" << *msgQDes << "]";

                //Unlink the Message Queue Name
                mqDes = mq_unlink((const char*)gMsgQueueName[msgQSvrIdx]);
                if ((mqd_t)0 == mqDes)
                {
                    qDebug() << "Message Queue Unlink Success for Index: "
                             << msgQSvrIdx << ":" << gMsgQueueName[msgQSvrIdx];
                    //Reset Message Queue Descriptor
                    *msgQDes = (mqd_t) -1;
                    retStatus = AFM_STATUS_SUCCESS;
                }
                else
                {
                    qWarning() << "Message Queue Close Failed for Index: " << msgQSvrIdx << "["
                               << *msgQDes << "]:" << "errno=" << errno << ":" << strerror(errno);
                }
            }
            else
            {
                qWarning() << "Message Queue Close Failed for Index: " << msgQSvrIdx
                           << "errno=" << errno << ":" << strerror(errno);
            }
        }
        else
        {
            qInfo() << "Message Queue Index:" << msgQSvrIdx << " is already Destroyed/Not Opened";
        }
    }
    else
    {
        qWarning() << "Message Queue Index:" << msgQSvrIdx << " is out of Range Min:"
                   << AFM_TASK_MSQ_INDEX << " & Max: " << AFM_MAX_MSQ_INDEX;
    }
    return retStatus;
}


/**
 * @brief msgQueueOpen, Open Message Queue that is used across App Framework Mgr.
 * @param msgQSvrIdx - Server Index for which Message Queue will be opened.
 * @return Returns Message Queue Descriptor on Success & (mqd_t)-1 on failure.
 */
mqd_t AFMOsUtils::msgQueueOpen (eAFM_MsgQServerIndex msgQSvrIdx)
{
    mqd_t mqDes = (mqd_t) -1;  // Msq Queue Descriptor
    int oFlags = O_RDWR;    // Operation Flags

    qTrace() << "Message Queue Index:" << msgQSvrIdx;

    if ((AFM_TASK_MSQ_INDEX <= msgQSvrIdx) && (AFM_MAX_MSQ_INDEX > msgQSvrIdx))
    {
        // Create Message Queue
        mqDes = mq_open((const char*)gMsgQueueName[msgQSvrIdx], oFlags);
        if ((mqd_t) -1 != mqDes)
        {
            qDebug() << "Message Queue Open Success for Index: " << msgQSvrIdx
                     << "[" << mqDes << "]";
        }
        else
        {
            qWarning() << "Message Queue Open Failed for Index: " << msgQSvrIdx
                       << "errno=" << errno << ":" << strerror(errno);
        }
    }
    else
    {
        qWarning() << "Message Queue Index:" << msgQSvrIdx << " is out of Range Min:"
                   << AFM_TASK_MSQ_INDEX << " & Max: " << AFM_MAX_MSQ_INDEX;
    }
    return mqDes;
}


/**
 * @brief msgQueueClose, closes Message Queue that is used across App Framework Mgr.
 * @param msgQDes - Pointer to Message Queue Descriptor to be closed.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMOsUtils::msgQueueClose (mqd_t *msgQDes)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;  // Return Status of Message Queue Close
    mqd_t mqDes = 0;  // Msq Queue Descriptor

    //Validate the Message Queue Descriptor
    if (NULL != msgQDes)
    {
        qTrace() << "Message Queue Descriptor:" << *msgQDes;

        //Check if already Closed
        if ((mqd_t)-1 != *msgQDes)
        {
            //Close the Message Queue
            mqDes = mq_close(*msgQDes);

            if ((mqd_t)0 == mqDes)
            {
                qDebug() << "Message Queue Close Success for MsgQ Des[" << *msgQDes << "]";

                *msgQDes = (mqd_t) -1;
                retStatus = AFM_STATUS_SUCCESS;
            }
            else
            {
                qWarning() << "Message Queue Close Failed for Index: MsgQ Des["
                           << *msgQDes << "]:" << "errno=" << errno << ":" << strerror(errno);
            }
        }
        else
        {
            qInfo() << "Message Queue is already Closed/Not Opened";
        }
    }
    else
    {
        qWarning() << "Invalid Message Queue Descriptor";
    }
    return retStatus;
}


/**
 * @brief msgQueueSend, sends Message of Requested Priority to App Framework Mgr Message Queue.
 * @param msgQDes - Message Queue Descriptor for which Message will be sent.
 * @param event - Event Data that needs to be sent
 * @param eventSize - Size of the Event
 * @param eventPrio - Priority of the Event.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMOsUtils::msgQueueSend (mqd_t msgQDes,
                                           tAFM_EventInfo *event,
                                           uint32_t eventSize,
                                           uint32_t eventPrio)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;  // Return Status of Message Queue Send
    mqd_t mqDes = 0;  // Msq Queue Descriptor

    qTrace() << "Message Queue Descriptor:" << msgQDes;

    do
    {
        //Validate the Message Queue Descriptor
        if ((mqd_t)-1 == msgQDes)
        {
            qWarning() << "Invalid Message Queue Descriptor";
            break;
        }

        //Validate Message
        if (NULL == event)
        {
            qWarning() << "Invalid Message";
            break;
        }

        //Validate Message
        if (AFM_MAX_MSGQ_BUF_SIZE <= eventSize)
        {
            qWarning() << "Invalid Message Size:" << eventSize;
            break;
        }

        //Validate Message Priority
        if (AFM_MSGQ_PRIO_MAX < eventPrio)
        {
            qWarning() << "Invalid Message Priority" << eventPrio;
            break;
        }

        //Send the Message with requested priority
        mqDes = mq_send(msgQDes, (const char*)event, (size_t)eventSize, (unsigned)eventPrio);

        if ((mqd_t)0 == mqDes)
        {
            qDebug() << "Message Queue Send Success for MsgQ:" << msgQDes;
            retStatus = AFM_STATUS_SUCCESS;
        }
        else
        {
            qWarning() << "Message Queue Send Failed for MsgQ:" << msgQDes
                       << ":errno=" << errno << ":" << strerror(errno);
        }
    } while(0);
    return retStatus;
}


/**
 * @brief msgQueueSend, sends Message of Default Priority to App Framework Mgr Message Queue.
 * @param msgQDes - Message Queue Descriptor for which Message will be sent.
 * @param event - Event Data that needs to be sent
 * @param eventSize - Size of the Event
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMOsUtils::msgQueueSend (mqd_t msgQDes,
                                           tAFM_EventInfo *event,
                                           uint32_t eventSize)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;  // Return Status of Message Queue Send

    qTrace() << "Message Queue Descriptor:" << msgQDes;
    retStatus = msgQueueSend (msgQDes, event, eventSize, AFM_MSGQ_PRIO_DEFAULT);
    return retStatus;
}


/**
 * @brief msgQueueReceive, receives Message of requested Priority from App Framework Mgr Message Queue.
 * @param msgQDes - Message Queue Descriptor for which Message will be received.
 * @param event - Event received
 * @param eventSize - Size of the Event to be received.
 * @param eventPrio - Priority of the Event received.
 * @return Returns Size of Message on Success & -1 on failure.
 */
ssize_t AFMOsUtils::msgQueueReceive (mqd_t msgQDes,
                                            char *event,
                                            uint32_t eventSize,
                                            uint32_t *eventPrio)
{
    ssize_t msqRecvSize = 0;  // Msq Receive Size

    qTrace() << "Message Queue Descriptor:" << msgQDes;

    do
    {
        //Validate the Message Queue Descriptor
        if ((mqd_t)-1 == msgQDes)
        {
            qWarning() << "Invalid Message Queue Descriptor";
            break;
        }

        //Validate Message
        if (NULL == event)
        {
            qWarning() << "Invalid Message";
            break;
        }

        //Validate Message
        if (AFM_MAX_MSGQ_BUF_SIZE > eventSize)
        {
            qWarning() << "Invalid Message Size" << eventSize;
            break;
        }

        //Validate Message Priority
        if (NULL == eventPrio)
        {
            qInfo() << "Message Priority is not used";
        }

        //Receive the Message with requested priority
        msqRecvSize = mq_receive(msgQDes, (char*)event, (size_t)eventSize, (unsigned *)eventPrio);

        if (-1 != msqRecvSize)
        {
            qDebug() << "Message Queue Receive Success for MsgQ: " << msgQDes;
        }
        else
        {
            qWarning() << "Message Queue Receive Failed for MsgQ:" << msgQDes
                       << " errno=" << errno << ":" << strerror(errno);
        }
    } while(0);
    return msqRecvSize;
}


/**
 * @brief msgQueueReceive, receives Message of requested Priority from App Framework Mgr Message Queue.
 * @param msgQDes - Message Queue Descriptor for which Message will be received.
 * @param event - Event received
 * @param eventSize - Size of the Event to be received.
 * @return Returns Size of Message on Success & -1 on failure.
 */
ssize_t AFMOsUtils::msgQueueReceive (mqd_t msgQDes,
                                            char *event,
                                            uint32_t eventSize)
{
    ssize_t msqRecvSize = 0;  // Msq Receive Size

    qTrace() << "Message Queue Descriptor:" << msgQDes;
    msqRecvSize = msgQueueReceive (msgQDes, event, eventSize, NULL);
    return msqRecvSize;
}


/* AFMOsUtils.cpp */
