
extern "C"{
#include "msm_pbag.h"
#include "msm_common.h"
#include "ms_xdebug.h"
#include "ms_types.h"
}
#include "item.hpp"
#include "ms_fusion.hpp"
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_PARAMBAG_FILE_ID, "MS_PARAMBAG");


#if defined (ENABLE_TRANSCODING) || defined (ENABLE_SMOOTH_STREAMING)
typedef struct _MS_PBAG_STRUCT
{
	MSM_PBAG_TYPE type;
	union {
	    MS_APP_INFO app_info;
#if defined (ENABLE_SMOOTH_STREAMING)
	    MS_HSS_PROXY_INFO hss_proxy_info;
#endif
	}data;
	bool used;
} MS_PBAG_STRUCT;

#define MAX_MSM_PBAGS (2) /*or what?*/

MS_PBAG_STRUCT g_pbags[MAX_MSM_PBAGS];


extern "C"
{
    SYSTEM_STATUS MSM_PBAG_Create(MSM_PBAG *p_pbag, MSM_PBAG_TYPE type)
    {
        XDEBUG_DEFINE_FUNC_INFO_STATIC("MSM_PBAG_Create");
        XDEBUG_TRACE1_0("in");
        unsigned long i;
        for (i=0; i<MAX_MSM_PBAGS; ++i)
        {
            if (!g_pbags[i].used)
            {
                break;
            }
        }
        if (i==MAX_MSM_PBAGS)
        {
            XDEBUG_ERR1_1("Can't have more than %d MSM_PBAGs", MAX_MSM_PBAGS);
            MS_ASSERT_ZERO("Too much MSM_PBAGs");
            return MSM_STATUS_NOT_OK;
        }
        else
        {
            /* init current pbag with 0 */
            memset(&g_pbags[i], 0, sizeof(MS_PBAG_STRUCT));
            g_pbags[i].used = true;
            g_pbags[i].type = type;
        }
        *p_pbag = (MSM_PBAG)i;
        return MSM_STATUS_OK;
    }

    SYSTEM_STATUS MSM_PBAG_Free(MSM_PBAG pbag)
    {
        XDEBUG_DEFINE_FUNC_INFO_STATIC("MSM_PBAG_Free");
        XDEBUG_TRACE1_0("in");
        SYSTEM_STATUS sys_stat = MSM_STATUS_OK;
        unsigned long i = (unsigned long)pbag;
        MS_ASSERT(i<MAX_MSM_PBAGS);
        MS_ASSERT(g_pbags[i].used);

        /* Note we should not destroy the SYSTEMSTRINGs now, as they should still be used by the filter-chain (specifically, by Netdest).
           they will be destroyed by Netdest after fetching the char* string and sending the APP_INFO header */

        if ((i<MAX_MSM_PBAGS) && (g_pbags[i].used))
        {
        memset(&g_pbags[i], 0, sizeof(MS_PBAG_STRUCT));
        }
        else
        {
        sys_stat = MSM_STATUS_NOT_OK;
        }
        return sys_stat;
    }
}
#else
SYSTEM_STATUS MSM_PBAG_Create(MSM_PBAG *p_pbag, MSM_PBAG_TYPE type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSM_PBAG_Create");
    XDEBUG_WARN1_0("function not implemented when ENABLE_TRANSCODING or ENABLE_SMOOTH_STREAMING is not defined");

    return MSM_STATUS_NOT_OK ;
}

SYSTEM_STATUS MSM_PBAG_Free(MSM_PBAG pbag)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSM_PBAG_Free");
    XDEBUG_WARN1_0("function not implemented when ENABLE_TRANSCODING or ENABLE_SMOOTH_STREAMING is not defined");

    return MSM_STATUS_NOT_OK ;
}
#endif

