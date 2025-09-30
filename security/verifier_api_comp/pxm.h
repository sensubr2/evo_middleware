#ifndef FILE_PXM_H
#define FILE_PXM_H
#ifdef __cplusplus 
extern "C" {
#endif

#include "porting.h"
#include "mdlrgstr.h"

enum
{
   PXM_OS_CREATE_THREAD_ID,
   PXM_OS_DESTROY_THREAD_ID,
   PXM_OS_CREATE_SEMAPHORE_ID,
   PXM_OS_REQUEST_SEMAPHORE_ID,
   PXM_OS_RELEASE_SEMAPHORE_ID,
   PXM_OS_DESTROY_SEMAPHORE_ID,
   PXM_OS_TIME_DELAY_ID,
   PXM_READ_FILE_ID,
   PXM_WRITE_FILE_ID,
   PXM_GET_CURRENT_TIME_ID
};

typedef void NDS_OS_MAIN_FUNCTION (void *);       /* typedef for declaration of task entry point */
typedef void  * PFVOID;
typedef unsigned long PXM_OS_CREATE_THREAD_FUNC_TYPE(char *process_abbrivation,
                                                     NDS_OS_MAIN_FUNCTION *task_main_function,
                                                     unsigned long *thread_handle);
typedef unsigned long PXM_OS_DESTROY_THREAD_FUNC_TYPE(unsigned long thread_handle);
typedef unsigned long PXM_OS_CREATE_SEMAPHORE_FUNC_TYPE(void **sem_handle, int init_val);
typedef unsigned long PXM_OS_REQUEST_SEMAPHORE_FUNC_TYPE(void *sem_handle);
typedef unsigned long PXM_OS_RELEASE_SEMAPHORE_FUNC_TYPE(void *sem_handle);
typedef unsigned long PXM_OS_DESTROY_SEMAPHORE_FUNC_TYPE(void *sem_handle);
typedef unsigned long PXM_OS_TIME_DELAY_FUNC_TYPE(unsigned long time);
typedef unsigned long PXM_READ_FILE_FUNC_TYPE(unsigned long file_id, unsigned char *buffer, unsigned int *size);
typedef unsigned long PXM_WRITE_FILE_FUNC_TYPE(unsigned long file_id, unsigned char *buffer, unsigned int size);
typedef unsigned long PXM_GET_CURRENT_TIME_FUNC_TYPE(unsigned int *time);

typedef unsigned long PXM_SANCTION_NOTIFICATION_FUNC_TYPE(unsigned long handle, unsigned long policy_level);
typedef unsigned long PXM_GENERIC_NOTIFICATION_FUNC_TYPE(unsigned int notification_type,
                                                         unsigned char *payload, unsigned long payload_length);


typedef struct
{
   unsigned long func_id;
   PFVOID        func;
}PXM_REGISTER_FUNC_STRUCT;

#define PXM_STATUS_OK                  0
#define PXM_STATUS_FAIL                1
#define PXM_STATUS_BAD_TIMING          2
#define PXM_STATUS_BUFFER_OVERFLOW     3


#define PXM_LIST_OF_DEVICES_TYPE        0
#define PXM_CNFG_SCHEME_TYPE            1
#define PXM_SANCTION_NOTIFICATION_TYPE  2
#define PXM_GENERIC_NOTIFICATION_TYPE   3

#define PXM_GENERIC_NOTIFICATION_DEVICE_RETEST        1
#define PXM_GENERIC_NOTIFICATION_ACTIVITY_STATUS      2

#define PXM_MAX_SUPPORTED_LEVELS    10

#define PXM_DEVICE_NAME_DESC_TAG            0x01
#define PXM_TIMEOUT_DESC_TAG                0x02
#define PXM_DEVICE_POLICY_DESC_TAG          0x03
#define PXM_PROXIMITY_TEST_STATUS_DESC_TAG  0x04
#define PXM_RETEST_RATE_DESC_TAG            0x05
#define PXM_ACTIVITY_STATUS_DESC_TAG        0x06

#define PXM_DISMISSIBLE_OSD_MASK            0x01
#define PXM_NON_DISMISSIBLE_OSD_MASK        0x02
#define PXM_BLOCK_VIEWING_MASK              0x04
#define PXM_BLOCK_RECORING_MASK             0x08

#define PXM_DIAG_GROUP_DESC_TAG             0x07
#define PXM_FREE_TEXT_DESC_TAG              0x08
#define PXM_GENERAL_STATUS_DESC_TAG         0x09
#define PXM_DEVICE_TIMING_DESC_TAG          0x0A   

/* PXM general status */
#define PXM_GENERAL_STATUS_ENABLED_MASK 1


unsigned long  PXM_Init(unsigned long *payload,  unsigned long payload_length);
unsigned long  PXM_Start(unsigned long *payload, unsigned long payload_length);
unsigned long  PXM_Stop(void);
unsigned long  PXM_Term(void);
unsigned long  PXM_RegisterServices(PXM_REGISTER_FUNC_STRUCT *func_list, unsigned long number_of_func);
unsigned long  PXM_SetConfiguration(unsigned long conf_type, unsigned char *payload, unsigned long payload_length);
unsigned long  PXM_RegisterClientNotify(unsigned long handle, unsigned long notification_type, void *pNotify);
unsigned long  PXM_ReportProximityTestStatus(unsigned char *payload, unsigned long payload_length);
unsigned long  PXM_GetDiagnosticString(unsigned char *diag_buffer, unsigned long diag_buffer_size, unsigned long *diag_length);
#ifdef __cplusplus 
}
#endif
#endif
