/* Exercise real acquisition processing without an asynchronous MHC download. */
#include "../../../../engine/AppEngine/code/channelsegmentation/code/csacquisition.c"

STATUS CSACQUISITION_CompleteCampaignForL2Test(void)
{
    APPENG_MHC_MODULE_PAYLOAD payload = {
        APPENG_MHC_CLIENT_CS_CAMPAIGN, 0xC501, TRUE, 0, 0, NULL};
    CS_ACQUISITION_CONTEXT *acq_ctx = CSACQUISITION_GET_CONTEXT();
    CS_ACQUISITION_MODULE *module = &acq_ctx->modules[CS_MHC_CLIENT_CAMPAIGN];

    memset(acq_ctx, 0, sizeof(*acq_ctx));
    module->module_handle = payload.handle;
    strcpy((char *)module->module_info.module_name, CAMPAIGN_BINARY_FILE);
    return CSHandleMHCModuleAcquire(AP_EV_MHC_CLIENT_MODULE_ACQUIRE, &payload);
}

void CSACQUISITION_SeedProfileCleanupForL2Test(void)
{
    CS_ACQUISITION_CONTEXT *acq_ctx = CSACQUISITION_GET_CONTEXT();
    CS_ACQUISITION_MODULE *module = &acq_ctx->modules[CS_MHC_CLIENT_PROFILE];

    memset(acq_ctx, 0, sizeof(*acq_ctx));
    acq_ctx->profile_state = CS_PROFILE_ACQUISITION_CLEANUP;
    module->module_handle = 0xC502;
    strcpy((char *)module->module_info.module_name, PROFILE_BINARY_FILE);
}

STATUS CSACQUISITION_ReleaseProfileForL2Test(void)
{
    return ReleaseCSProfile();
}
