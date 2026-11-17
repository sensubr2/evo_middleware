/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * @file cscampaign_test_support.c
 * @brief Test support translation unit for cscampaign.c L1 tests.
 *
 * This file includes cscampaign.c directly in this translation unit so that
 * CSCAMPAIGN_ResetForTest() can access cscampaign.c's internal types/helpers
 * and module context needed to free cached campaign allocations before
 * resetting module state.
 *
 * It is compiled INSTEAD OF the production cscampaign.c (see CMakeLists.txt).
 * The production source is included here via #include so it is still compiled
 * as part of this translation unit.
 */

#define CSUTIL_GetFileData CSCAMPAIGN_Test_GetFileData
#include "../../../../engine/AppEngine/code/channelsegmentation/code/cscampaign.c"  /* NOLINT */
#undef CSUTIL_GetFileData

#include <string.h>

STATUS CSCAMPAIGN_LoadCampaignDataForTest(const UBYTE *data, ULONG size,
    CS_CAMPAIGN_UPDATE_RESULT *result)
{
    CS_CAMPAIGN_PARSE_FAILURE failure_reason = CS_CAMPAIGN_PARSE_FAILURE_NONE;
    return ProcessCampaignBinaryData(data, size, result, &failure_reason);
}

STATUS CSCAMPAIGN_ParseAcquiredDataForTest(const UBYTE *data, ULONG size,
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

/* Exercise the exact private macros in their caller's control-flow scopes. */
STATUS CSCAMPAIGN_RequireBytesLoopForTest(ULONG size, ULONG offset, ULONG need,
    ULONG *reached, ULONG *evaluations)
{
    STATUS status = OK;
    CS_CAMPAIGN_PARSE_FAILURE failure_reason = CS_CAMPAIGN_PARSE_FAILURE_NONE;
    ULONG iteration;

    for (iteration = 0; iteration < 2; ++iteration)
    {
        if (TRUE)
            CSCAMPAIGN_EOF_BREAK((++evaluations[0], size),
                (++evaluations[1], offset), (++evaluations[2], need), status, &failure_reason);
        else
            *reached += 100;
        ++*reached;
    }
    *reached += 10;
    return status;
}

STATUS CSCAMPAIGN_RequireBytesSwitchForTest(ULONG size, ULONG offset, ULONG need,
    ULONG *reached, ULONG *evaluations)
{
    STATUS status = OK;
    CS_CAMPAIGN_PARSE_FAILURE failure_reason = CS_CAMPAIGN_PARSE_FAILURE_NONE;
    ULONG iteration;

    for (iteration = 0; iteration < 2; ++iteration)
    {
        switch (0)
        {
            case 0:
                CSCAMPAIGN_EOF_BREAK((++evaluations[0], size),
                    (++evaluations[1], offset), (++evaluations[2], need), status, &failure_reason);
                ++*reached;
                break;
        }
        *reached += 10;
    }
    return status;
}

STATUS CSCAMPAIGN_RequireBytesReturnForTest(ULONG size, ULONG offset, ULONG need,
    ULONG *reached, ULONG *evaluations)
{
    CS_CAMPAIGN_PARSE_FAILURE failure_reason = CS_CAMPAIGN_PARSE_FAILURE_NONE;
    CSCAMPAIGN_EOF_RETURN((++evaluations[0], size),
        (++evaluations[1], offset), (++evaluations[2], need), (++evaluations[3], NOT_OK), &failure_reason);
    ++*reached;
    return OK;
}

/**
 * @brief Reset the cscampaign module context to its initial value.
 *
 * Called from the test fixture SetUp() and TearDown() to ensure complete
 * test isolation without reaching into private struct definitions or
 * touching the production source file.
 */
void CSCAMPAIGN_ResetForTest(void)
{
    CAMPAIGN_CONTEXT *context = CSCAMPAIGN_GET_CONTEXT();

    if (context->campaign.cpgns_scripts != NULL)
    {
        ReleaseCampaignData(&context->campaign);
    }
    if (context->promotext.user_data.promo_blob_cache_ptr != NULL)
    {
        APPBASE_Free((void **)&context->promotext.user_data.promo_blob_cache_ptr);
    }
    memset(context, 0, sizeof(*context));
}

/**
 * @brief Test accessors for cscampaign module state.
 *
 * These read-only helpers let the L1 tests assert on the cached campaign
 * state (for example after a malloc-failure path) without reaching into the
 * private struct definitions in cscampaign.c.
 */
USHORT CSCAMPAIGN_GetNumCampaignsForTest(void)
{
    CAMPAIGN_CONTEXT *context = CSCAMPAIGN_GET_CONTEXT();

    return context->campaign.num_campaign_script;
}

const void *CSCAMPAIGN_GetServiceCampaignDataForTest(void)
{
    CAMPAIGN_CONTEXT *context = CSCAMPAIGN_GET_CONTEXT();

    return (const void *)context->campaign.cpgns_scripts;
}

/**
 * @brief Seed a single cached campaign for tests that exercise
 *        CSCAMPAIGN_GetSwitchedServiceCampaign against populated cache.
 *
 * Builds one campaign that maps enhanced-segmented service @p service_id to a
 * single service-campaign whose switched service is @p switched_service_id and
 * that is applicable to profile @p profile_id, valid within [start_time,
 * end_time). The campaign header expiration_date is set so IsCampaignActive()
 * reflects @p expiration_date. All allocations use malloc so that
 * CSCAMPAIGN_ResetForTest()/ReleaseCampaignData() release them normally.
 */
void CSCAMPAIGN_SeedSingleCampaignForTest(USHORT service_id, USHORT switched_service_id,
    UBYTE profile_id, ULONG start_time, ULONG end_time, ULONG expiration_date)
{
    CAMPAIGN_CONTEXT *context = CSCAMPAIGN_GET_CONTEXT();
    CAMPAIGN_SCRIPTS *campaign = NULL;
    SERVICE_CAMPAIGNS *serv_campaign = NULL;

    if (context->campaign.cpgns_scripts != NULL)
    {
        ReleaseCampaignData(&context->campaign);
    }
    memset(&context->campaign, 0, sizeof(context->campaign));
    memset(&context->seg_srvs_list, 0, sizeof(context->seg_srvs_list));

    context->header.expiration_date = expiration_date;
    context->campaign.num_campaign_script = 1;
    campaign = (CAMPAIGN_SCRIPTS *)malloc(sizeof(CAMPAIGN_SCRIPTS));
    memset(campaign, 0, sizeof(CAMPAIGN_SCRIPTS));
    context->campaign.cpgns_scripts = campaign;

    campaign->num_subs_indexs = 1;
    campaign->subs_index_srvs = (USHORT *)malloc(sizeof(USHORT));
    campaign->subs_index_srvs[0] = service_id;

    campaign->num_serv_campaigns = 1;
    serv_campaign = (SERVICE_CAMPAIGNS *)malloc(sizeof(SERVICE_CAMPAIGNS));
    memset(serv_campaign, 0, sizeof(SERVICE_CAMPAIGNS));
    campaign->serv_cpgns = serv_campaign;
    serv_campaign->service_id = switched_service_id;
    serv_campaign->start_time = start_time;
    serv_campaign->end_time = end_time;
    serv_campaign->applicable_profile_id.num_profiles = 1;
    serv_campaign->applicable_profile_id.profile_ids = (UBYTE *)malloc(sizeof(UBYTE));
    serv_campaign->applicable_profile_id.profile_ids[0] = profile_id;

    /* Mirror the enhanced service into the context's lookup list so
       CSCAMPAIGN_IsEnhancedSegmentedservice() finds it. */
    context->seg_srvs_list.num_seg_srvs = 1;
    context->seg_srvs_list.service_ids[0] = service_id;
}
