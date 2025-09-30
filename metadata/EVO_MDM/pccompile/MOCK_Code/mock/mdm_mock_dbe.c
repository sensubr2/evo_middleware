/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     :
*  File Name            : mdm_mock_dbe.c
*  Author               : Mahind PG
*  Originated           : 25/12/11
*
*  Description          : This file has testcode for Sqlite.
*
*******************************************************************************/
/* ANSI Includes */
#include <string.h>
#include <stdio.h>
#include <nds/xstd.h>
#include <stdlib.h>

/*General  Include */
#include "ucos.h"
#include "type.h"

/*API Include*/
#include "apitype.h"
#include "apixdbg.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_xml.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "diag_log.h"

/* MDM API Includes */
#include "apimdm.h"
#include "apitype.h"
#include "apiofs.h"

/* MDM External Includes */
#include "content_util.h"
#include "xtvtypes.h"
#include "x37_ctlg.h"
#include "x37_common.h"
#include "pcdb.h"
#include "pcdbif.h"
#include "sam.h"

/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_log.h"
#include "apiofs.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_utils.h"
#include "dbengine_api.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_mda_cmdc.h"
#include "mdm_rmd_client.h"
#include "mdm_mda_mrdvr.h"
#include "mdm_mda_pcdb.h"
#include "mdm_mda_http.h"
#include "mdm_storage.h"
#include "mdm_chl_cm_client.h"
#include "mdm_tnl_cm_client.h"
#include "mdm_test_internal.h"

#define MDM_MOCK_TNL_INDEX_FILE             "c:Mock_Thumbnail.db"
#define MDM_MOCK_TNL_CONFIG_INDEX_FILE      "c:Mock_ThumbnailCofig.db"


/*****************************************************************************
 *  Function Name :
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
void TEST_MDM_DB_Query_IndexFile(void)
{
    MDM_INT_STATUS status   = MDM_INT_STATUS_OK;
    const char file_name[] = MDM_MOCK_TNL_INDEX_FILE;
#if 0
        status = MDM_DB_Query_IndexFile(file_name);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);
#endif /* #if 0 */
}

