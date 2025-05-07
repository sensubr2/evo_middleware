
#ifdef __cplusplus

extern "C" {

#endif

#ifndef __MHC_MOCK_CONTAINER_H__
#define __MHC_MOCK_CONTAINER_H__

/*****************************************************************************
*                               Defines Area                             *
*****************************************************************************/

/*****************************************************************************
*                               Enumaration Area                             *
*****************************************************************************/


/*****************************************************************************
*                               Structure Area                               *
*****************************************************************************/

typedef struct _MHC_MOCK_ROOT_CONTAINER_INFO_
{
    struct _MHC_MOCK_ROOT_CONTAINER_INFO_ *     next;
    uint8_t *                                   name;
    uint8_t                                     id;
    uint16_t                                    block_size;
    uint8_t                                     component_tag;
} MHC_MOCK_ROOT_CONTAINER_INFO;

typedef struct _MHC_MOCK_NM_INFO_
{
    struct _MHC_MOCK_NM_INFO_ *     next;
    uint8_t *                       name;
    uint8_t *                       mime_type;
    uint16_t                        module_id;
    uint8_t                         version;
    uint32_t                        module_size;
    uint8_t                         compression;
    uint8_t                         module_mantissa;
    uint8_t                         module_exponent;
    uint8_t                         section_mantissa;
    uint8_t                         section_exponent;
    uint8_t                         fast_update_flag;
} MHC_MOCK_NM_INFO;

/*****************************************************************************
*                               Extern variable                              *
*****************************************************************************/


/*****************************************************************************
*                               MACROS                                       *
*****************************************************************************/


/*****************************************************************************
*                               Function Prototypes                          *
*****************************************************************************/


void MHC_MOCK_MHC_CreateRootContainer (
                    MHC_MOCK_ROOT_CONTAINER_INFO *  root_container_info,
                    uint8_t *                       root_container,
                    uint16_t *                      root_container_length );

void MHC_MOCK_MHC_CreateNMAppContainer (
                    MHC_MOCK_NM_INFO *  nm_container_info,
                    uint8_t *           app_container,
                    uint16_t *          app_container_length );

void MHC_MOCK_MODULE_Activate_fast_update_flag(bool enable_fast_update_flag);

#endif /* __MHC_MOCK_CONTAINER_H__ */

#ifdef __cplusplus

}

#endif

