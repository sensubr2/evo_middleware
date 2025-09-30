#include "CUnit.h"
#include "cmdc_api.h"
#include "cmdc_test.h"
#include "diag_log.h"


extern DIAG_LOG_uiSegmentId_t g_cmdc_diag_test_id;


void FreeMedia(CMDC_API_Media_t *media)
{
    CMDC_TEST_DECLARE_FUNC(("FreeMedia"));

    if(media->mediaUri != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(media->mediaUri);
    }
    if (media->trailer != SYSTEMLOCATOR_NULL_HANDLE)
    {
        (void)SYSTEMLOCATOR_Delete(media->trailer);
    }
    if(media->promoText!= SYSTEMSTRING_NULL_HANDLE)
    {
     (void)SYSTEMSTRING_Destroy(media->promoText);
    }
    if(media->mimeType!= SYSTEMSTRING_NULL_HANDLE)
    {
     (void)SYSTEMSTRING_Destroy(media->mimeType);
    }

    CMDC_TEST_FUNC_EXIT (0);
}

void FreeClassification(CMDC_API_Classification_t *classification)
{
    uint16_t counter = 0;

    CMDC_TEST_DECLARE_FUNC(("FreeClassification"));

    if(classification->id != SYSTEMLOCATOR_NULL_HANDLE)
    {
       SYSTEMLOCATOR_Delete(classification->id);
    }

    if(classification->num_of_filters > 0)
    {
        for(counter = 0; counter < classification->num_of_filters; counter++)
        {
            SYSTEMSTRING_Destroy(classification->filters[counter].displayName);
        }
    }

    if(classification->name != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(classification->name);
    }

    if(classification->num_of_barker_channels > 0)
    {
        for(counter = 0; counter < classification->num_of_barker_channels; counter++)
        {
            SYSTEMSTRING_Destroy(classification->barkerChannelList[counter]);
        }
    }

    if(classification->description != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(classification->description);
    }

    if(classification->parentClassificationId != NULL)
    {
        SYSTEMLOCATOR_Delete(classification->parentClassificationId);
    }

    if(classification->num_of_media > 0)
    {
        for(counter = 0; counter < classification->num_of_media; counter++)
        {
            FreeMedia(&classification->media[0]);
        }
    }

    CMDC_TEST_FUNC_EXIT (0);
}



void FreeExpandedClassification(CMDC_API_Expanded_Classification_t *expandedClassification)
{
    uint16_t num_of_expanded_classifications = 0;
    uint16_t counter = 0;
    CMDC_API_Expanded_Classification_t *ptr_Expanded_Response2 = NULL;

    CMDC_TEST_DECLARE_FUNC(("FreeExpandedClassification"));

    if(expandedClassification != NULL)
    {
        FreeClassification(&expandedClassification->classification);

        if(expandedClassification->num_of_expanded_classifications != 0)
        {
            num_of_expanded_classifications = expandedClassification->num_of_expanded_classifications;
            for(counter = 0; counter < num_of_expanded_classifications; counter++)
            {
                ptr_Expanded_Response2 = &(expandedClassification->expanded_classifications[counter]);
                CU_ASSERT_NOT_EQUAL(ptr_Expanded_Response2, NULL);
                FreeExpandedClassification(ptr_Expanded_Response2);
            }
        }

    }

    CMDC_TEST_FUNC_EXIT (0);
}

void FreeBasicContent(CMDC_API_Basic_Content_t *basicContent)
{
    uint16_t counter = 0;

    CMDC_TEST_DECLARE_FUNC(("FreeRecommendContent"));

    if(basicContent->id != SYSTEMLOCATOR_NULL_HANDLE)
    {
       SYSTEMLOCATOR_Delete(basicContent->id);
    }

    if(basicContent->num_of_media > 0)
    {
        for(counter = 0; counter < basicContent->num_of_media; counter++)
        {
            FreeMedia(&basicContent->media[counter]);
        }
    }

    CMDC_TEST_FUNC_EXIT (0);
}


void FreeContent(CMDC_API_Content_t *content)
{
    uint16_t counter = 0;

    CMDC_TEST_DECLARE_FUNC(("FreeContent"));

    FreeBasicContent(&content->basicContent);

    if(content->uri != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(content->uri);
    }

    if(content->title != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(content->title);
    }

    if(content->genre != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(content->genre);
    }

    if(content->locator != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(content->locator);
    }

    if(content->channel != SYSTEMLOCATOR_NULL_HANDLE)
    {
        SYSTEMLOCATOR_Delete(content->channel);
    }

    if(content->episodeTitle != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(content->episodeTitle);
    }

    if(content->channelLogoURL != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(content->channelLogoURL);
    }

    if(content->collapsingLocator != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(content->channelLogoURL);
    }

    if(content->broadcasterLogoURL != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(content->broadcasterLogoURL);
    }

    if(content->parentGroupId != SYSTEMLOCATOR_NULL_HANDLE)
    {
        SYSTEMLOCATOR_Delete(content->channel);
    }

    FreeDefaultProduct(&content->defaultProduct);

    for(counter = 0; counter < content->num_of_products; counter++)
    {
       FreeDetailedProduct(&content->products[counter]);
    }

    CMDC_TEST_FUNC_EXIT (0);
}