/*****************************************************************************
 *  Function Name :
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
void TEST_MDM_DB_BuildIndexFile(void)
{
    MDM_INT_STATUS status   = MDM_INT_STATUS_OK;
    uint32_t * file_handle = NULL;
    const char file_name[] = MDM_MOCK_TNL_INDEX_FILE;
#if 0
    status = MDM_DB_Open_IndexFile(file_name,&file_handle);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    status = MDM_DB_BuildIndexFile(
                        file_name,
                        MDM_DB_NAME_THUMBNAIL,
                        API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

   status = MDM_DB_Delete_database(
                        file_handle,
                        MDM_DB_NAME_THUMBNAIL,
                        API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
   CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    if(NULL != file_handle)
    {
        status = MDM_DB_Close_IndexFile(file_handle);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);
    }
#endif
}


/*****************************************************************************
 *  Function Name :
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
void TEST_MDM_DB_Open_IndexFile(void)
{
    MDM_INT_STATUS status = MDM_INT_STATUS_OK;
    const char file_name[] = MDM_MOCK_TNL_INDEX_FILE;
    uint32_t * file_handle;

    #if 0
    status = MDM_DB_Open_IndexFile(file_name, &file_handle);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    if(NULL != file_handle)
    {
        status = MDM_DB_Close_IndexFile(file_handle);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);
    }
    #endif
}

/*****************************************************************************
 *  Function Name :
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
void TEST_MDM_DB_Close_IndexFile(void)
{
    MDM_INT_STATUS status = MDM_INT_STATUS_OK;
    uint32_t * file_handle;
    const char file_name[] = MDM_MOCK_TNL_INDEX_FILE;

#if 0
    status = MDM_DB_Open_IndexFile(file_name, &file_handle);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    if(NULL != file_handle)
    {
        status = MDM_DB_Close_IndexFile(file_handle);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);
    }
    #endif
}

/*****************************************************************************
 *  Function Name :
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
void TEST_MDM_DB_Delete_database(void)
{
    const char      file_name[] = MDM_MOCK_TNL_INDEX_FILE;
    MDM_INT_STATUS  status = MDM_INT_STATUS_OK;
    uint32_t *      file_handle;
    MDM_TNL_UPDATE_STRUCT     index_table_data;
#if 0
    index_table_data.content_id   = 10;
    index_table_data.content_id   = 10;
    index_table_data.download_url = "http://10.201.76.151/Tulips.jpg";
    index_table_data.asset_size   = 1024;
    index_table_data.status_flags = 0;
    index_table_data.row_id       = 1;

    status = MDM_DB_Open_IndexFile(file_name,&file_handle);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    status = MDM_DB_BuildIndexFile(
                        file_name,
                        MDM_DB_NAME_THUMBNAIL,
                        API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    status = MDM_DB_Insert_IndexFile(file_handle,
                                     MDM_DB_NAME_THUMBNAIL,
                                     API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                                     &index_table_data);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    status = MDM_DB_Delete_database(file_handle,
                                    MDM_DB_NAME_THUMBNAIL,
                                    API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    if(NULL != file_handle)
    {
        status = MDM_DB_Close_IndexFile(file_handle);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);
    }
    #endif
}


/*****************************************************************************
 *  Function Name :
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
void TEST_MDM_DB_Get_RowCount(void)
{
    const char      file_name[] = MDM_MOCK_TNL_INDEX_FILE;
    uint32_t *      file_handle;
    MDM_INT_STATUS  status = MDM_INT_STATUS_OK;
    uint32_t        row_count;
    MDM_TNL_UPDATE_STRUCT     index_table_data;
    uint32_t        status_flags = 0;
#if 0
    index_table_data.content_id         = 10;
    index_table_data.content_inst_id    = 10;
    index_table_data.download_url       = "http://10.201.76.151/Tulips.jpg";
    index_table_data.asset_size         = 1024;
    index_table_data.status_flags       = 0;
    index_table_data.row_id             = 1;



        status = MDM_DB_Open_IndexFile(file_name,&file_handle);
        if(MDM_INT_STATUS_OK != status)
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

        status = MDM_DB_BuildIndexFile(
                            file_name,
                            MDM_DB_NAME_THUMBNAIL,
                            API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

        status = MDM_DB_Insert_IndexFile(file_handle,
                                         MDM_DB_NAME_THUMBNAIL,
                                         API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                                         &index_table_data);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


        status = MDM_DB_Get_RowCount(
                                    (void *)file_name,
                                    MDM_DB_NAME_THUMBNAIL,
                                    API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                                    &status_flags,NULL,
                                    &row_count);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


        status = MDM_DB_Delete_database(file_handle,
                                        MDM_DB_NAME_THUMBNAIL,
                                        API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    if(NULL != file_handle)
    {
        status = MDM_DB_Close_IndexFile(file_handle);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);
    }
    #endif
}

/*****************************************************************************
 *  Function Name :
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
void TEST_MDM_DB_Insert_IndexFile(void)
{
    MDM_INT_STATUS  status = MDM_INT_STATUS_OK;
    uint32_t *      file_handle;
    const char      file_name[] = MDM_MOCK_TNL_INDEX_FILE;
    MDM_TNL_UPDATE_STRUCT     index_table_data;
    MDM_TNL_DB_RETRIVE_PARAM   retrive_param_info;
#if 0
    index_table_data.content_id         = 10;
    index_table_data.content_inst_id    = 10;
    index_table_data.download_url       = "http://10.201.76.151/Tulips.jpg";
    index_table_data.asset_size         = 1024;
    index_table_data.status_flags       = 0;
    index_table_data.row_id             = 1;


    status = MDM_DB_Open_IndexFile(file_name,&file_handle);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    status = MDM_DB_BuildIndexFile(
                        file_name,
                        MDM_DB_NAME_THUMBNAIL,
                        API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    status = MDM_DB_Insert_IndexFile(file_handle,
                                     MDM_DB_NAME_THUMBNAIL,
                                     API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                                     &index_table_data);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    status = MDM_DB_Delete_database(file_handle,
                                    MDM_DB_NAME_THUMBNAIL,
                                    API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    if(NULL != file_handle)
    {
        status = MDM_DB_Close_IndexFile(file_handle);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);
    }
    #endif
}


/*****************************************************************************
 *  Function Name :
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
void TEST_MDM_DB_Retrive_data(void)
{
    MDM_INT_STATUS status = MDM_INT_STATUS_OK;
    uint32_t * file_handle;
    const char file_name[] = MDM_MOCK_TNL_INDEX_FILE;
    MDM_TNL_UPDATE_STRUCT     index_table_data;
    MDM_TNL_UPDATE_STRUCT     retrive_index_table_data = {0};
    MDM_TNL_DB_RETRIVE_PARAM   retrive_param_info;
#if 0
    index_table_data.content_id         = 10;
    index_table_data.content_inst_id    = 10;
    index_table_data.download_url       = "http://10.201.76.151/Tulips.jpg";
    index_table_data.asset_size         = 1024;
    index_table_data.status_flags       = 0;
    index_table_data.row_id             = 1;

    retrive_param_info.content_id       = 10;
    retrive_param_info.content_inst_id  = 10;
    retrive_param_info.start_index      = NULL;
    retrive_param_info.status_flags     = 0;


    status = MDM_DB_Open_IndexFile(file_name,&file_handle);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    status = MDM_DB_BuildIndexFile(
                    file_name,
                    MDM_DB_NAME_THUMBNAIL,
                    API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    status = MDM_DB_Insert_IndexFile(file_handle,
                                 MDM_DB_NAME_THUMBNAIL,
                                 API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                                 &index_table_data);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    status = MDM_DB_Retrive_data(
                            file_handle,
                            MDM_DB_NAME_THUMBNAIL,
                            API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                            &retrive_index_table_data,
                            &retrive_param_info);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    status = MDM_DB_Delete_database(file_handle,
                                    MDM_DB_NAME_THUMBNAIL,
                                    API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    if(NULL != file_handle)
    {
        status = MDM_DB_Close_IndexFile(file_handle);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);
    }
    #endif
}


/*****************************************************************************
 *  Function Name :
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
void TEST_MDM_DB_Update_data(void)
{
    const char file_name[] = MDM_MOCK_TNL_INDEX_FILE;
    MDM_INT_STATUS status = MDM_INT_STATUS_OK;
    uint32_t * file_handle;
    MDM_TNL_UPDATE_STRUCT     index_table_data;
    MDM_TNL_UPDATE_STRUCT     update_index_table_data = {0};

    #if 0
    index_table_data.content_id         = 10;
    index_table_data.content_inst_id    = 10;
    index_table_data.download_url       = "http://10.201.76.151/Tulips.jpg";
    index_table_data.asset_size         = 0;
    index_table_data.status_flags       = 0;
    index_table_data.row_id             = 1;

    update_index_table_data.content_id      = 10;
    update_index_table_data.content_inst_id = 10;
    update_index_table_data.download_url    = "http://10.201.76.151/Tulips.jpg";
    update_index_table_data.asset_size      = 1024;
    update_index_table_data.status_flags    = 1;
    update_index_table_data.row_id          = 1;


        status = MDM_DB_Open_IndexFile(file_name,&file_handle);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    status = MDM_DB_BuildIndexFile(
                                    file_name,
                                    MDM_DB_NAME_THUMBNAIL,
                                    API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    status = MDM_DB_Insert_IndexFile(file_handle,
                                     MDM_DB_NAME_THUMBNAIL,
                                     API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                                 &index_table_data);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    status = MDM_DB_Update_data(
                                file_handle,
                                MDM_DB_NAME_THUMBNAIL,
                                API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                                &update_index_table_data,
                                NULL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    status = MDM_DB_Delete_database(file_handle,
                                    MDM_DB_NAME_THUMBNAIL,
                                    API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    if(NULL != file_handle)
    {
        status = MDM_DB_Close_IndexFile(file_handle);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);
    }
    #endif
}

/*****************************************************************************
 *  Function Name :
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
void TEST_MDM_DB_Delete_data(void)
{
    MDM_INT_STATUS          status = MDM_INT_STATUS_OK;
    uint32_t *              file_handle;
    const char              file_name[] = MDM_MOCK_TNL_INDEX_FILE;
    MDM_TNL_UPDATE_STRUCT             index_table_data;
    MDM_TNL_DB_DELETE_PARAM delete_info;
#if 0
    index_table_data.content_id         = 10;
    index_table_data.content_inst_id    = 10;
    index_table_data.download_url       = "http://10.201.76.151/Tulips.jpg";
    index_table_data.asset_size         = 0;
    index_table_data.status_flags       = 0;
    index_table_data.row_id             = 1;

    delete_info.content_id      = 10;
    delete_info.content_inst_id = 10;


    status = MDM_DB_Open_IndexFile(file_name,&file_handle);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    status = MDM_DB_BuildIndexFile(
                    file_name,
                    MDM_DB_NAME_THUMBNAIL,
                    API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    status = MDM_DB_Insert_IndexFile(file_handle,
                                 MDM_DB_NAME_THUMBNAIL,
                                 API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                                 &index_table_data);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    status = MDM_DB_Delete_data(file_handle,
                                    MDM_DB_NAME_THUMBNAIL,
                                    API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                                    &delete_info);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    status = MDM_DB_Delete_database(file_handle,
                                    MDM_DB_NAME_THUMBNAIL,
                                    API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    if(NULL != file_handle)
    {
        status = MDM_DB_Close_IndexFile(file_handle);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);
    }
    #endif
}


/******************************************************************************************************/
/*                      Config Index File Sqlite Query                                                */
/******************************************************************************************************/




