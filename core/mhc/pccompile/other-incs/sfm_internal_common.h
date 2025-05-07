#ifndef sfm_internal_common_h
#define sfm_internal_common_h
#include <semaphore.h>

#include "system_common.h"
#include "demuxsectionfilter.h"
#include "sfm_api.h"
#include "sfm_api_mpeg.h"
#include "mdm_device.h"
#include "sfm_api_session.h"
#include "diag_log.h"
#include "memman_api.h"

#ifdef __SFM_TEST_DEVICE__
#include "poll.h"

int SFM_TEST_DEVICE_Poll(struct pollfd *fds, nfds_t nfds, int timeout);
int SFM_TEST_DEVICE_Open(const char *filename, int flags);
int SFM_TEST_DEVICE_Close(int fd);
ssize_t SFM_TEST_DEVICE_Read(int fd, void *buf, size_t nbyte);

#define POLL  SFM_TEST_DEVICE_Poll
#define OPEN  SFM_TEST_DEVICE_Open
#define CLOSE SFM_TEST_DEVICE_Close
#define READ  SFM_TEST_DEVICE_Read

#else

#define POLL  poll
#define OPEN  open
#define CLOSE close
#define READ  read

#endif

/** @addtogroup INTERNAL_STRUCUTRES Internal data structures
  * @{
  */

/** @addtogroup INTERNAL_REQUESTS Internal request structures
  * @{
  */
typedef struct SFM_RequestTag SFM_Request;
typedef struct SFM_ActiveRequestTag SFM_ActiveRequest;
/**@}*/

#include "sfm_queue.h"

/** @addtogroup CONFIG SFM Configuration
  * @{
  */

/*************************************************
Flow rate keywords defined below in local array
*************************************************/
#define FLOW_RATES                                     (((uint32_t)SFM_API_SESSION_FlowLastValue - (uint32_t)SFM_API_SESSION_FlowUNDEF) - 1U)
#define FLOW_RATE_IS_VALID(rate)                       (((uint32_t)(rate) > (uint32_t)SFM_API_SESSION_FlowUNDEF) && ((uint32_t)(rate) < (uint32_t)SFM_API_SESSION_FlowLastValue))
#define FLOW_RATE_TO_INDEX(rate)                       (((uint32_t)(rate) - (uint32_t)SFM_API_SESSION_FlowUNDEF) - 1U)


/***********************************************************
  SFM Config Parameters
***********************************************************/
typedef struct SFM_ConfigTag
{
    uint32_t    session_Pool_Size;                              /*!< @brief Amount of memory required by clients for section buffering */
    uint32_t    admin_Pool_Size;                                /*!< @brief Amount of memory required internally by SFM's */
    char        memory_pool_name[MEMMAN_API_MAX_POOL_NAME_LEN]; /*!< @brief Name of SFM's memory pool */
    uint32_t    flow_rate_buffer_sizes[FLOW_RATES];             /*!< @brief CDI section buffer sized for each flow rate */
    int32_t     priority_run_level_request_offset;              /*!< @brief Thread priority offset for Run Level Request thread */
    int32_t     priority_scheduler_offset;                      /*!< @brief Thread priority offset for the Scheduler */
    int32_t     priority_filter_monitor_offset;                 /*!< @brief Thread priority offset for the CDI Filter Monitor */
    uint32_t    memory_pool_flags;                              /*!< @brief Flags for the SFM's memory pool */
} SFM_Config;

extern DIAG_LOG_uiSegmentId_t g_SFM_SERVER_segment;
extern MEMMAN_API_MemoryPoolHandle * g_SFM_mempool;
extern SFM_Config g_SFM_config;

/**@}*/

/** @addtogroup INTERNAL_SESSIONS Internal representation of sessions
  * @{
  */

typedef enum SFM_SessionStateTag
{
  SFM_SessionStateUNDEF = 0,
  SFM_SessionStateSuspended,                /*!< @brief Session suspended state */
  SFM_SessionStateActive,                   /*!< @brief Session active state */
  SFM_SessionStateDestroyed,                /*!< @brief Session destroyed state */
  SFM_SessionStateLastValue
} SFM_SessionState;

