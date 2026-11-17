/* Compile the real Campaign implementation with test-only state cleanup. */
#include "../../../../engine/AppEngine/code/channelsegmentation/code/cscampaign.c"

STATUS CSCAMPAIGN_ParseAcquiredDataForL2Test(const UBYTE *data, ULONG size,
    CS_CAMPAIGN_UPDATE_RESULT *result)
{
    CAMPAIGN_CONTEXT *context = CSCAMPAIGN_GET_CONTEXT();
    CS_CAMPAIGN_PARSE_FAILURE failure_reason = CS_CAMPAIGN_PARSE_FAILURE_NONE;
    STATUS status = ProcessCampaignBinaryData(data, size, result, &failure_reason);

    if (OK == status)
    {
        context->campaign.user_data.loaded_from_ram = TRUE;
        if (CS_CAMPAIGN_UPDATED == *result)
        {
            context->campaign.user_data.persistence_pending = TRUE;
        }
    }
    return status;
}

void CSCAMPAIGN_ResetForL2Test(void)
{
    CAMPAIGN_CONTEXT *context = CSCAMPAIGN_GET_CONTEXT();

    ReleaseCampaignData(&context->campaign);
    APPBASE_Free((void **)&context->promotext.user_data.promo_blob_cache_ptr);
    memset(context, 0, sizeof(*context));
}
