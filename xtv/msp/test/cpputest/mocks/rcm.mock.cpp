#include "CppUTestExt/MockSupport.h"
extern "C"
{
	#include "x37_common.h"
	#include "mor/x37_ctlg_proj.h"
	#include "uplayer.h"

	#include "cmediasessionmgr.hpp"

	#include "rcm.h"
 
	XSTATUS RCM_AddClient(RCM_CLIENT *p_client, RCM_CLIENT_HANDLE *p_handle)
	{
           // return fixed client handle
          *p_handle = 0xde;
           return XSTATUS_OK;
       }

       XSTATUS RCM_CreateJob( JOB_PARAMS *p_params, RCM_CLIENT_HANDLE	client_handle,
                                                XRCM_JOB_HANDLE *p_handle)
      {
          mock().actualCall("RCM_CreateJob")
              .withOutputParameter("p_handle", p_handle);

          return XSTATUS_OK;
      }

      XSTATUS RCM_GetJobInfo( XRCM_JOB_HANDLE job, RCM_JOB_INFO *p_info)
      {
          mock().actualCall("RCM_GetJobInfo")
              .withParameter("job", job);

          return XSTATUS_OK;
      }

      XSTATUS	RCM_BeginReleasing( XRCM_JOB_HANDLE job, RCM_RESOURCE_USES_ASSIGNMENT_SET *p_resource_uses)
      {
          mock().actualCall("RCM_BeginReleasing")
              .withParameter("job", job);

          return XSTATUS_OK;
      }

      XSTATUS	RCM_ResourcesReleased( XRCM_JOB_HANDLE	job, RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_resource_uses)
      {
          return mock().actualCall("RCM_ResourcesReleased")
              .withParameter("job", job)
              .returnUnsignedIntValueOrDefault(0);
      }

      XSTATUS RCM_BeginBatchUpdate (RCM_BATCH_UPDATE_HANDLE *p_handle)
      {
          mock().actualCall("RCM_BeginBatchUpdate")
              .withOutputParameter("p_handle", p_handle);

          return XSTATUS_OK;
      }

      XSTATUS	RCM_UpdateJob( RCM_BATCH_UPDATE_HANDLE handle, XRCM_JOB_HANDLE job, RCM_JOB_UPDATE_INFO *p_info)
      {
          mock().actualCall("RCM_UpdateJob")
              .withParameter("handle", handle)
              .withParameter("job", job);

          return XSTATUS_OK;
      }

      XSTATUS RCM_EndBatchUpdate(_in_ RCM_BATCH_UPDATE_HANDLE handle)
      {
          mock().actualCall("RCM_EndBatchUpdate")
              .withParameter("handle", handle);

          return XSTATUS_OK;
      }

      XSTATUS RCM_AssignJobResources( XRCM_JOB_HANDLE  job, RCM_RESOURCE_USES_ASSIGNMENT_SET *p_assignment,
                                                                RCM_ASSIGNMENT_REQUEST_STATUS *p_result, RCM_JOB_FAIL_REASON_INFO	*p_info)
      {
         *p_result = E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS;

         return mock().actualCall("RCM_AssignJobResources")
             .withParameter("job", job)
             .returnUnsignedIntValueOrDefault(0);
      }
}