#ifdef ENABLE_TRANSCODING
extern "C"
{
	SYSTEM_STATUS MSM_PBAG_SetHttpResponseAppInfoCdsId(MSM_PBAG pbag, SYSTEMSTRING_Handle cds_id) /* cds_id is a system string object containing a raw string identifying the event. MSM will format the header. */
	{
		XDEBUG_DEFINE_FUNC_INFO_STATIC("MSM_PBAG_SetHttpResponseAppInfoCdsId");
		XDEBUG_TRACE1_0("in");
		SYSTEM_STATUS sys_stat;

		unsigned long i = (unsigned long)pbag;
		bool clonable; /*just for extra warning*/
		MS_ASSERT(i<MAX_MSM_PBAGS);
		MS_ASSERT(g_pbags[i].used);
		MS_ASSERT(g_pbags[i].type==MSM_PBAG_TYPE_HTTP_RESPONSE_APP_INFO);
		MS_ASSERT(cds_id!=SYSTEMSTRING_NULL_HANDLE);
		SYSTEMSTRING_IsClonable(cds_id, &clonable);
		MS_ASSERT(clonable);
		clonable = false; /*avoid warnings in release compilation*/

		sys_stat = SYSTEMSTRING_Clone(cds_id, &g_pbags[i].data.app_info.cds_id);
		MS_ASSERT(SYSTEM_STATUS_IS_OK(sys_stat));
		if (SYSTEM_STATUS_IS_OK(sys_stat))
		{
		    g_pbags[i].data.app_info.is_cds_id_set = true;
		}
		return sys_stat;
	}


	SYSTEM_STATUS MSM_PBAG_SetHttpResponseAppInfoPublicUri(MSM_PBAG pbag, SYSTEMSTRING_Handle public_uri) /* public_uri is a system string object containing a raw string identifying the public uri of the event. MSM will format the header. */
	{
		XDEBUG_DEFINE_FUNC_INFO_STATIC("MSM_PBAG_SetHttpResponseAppInfoPublicUri");
		XDEBUG_TRACE1_0("in");
		SYSTEM_STATUS sys_stat;

		unsigned long i = (unsigned long)pbag;
		bool clonable; /*just for extra warning*/
		MS_ASSERT(i<MAX_MSM_PBAGS);
		MS_ASSERT(g_pbags[i].used);
		MS_ASSERT(g_pbags[i].type==MSM_PBAG_TYPE_HTTP_RESPONSE_APP_INFO);
		MS_ASSERT(public_uri!=SYSTEMSTRING_NULL_HANDLE);
		SYSTEMSTRING_IsClonable(public_uri, &clonable);
		MS_ASSERT(clonable);
		clonable = false; /*avoid warnings in release compilation*/

		sys_stat = SYSTEMSTRING_Clone(public_uri, &g_pbags[i].data.app_info.public_uri);
		MS_ASSERT(SYSTEM_STATUS_IS_OK(sys_stat));
		if (SYSTEM_STATUS_IS_OK(sys_stat))
		{
		    g_pbags[i].data.app_info.is_public_uri_set = true;
		}
		return sys_stat;
	}

	SYSTEM_STATUS MSM_PBAG_SetHttpResponseAppInfoRating (MSM_PBAG pbag, unsigned int rating) /* rating is an integer identifying the rating for the current event. MSM will format the header. */
	{
		XDEBUG_DEFINE_FUNC_INFO_STATIC("MSM_PBAG_SetHttpResponseAppInfoRating");
		XDEBUG_TRACE1_0("in");
		unsigned long i = (unsigned long)pbag;
		MS_ASSERT(i<MAX_MSM_PBAGS);
		MS_ASSERT(g_pbags[i].used);
		MS_ASSERT(g_pbags[i].type==MSM_PBAG_TYPE_HTTP_RESPONSE_APP_INFO);

		g_pbags[i].data.app_info.rating = rating;
		g_pbags[i].data.app_info.is_rating_set = true;
		return MSM_STATUS_OK;
	}


	SYSTEM_STATUS MSM_AddHeaderToHttpResponse(MCM_MEDIACONN_HANDLE h_media_connection, MSM_PBAG pbag)
	{
		XDEBUG_DEFINE_FUNC_INFO_STATIC("MSM_AddHeaderToHttpResponse");
		XDEBUG_TRACE1_1("hMC=0x%x", h_media_connection);

		SYSTEM_STATUS sys_stat;
		unsigned long i = (unsigned long)pbag;
		MS_ASSERT(i<MAX_MSM_PBAGS);
		MS_ASSERT(g_pbags[i].used);
		MS_ASSERT(g_pbags[i].type==MSM_PBAG_TYPE_HTTP_RESPONSE_APP_INFO);

		sys_stat = MSCPP::MS_FUSION::UpdateAppInfo(h_media_connection, &(g_pbags[i].data.app_info));
		return sys_stat;
	}
}//extern
#else
	SYSTEM_STATUS MSM_PBAG_SetHttpResponseAppInfoCdsId(MSM_PBAG pbag, SYSTEMSTRING_Handle cds_id) /* cds_id is a system string object containing a raw string identifying the event. MSM will format the header. */
	{
	    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSM_PBAG_SetHttpResponseAppInfoCdsId");
	    XDEBUG_WARN1_0("function not implemented when ENABLE_TRANSCODING is not defined");

	    return MSM_STATUS_NOT_OK ;
	}
	SYSTEM_STATUS MSM_PBAG_SetHttpResponseAppInfoPublicUri(MSM_PBAG pbag, SYSTEMSTRING_Handle public_uri)
	{
	    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSM_PBAG_SetHttpResponseAppInfoPublicUri");
	    XDEBUG_WARN1_0("function not implemented when ENABLE_TRANSCODING is not defined");

	    return MSM_STATUS_NOT_OK ;
	}
	SYSTEM_STATUS MSM_PBAG_SetHttpResponseAppInfoRating (MSM_PBAG pbag, unsigned int rating) /* rating is an integer identifying the rating for the current event. MSM will format the header. */
	{
	    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSM_PBAG_SetHttpResponseAppInfoRating");
	    XDEBUG_WARN1_0("function not implemented when ENABLE_TRANSCODING is not defined");

	    return MSM_STATUS_NOT_OK ;
	}
	SYSTEM_STATUS MSM_AddHeaderToHttpResponse(MCM_MEDIACONN_HANDLE h_media_connection, MSM_PBAG pbag)
	{
	    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSM_AddHeaderToHttpResponse");
	    XDEBUG_WARN1_0("function not implemented when ENABLE_TRANSCODING is not defined");

	    return MSM_STATUS_NOT_OK ;
	}