void FreeCredit(CMDC_API_Credit_t *credit)
{
    CMDC_TEST_DECLARE_FUNC(("FreeCredit"));

    if(credit->personTitle != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(credit->personTitle);
    }

    if(credit->personGivenName != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(credit->personGivenName);
    }

    if(credit->personFamilyName != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(credit->personFamilyName);
    }

    CMDC_TEST_FUNC_EXIT (0);
}

void FreeDetailedContent(CMDC_API_Detailed_Content_t *detailedContent)
{
    uint16_t counter = 0;

    CMDC_TEST_DECLARE_FUNC(("FreeExpandedClassification"));

    FreeContent(&detailedContent->content);

    if(detailedContent->synopsis != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(detailedContent->synopsis);
    }

    if(detailedContent->broadcaster != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(detailedContent->broadcaster);
    }

    for(counter = 0; counter < detailedContent->num_of_audio_langs; counter++)
    {
        SYSTEMSTRING_Destroy(detailedContent->audioLangList[counter]);
    }

    for(counter = 0; counter < detailedContent->num_of_subtitle_langs; counter++)
    {
        SYSTEMSTRING_Destroy(detailedContent->subtitleLangList[counter]);
    }

    if(detailedContent->productionLocation != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(detailedContent->productionLocation);
    }

    for(counter = 0; counter < detailedContent->num_of_credits; counter++)
    {
        FreeCredit(&detailedContent->credits[counter]);
    }
    CMDC_TEST_FUNC_EXIT (0);
}



void FreeTrigger(CMDC_API_Trigger_t *trigger)
{
    CMDC_TEST_DECLARE_FUNC(("FreeTrigger"));

    if(trigger->name != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(trigger->name);
    }

    CMDC_TEST_FUNC_EXIT (0);
}

void FreeProposalCondition(CMDC_API_Proposal_Condition_t *proposalCond)
{
}


void FreeBundleProposalCondition(CMDC_API_Bundle_Proposal_Condition_t *bundleProposalCond)
{
    CMDC_TEST_DECLARE_FUNC(("FreeBundleProposalCondition"));

    if(bundleProposalCond->bundleProductId != SYSTEMLOCATOR_NULL_HANDLE)
    {
       SYSTEMLOCATOR_Delete(bundleProposalCond->bundleProductId);
    }

    if(bundleProposalCond->bundleDescription != SYSTEMSTRING_NULL_HANDLE)
    {
       SYSTEMSTRING_Destroy(bundleProposalCond->bundleDescription);
    }

    CMDC_TEST_FUNC_EXIT (0);
}

void FreeProposal(CMDC_API_Proposal_t *proposal)
{
    uint16_t counter = 0;

    CMDC_TEST_DECLARE_FUNC(("FreeBundleProposalCondition"));

    if(proposal->id != SYSTEMLOCATOR_NULL_HANDLE)
    {
       SYSTEMLOCATOR_Delete(proposal->id);
    }

    if(proposal->name != SYSTEMSTRING_NULL_HANDLE)
    {
       SYSTEMSTRING_Destroy(proposal->name);
    }

    if(proposal->graphicUrl != SYSTEMSTRING_NULL_HANDLE)
    {
       SYSTEMSTRING_Destroy(proposal->graphicUrl);
    }

    if(proposal->priceDescription != SYSTEMSTRING_NULL_HANDLE)
    {
       SYSTEMSTRING_Destroy(proposal->priceDescription);
    }

    FreeProposalCondition(&proposal->proposalCondition);

    for(counter = 0; counter < proposal->numOfTriggerElements; counter++)
    {
        FreeTrigger(&proposal->triggers[counter]);
    }

    CMDC_TEST_FUNC_EXIT (0);
}

void FreeProduct(CMDC_API_Product_t *product)
{
    uint32_t    counter = 0U;

    CMDC_TEST_DECLARE_FUNC(("FreeProduct"));

    if(product->id != SYSTEMLOCATOR_NULL_HANDLE)
    {
        SYSTEMLOCATOR_Delete(product->id);
    }

    if(product->name != SYSTEMSTRING_NULL_HANDLE)
    {
       SYSTEMSTRING_Destroy(product->name);
    }

    if(product->description != SYSTEMSTRING_NULL_HANDLE)
    {
       SYSTEMSTRING_Destroy(product->description);
    }

    if(product->num_of_media > 0)
    {
        for(counter = 0; counter < product->num_of_media; counter++)
        {
            FreeMedia(&product->media[counter]);
        }
    }

    CMDC_TEST_FUNC_EXIT (0);
}

void FreeDefaultProduct(CMDC_API_Default_Product_t *defaultProduct)
{
    CMDC_TEST_DECLARE_FUNC(("FreeDefaultProduct"));

    FreeProduct(&defaultProduct->product);
    FreeProposal(&defaultProduct->proposal);

    CMDC_TEST_FUNC_EXIT (0);
}

void FreeDetailedProduct(CMDC_API_Detailed_Product_t *detailedProduct)
{
    uint16_t counter;

    CMDC_TEST_DECLARE_FUNC(("FreeDetailedProduct"));

    FreeProduct(&detailedProduct->product);

    for(counter = 0; counter < detailedProduct->num_of_proposals; counter++)
    {
        FreeProposal(&detailedProduct->proposals[counter]);
    }

    CMDC_TEST_FUNC_EXIT (0);
}