/*****************************************************************************
 *  Function Name :
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
 void TEST_MDM_DB_Config_Query_IndexFile(void)
{
    MDM_INT_STATUS  status   = MDM_INT_STATUS_OK;
    const char      file_name[] = MDM_MOCK_TNL_CONFIG_INDEX_FILE;

  #if 0
  status = MDM_DB_Query_IndexFile(file_name);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);
        #endif
}

/*****************************************************************************
 *  Function Name :
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
void TEST_MDM_DB_Config_BuildIndexFile(void)
{
    MDM_INT_STATUS  status   = MDM_INT_STATUS_OK;
    uint32_t *      file_handle = NULL;
    const char      file_name[] = MDM_MOCK_TNL_CONFIG_INDEX_FILE;
#if 0
    status = MDM_DB_Open_IndexFile(file_name,&file_handle);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    status = MDM_DB_BuildIndexFile(
                        file_name,
                        MDM_DB_NAME_THUMBNAIL_CONFIG,
                        API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

   status = MDM_DB_Delete_database(
                        file_handle,
                        MDM_DB_NAME_THUMBNAIL_CONFIG,
                        API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
   CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    if(NULL != file_handle)
    {
        status = MDM_DB_Close_IndexFile(file_handle);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);
    }
    #endif
}


/*****************************************************************************
 *  Function Name :
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
void TEST_MDM_DB_Config_Open_IndexFile(void)
{
    MDM_INT_STATUS  status = MDM_INT_STATUS_OK;
    const char      file_name[] = MDM_MOCK_TNL_CONFIG_INDEX_FILE;
    uint32_t *      file_handle;
#if 0
    status = MDM_DB_Open_IndexFile(file_name, &file_handle);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    if(NULL != file_handle)
    {
        status = MDM_DB_Close_IndexFile(file_handle);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);
    }
    #endif
}

/*****************************************************************************
 *  Function Name :
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
void TEST_MDM_DB_Config_Close_IndexFile(void)
{
    MDM_INT_STATUS  status = MDM_INT_STATUS_OK;
    uint32_t *      file_handle;
    const char      file_name[] = MDM_MOCK_TNL_CONFIG_INDEX_FILE;
#if 0
    status = MDM_DB_Open_IndexFile(file_name, &file_handle);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    if(NULL != file_handle)
    {
        status = MDM_DB_Close_IndexFile(file_handle);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);
    }
    #endif
}

/*****************************************************************************
 *  Function Name :
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
void TEST_MDM_DB_Config_Delete_database(void)
{
    const char                  file_name[] = MDM_MOCK_TNL_CONFIG_INDEX_FILE;
    MDM_INT_STATUS              status = MDM_INT_STATUS_OK;
    uint32_t *                  file_handle;
    MDM_TNL_CONFIG_INDEX_FILE   cfg_index_table_data = {0};
#if 0
    cfg_index_table_data.schema_version     = 1;
    cfg_index_table_data.region_id          = 10;
    cfg_index_table_data.catalogue_id       = 20;
    cfg_index_table_data.no_of_images       = 10240;
    cfg_index_table_data.no_download_images = 10000;

    status = MDM_DB_Open_IndexFile(file_name,&file_handle);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    status = MDM_DB_BuildIndexFile(
                        file_name,
                        MDM_DB_NAME_THUMBNAIL_CONFIG,
                        API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    status = MDM_DB_Insert_IndexFile(file_handle,
                                     MDM_DB_NAME_THUMBNAIL_CONFIG,
                                     API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                                     &cfg_index_table_data);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    status = MDM_DB_Delete_database(file_handle,
                                    MDM_DB_NAME_THUMBNAIL_CONFIG,
                                    API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    if(NULL != file_handle)
    {
        status = MDM_DB_Close_IndexFile(file_handle);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);
    }
    #endif
}

/*****************************************************************************
 *  Function Name :
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
void TEST_MDM_DB_Config_Get_RowCount(void)
{
    const char                  file_name[] = MDM_MOCK_TNL_CONFIG_INDEX_FILE;
    MDM_INT_STATUS              status = MDM_INT_STATUS_OK;
    MDM_TNL_CONFIG_INDEX_FILE   cfg_index_table_data = {0};
    uint32_t *                  file_handle;
    uint32_t                    row_count;
    uint32_t                    status_flags = 0;
#if 0
    cfg_index_table_data.schema_version     = 1;
    cfg_index_table_data.region_id          = 10;
    cfg_index_table_data.catalogue_id       = 20;
    cfg_index_table_data.no_of_images       = 10240;
    cfg_index_table_data.no_download_images = 10000;

        status = MDM_DB_Open_IndexFile(file_name,&file_handle);
        if(MDM_INT_STATUS_OK != status)
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

        status = MDM_DB_BuildIndexFile(
                            file_name,
                            MDM_DB_NAME_THUMBNAIL_CONFIG,
                            API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

        status = MDM_DB_Insert_IndexFile(file_handle,
                                         MDM_DB_NAME_THUMBNAIL_CONFIG,
                                         API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                                         &cfg_index_table_data);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

        status = MDM_DB_Get_RowCount(
                                    (void *)file_name,
                                    MDM_DB_NAME_THUMBNAIL_CONFIG,
                                    API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                                    NULL,NULL,
                                    &row_count);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

        status = MDM_DB_Delete_database(file_handle,
                                        MDM_DB_NAME_THUMBNAIL_CONFIG,
                                        API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    if(NULL != file_handle)
    {
        status = MDM_DB_Close_IndexFile(file_handle);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);
    }
    #endif
}

/*****************************************************************************
 *  Function Name :
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
void TEST_MDM_DB_Config_Insert_IndexFile(void)
{
    MDM_INT_STATUS              status = MDM_INT_STATUS_OK;
    uint32_t *                  file_handle;
    const char                  file_name[] = MDM_MOCK_TNL_CONFIG_INDEX_FILE;
    MDM_TNL_CONFIG_INDEX_FILE   cfg_index_table_data = {0};
#if 0
    cfg_index_table_data.schema_version     = 1;
    cfg_index_table_data.region_id          = 10;
    cfg_index_table_data.catalogue_id       = 20;
    cfg_index_table_data.no_of_images       = 10240;
    cfg_index_table_data.no_download_images = 10000;

    status = MDM_DB_Open_IndexFile(file_name,&file_handle);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    status = MDM_DB_BuildIndexFile(
                        file_name,
                        MDM_DB_NAME_THUMBNAIL_CONFIG,
                        API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    status = MDM_DB_Insert_IndexFile(file_handle,
                                     MDM_DB_NAME_THUMBNAIL_CONFIG,
                                     API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                                     &  cfg_index_table_data);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    status = MDM_DB_Delete_database(file_handle,
                                    MDM_DB_NAME_THUMBNAIL_CONFIG,
                                    API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    if(NULL != file_handle)
    {
        status = MDM_DB_Close_IndexFile(file_handle);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);
    }
    #endif
}

/*****************************************************************************
 *  Function Name :
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
void TEST_MDM_DB_Config_Double_Insert_IndexFile(void)
{
    MDM_INT_STATUS              status = MDM_INT_STATUS_OK;
    uint32_t *                  file_handle;
    uint32_t                    row_count;
    const char                  file_name[] = MDM_MOCK_TNL_CONFIG_INDEX_FILE;
    MDM_TNL_CONFIG_INDEX_FILE   cfg_index_table_data = {0};
    MDM_TNL_CONFIG_INDEX_FILE   ret_cfg_index_table_data = {0};
#if 0
    cfg_index_table_data.schema_version     = 1;
    cfg_index_table_data.region_id          = 10;
    cfg_index_table_data.catalogue_id       = 20;
    cfg_index_table_data.no_of_images       = 10240;
    cfg_index_table_data.no_download_images = 10000;

    status = MDM_DB_Open_IndexFile(file_name,&file_handle);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    status = MDM_DB_BuildIndexFile(
                        file_name,
                        MDM_DB_NAME_THUMBNAIL_CONFIG,
                        API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    status = MDM_DB_Insert_IndexFile(file_handle,
                                     MDM_DB_NAME_THUMBNAIL_CONFIG,
                                     API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                                     &cfg_index_table_data);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    status = MDM_DB_Retrive_data(
                            file_handle,
                            MDM_DB_NAME_THUMBNAIL_CONFIG,
                            API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                            &ret_cfg_index_table_data,
                            NULL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    CU_ASSERT_EQUAL(ret_cfg_index_table_data.schema_version, 1);

    cfg_index_table_data.schema_version     = 4;
    cfg_index_table_data.region_id          = 10;
    cfg_index_table_data.catalogue_id       = 20;
    cfg_index_table_data.no_of_images       = 10240;
    cfg_index_table_data.no_download_images = 10000;

    status = MDM_DB_Insert_IndexFile(file_handle,
                                     MDM_DB_NAME_THUMBNAIL_CONFIG,
                                     API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                                     &cfg_index_table_data);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    status = MDM_DB_Get_RowCount(
                                (void *)file_name,
                                MDM_DB_NAME_THUMBNAIL_CONFIG,
                                API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                                NULL,NULL,
                                &row_count);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    CU_ASSERT_EQUAL(row_count, 1);

    status = MDM_DB_Retrive_data(
                            file_handle,
                            MDM_DB_NAME_THUMBNAIL_CONFIG,
                            API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                            &ret_cfg_index_table_data,
                            NULL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    CU_ASSERT_EQUAL(ret_cfg_index_table_data.schema_version, 4);


    status = MDM_DB_Delete_database(file_handle,
                                    MDM_DB_NAME_THUMBNAIL_CONFIG,
                                    API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    if(NULL != file_handle)
    {
        status = MDM_DB_Close_IndexFile(file_handle);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);
    }
    #endif
}


/*****************************************************************************
 *  Function Name :
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
void TEST_MDM_DB_Config_Retrive_data(void)
{
    MDM_INT_STATUS              status = MDM_INT_STATUS_OK;
    uint32_t *                  file_handle;
    const char                  file_name[] = MDM_MOCK_TNL_CONFIG_INDEX_FILE;
    MDM_TNL_CONFIG_INDEX_FILE   cfg_index_table_data = {0};
    MDM_TNL_CONFIG_INDEX_FILE   ret_cfg_index_table_data = {0};
#if 0
    cfg_index_table_data.schema_version     = 1;
    cfg_index_table_data.region_id          = 10;
    cfg_index_table_data.catalogue_id       = 20;
    cfg_index_table_data.no_of_images       = 10240;
    cfg_index_table_data.no_download_images = 10000;

    status = MDM_DB_Open_IndexFile(file_name,&file_handle);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    status = MDM_DB_BuildIndexFile(
                    file_name,
                    MDM_DB_NAME_THUMBNAIL_CONFIG,
                    API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    status = MDM_DB_Insert_IndexFile(file_handle,
                                 MDM_DB_NAME_THUMBNAIL_CONFIG,
                                 API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                                 &cfg_index_table_data);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    status = MDM_DB_Retrive_data(
                            file_handle,
                            MDM_DB_NAME_THUMBNAIL_CONFIG,
                            API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                            &ret_cfg_index_table_data,
                            NULL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    CU_ASSERT_EQUAL(ret_cfg_index_table_data.schema_version, 1);

    status = MDM_DB_Delete_database(file_handle,
                                    MDM_DB_NAME_THUMBNAIL_CONFIG,
                                    API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    if(NULL != file_handle)
    {
        status = MDM_DB_Close_IndexFile(file_handle);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);
    }
    #endif
}


/*****************************************************************************
 *  Function Name :
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
void TEST_MDM_DB_Config_Update_data(void)
{
    const char                  file_name[] = MDM_MOCK_TNL_CONFIG_INDEX_FILE;
    MDM_INT_STATUS              status = MDM_INT_STATUS_OK;
    uint32_t *                  file_handle;
    MDM_TNL_CONFIG_INDEX_FILE   cfg_index_table_data = {0};
    MDM_TNL_CONFIG_INDEX_FILE   ret_cfg_index_table_data = {0};
#if 0
    cfg_index_table_data.schema_version     = 1;
    cfg_index_table_data.region_id          = 10;
    cfg_index_table_data.catalogue_id       = 20;
    cfg_index_table_data.no_of_images       = 10240;
    cfg_index_table_data.no_download_images = 10000;

        status = MDM_DB_Open_IndexFile(file_name,&file_handle);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    status = MDM_DB_BuildIndexFile(
                                    file_name,
                                    MDM_DB_NAME_THUMBNAIL_CONFIG,
                                    API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    status = MDM_DB_Insert_IndexFile(file_handle,
                                     MDM_DB_NAME_THUMBNAIL_CONFIG,
                                     API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                                     &cfg_index_table_data);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    cfg_index_table_data.schema_version     = 4;
    cfg_index_table_data.region_id          = 10;
    cfg_index_table_data.catalogue_id       = 20;
    cfg_index_table_data.no_of_images       = 10240;
    cfg_index_table_data.no_download_images = 10000;

    status = MDM_DB_Retrive_data(
                            file_handle,
                            MDM_DB_NAME_THUMBNAIL_CONFIG,
                            API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                            &ret_cfg_index_table_data,
                            NULL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    CU_ASSERT_EQUAL(ret_cfg_index_table_data.schema_version, 1);

    status = MDM_DB_Update_data(
                                file_handle,
                                MDM_DB_NAME_THUMBNAIL_CONFIG,
                                API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                                &cfg_index_table_data,
                                NULL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    status = MDM_DB_Retrive_data(
                            file_handle,
                            MDM_DB_NAME_THUMBNAIL_CONFIG,
                            API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                            &ret_cfg_index_table_data,
                            NULL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    CU_ASSERT_EQUAL(ret_cfg_index_table_data.schema_version, 4);

    status = MDM_DB_Delete_database(file_handle,
                                    MDM_DB_NAME_THUMBNAIL_CONFIG,
                                    API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);


    if(NULL != file_handle)
    {
        status = MDM_DB_Close_IndexFile(file_handle);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);
    }
    #endif
}

/*****************************************************************************
 *  Function Name :
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
void TEST_MDM_DB_Config_Delete_data(void)
{
    MDM_INT_STATUS              status = MDM_INT_STATUS_OK;
    uint32_t *                  file_handle;
    const char                  file_name[] = MDM_MOCK_TNL_CONFIG_INDEX_FILE;
    MDM_TNL_CONFIG_INDEX_FILE   cfg_index_table_data = {0};
    MDM_TNL_CONFIG_INDEX_FILE   ret_cfg_index_table_data = {0};
#if 0
    cfg_index_table_data.schema_version     = 1;
    cfg_index_table_data.region_id          = 10;
    cfg_index_table_data.catalogue_id       = 20;
    cfg_index_table_data.no_of_images       = 10240;
    cfg_index_table_data.no_download_images = 10000;

    status = MDM_DB_Open_IndexFile(file_name,&file_handle);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    status = MDM_DB_BuildIndexFile(
                    file_name,
                    MDM_DB_NAME_THUMBNAIL_CONFIG,
                    API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    status = MDM_DB_Insert_IndexFile(file_handle,
                                 MDM_DB_NAME_THUMBNAIL_CONFIG,
                                 API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                                 &cfg_index_table_data);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    status = MDM_DB_Delete_data(file_handle,
                                    MDM_DB_NAME_THUMBNAIL_CONFIG,
                                    API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL,
                                    NULL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    status = MDM_DB_Delete_database(file_handle,
                                    MDM_DB_NAME_THUMBNAIL_CONFIG,
                                    API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL);
    CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);

    if(NULL != file_handle)
    {
        status = MDM_DB_Close_IndexFile(file_handle);
        CU_ASSERT_EQUAL(status, MDM_INT_STATUS_OK);
    }
#endif
}



