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
 * and module globals needed to free cached campaign allocations before
 * resetting module state.
 *
 * It is compiled INSTEAD OF the production cscampaign.c (see CMakeLists.txt).
 * The production source is included here via #include so it is still compiled
 * as part of this translation unit.
 */

#include "../../../../engine/AppEngine/code/channelsegmentation/code/cscampaign.c"  /* NOLINT */

#include <string.h>

/**
 * @brief Reset the cscampaign module globals to their initial values.
 *
 * Called from the test fixture SetUp() and TearDown() to ensure complete
 * test isolation without reaching into private struct definitions or
 * touching the production source file.
 */
void CSCAMPAIGN_ResetForTest(void)
{
    if (f_campaign_data.service_campaign_data != NULL)
    {
        FreeServiceCampaignData(f_campaign_data.service_campaign_data,
                                f_campaign_data.num_campaigns);
    }
    if (f_promotext.user_data.promo_blob_cache_ptr != NULL)
    {
        APPBASE_Free((void **)&f_promotext.user_data.promo_blob_cache_ptr);
    }
    memset(&f_promotext, 0, sizeof(f_promotext));
    f_campaign_binary_data_size = 0;
    memset(&f_campaign_data, 0, sizeof(f_campaign_data));
    memset(&f_enhanced_seg_srvs_list, 0, sizeof(f_enhanced_seg_srvs_list));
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
    return f_campaign_data.num_campaigns;
}

const void *CSCAMPAIGN_GetServiceCampaignDataForTest(void)
{
    return (const void *)f_campaign_data.service_campaign_data;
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
 * CSCAMPAIGN_ResetForTest()/FreeServiceCampaignData() release them normally.
 */
void CSCAMPAIGN_SeedSingleCampaignForTest(USHORT service_id, USHORT switched_service_id,
    UBYTE profile_id, ULONG start_time, ULONG end_time, ULONG expiration_date)
{
    SERVICE_CAMPAIGN_SCRIPTS *campaign = NULL;
    SERVICE_CAMPAIGNS *serv_campaign = NULL;

    if (f_campaign_data.service_campaign_data != NULL)
    {
        FreeServiceCampaignData(f_campaign_data.service_campaign_data,
                                f_campaign_data.num_campaigns);
    }
    memset(&f_campaign_data, 0, sizeof(f_campaign_data));
    memset(&f_enhanced_seg_srvs_list, 0, sizeof(f_enhanced_seg_srvs_list));

    f_campaign_data.header.expiration_date = expiration_date;
    f_campaign_data.num_campaigns = 1;
    campaign = (SERVICE_CAMPAIGN_SCRIPTS *)malloc(sizeof(SERVICE_CAMPAIGN_SCRIPTS));
    memset(campaign, 0, sizeof(SERVICE_CAMPAIGN_SCRIPTS));
    f_campaign_data.service_campaign_data = campaign;

    campaign->num_enhanced_seg_srvs = 1;
    campaign->enhanced_seg_srvs = (USHORT *)malloc(sizeof(USHORT));
    campaign->enhanced_seg_srvs[0] = service_id;

    campaign->num_serv_campaigns = 1;
    serv_campaign = (SERVICE_CAMPAIGNS *)malloc(sizeof(SERVICE_CAMPAIGNS));
    memset(serv_campaign, 0, sizeof(SERVICE_CAMPAIGNS));
    campaign->serv_campaigns = serv_campaign;
    serv_campaign->service_id = switched_service_id;
    serv_campaign->start_time = start_time;
    serv_campaign->end_time = end_time;
    serv_campaign->applicable_profile_id.num_profiles = 1;
    serv_campaign->applicable_profile_id.profile_ids = (UBYTE *)malloc(sizeof(UBYTE));
    serv_campaign->applicable_profile_id.profile_ids[0] = profile_id;

    /* Mirror the enhanced service into the global lookup list so
       CSCAMPAIGN_IsEnhancedSegmentedservice() finds it. */
    f_enhanced_seg_srvs_list.num_enhanced_seg_srvs = 1;
    f_enhanced_seg_srvs_list.enhanced_seg_srvs[0] = service_id;
}
