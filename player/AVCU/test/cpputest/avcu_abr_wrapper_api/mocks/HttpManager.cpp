#include "CppUTestExt/MockSupport.h"

#include "instanceTracking.hpp"

#include "abr_wrapper_http_manager.hpp"

using namespace AbrWrapper;

HttpManager::HttpManager(CircularBuffer       *buffer,
        HTTP_MANAGER_JOB_TYPE job_type,
        CacheManager* cache_manager, SessionInterface *session_iface)
{
    mock("hm").actualCall("HttpManager")
        .withParameter("job_type", job_type);

    bool foundBuffer = false;
    porting::vector<MOCK_INSTANCE_TRACKER>::iterator it = g_mockInstanceTrackers->begin();
    for (;
            it != g_mockInstanceTrackers->end();
            it++)
    {
        if (it->pCircularBuffer == buffer) {
            foundBuffer = true;
            break;
        }
    }
    CHECK_TRUE(foundBuffer);
    if (job_type == HTTP_MANAGER_JOB_TYPE_DASH_DOWNLOAD) {
        CHECK_TRUE(cache_manager != NULL);
        CHECK_EQUAL(it->pCacheManager, cache_manager);
    }
}

HttpManager::~HttpManager()
{
    mock("hm").actualCall("~HttpManager");
}

