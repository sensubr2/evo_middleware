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
*  File Name            : mdm_mock_download.c
*  Author               : Mahind PG
*  Originated           : 25/12/11
*
*  Description          : This file has Mock data testing the Download.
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
#include "sqlite3.h"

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
#include "mdm_mock_download.h"

#define THUMBNAIL_PATH           "THUMBNAIL.db"
#define THUMBNAIL_DB_FILE_NAME   "THUMBNAIL.db"

int gfirst_row;
static int i_down = 0;

sqlite3 *db; //db is a pointer to the .db file

typedef struct _thumbnail_cache_update_t_
{
    char content_id[15];
    char content_inst_id[15];
    char current_url[40];
    char asset_size[30];
    char status_flag[20];
    char row_id[15];
}thumbnail_cache_update_t;

thumbnail_cache_update_t thumbnails[5];

extern char * Get_IP_Address(void);


void mdxcim_BuildIndexFile()
{
     open_db(THUMBNAIL_PATH);       //open file index_file.db
     create_db_thumbnail();         //create table index_file in index_file.db
}

void open_db(char *name)
{
     sqlite3_open(name, &db);

     if(db == 0)
     {
       printf("Could not open database.");
     }
}

void create_db_thumbnail(void)
{
     sql_stmt("create table Thumbnail( content_id INTEGER, "
                "content_inst_id INTEGER, download_url CHAR(255), asset_size INTEGER, "
                "status_flags INTEGER, row_id INTEGER, "
                "PRIMARY KEY (content_id, content_inst_id))");
}

void mdmxcim_insert_indexfile()
{
   insert_db();
}

void insert_db(void)
{
     long a = 10,index;
     char arr[100];

     sql_stmt("begin");

     for(index = 1; index <= 8; index++)
    {
        sprintf(arr,"insert into Thumbnail values (%u,%u,'http://%s/%d.jpg',0,0,%u)",a,a,Get_IP_Address(),index,index);
        sql_stmt(arr);
        a++;
    }

     sql_stmt("commit");
}

void sql_stmt(const char* stmt)
{
     char *errmsg;
     int   ret;

     MDM_DECLARE_FUNCTION("sql_stmt");
     MDM_LOG_FN_ENTRY();

     ret = sqlite3_exec(db, stmt, NULL, NULL, &errmsg);

     if(ret != SQLITE_OK)
     {
        printf("Error in statement: %s [%s].\n", stmt, errmsg);
        MDM_LOG_FATAL(("Error in statement: %s [%s].\n", stmt, errmsg));
     }
}

int select_callback_download(void *p_data, int num_fields, char **p_fields, char **p_col_names)
{

    int i,size;
    int j = 0;
    int *p_rn = (int*)p_data;


    if (gfirst_row)
    {
       gfirst_row = 0;

       for(i=0; i < num_fields-1; i++)
       {
         printf("%15s", p_col_names[i]);
       }
        printf("%45s",p_col_names[i]);

       printf("\n");

       for(i=0; i< (num_fields*15+30); i++)
       {
                printf("-");
       }

       printf("\n");
    }

    (*p_rn)++;

     if(i_down == 5)
    i_down = 0;

     memcpy(thumbnails[i_down].content_id,*p_fields,strlen(*p_fields));
     printf("%15s",thumbnails[i_down].content_id);

      *p_fields++;
      memcpy(thumbnails[i_down].content_inst_id,*p_fields,strlen(*p_fields));
      printf("%15s",thumbnails[i_down].content_inst_id);

      *p_fields++;
      memcpy(thumbnails[i_down].current_url,*p_fields,strlen(*p_fields));
      printf("%15s",thumbnails[i_down].current_url);

      *p_fields++;
      memcpy(thumbnails[i_down].asset_size,*p_fields,strlen(*p_fields));
      printf("%45s",thumbnails[i_down].asset_size);

      *p_fields++;
      memcpy(thumbnails[i_down].status_flag,*p_fields,strlen(*p_fields));
      printf("%45s",thumbnails[i_down].status_flag);

      *p_fields++;
      memcpy(thumbnails[i_down].row_id,*p_fields,strlen(*p_fields));
      printf("%45s",thumbnails[i_down].row_id);

      i_down++;


      printf("\n");
      return 0;
}



void select_stmt(const char* stmt)
{
     char *errmsg;
     int   ret;
     int   nrecs = 0;

     gfirst_row = 1;

     ret = sqlite3_exec(db, stmt, select_callback_download, &nrecs, &errmsg);

     if(ret!=SQLITE_OK)
     {
        printf("Error in select statement %s [%s].\n", stmt, errmsg);
     }
}

#if 0
void MDM_Test_MDA_StartDownload(void)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    API_MDM_STATUS              return_status = API_MDM_STATUS_OK;
    char*                       open_mode = "w";
    long                        size = 70;
    OBJ_TAG                     object_tag = 0;
    MDM_RETRIEVAL_SOURCE_CONFIG source_type;
    uint32_t                    event_received;
    MDM_PL_EV_TOC_COMPLETE      pl_toc_complete = {0};


    int i1,bb = 0;
    char ad[80];
    int j,z;
    char *name,*ppt;
    char up[120] = {};

    MDM_DECLARE_FUNCTION("MDM_Test_MDA_StartDownload");
    MDM_LOG_FN_ENTRY();


    mdxcim_BuildIndexFile();
    mdmxcim_insert_indexfile();

    if(SQLITE_OK != sqlite3_close(db))
    {
        MDM_LOG_FATAL(("sqlite3_close Failed"));
    }

    pl_toc_complete.asset_prop_type =
                API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    /* Post event to Control task to handle the this event */
    mdm_status = MDM_PostEventToMDM (
                            MDM_INT_EV_TOC_COMPLETE,
                            (void *)&pl_toc_complete,
                            sizeof(MDM_PL_EV_TOC_COMPLETE));
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    return_status = SEM_LOCK(5000);
    CU_ASSERT_EQUAL(return_status, API_MDM_STATUS_OK);

    MDM_Get_Updated_Event(&event_received);
    CU_ASSERT_EQUAL(event_received, MDM_INT_EV_TOC_DOWNLOAD_COMPLETE);
}
#endif /* #if 0 */


