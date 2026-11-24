/* Exercise real acquisition processing without an asynchronous MHC download. */
#include "../../../../engine/AppEngine/code/channelsegmentation/code/csacquisition.c"

void CSACQUISITION_ResetForL2Test(void)
{
    memset(CSACQUISITION_GET_CONTEXT(), 0, sizeof(CS_ACQUISITION_CONTEXT));
}

STATUS CSACQUISITION_CompleteProfileForL2Test(void)
{
    CS_ACQUISITION_CONTEXT *context = CSACQUISITION_GET_CONTEXT();
    CS_ACQUISITION_MODULE *module = &context->modules[CS_MHC_CLIENT_PROFILE];
    APPENG_MHC_MODULE_PAYLOAD acquired = {
        APPENG_MHC_CLIENT_CS_PROFILE, 0xC502, TRUE, 0, 0, NULL};

    module->module_handle = acquired.handle;
    strcpy((char *)module->module_info.module_name, PROFILE_BINARY_FILE);
    context->profile.state = CS_PROFILE_ACQUISITION_ACQUIRING;
    return CSMHCClientEventHandler(AP_EV_MHC_CLIENT_MODULE_ACQUIRE, &acquired);
}

STATUS CSACQUISITION_CompleteCampaignForL2Test(void)
{
    APPENG_MHC_MODULE_PAYLOAD payload = {
        APPENG_MHC_CLIENT_CS_CAMPAIGN, 0xC501, TRUE, 0, 0, NULL};
    CS_ACQUISITION_CONTEXT *acq_ctx = CSACQUISITION_GET_CONTEXT();
    CS_ACQUISITION_MODULE *module = &acq_ctx->modules[CS_MHC_CLIENT_CAMPAIGN];

    memset(module, 0, sizeof(*module));
    module->module_handle = payload.handle;
    strcpy((char *)module->module_info.module_name, CAMPAIGN_BINARY_FILE);
    return CSHandleMHCModuleAcquire(AP_EV_MHC_CLIENT_MODULE_ACQUIRE, &payload);
}