#endif

#ifdef ENABLE_SMOOTH_STREAMING
extern "C"
{
    SYSTEM_STATUS MSM_PBAG_SetHSSProxyUri(MSM_PBAG pbag, SYSTEMSTRING_Handle proxy_uri)
    {
        XDEBUG_DEFINE_FUNC_INFO_STATIC("MSM_PBAG_SetHSSProxyUri");
        XDEBUG_TRACE1_0("in");
        SYSTEM_STATUS sys_stat;

        unsigned long i = (unsigned long)pbag;
        bool clonable; /*just for extra warning*/
        MS_ASSERT(i<MAX_MSM_PBAGS);
        MS_ASSERT(g_pbags[i].used);
        MS_ASSERT(g_pbags[i].type==MSM_PBAG_TYPE_HSS_PROXY_INFO);
        MS_ASSERT(proxy_uri!=SYSTEMSTRING_NULL_HANDLE);
        SYSTEMSTRING_IsClonable(proxy_uri, &clonable);
        MS_ASSERT(clonable);
        clonable = false; /*avoid warnings in release compilation*/

        sys_stat = SYSTEMSTRING_Clone(proxy_uri, &g_pbags[i].data.hss_proxy_info.proxy_uri);
        MS_ASSERT(SYSTEM_STATUS_IS_OK(sys_stat));
        if (SYSTEM_STATUS_IS_OK(sys_stat))
        {
            g_pbags[i].data.hss_proxy_info.is_proxy_uri_set = true;
        }
        return sys_stat;
    }

    SYSTEM_STATUS MSM_ApplyHSSProxyParameters(MSM_PBAG pbag)
    {
        XDEBUG_DEFINE_FUNC_INFO_STATIC("MSM_ApplyHSSProxyParameters");

        SYSTEM_STATUS sys_stat;
        unsigned long i = (unsigned long)pbag;
        MS_ASSERT(i<MAX_MSM_PBAGS);
        MS_ASSERT(g_pbags[i].used);
        MS_ASSERT(g_pbags[i].type==MSM_PBAG_TYPE_HSS_PROXY_INFO);

        sys_stat = MSCPP::MS_FUSION::UpdateHSSProxyInfo(&(g_pbags[i].data.hss_proxy_info));

        return sys_stat;
    }
}//extern
#else
SYSTEM_STATUS MSM_PBAG_SetHSSProxyUri(MSM_PBAG pbag, SYSTEMSTRING_Handle proxy_uri)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSM_PBAG_SetHSSProxyUri");
    XDEBUG_WARN1_0("function not implemented when ENABLE_SMOOTH_STREAMING is not defined");

    return MSM_STATUS_NOT_OK;
}

SYSTEM_STATUS MSM_ApplyHSSProxyParameters(MSM_PBAG pbag)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSM_ApplyHSSProxyParameters");
    XDEBUG_WARN1_0("function not implemented when ENABLE_SMOOTH_STREAMING is not defined");

    return MSM_STATUS_NOT_OK;
}
#endif