typedef struct SFM_SessionTag
{
  struct SFM_SessionTag *   next;           /*!< @brief Pointer to next session */
  uint32_t                  handle;         /*!< @brief Session handle */
  SFM_SessionState          state;          /*!< @brief Current state of the session for Session Manager */
  SFM_SessionState          scheduler_state;/*!< @brief Current state of the session for Scheduler */
  MDM_DEVICE_ID             demux_id;       /*!< @brief Demux ID */
  MDM_DEVICE_ID             tschannel_id;   /*!< @brief TSChannel ID */
  MDM_DEVICE_ID             new_demux_id;     /*!< @brief Demux ID to be assigned */
  MDM_DEVICE_ID             new_tschannel_id; /*!< @brief TSChannel ID to be assigned */
  size_t                    buffer_size;    /*!< @brief Section buffer size */
  uint32_t                  memory_limit;   /*!< @brief Memory limit for session */
  uint32_t                  memory_used;    /*!< @brief Memory currently used by session */
  SFM_API_SESSION_SECTION_LISTENER section_listener;/*!< @brief Listener to be called upon reception of a section */
  SFM_API_SESSION_STATE_LISTENER state_listener;    /*!< @brief Listener to be called on session state change */
  uint32_t                  cancel_count;   /*!< @brief Reference count for CancelRequests */
  uint32_t                  full_count;     /*!< @brief Reference count of memory allocations failures */
} SFM_Session;

/**@}*/

/** @addtogroup INTERNAL_DEVICES Internal representation of devices
  * @{
  */
#define SFM_MAX_TPID_FILTERS_PER_DEMUX  MDM_DEVICE_MAX_NUM_TPID_FILTERS

#define SFM_INVALID_TPID (0xFFFFFFFFU)
#define SFM_INVALID_TSCHANNEL (0xFFFFFFFFU)
#define SFM_INVALID_FD (-1)
#define SFM_POSIX_ERROR (-1)
#define SFM_SEM_FAIL (-1)
#define SFM_IO_FAIL (-1)
#define SFM_IO_SUCCESS (0)

/** @brief Structure representing a TPID filter device */
typedef struct SFM_TPIDFilterTag
{
    MDM_DEVICE_ID device_id;    /*!< @brief Device id of this TPID filter */
    uint32_t tpid;              /*!< @brief TPID currently configured */
    uint32_t ts_channel;        /*!< @brief TS channel currently attached */
    uint16_t usage_count;       /*!< @brief Number of section filters attached */
    uint16_t bank_index;        /*!< @brief Index (in sectionfilter array) of first entry of bank used */
    bool preemptible;           /*!< @brief Flag used during stealTPIDfilter to mark preemptible groups of requests */
    uint32_t highest_priority;  /*!< @brief Used during stealTPIDfilter to find highest priority of requests on this tpid filter */
    int fd;                     /*!< @brief File descriptor of the TPID filter device */
}SFM_TPIDFilter;


/** @brief Structure representing a section bank */
typedef struct SFM_SectionBankTag
{
    uint8_t bank;               /*!< @brief SectionFilter bank in use for this device */
    uint16_t num_filters;       /*!< @brief Number of filters in this bank */
    uint16_t free_filters;      /*!< @brief Number free in this bank */
    uint16_t bank_start_index;  /*!< @brief Index of first section filter semantically in this bank */
    uint16_t bank_end_index;    /*!< @brief Index of last section filter semantically in this bank */
    bool real_bank_mode;        /*!< @brief Bool to indicate if this is a "real" section filter bank or a semantic one on a box without bank support*/
}SFM_SectionBank;

/** @brief Structure representing a section filter device */
typedef struct SFM_SectionFilterTag
{
    int fd;                     /*!< @brief File descriptor of the section filter device */
    bool used;                  /*!< @brief Flag showing if this section filter is in use */
    SFM_TPIDFilter *tpid_filter;/*!< @brief Tpid filter attached to this section filter */
    size_t buffer_size;         /*!< @brief CDI buffer size configured for this section filter */
    SFM_SectionBank* bank_data; /*!< @brief Bank that this section filter is part of.  */

}SFM_SectionFilter;




