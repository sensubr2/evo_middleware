#ifndef __INC_MOCK_INT_MHC__
#define __INC_MOCK_INT_MHC__

#include "apimhc.h"


/* below event is internal to mhc mock */
#define MHC_API_EVENT_MODULE_ACQUIRE_INT	(MHC_API_EVENT_BASE + 0x00000400)


typedef enum MHC_TEST_FILE_MODIFICATION_REASON
{
    MHC_TEST_FILE_MODIFICATION_REASON_START                   = (0x00000000),

    MHC_TEST_FILE_MODIFICATION_REASON_ADDED                   = (0x00000001),
    MHC_TEST_FILE_MODIFICATION_REASON_REMOVED                 = (0x00000002),
    MHC_TEST_FILE_MODIFICATION_REASON_ACQ_FAILED              = (0x00000003),

    MHC_CC_SOURCE_STATUS_REASON_END                           = (0xFFFFFFFF)
}MHC_TEST_FILE_MODIFICATION_REASON;


typedef struct MHC_FILE_DETAILS
{
    char		filename[64];
    uint32_t	cycle_time;
    uint32_t	handle;
    uint32_t	version;
    uint32_t	alarm_handle;
    bool		is_alarm_set;
    bool		is_file_acquired;
}MHC_FILE_DETAILS;


typedef struct MHC_API_INTERNAL_DATA
{
    uint32_t	handle;
    uint32_t	version;
} MHC_API_INTERNAL_DATA;


typedef struct MHC_API_MODULE_CANCEL_DATA
{
    uint32_t	handle;
} MHC_API_MODULE_CANCEL_DATA;


typedef struct MHC_API_MODULE_ACQUIRE_DATA
{
    int8_t		file_name[64];
    int8_t		storage_filename[64];
    uint32_t	file_index;
}MHC_API_MODULE_ACQUIRE_DATA;


typedef struct MHC_API_DELETE_MOD_DATA
{
    uint32_t		handle;
    MHC_API_STATUS	status;
} MHC_API_DELETE_MOD_DATA;


MHC_API_STATUS MOCK_MHC_Initialise(void);

MHC_API_STATUS Create_MOCK_MHC_Task (void);

MHC_API_STATUS PostEventToMockMHCTask(
										uint32_t     event,
										const void*  payload,
										uint32_t     payload_length);

MHC_API_STATUS MOCK_MHC_GetFileDetailsBasedOnModuleName(
										int8_t*		file_name,
										uint32_t*	in_file_handle,
										uint32_t*	file_index);

MHC_API_STATUS MOCK_MHC_GetFileDetailsBasedOnModuleHandle(
										uint32_t	module_handle,
										int8_t*		file_name,
										uint32_t*	file_index);

MHC_API_STATUS MHC_CancelAlarm(uint32_t alarm_handle);

MHC_API_STATUS MHC_AcquireModule(
								int8_t*		filename, 
								int8_t*		storage_filename, 
								uint32_t	file_index);

MHC_API_STATUS MHC_SetAlarmForFileToBeAdded(void);

MHC_API_STATUS MHC_AcquireModuleForMonitoring(
										int8_t*		filename,
										int8_t*		storage_filename,
										uint32_t	file_index);

MHC_API_STATUS MOCK_MHC_Term ( MHC_API_TAG data );

#endif /* __INC_MOCK_INT_MHC__ */

