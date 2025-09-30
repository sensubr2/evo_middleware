#ifndef _SYSTEMITC_INTERNAL_H_
#define _SYSTEMITC_INTERNAL_H_

#include "system_common.h"
#include "memman_api.h"
#include "systemutil_thread.h"

/** 
  * \addtogroup SYSTEMITC
  * \{
  */
/**
  *
  * \defgroup SYSTEMITC_INTERNAL
  */
  
/**
  * \addtogroup SYSTEMITC_INTERNAL
  * \{
  */

/** \brief Name of the SYSTEMITC component */
#define SYSTEMITC_COMPONENT_NAME "SYSTEMITC"
/** \brief Version of the SYSTEMITC component */
#define SYSTEMITC_VERSION_STR "0.0"

#if !defined(CMCF_ITC_MAX_NUM_OF_QUEUES)
#define CMCF_ITC_MAX_NUM_OF_QUEUES 6U
#endif

#if !defined(CMCF_ITC_MAX_NUM_OF_MSGS_PER_QUEUE)
#define CMCF_ITC_MAX_NUM_OF_MSGS_PER_QUEUE 100U
#endif

/*
 * For Evolution CMCF_ITC_MAX_MSG_DATA_SIZE is project specific.Suppose, if
 * project is not defined this, then CMCF_ITC_MAX_MSG_DATA_SIZE will be
 * assigned to default value 500 which is not suitable for evolution.
 */
#if !defined(CMCF_ITC_MAX_MSG_DATA_SIZE)
#define CMCF_ITC_MAX_MSG_DATA_SIZE SYSTEMITC_API_MAX_PAYLOAD_SIZE
#endif

#if !defined(CMCF_ITC_MIN_MSG_DATA_SIZE)
#define CMCF_ITC_MIN_MSG_DATA_SIZE 20U
#endif

#define ITC_QUEUE_PARTITION_SIZE \
        (CMCF_ITC_MAX_NUM_OF_QUEUES * sizeof(SYSTEMITC_INTERNAL_QUEUE))

#define ITC_MSG_PARTITION_SIZE \
                    (CMCF_ITC_MAX_NUM_OF_QUEUES * \
                     CMCF_ITC_MAX_NUM_OF_MSGS_PER_QUEUE * \
                     sizeof(SYSTEMITC_INTERNAL_MESSAGE))

#define ITC_MSG_DATA_PARTITION_SIZE \
                     (CMCF_ITC_MAX_NUM_OF_QUEUES * \
                      CMCF_ITC_MAX_NUM_OF_MSGS_PER_QUEUE * \
                      CMCF_ITC_MAX_MSG_DATA_SIZE)


/**
 * ITC_MIN_MSG_DATA_SIZE used as array size.
 * compiler throws an error if we try to declare an array with size zero.
 * so we are over writing the value with 1.
 */
#if (CMCF_ITC_MIN_MSG_DATA_SIZE > 0)
#define ITC_MIN_MSG_DATA_SIZE (CMCF_ITC_MIN_MSG_DATA_SIZE)
#else
#define ITC_MIN_MSG_DATA_SIZE (1)
#endif

/**
 *\brief Message structure
 * If actual message is less than MIN_MSG_DATA_SIZE static buffer is used.
 * else, we dynamically allocate memory to store message.
 *
 */
typedef struct _SYSTEMITC_INTERNAL_MESSAGE_TAG_
{
    uint8_t *data;                                 /*!< \brief Points to actual message dynamic mem*/
    uint8_t  data_static[ITC_MIN_MSG_DATA_SIZE];   /*!< \brief store actual message */
    uint32_t msg_ev;                               /*!< \brief Identifies individual message */
    uint32_t size;                                 /*!< \brief size of message */
    struct _SYSTEMITC_INTERNAL_MESSAGE_TAG_ *next; /*!< \brief points to next element in queue */
}SYSTEMITC_INTERNAL_MESSAGE;

/**
 *\brief Queue structure used for evolution ITC
 *
 */
typedef struct _SYSTEMITC_INTERNAL_QUEUE_
{
    SYSTEMITC_INTERNAL_MESSAGE *first;      /*!< \brief Read side/head of the queue */
    SYSTEMITC_INTERNAL_MESSAGE *last;       /*!< \brief Write side/tail of the queue */
    SYSTEMITC_INTERNAL_MESSAGE *payload;    /*!< \brief Pointer to Payload */
    void *fSem;                             /*!< \brief Signals when a message enters the queue */
    SYSTEMUTIL_THR_Mutex_t fMutex;          /*!< \brief Mutex to protect queue */
    struct _SYSTEMITC_INTERNAL_QUEUE_ *next;
}SYSTEMITC_INTERNAL_QUEUE;

/** \} */
/** \} */

#endif    /*  _SYSTEMITC_INTERNAL_H_  */

