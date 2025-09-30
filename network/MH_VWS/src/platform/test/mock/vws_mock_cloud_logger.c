#include "vws_mock_internal.h"
#include "vws_test_util.h"

#ifdef ENABLE_CLOUD_LOGGING
#include "cloud_logger_client.h"
#endif /* ENABLE_CLOUD_LOGGING  */

/******************************************************************************
*  Function Name : CloudloggerClient_notify_logController
******************************************************************************/
#ifdef ENABLE_CLOUD_LOGGING
int CloudloggerClient_notify_logController(char* process_name,
                                           char* trigger_reason,
                                           char * payload,
                                           size_t payload_len)
{
    return CLOUD_LOGGER_CLIENT_STATUS_SUCCESS;
}
#endif  /* ENABLE_CLOUD_LOGGING */

