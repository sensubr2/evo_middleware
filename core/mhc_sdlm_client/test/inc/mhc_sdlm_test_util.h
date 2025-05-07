#ifndef __MHC_SDLM_TEST_UTIL_H__
#define __MHC_SDLM_TEST_UTIL_H__

typedef enum _MHC_SDLM_MOCK_CORE_API_VALUE
{
    MHC_SDLM_MOCK_CORE_APIGETUTCNDSCURRENTTIME_STATUS,
    MHC_SDLM_MOCK_CORE_APINDSTIMETOANSITIMETYPE_STATUS
}MHC_SDLM_MOCK_CORE_API_VALUE;

/*sets return value of a function in mhc_sdlm_mock_api.c*/
void Mock_Set_CORE_Return_Value(MHC_SDLM_MOCK_CORE_API_VALUE api, void* value);

#endif /*__MHC_SDLM_TEST_UTIL_H__*/