/** @brief Structure representing a demux device */
typedef struct SFM_DemuxTag
{
    MDM_DEVICE_ID demux_id;             /*!< @brief Device id of this demux */
    struct SFM_DemuxTag *next;          /*!< @brief Pointer to next demux in the demux list */
    SFM_Queue active_queue;             /*!< @brief Active queue of this demux */
    SFM_Queue inactive_queue;           /*!< @brief Inactive queue of this demux */
    sem_t resource_sema;                /*!< @brief Semaphore to protect structures during resource allocation and deallocation */
    uint8_t free_tpid_filters;          /*!< @brief Numer of free TPID filter devices belonging to this demux and controlled by SFM */
    uint8_t num_section_filters;        /*!< @brief Total number of section filters in this demux */
    uint8_t num_banks;                  /*!< @brief Total number of section banks in the demux */
    uint16_t active_session_count;      /*!< @brief When this is 0 we can destroy a demux */
    SFM_TPIDFilter *tpid_filters;       /*!< @brief Assigned to an array of structures representing the TPID filters */
    SFM_SectionFilter *section_filters; /*!< @brief Assigned to an array of structures representing the section filters */
    SFM_SectionBank* bank_data;         /*!< @brief Assigned to an array of structures representing the filter banks */
    uint32_t caps_version;              /*!< @brief Caps version supported by this section filter */
    uint8_t num_filters_per_tpid;       /*!< @brief Number of section filters per tpid */
    
}SFM_Demux;

#define SFM_NUMBER_OF_SECTIONS_IN_TABLE 256U
#define SFM_NUMBER_OF_BYTES_TO_STORE_SECTIONS_IN_TABLE (SFM_NUMBER_OF_SECTIONS_IN_TABLE / 8U)
#define SFM_HIGHEST_PRIORITY SFM_API_MPEG_COMMON_CONTROL_PRIORITY_SYSTEM
#define SFM_LOWEST_PRIORITY SFM_API_MPEG_COMMON_CONTROL_PRIORITY_UPDATE
#define SFM_MAX_DEVICE_FILENAME_LENGTH sizeof("/dev/nds/demuxNNN/tpidfilterMMM")
#define DEMUX_PATH "/dev/nds/demux"
#define SECTION_FILTER_RELATIVE_PATH "/sectionfilter"
#define TPID_FILTER_RELATIVE_PATH "/tpidfilter"
#define CONTROL_RELATIVE_PATH "/control"

/**@}*/

/** @addtogroup INTERNAL_REQUESTS Internal request structures
  * @{
  */

/** @brief Structure used by Request Manager to track the state of a Private Section request */
typedef struct SFM_RequestManagerPrivateSectionStorageTag
{
  bool firstSectionReceived;    /*!< @brief Flag to indicate whether any section required for this request has been received */
  uint8_t sectionsRemaining;    /*!< @brief Number of sections remaining to complete this request */
  uint8_t acquisitionVersion;   /*!< @brief Table version indicated in the last section received for this request */
  uint8_t tableProgress[SFM_NUMBER_OF_BYTES_TO_STORE_SECTIONS_IN_TABLE];    /*!< Bitmask showing which section numbers have been received for this request */
} SFM_RequestManagerPrivateSectionStorage;

/** @brief Structure used by Request Manager to track the state of a request */
typedef struct SFM_RequestManagerStorageTag
{
  bool requestComplete;                                     /*!< @brief Flags to indicate whether the request is complete */
  SFM_RequestManagerPrivateSectionStorage *privateSection;  /*!< @brief Pointer to specific information for a Private Section request */
  SFM_API_SECTION_HANDLE lastSectionHandle;                 /*!< @brief Handle of the last section received */
} SFM_RequestManagerStorage;

