/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef CAPTRANS_PRIVATE_COMMON_H_
#define CAPTRANS_PRIVATE_COMMON_H_

#include <stdint.h>
#include <sys/types.h>
#include <nds/xstd.h>

#include "type.h"
#include <string.h>
#include <fcntl.h>
#include <poll.h>
#include <semaphore.h>
#include <stropts.h>
#include <unistd.h>
#include "memman_api.h"
#include "diag_log.h"
#include "captrans.h"
#include "captrans_common.h"

#ifdef CAPTRANS_TEST
#include "../../test/inc/captrans_test_private_common.h"
#else
#define IOCTL_PV ioctl
#define IOCTL_PUINT8_T ioctl
#define IOCTL_UINT32_T ioctl
#define OPEN open
#define READ read
#define WRITE write
#define POLL poll
#define CLOSE close
#define FCNTL fcntl
#define FCNTL_INT fcntl
#define PRIVATE static
#endif

#define CAPTRANS_POLL_FOREVER -1

typedef uint32_t CAPTRANS_Handle;
typedef CAPTRANS_Handle CAPTRANS_CONTROL_Handle;
#define CAPTRANS_HANDLE_INVALID 0x00000000U

#define TIMING_INVALID 0xFFFFFFFFU

/*
 *  Defines and types that are common to both server and client but that are not
 *  explicitly IPC related
 */

#define CAPTRANS_SHM_FILENAME_LENGTH     (14U)
#define CAPTRANS_POSIX_OK                (0)
#define CAPTRANS_POSIX_ERROR             (-1)
#define CAPTRANS_NAME                    ("CAPTRANS")
#define CAPTRANS_INPUT_NAME              ("CAPTRANS_INPUT")
#define CAPTRANS_OUTPUT_NAME             ("CAPTRANS_OUTPUT")

#define CAPTRANS_EV_TERMINATION          (0x00000000U)    /* Used to terminate a CAPTRANS_EVENT_HANDLER list */
#define CAPTRANS_POLL_TIMED_OUT          (0)              /* Poll return value that indicates timeout */
#define CAPTRANS_SEM_TIMEOUT             (4)              /* Max time to be waited for a semaphore - in seconds */

#define CAPTRANS_MS_TO_STC(a) ((a)*90U) /* convert ms value to 90KHx value */


#define CAPTRANS_INPUT_REQUEST_HANDLE_INVALID  (0xFFFFFFFFU)

#define CAPTRANS_IGNORE_UNUSED_PARAM(a) ((a)=(a))
#define CAPTRANS_ARG_COULD_BE_CONST(a) ((a)=(a))


#define CAPTRANS_SUBTITLE_FILENAME_MAX_SIZE 50
/* The time gap between two subtitle chunk transfers in milliseconds*/
#define CAPTRANS_TRANSFER_INTERVAL      (500)
/* IPv4-mapped IPv6 (45 bytes) + terminator :
ABCD:ABCD:ABCD:ABCD:ABCD:ABCD:192.168.158.190
*/
#define CAPTRANS_MAX_IP_STRING 46U

typedef enum
{
    CAPTRANS_INPUT_DATA_TYPE_UNDEF = 0,             /*!< @brief Undefined */
    CAPTRANS_INPUT_DATA_TYPE_DVB_SUBTITLES,     /*!< @brief DVB subtitles */
    CAPTRANS_INPUT_DATA_TYPE_TELETEXT,          /*!< @brief Teletext delivered over DVB */
    CAPTRANS_INPUT_DATA_TYPE_CC_608,            /*!< @brief Closed captions for insertion into VBI (CEA-608 type) */
    CAPTRANS_INPUT_DATA_TYPE_CC_708,            /*!< @brief Closed captions for display by the STB (CEA-708 type) */
    CAPTRANS_INPUT_DATA_TYPE_SUBTITLE_FILE,     /*!< @brief Subtitles carried in text file */
#ifdef CAPTRANS_TEST
    CAPTRANS_INPUT_DATA_TYPE_TEST,
#endif
    CAPTRANS_INPUT_DATA_TYPE_LAST,
}CAPTRANS_INPUT_DATA_TYPE;

/** @brief A handle that uniquely identifies a client's request for stream delivery.
 */
typedef CAPTRANS_Handle CAPTRANS_INPUT_REQUEST_HANDLE;

/** @brief A bitfield used to pass auxiliary data during a caption data transfer
 */
typedef uint8_t CAPTRANS_INPUT_FLAGS;

#define CAPTRANS_INPUT_FLAG_NONE               (0x00U)  /*!< @brief No flags are set */
#define CAPTRANS_INPUT_FLAG_DATA_COMPLETE      (0x01U)  /*!< @brief Bit #0 set - this transfer completes the current data block */
#define CAPTRANS_INPUT_FLAG_RESET_OCCURRED     (0x02U)  /*!< @brief Bit #1 set - a reset has occurred - transfers will resume from start of next whole data block */


#define CAPTRANS_DATA_TYPE_OUTPUT             (0x00000001U)
#define CAPTRANS_DATA_TYPE_OUTPUT_FONT        (0x00000002U)
#define CAPTRANS_DATA_TYPE_OUTPUT_STYLE       (0x00000003U)
#define CAPTRANS_DATA_TYPE_OUTPUT_REGION      (0x00000004U)
#define CAPTRANS_DATA_TYPE_OUTPUT_CUE         (0x00000005U)

#define UNUSED(x) ((x) = (x))

/* Event handler structure */
typedef struct captrans_event_handler
{
    uint32_t    event;
    void        (*handler)(const void *payload);
    const char * debug_string;
}CAPTRANS_EVENT_HANDLER;

extern uint32_t CAPTRANS_LogID;
extern uint32_t CAPTRANS_INPUT_LogID;
extern uint32_t CAPTRANS_OUTPUT_LogID;

extern MEMMAN_API_MemoryPoolHandle  *p_captrans_mem_pool_handle;

/*===========================================================================*/
/**  @brief Initialises the CAPTRANS server functionality
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  *
  *  @post The CAPTRANS server side component will have been initialised.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_Init(void);

/*===========================================================================*/
/**  @brief Initialises the CAPTRANS mudules functionality
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
 */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_InitModules(void);

/*===========================================================================*/
/**  @brief Terminates the CAPTRANS server functionality (Not yet implemented)
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  *
  *  @post The CAPTRANS server side component will have been terminated.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_Term(void);


#endif

