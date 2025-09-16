#include "CppUTestExt/MockSupport.h"
extern "C"
{
    #include "x37_common.h"
    #include "rcm.h"

    XSTATUS PVR_CreateTransferDirectory(XPROGRAM_ID prog_id)
    {
        return mock().actualCall("PVR_CreateTransferDirectory")
                   .withParameter("prog_id", prog_id)
                   .returnIntValueOrDefault(0);
    }

    XSTATUS PVR_TransferJobOwnership(XPROGRAM_ID prog_id, XRCM_JOB_HANDLE job_handle)
    {
        return (XSTATUS_OK);
    }
}