#define SFM_REQUEST_FLAG_RESCHEDULING 0x1U  /*!< @brief Flag to show if a request is currently being rescheduled */

/** @brief Type of request */
typedef enum SFM_RequestTypeTag
{
  SFM_RequestType_PrivateSection=1,
  SFM_RequestType_UserDefined
} SFM_RequestType;

/** @brief Filtering modes to be applied by Request manager */
typedef enum SFM_FilterModeTag
{
  SFM_FilterModeUNDEF = 0,
  SFM_FilterMode_None,            /*!< @brief No negative filtering */
  SFM_FilterMode_Hardware,        /*!< @brief Negative filtering in hardware filtered bytes only */
  SFM_FilterMode_Software,        /*!< @brief Negative filtering in non-hardware filtered bytes only */
  SFM_FilterMode_FullSoftware,    /*!< @brief Negative filtering in hardware and non-hardware filtered bytes */
  SFM_FilterModeLastValue
} SFM_FilterMode;


typedef enum SFM_DropDetectStateTag
{
  SFM_DropDetectStateUNDEF = 0,
  SFM_DropDetectStateOff,                /*!< @brief Drop Detect not currently enabled */
  SFM_DropDetectStateMonitoringPOS,      /*!< @brief Drop Detect monitoring on postive filter */
  SFM_DropDetectStateMonitoringNEG,      /*!< @brief Drop Detect monitoring on negative filter */
  SFM_DropDetectStateLastValue
} SFM_DropDetectState;

/** @brief Structure representing a request */
struct SFM_RequestTag
{
    SFM_QueueStorage queueStorage;      /*!< @brief Structure used by the Request Queue */ /* WARNING - MUST ALWAYS BE FIRST ITEM*/
    struct SFM_RequestTag *next;        /*!< @brief Pointer to next request in Client Interface's list of requests */
    SFM_RequestType type;               /*!< @brief Type of the request */
    uint8_t flags;                      /*!< @brief Internal scheduling flags.  Takes one or more SFM_REQUEST_FLAGs */
    SFM_API_REQUEST_HANDLE handle;      /*!< @brief Handle of this request */
    SFM_API_MPEG_PrivateSectionFilter *private_section_params;  /*!< @brief Pointer to parameters for a Private Section request */
    SFM_API_MPEG_UserDefinedSectionFilter *user_defined_params; /*!< @brief Pointer to parameters for a User Defined request */
    SFM_Session *session;               /*!< @brief Pointer to session owning this request */
    SFM_RequestManagerStorage requestManagerStorage;            /*!< @brief Structure used by Request Manager to track request state */
    SFM_FilterMode filter_mode;         /*!< @brief Filtering mode to be used by Request Manager */
    bool persistent_request;            /*!< @brief If true, this request will remain on a section filter until it is explicitly cancelled by the client */
    bool internal_cancel;                /*!< @brief If true, this request was cancelled internally by SFM, not by a user request */ 
};

/** @brief Structure representing an active request */
struct SFM_ActiveRequestTag
{
    SFM_QueueStorage queueStorage;      /*!< @brief Structure used by the Request Queue */ /* WARNING - MUST ALWAYS BE FIRST ITEM*/
    SFM_Request *details;               /*!< @brief Pointer to the underlying request structure */
    DemuxSectionfilter raw_params;      /*!< @brief Structure containing CDI section filter parameters */
    DemuxSectionfilter original_params; /*!< @brief Structure containing CDI section filter parameters that were originally set got this request */
    uint8_t state;                      /*!< @brief Scheduling state. Takes one of the SFM_REQUEST_STATE_* macros */
    bool timed_out;                     /*!< @brief Flag to indicate whether the active request timed out */
    uint32_t drop_detect_section_count; /*!< @brief Count of sections received on a request with drop detection and used to determine if we report timeout or drop detected  */
    SFM_TPIDFilter *tpid_filter;        /*!< @brief Pointer to the TPID filter used by this active request */
    SFM_SectionFilter *section_filter;  /*!< @brief Pointer to the section filter used by this active request */
};
/** @}*/
/** @}*/
#endif
