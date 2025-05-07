#include "CppUTest/TestHarness.h"
#include "type.h"
#include "apitype.h"
#include <string.h>
#include "api_cmm.h"
#include "cmi_cmm.h"
#include "mem_obj.h"
#include "http_resp_export.h"
#include "http_resp_internal.h"

#include "httpsm.h"

//if max-age is valid it will be taken as cache_lifetime
//	else if both Expires and max-age are valid, max-age will be taken as cache_lifetime
//	else if Expires is only valid then expires will be taken as cache_lifetime

extern "C" HTTP_TIME_STAMP CalculateCacheLifeTime(CACHE_CONTROL_VALUE *cache_control_info);

#define DUMMY_MAXAGE_VAL 1000
#define DUMMY_EXPIRES_VAL 2000
#define DUMMY_RESPONSE_VAL 3000

TEST_GROUP(HTTP_CALCULATE_CACHE_LIFE_TIME_TESTER_SHOULD)
{
	HTTP_TIME_STAMP cache_lifetime;
	CACHE_CONTROL_VALUE *cache_control_val;
	
	void init_current_session_ParsedResponseCacheTime()
	{
		cache_control_val = (CACHE_CONTROL_VALUE *)malloc(sizeof(CACHE_CONTROL_VALUE));
		cache_control_val->http_resp_cache_maxage = INVALID_TIMESTAMP_VALUE;
		cache_control_val->http_resp_date = INVALID_TIMESTAMP_VALUE;
		cache_control_val->http_resp_expires = INVALID_TIMESTAMP_VALUE;
		cache_control_val->time_stamp = INVALID_TIMESTAMP_VALUE;
		
	};
	void init_cachecontrol_maxage_responseTimeAndExpiresWithDummy()
	{
		cache_control_val->http_resp_cache_maxage = DUMMY_MAXAGE_VAL;
		cache_control_val->http_resp_expires = DUMMY_EXPIRES_VAL;
		//DUMMY_RESPONSE_VAL
		cache_control_val->http_resp_date = DUMMY_RESPONSE_VAL;
	};


};

TEST(HTTP_CALCULATE_CACHE_LIFE_TIME_TESTER_SHOULD,AssignCacheLifeTimeToMaxAgeIfMaxAgeIsAvailable )
{
	init_current_session_ParsedResponseCacheTime();
	init_cachecontrol_maxage_responseTimeAndExpiresWithDummy();
    cache_lifetime = CalculateCacheLifeTime(cache_control_val);

	CHECK(cache_lifetime == (DUMMY_MAXAGE_VAL+DUMMY_RESPONSE_VAL));
}

TEST(HTTP_CALCULATE_CACHE_LIFE_TIME_TESTER_SHOULD,AssignCacheLifeTimeToMaxAgeIfMaxAgeAndExpireIsAvailable )
{
	//CalculateCacheLifeTime(cache_control_val);
}

TEST(HTTP_CALCULATE_CACHE_LIFE_TIME_TESTER_SHOULD,AssignCacheLifeTimeToExpireIfOnlyExpiresIsAvailable )
{

}


