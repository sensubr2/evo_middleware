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
*  File Name            : mdm_mock_ofs.c
*  Author               : Mahind PG
*  Originated           : 25/12/11
*
*  Description          : This file has mock for the OFS related queries.
*
*******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <curl/curl.h>
#include <nds/xstd.h>


#include "xtvtypes.h"
#include "x37_client.h"
#include "deviceman.h"
#include "x37_deviceman.h"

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

#include "sam.h"

/* MDM API Includes */
#include "apimdm.h"
#include "apitype.h"
#include "apiofs.h"
#include "apievent.h"

/* MDM External Includes */
#include "content_util.h"
#include "sam.h"

/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_log.h"
#include "apiofs.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_utils.h"
#include "mdm_interface.h"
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
#include "mdm_mock_download.h"

#include "mdm_test_internal.h"

#define MDM_MOCK_OFS_MAX_OPEN           200

#define MDM_MOCK_OFS_INVALID_OBJ_TAG    0

#define MDM_MOCK_OFS_INVALID_INDEX      0xFFFFFF

#define OFS_TAG_SIG                     (0x0F500000) /* or'd into object tags allocated by OFS */

OBJ_TAG     f_object_tag = 1;

static char file_name[50] = {0};
static char temp_file_name[30] = {0};

#ifdef MDM_MRDVR_ENALED
extern char g_string_cat[30];
extern MDM_INT_IMAGE_CATEGORY  g_image_category;
#else
char g_string_cat[30]={0};
MDM_INT_IMAGE_CATEGORY  g_image_category;
#endif

typedef struct payload_list_node{
          PL_OFS_OBJECT_ACQUIRED* objectAcquired;
          struct payload_list_node* next;
}payload_list_node;


typedef struct _OBJ_TAG_LIST_
{
    OBJ_TAG     object_tag;
    char *      obj_name;
    FILE *      file_pointer;
    bool        range_bytes_set;
	uint8_t     range_byte[40];
	uint32_t    range_low_byte;
	uint32_t    range_high_byte;
	//	OFSFNCLBK   OFSSendClientEvent;
}OBJ_TAG_LIST;


static OBJ_TAG_LIST *       f_obj_tag_list      = NULL;

static  payload_list_node* pHead                = NULL;

OFSFNCLBK                   open_fun_callback   = NULL;


char* SeekAndReadFile(char *name, ULONG seek_value,ULONG * bytes_read);

/*****************************************************************************
 *  Function Name : MDM_MOCK_Ofs_Init
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 *****************************************************************************/
void MDM_MOCK_Ofs_Init(void)
{

    printf("MDM_MOCK_Ofs_Init\n");

    f_obj_tag_list = (OBJ_TAG_LIST *)malloc(
                            sizeof(OBJ_TAG_LIST) *MDM_MOCK_OFS_MAX_OPEN);

    if(NULL == f_obj_tag_list)
    {
        printf("Memory allocation failed for f_obj_tag_list\n");
    }
    else
    {
        memset(f_obj_tag_list, 0, sizeof(OBJ_TAG_LIST) *MDM_MOCK_OFS_MAX_OPEN);
    }

}

int MDM_MOCK_OFS_GetFreeTagIndex(void)
{
    int index = 0;

    for(; index < MDM_MOCK_OFS_MAX_OPEN; index++)
    {
        if((OBJ_TAG)MDM_MOCK_OFS_INVALID_OBJ_TAG == f_obj_tag_list[index].object_tag)
        {
            return index;
        }
    }
    return MDM_MOCK_OFS_INVALID_INDEX;
}


void MDM_MOCK_OFS_FreeTagIndex(
                    OBJ_TAG     object_tag)
{
    int index = 0;

    for(; index < MDM_MOCK_OFS_MAX_OPEN; index++)
    {
        if(object_tag == f_obj_tag_list[index].object_tag)
        {
            f_obj_tag_list[index].object_tag = MDM_MOCK_OFS_INVALID_OBJ_TAG;

            free(f_obj_tag_list[index].obj_name);
            f_obj_tag_list[index].obj_name      = NULL;

            f_obj_tag_list[index].file_pointer  = NULL;

            return index;
        }
    }
}


int MDM_MOCK_OFS_GetTagIndex(
                    OBJ_TAG     object_tag)
{
    int index = 0;

    for(; index < MDM_MOCK_OFS_MAX_OPEN; index++)
    {
        if(object_tag == f_obj_tag_list[index].object_tag)
        {
            return index;
        }
    }

    return MDM_MOCK_OFS_INVALID_INDEX;
}


/****************************************************************************
 *
 *  Function Name : APIOfsObjectOpen
 *  Description   : Open an object for use. Ptr to object will be posted
 *                  back. If the operation completes successfully then either
 *                  an EV_OFS_OBJECT_ACQUIRED or EV_OFS_OBJECT_NOT_ACQUIRED
 *                  event will be posted on the application event queue.
 *
 *  Parameters    : object_name     The name of the object and its path
 *                  open_mode       "r" open existing
 *                                  "w" to create new
 *                  size            The size of the object
 *                                  (valid only if "w" open mode)
 *                  object_tag      (output) where to return the reference to
 *                                  the object
 *  Changes       :
 *  Returns       : STATUS          OK if successful
 *
 ******************************************************************************/
STATUS APIOfsObjectOpen(
                        const UBYTE *   object_name,
                        UBYTE  *        open_mode,
                        ULONG           size,
                        OBJ_TAG *       object_tag)
{
    STATUS  status = OK;
    int     free_index = 0;
    int     str_len = 0;
    FILE *  file_pointer = NULL;
    uint8_t filename[] = "./HDD/MEDIA";

    free_index = MDM_MOCK_OFS_GetFreeTagIndex();
    if(MDM_MOCK_OFS_INVALID_INDEX == free_index)
    {
        printf("APIOfsObjectOpen failed due to insufficient Indexes\n");
        return NOT_OK;
    }

    f_obj_tag_list[free_index].object_tag = f_object_tag;

    *object_tag = f_object_tag;

    f_object_tag++;

    if(!strncmp((const char *)object_name,(const char *)"bfs://",6))
    {
        printf("OPEN:BFS File Open Call\n");

        str_len = strlen(object_name+6+2); /* 2 for b: removal */

        f_obj_tag_list[free_index].obj_name = (char *)malloc(str_len+1);

        strcpy((char *)f_obj_tag_list[free_index].obj_name,(char *)(object_name+8));

        printf("file_name: %s\n",f_obj_tag_list[free_index].obj_name);

        if ((file_pointer = fopen(f_obj_tag_list[free_index].obj_name, open_mode)) == NULL)
        {
            printf("OPEN:File Open failed for file_name: %s\n",
                        f_obj_tag_list[free_index].obj_name);
            return NOT_OK;
        }

        f_obj_tag_list[free_index].file_pointer = file_pointer;

    }

    else if(!strncmp((const char *)object_name,(const char *)"hdd://",6))
    {
        str_len = strlen(object_name+13); /* Remove hdd://MDMTN\ */

        f_obj_tag_list[free_index].obj_name = (char *)malloc(str_len+1+6); /* 18 for "./HDD/" string */

        sprintf(f_obj_tag_list[free_index].obj_name,"./HDD/%s",object_name+12);

        printf("OPEN:file_name:%s open_mode:%s object_name:%s\n",f_obj_tag_list[free_index].obj_name, open_mode,object_name);

        if ((file_pointer = fopen(f_obj_tag_list[free_index].obj_name, open_mode)) == NULL)
        {
            printf("OPEN:File Open failed for file_name: %s\n",
                        f_obj_tag_list[free_index].obj_name);
            return NOT_OK;
        }

        printf("free_index:%x file_pointer:0x%X", free_index, file_pointer);
        OSTimeDly(2);

        f_obj_tag_list[free_index].file_pointer = file_pointer;
		printf("filename:%s f_obj_tag_list[free_index].obj_name:%s, 0x%X", filename, f_obj_tag_list[free_index].obj_name, f_obj_tag_list[free_index].file_pointer);
        OSTimeDly(2);
        if(strcmp(filename,f_obj_tag_list[free_index].obj_name) == 0)
        {
            *object_tag = OFS_TAG_SIG | (*object_tag);
            f_obj_tag_list[free_index].object_tag = *object_tag;
           // f_obj_tag_list[free_index].file_pointer = ;
            printf("SIG :0x%X\n",*object_tag);
        }
        else
        {
            printf("Non SIG :0x%X\n",*object_tag);
        }
    }
    else if(!strncmp((const char *)object_name,(const char *)"file://",7))
    {
        str_len = strlen(object_name+13); /* Remove hdd://MDMTN\ */

        f_obj_tag_list[free_index].obj_name = (char *)malloc(str_len+1+8); /* 18 for "./HDD/" string */

        sprintf(f_obj_tag_list[free_index].obj_name,"./Logos/%s",object_name+13);

        printf("OPEN:file_name:%s\n",f_obj_tag_list[free_index].obj_name);

        if ((file_pointer = fopen(f_obj_tag_list[free_index].obj_name, open_mode)) == NULL)
        {
            printf("OPEN:File Open failed for file_name: %s\n",
                        f_obj_tag_list[free_index].obj_name);
            return NOT_OK;
        }

        printf("free_index:%x file_pointer:0x%X", free_index, file_pointer);

        f_obj_tag_list[free_index].file_pointer = file_pointer;
    }
    else if(!strncmp((const char *)object_name,(const char *)"ffs://",6))
    {
        printf("OPEN:BFS File Open Call\n");

        str_len = strlen(object_name+12);

        f_obj_tag_list[free_index].obj_name = (char *)malloc(str_len+1+ 6);

        sprintf((char *)f_obj_tag_list[free_index].obj_name,"./HDD/%s", (char *)(object_name+12));

        printf("file_name: %s\n",f_obj_tag_list[free_index].obj_name);

        if ((file_pointer = fopen(f_obj_tag_list[free_index].obj_name, open_mode)) == NULL)
        {
            printf("OPEN:File Open failed for file_name: %s\n",
                        f_obj_tag_list[free_index].obj_name);
            return NOT_OK;
        }

        f_obj_tag_list[free_index].file_pointer = file_pointer;
    }
    else
    {
        printf("OPEN:ERROR: Invalid File System\n");
    }

    return (status);
}


/****************************************************************************
 *
 *  Function Name : APIOfsObjectOpenEx
 *  Description   : Open an object for use. If the operation completes successfully
 *                  then either an EV_OFS_OBJECT_ACQUIRED or EV_OFS_OBJECT_NOT_ACQUIRED
 *                  event will be posted on the application event queue.
 *
 *  Parameters    : object_name     The name of the object and its path
 *                  open_mode       "r" open existing
 *                                  "w" to create new
 *                  size            The size of the object
 *                                  (valid only if "w" open mode)
 *                  object_tag
 *                  OFSFNCLBK       OFSSendClientEvent
 *  Changes       :
 *  Returns       : STATUS          OK if successful
 *
 ******************************************************************************/
STATUS APIOfsObjectOpenEx (
                       const UBYTE *    object_name,
                       UBYTE *          open_mode,
                       ULONG            size,
                       OBJ_TAG          object_tag,
                       OFSFNCLBK        OFSSendClientEvent)
{
    STATUS                      status = OK;
    CURL *                      curl_handle;
    static const char *         headerfilename = "head.txt";
    FILE *                      headerfile;
    char *                      image;
    char                        bodyfilename[50] = {0};
    FILE *                      bodyfile;
    PL_OFS_OBJECT_ACQUIRED*     pl_obj_acquried = NULL;
    PL_OFS_OBJECT_NOT_ACQUIRED  pl_obj_not_acuqired = {0};
    PL_OFS_OBJ_RESPONSE_RECEIVED pl_chunk_resp_obj ={0};
    char *                      fileBuf;
    char *                      name,*obj_name;
    ULONG                       bytes_read,seek_val;
    CURLcode                    curl_return = CURLE_OK;
    int index;
    int str_length;
    do
    {
        index = MDM_MOCK_OFS_GetTagIndex(object_tag);
        if(MDM_MOCK_OFS_INVALID_INDEX == index)
        {
           printf("MDM_MOCK_OFS_GetTagIndex failed no onb taj matched\n");
           status = NOT_OK;
           break;
        }

        char* ppt = (char *)object_name;
        do
        {
            if (*ppt == '/')
            name = (char*)ppt;
        }while(*ppt++);

        name++;

        sprintf(bodyfilename,"./OFS_Images/%s", name);

        str_length = strlen(object_name);
        obj_name = malloc(str_length+1);

        strcpy(obj_name,object_name);

        if(strcmp(object_name,"http://127.0.0.1:8080/mediaInfo_7.json")==0)
        {
            strcat(obj_name,&g_string_cat);
        }
        printf("%d  range set:%d %s\n",__LINE__,f_obj_tag_list[index].range_bytes_set,obj_name);

        if (f_obj_tag_list[index].range_bytes_set == true)
        {
            sprintf(bodyfilename,"./Media_Files/%s", name);
            printf("%d AM here in media files %s\n",__LINE__,name);
            curl_return = CURLE_OK;
        }
        else
        {


        curl_global_init(CURL_GLOBAL_ALL);

        curl_handle = curl_easy_init();

        curl_return = curl_easy_setopt(curl_handle, 0x2712/*CURLOPT_URL*/, obj_name);
        if(CURLE_OK != curl_return)
        {
            printf("Http Request ERROR. Error: 0x%X\n", curl_return);
            break;
        }

        curl_return = curl_easy_setopt(curl_handle, 0x2B/*CURLOPT_NOPROGRESS*/, 1L);
        if(CURLE_OK != curl_return)
        {
            printf("Http Request ERROR. Error: 0x%X\n", curl_return);
            break;
        }

        if(f_obj_tag_list[index].range_bytes_set == true)
        {

        curl_return = curl_easy_setopt(curl_handle, CURLOPT_RANGE, &f_obj_tag_list[index].range_byte);
        if(CURLE_OK != curl_return)
        {
            printf("Http Request CURLOPT_RANGE. Error: 0x%X\n", curl_return);
            break;
        }
            }


        curl_return = curl_easy_setopt(curl_handle, 0x4E2B/*CURLOPT_WRITEFUNCTION*/, write_data);
        if(CURLE_OK != curl_return)
        {
            printf("Http Request ERROR. Error: 0x%X\n", curl_return);
            break;
        }

        headerfile = fopen(headerfilename,"w");
        if (headerfile == NULL)
        {
           curl_easy_cleanup(curl_handle);
           return -1;
        }
        bodyfile = fopen(bodyfilename,"w");
        if (bodyfile == NULL)
        {
           curl_easy_cleanup(curl_handle);
           return -1;
        }

        curl_return = curl_easy_setopt(curl_handle,   CURLOPT_WRITEHEADER, headerfile);
        if(CURLE_OK != curl_return)
        {
            printf("Http Request ERROR. Error: 0x%X\n", curl_return);
            break;
        }

        curl_return = curl_easy_setopt(curl_handle,  0x2711 /*CURLOPT_WRITEDATA*/, bodyfile);
        if(CURLE_OK != curl_return)
        {
            printf("Http Request ERROR. Error: 0x%X\n", curl_return);
            break;
        }

        curl_return = curl_easy_perform(curl_handle);
        if(CURLE_OK != curl_return)
        {
            printf("Http Request ERROR. Error: 0x%X\n", curl_return);
            break;
        }

        fclose(headerfile);

        fclose(bodyfile);

        fileBuf = ReadFile(bodyfilename,&bytes_read);

        printf("sizeof Buffer: %d bodyfilename: %s\n",bytes_read,bodyfilename);

        if(NULL != fileBuf)
        {
                     printf("APIOfsObjectOpenEx:object tag is %x\n",object_tag);
                     pl_obj_acquried = Add_to_List(object_tag,fileBuf,bytes_read);
        }
    }
    } while(false);

    if(OFSSendClientEvent)
    {
        usleep(10000);

        if(MDM_INT_IMAGE_RETRY == g_image_category)
        {
            pl_obj_not_acuqired.status      = ERR_OFS_OBJ_NOT_FOUND;
            pl_obj_not_acuqired.object_tag  = object_tag;

            OFSSendClientEvent(
                    EV_OFS_OBJECT_NOT_ACQUIRED,
                    (void*)&pl_obj_not_acuqired,
                    sizeof(pl_obj_not_acuqired));
        }
        else if(CURLE_OK == curl_return)
        {
            printf("%d  range set:%d\n",__LINE__,f_obj_tag_list[index].range_bytes_set);

            if (f_obj_tag_list[index].range_bytes_set == true)
            {
                printf("%d  range set:%d\n",__LINE__,f_obj_tag_list[index].range_bytes_set);
                //f_obj_tag_list[index].OFSFNCLBK =  OFSSendClientEvent;
                seek_val = f_obj_tag_list[index].range_low_byte;

                bytes_read = f_obj_tag_list[index].range_high_byte - f_obj_tag_list[index].range_low_byte;

                fileBuf = SeekAndReadFile(bodyfilename,seek_val,&bytes_read);

                printf("%dobject_tag:%d  sizeof Buffer: %d bodyfilename: %s buffadd:%x\n",
                            __LINE__,object_tag,bytes_read,bodyfilename,fileBuf);

                if (NULL != fileBuf)
                {
                    printf("APIOfsObjectOpenEx:object tag is %x\n",object_tag);
                    pl_obj_acquried = Add_to_List(object_tag,fileBuf,bytes_read);
                    pl_chunk_resp_obj.object_tag = object_tag;
                    OFSSendClientEvent(
                        EV_OFS_OBJ_RESPONSE_RECEIVED,
                        (void*)&pl_chunk_resp_obj,
                       sizeof(pl_chunk_resp_obj));
                }
                else
                {
                    pl_obj_not_acuqired.status      = ERR_OFS_OBJ_NOT_FOUND;
                              pl_obj_not_acuqired.object_tag  = object_tag;

                   OFSSendClientEvent(
                                      EV_OFS_OBJECT_NOT_ACQUIRED,
                                      (void*)&pl_obj_not_acuqired,
                                      sizeof(pl_obj_not_acuqired));

                }
            }
            else
            {
                OFSSendClientEvent(
                    EV_OFS_OBJECT_ACQUIRED,
                    (void*)pl_obj_acquried,
                       sizeof(pl_obj_acquried));
            }
        }
        else
        {
            pl_obj_not_acuqired.status      = ERR_OFS_OBJ_NOT_FOUND;
            pl_obj_not_acuqired.object_tag  = object_tag;

            OFSSendClientEvent(
                    EV_OFS_OBJECT_NOT_ACQUIRED,
                    (void*)&pl_obj_not_acuqired,
                    sizeof(pl_obj_not_acuqired));
        }
    }

    if (f_obj_tag_list[index].range_bytes_set != true)
    {
       curl_easy_cleanup(curl_handle);
    }

    return (status);
}


/****************************************************************************
 *
 *  Function Name : APIOfsObjectClose
 *  Description   : API interface to release an object
 *
 *  Parameters    : object_tag      A reference to the object
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsObjectClose (OBJ_TAG object_tag)
{
    STATUS status = OK;

    int index = 0;

    for(; index < MDM_MOCK_OFS_MAX_OPEN; index++)
    {
        if(object_tag == f_obj_tag_list[index].object_tag)
        {
            f_obj_tag_list[index].object_tag = MDM_MOCK_OFS_INVALID_OBJ_TAG;

            if(0 != fclose(f_obj_tag_list[index].file_pointer))
            {
                printf("ERROR: fclose Failed for filename: %s\n",
                            f_obj_tag_list[index].obj_name);
            }

            free(f_obj_tag_list[index].obj_name);
            f_obj_tag_list[index].obj_name      = NULL;

            f_obj_tag_list[index].file_pointer  = NULL;

        }
    }

    return (status);
}

/****************************************************************************
 *
 *  Function Name : APIOfsObjectRemove
 *  Description   : API interface to remove an object resident in file system
 *
 *  Parameters    :
 *                  object_name         The name of the object
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsObjectRemove (const UBYTE *object_name)
{
    int             str_len = 0;
    char *          temp_pfilePath = NULL;

    if(!strncmp((const char *)object_name,(const char *)"bfs://",6))
    {
        printf("BFS File Open Call\n");

        str_len = strlen(object_name+6+2); /* 2 for b: removal */

        temp_pfilePath = (char *)malloc(str_len+1);

        strcpy((char *)temp_pfilePath,(char *)(object_name+8));

        printf("file_name: %s\n",temp_pfilePath);

        if(remove(temp_pfilePath))
        {
            printf("Remove Failed for filename: %s\n",temp_pfilePath);
        }

    }

    else if(!strncmp((const char *)object_name,(const char *)"hdd://",6))
    {
        str_len = strlen(object_name+12); /* Remove hdd://MDMTN\ */

        temp_pfilePath = (char *)malloc(str_len+1+6); /* 18 for "./HDD/" string */

        sprintf(temp_pfilePath,"./HDD/%s",object_name+12);

        printf("remove hdd file_name:%s\n",temp_pfilePath);

        if(remove(temp_pfilePath))
        {
            printf("Remove Failed for filename: %s\n",temp_pfilePath);
        }

        free(temp_pfilePath);
        temp_pfilePath = NULL;
        /* remove bfs also */
        if(!strncmp((const char *)object_name,(const char *)"hdd://MDMCL",11))
        {
            /* remove bfs image information also */
            str_len = strlen(object_name+12) + strlen("./OFS_Images/")+ strlen(".jpg"); /* Remove hdd://MDMCL\\ */

            temp_pfilePath = (char *)malloc(str_len+1);

            sprintf(temp_pfilePath,"./OFS_Images/%s.jpg",object_name+12);

            printf("remove ram file_name:%s\n",temp_pfilePath);

            if(remove(temp_pfilePath))
        {
            printf("Remove Failed for filename: %s\n",temp_pfilePath);
        }
            free(temp_pfilePath);
            temp_pfilePath = NULL;
        }
    }
    else
    {
        printf("ERROR: Invalid File System\n");
    }

    return OK;
}

/****************************************************************************
 *
 *  Function Name : APIOfsObjectCloseEx
 *  Description   : API interface to release an object.
 *
 *  Parameters    : object_tag - Reference to the object.
 *                  OFSFNCLBK OFSSendClientEvent
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsObjectCloseEx (OBJ_TAG object_tag, OFSFNCLBK OFSSendClientEvent)
{
    STATUS status = OK;
    printf("entered APIOfsObjectCloseEx object tag %x \n",object_tag);
    RemoveFromList(object_tag);
    MDM_MOCK_OFS_FreeTagIndex(object_tag);

    return (status);
}

/******************************************************************************
 * Function: APIOfsObjectWriteData
 ******************************************************************************/
 /*!
 *
 * \brief      .This API is for writing data in an existing file.
 *              Obtains a file specified by the object_tag parameter, writes
 *              the block of data length (ULONG bytes_to_write) pointed by pbuffer
 *              to the current position in the file.
 *              In case of BFS:// or OFS:// schema the total bytes written successfully
 *              is returned as bytes_written (ULONG * bytes_written).
 *              If the sync_flag is true the synchronous write is done else it will be asynchronous.
 *
 *              NOTE: As of current implementation based on schema sync write is supported
 *              for BFS:// and FFS:// only; for schemas FILE://, DSMCC://, HTTP://, HTTPS://
 *              async write is supported.
 *
 * \param[in]  .   OBJ_TAG objtag       : obj tag of the file to be read from
 * \param[in]  .   UBYTE *pbuffer       : pointer to buffer to write data to.
 * \param[in]  .   ULONG numbytes       : number of bytes to write to buffer
 * \param[in]  .   BOOLEAN sync_flag    : Make the write synchronous/asynchronous
 * \param[out] .   ULONG *bytes_written : Will be updated with the number of
 *                                        successful written bytes.
 * \return     .   STATUS
 *
 ******************************************************************************/
STATUS APIOfsObjectWriteData (OBJ_TAG objtag,
                            const UBYTE *pbuffer,
                            ULONG bytes_to_write,
                            BOOLEAN sync_flag,
                            ULONG *bytes_written)
{
    STATUS  status = OK;
    FILE *  fp;
    int     write_index = 0;

    do
    {
        write_index = MDM_MOCK_OFS_GetTagIndex(objtag);
        if(MDM_MOCK_OFS_INVALID_INDEX == write_index)
        {
            printf("MDM_MOCK_OFS_GetTagIndex failed due to insufficient Indexes\n");
            status = NOT_OK;
            break;
        }

        *bytes_written = fwrite(
                        pbuffer,
                        1,
                        bytes_to_write,
                        f_obj_tag_list[write_index].file_pointer);

		printf("APIOfsObjectWriteData tag:%d :%d %d, 0x%X 0x%X\n",objtag,bytes_to_write, *bytes_written, pbuffer, f_obj_tag_list[write_index].file_pointer);

        if(*bytes_written != bytes_to_write)
        {
            printf("fwrite failed for file_name: %s\n",
            f_obj_tag_list[write_index].obj_name);
            status = NOT_OK;
            break;
        }
		fflush(f_obj_tag_list[write_index].file_pointer);

    } while(false);

    return (status);
}

/******************************************************************************
 * Function: APIOfsObjectReadData
 ******************************************************************************/
/*!
*
* \brief       This API is for reading file data. Obtains a file specified by
*              the object_tag parameter, reads an array of bytes_to_read
*              (ULONG * bytes_to_read) elements and stores them in the block
*              of memory specified by buffer.
*              In case of BFS:// or OFS:// schema the total bytes read successfully
*              is returned as bytes_read (ULONG * bytes_read).
*              If the sync_flag is true the synchronous read is done else it
*              will be asynchronous.
*
*              Note    As of current implementation based on schema sync read is
*              supported for BFS:// and FFS:// only; for schemas FILE://, DSMCC://,
*              HTTP://, HTTPS:// async read is supported.
*
* \param[in]  .        OBJ_TAG object_tag
* \param[in]  .        UBYTE  *buffer
* \param[in]  .        ULONG bytes_to_read
* \param[in ] .        BOOLEAN sync_flag
* \param[out] .        ULONG *bytes_read
*
* \return     .        OK      success
*                      ERROR   failure
*
******************************************************************************/
STATUS APIOfsReadObject(OBJ_TAG object_tag,
                        UBYTE *buffer,
                        ULONG bytes_to_read)

{

    STATUS  status = OK;
    FILE *  fp;
    int     index = 0;
    ULONG bytes_read;
	PL_OFS_CHUNK_ACQUIRED pl_chunk_obj= {0};
    do
    {
        index = MDM_MOCK_OFS_GetTagIndex(object_tag);
        if(MDM_MOCK_OFS_INVALID_INDEX == index)
        {
            printf("MDM_MOCK_OFS_GetTagIndex failed due to insufficient Indexes\n");
            status = NOT_OK;
            break;
        }

		if ( f_obj_tag_list[index].range_bytes_set == true)
		{
			printf("111MDM_MOCK_OFS_GetTagIndex failed due to insufficient Indexes\n");

			GetBufferFromList(object_tag,buffer);
			pl_chunk_obj.object_tag = object_tag;
			pl_chunk_obj.chunk_start_address = buffer;//DUMMY NOT USED IN OUR CODE
			pl_chunk_obj.chunk_size = bytes_to_read;//DUMMY NOT USED IN OUR CODE
			open_fun_callback(
					EV_OFS_CHUNK_ACQUIRED,
					(void*)&pl_chunk_obj,
					   sizeof(pl_chunk_obj));
		}
		else
		{
		 printf("fread 1 for file_name: %s, size %d %d, position %d\n",
									f_obj_tag_list[index].obj_name,
									bytes_read,
									bytes_to_read,
									ftell(f_obj_tag_list[index].file_pointer));
	        bytes_read = fread(
	                        buffer,
	                        1,
	                        bytes_to_read,
	                        f_obj_tag_list[index].file_pointer);

	        if(bytes_read != bytes_to_read)
	        {
	            printf("fread failed for file_name: %s, size %d %d, position %d\n",
									f_obj_tag_list[index].obj_name,
									bytes_read,
									bytes_to_read,
									ftell(f_obj_tag_list[index].file_pointer));
	            status = NOT_OK;
	            break;
	        }
		}
    } while(false);

    return (status);
}

/******************************************************************************
 * Function: APIOfsObjectReadData
 ******************************************************************************/
/*!
*
* \brief       This API is for reading file data. Obtains a file specified by
*              the object_tag parameter, reads an array of bytes_to_read
*              (ULONG * bytes_to_read) elements and stores them in the block
*              of memory specified by buffer.
*              In case of BFS:// or OFS:// schema the total bytes read successfully
*              is returned as bytes_read (ULONG * bytes_read).
*              If the sync_flag is true the synchronous read is done else it
*              will be asynchronous.
*
*              Note    As of current implementation based on schema sync read is
*              supported for BFS:// and FFS:// only; for schemas FILE://, DSMCC://,
*              HTTP://, HTTPS:// async read is supported.
*
* \param[in]  .        OBJ_TAG object_tag
* \param[in]  .        UBYTE  *buffer
* \param[in]  .        ULONG bytes_to_read
* \param[in ] .        BOOLEAN sync_flag
* \param[out] .        ULONG *bytes_read
*
* \return     .        OK      success
*                      ERROR   failure
*
******************************************************************************/
STATUS APIOfsObjectReadData(OBJ_TAG object_tag,
                        UBYTE *buffer,
                        ULONG bytes_to_read,
                        BOOLEAN sync_flag,
                        ULONG *bytes_read)
{

    STATUS  status = OK;
    FILE *  fp;
    int     write_index = 0;

    do
    {
        write_index = MDM_MOCK_OFS_GetTagIndex(object_tag);
        if(MDM_MOCK_OFS_INVALID_INDEX == write_index)
        {
            printf("MDM_MOCK_OFS_GetTagIndex failed due to insufficient Indexes\n");
            status = NOT_OK;
            break;
        }

        *bytes_read = fread(
                        buffer,
                        1,
                        bytes_to_read,
                        f_obj_tag_list[write_index].file_pointer);
        if(*bytes_read != bytes_to_read)
        {
            printf("fread failed for file_name: %s bytes_read:%d to_read:%d",
            f_obj_tag_list[write_index].obj_name,*bytes_read,bytes_to_read);
            status = NOT_OK;
            break;
        }

    } while(false);

    return (status);
}
/****************************************************************************
 *
 *  Function Name : APIOfsConfigReturnPathEx
 *  Description   : API interface to set the return path configuration
 *
 *  Parameters    : IP_NETWK_IFACE *netwk_if_config,
 *                  OFSFNCLBK OFSSendClientEvent
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsConfigReturnPathEx (
                IP_NETWK_IFACE *    netwk_if_config,
                OFSFNCLBK OFSSendClientEvent)
{
    STATUS status = OK;

        open_fun_callback = OFSSendClientEvent;

        return (status);
}


/******************************************************************************
 * Function: APIOfsCreateObjectTag
 ******************************************************************************/
 /*!
 *
 * \brief      .        This fn calls OFSCreateObjectTag() which validates the
 *                      client and creates object tag
 *
 * \param[in]  .        OFSFNCLBK OFSSendClientEvent
 *
 * \param[out] .        OBJ_TAG *p_object_tag
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS APIOfsCreateObjectTag (OBJ_TAG *p_object_tag, OFSFNCLBK OFSSendClientEvent )
{
    printf("entered APIOfsCreateObjectTag \n");

    int     free_index = 0;

    free_index = MDM_MOCK_OFS_GetFreeTagIndex();
    if(MDM_MOCK_OFS_INVALID_INDEX == free_index)
    {
        printf("APIOfsObjectOpen failed due to insufficient Indexes\n");
        return NOT_OK;
    }

    f_obj_tag_list[free_index].object_tag = f_object_tag;

    *p_object_tag = f_object_tag;

    f_object_tag++;

    printf("object tag is  %x\n",*p_object_tag);

    return OK;
}

/******************************************************************************
 * Function: APIOfsSetObjectProperty
 ******************************************************************************/
 /*!
 *
 * \brief      .        This fn calls OFSSetObjectProperty() which sets
 *                      object specific properties as passed by client.
 *
 * \param[in]  .        OBJ_TAG object_tag,
 *
 * \param[in]  .        OFS_OBJ_PROPERTY *obj_property
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS APIOfsSetObjectProperty(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property)
{
    STATUS status = OK;
    uint32_t index;
	char *ptr;
	char string_low_range[32]={0};
	char string_high_range[32]={0};
	uint32_t loop =0;

    do
    {
        index = MDM_MOCK_OFS_GetTagIndex(object_tag);
        if(MDM_MOCK_OFS_INVALID_INDEX == index)
        {
           printf("MDM_MOCK_OFS_GetTagIndex failed no onb taj matched\n");
           status = NOT_OK;
           break;
        }

        if (obj_property->type == OFS_HTTP_HEADER_ENTRY)
        {
        	strcpy(f_obj_tag_list[index].range_byte, obj_property->property.one_header_entry.value);
        	f_obj_tag_list[index].range_bytes_set = true;

        	ptr = obj_property->property.one_header_entry.value;

			ptr = ptr + 6; /*"bytes=" leads to 6 char.. jump to 6th char*/
			while(*ptr != '-'  )
			{
				string_low_range[loop++] = *ptr;
				ptr++;
			}

			loop = 0;
			f_obj_tag_list[index].range_low_byte = MDM_Utils_Atoi(&string_low_range);
			ptr++;

			while(*ptr != '\0')
			{
				string_high_range[loop++] = *ptr;
				ptr++;
			}
			f_obj_tag_list[index].range_high_byte = MDM_Utils_Atoi(&string_high_range);

    	}


    }while(false);
    return (status);
}


/******************************************************************************
 * Function: APIOfsGetObjectProperty
 ******************************************************************************/
 /*!
 *
 * \brief      .        This api calls OFSGetObjectProperty() which gets
 *                      object specific properties as requested by client.
 *
 * \param[in]  .        OBJ_TAG object_tag
 *
 * \param[in]  .        OFS_OBJ_PROPERTY *obj_property
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS APIOfsGetObjectProperty(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property)
{
    if (NULL != obj_property)
    {
        printf("obj_property.type is %d & object_tag %d \n",obj_property,object_tag);
        return OK;
    }
    else
    {
        return NOT_OK;
    }
}


/******************************************************************************
*
 *
 *  Function Name : APIOfsDirectoryAction
 *  Description   : This api is used to perform the following directory
operations
 *                  depending on the type of 'action' given as input.
 *
 *  Parameters    : INPUT: OFS_DIRECTORY_ACTION action: can be one of the
following:
 *                                CREATE_DIRECTORY
 *                                REMOVE_DIRECTORY
 *                                RENAME_DIRECTORY
 *                                CHANGE_DIRECTORY
 *
 *                       : OFS_DIRECTORY_PARAMS dir_params : Parameters for the
 *                           directory given as input that aid in performing
the
 *                           action
 *
 *
 *  Returns       : STATUS
 *

******************************************************************************/
STATUS APIOfsDirectoryAction(
                OFS_DIRECTORY_ACTION    action,
                OFS_DIRECTORY_PARAMS dir_params)
{
    uint8_t dir[30]={0};
    uint8_t * ptr;
    uint8_t updir[30]={0};

    if(CREATE_DIRECTORY == action)
    {

        if( 0 > strncmp((const char *)dir_params.create_dir.pdir_create_path,(const char *)"hdd://MDMTNL\\",14))
        {
            sprintf(dir,"mkdir ./HDD/%s",dir_params.create_dir.pdir_create_path+6);
            system(dir);
        }
        else if(!strncmp((const char *)dir_params.create_dir.pdir_create_path,(const char *)"hdd://MDMTNL\\",14))
        {
            //ptr = &dir_params.create_dir.pdir_create_path+14;
            sprintf(updir,"%s",dir_params.create_dir.pdir_create_path+13);
            sprintf(dir,"mkdir ./HDD/MDMTNL/%s",updir);
            system(dir);
        }
        else
        {
             system("mkdir HDD");
        }
    }
    else if(REMOVE_DIRECTORY == action)
    {
        system("rm -fr HDD");
    }
    else
    {
        printf("ERROR:Invalid Action\n");
        return NOT_OK;
    }

    return OK;
}


STATUS OfsCreateDirectory(UBYTE *pPath)
{
    uint8_t updir[30]={0};
    uint8_t dir[30]={0};

    system("mkdir HDD");

    if( 0 > strncmp((const char *)pPath,(const char *)"hdd://MDMTNL\\",14))
    {
        sprintf(dir,"mkdir ./HDD/%s",pPath+6);
        system(dir);
    }
    else if(!strncmp((const char *)pPath,(const char *)"hdd://MDMTNL\\",14))
    {
        //ptr = &dir_params.create_dir.pdir_create_path+14;
        sprintf(updir,"%s",pPath+13);
        sprintf(dir,"mkdir ./HDD/MDMTNL/%s",updir);
        system(dir);
    }
    else
    {
         system("mkdir HDD");
    }

    return OK;


}


STATUS OfsRemoveDirectory(UBYTE *pPath)
{

    system("rm -fr HDD");

    return OK;

}

/******************************************************************************
 * Function: APIOfsGetObjectAttributes
 ******************************************************************************/
 /*!
 *
 * \brief      .   This API is used to get the attributes of a file that is
 *                   stored in the file-system.
 *
 * \param[in]  .   UBYTE *pfilepath   : Absolute path of the file
 *
 * \param[in,out]  . OFS_OBJECT_ATTRIBUTES *pobjectattr
 *                                            :pointer to object that will be
 *                                             populated with the properties of
 *                                             the file
 *
 * \return     .     STATUS
 *
 ******************************************************************************/
STATUS APIOfsGetObjectAttributes (UBYTE *pfilepath, OFS_OBJECT_ATTRIBUTES *pobjectattr)
{
    FILE *          file;
    char *          buffer;
    unsigned long   fileLen;
    int             str_len = 0;
    char *          temp_pfilePath = NULL;

    if(!strncmp((const char *)pfilepath,(const char *)"bfs://",6))
    {
        printf("BFS File Open Call\n");

        str_len = strlen(pfilepath+6+2); /* 2 for b: removal */

        temp_pfilePath = (char *)malloc(str_len+1);

        strcpy((char *)temp_pfilePath,(char *)(pfilepath+8));

        printf("ATTR:file_name: %s\n",temp_pfilePath);

        if ((file = fopen(temp_pfilePath, "rb")) == NULL)
        {
            printf("ATTR:File Open failed for file_name: %s\n",
                        temp_pfilePath);
            return NOT_OK;
        }
    }
    else if(!strncmp((const char *)pfilepath,(const char *)"hdd://",6))
    {
        str_len = strlen(pfilepath+13); /* Remove hdd://MDMTN\ */

        temp_pfilePath = (char *)malloc(str_len+1+6); /* 18 for "./HDD/" string */

        sprintf(temp_pfilePath,"./HDD//%s",pfilepath+13);

        printf("ATTR:file_name: %s\n",temp_pfilePath);

        if ((file = fopen(temp_pfilePath, "rb")) == NULL)
        {
            printf("ATTR:File Open failed for file_name: %s\n",
                        temp_pfilePath);
            return NOT_OK;
        }
    }
    else if(!strncmp((const char *)pfilepath,(const char *)"file://",7))
    {
        str_len = strlen(pfilepath+13); /* Remove hdd://MDMTN\ */

        temp_pfilePath = (char *)malloc(str_len+1+8); /* 18 for "./HDD/" string */

        sprintf(temp_pfilePath,"./Logos/%s",pfilepath+13);

        printf("ATTR:file_name: %s\n",temp_pfilePath);

        if ((file = fopen(temp_pfilePath, "rb")) == NULL)
        {
            printf("ATTR:File Open failed for file_name: %s\n",
                        temp_pfilePath);
            return NOT_OK;
        }
    }
    else
    {
        printf("ERROR: Invalid File System\n");
        pobjectattr->object_size.data[0] = 0U;
        return NOT_OK;
    }

    fseek(file, 0, SEEK_END);
    fileLen=ftell(file);
    fseek(file, 0, SEEK_SET);
//    rewind (file);

    fclose(file);

    pobjectattr->object_size.data[0] = fileLen;

    printf("filelen: %d\n",fileLen);

    return OK;
}

/******************************************************************************
 * Function: APIOfsObjectSeek
 ******************************************************************************/
 /*!
 *
 * \brief      .   This API will reposition the read/write offset of the
 *                   open file associated with the file tag "objtag" to the argument
 *                   "poffset" according to the directive "whence". "poffset" can
 *                   denote either a positive or a negative value. The new offset
 *                   reached is returned in "poffset"
 *
 * \param[in]  .   OBJ_TAG objtag   : File referenced by the object tag
 *
 * \param[in]  .   OFS_SEEK_MODE whence : Origin from where the file position
 *                                          has to be set
 * \param[in,out]  . MW_LONG64 *poffset     :Allocated pointer with the offset that
 *                                          needs to be set is given as input. Returned
 *                                          with the new offset position reached in
 *                                           the file
 *
 * \return     .   STATUS
 *
 ******************************************************************************/
STATUS APIOfsObjectSeek (OBJ_TAG objtag, OFS_SEEK_MODE whence, MW_LONG64 *poffset)
{
    uint32_t index;

     index = MDM_MOCK_OFS_GetTagIndex(objtag);
    if(MDM_MOCK_OFS_INVALID_INDEX == index)
    {
        printf("MDM_MOCK_OFS_GetTagIndex failed due to insufficient Indexes\n");

    }
   //else if ((((ULONG)objtag & OFS_TAG_SIG) == OFS_TAG_SIG))
    {
        fseek(f_obj_tag_list[index].file_pointer, poffset->data[0], whence);
    }
	printf("fseek   for file_name: %x  position %d  tel:%d",
									   objtag ,
									   poffset->data[0],
									   ftell(f_obj_tag_list[index].file_pointer));
    return OK;
}

STATUS OfsSeekfsObject(OBJ_TAG objtag, OFS_SEEK_MODE whence, MW_LONG64 *poffset)
{
    uint32_t index;

        index = MDM_MOCK_OFS_GetTagIndex(objtag);
       if(MDM_MOCK_OFS_INVALID_INDEX == index)
       {
           printf("MDM_MOCK_OFS_GetTagIndex failed due to insufficient Indexes\n");

       }
      //else if ((((ULONG)objtag & OFS_TAG_SIG) == OFS_TAG_SIG))
       {
           fseek(f_obj_tag_list[index].file_pointer, poffset->data[0], whence);
       }
       printf("fseek   for file_name: %x  position %d  tel:%d",
                                          objtag ,
                                          poffset->data[0],
                                          ftell(f_obj_tag_list[index].file_pointer));
       return OK;



}

/******************************************************************************
 * Function:
 ******************************************************************************/
 /*!
 *
 * \brief      .
 *
 *
 * \param[in]  .
 *
 * \param[in]  .
 *
 * \return     .
 *
 *
 ******************************************************************************/
void RemoveFromList(OBJ_TAG object_tag)
{
    bool                node_found = false;
    payload_list_node * temp_node;
    payload_list_node * prev_node = NULL;

    printf("entered RemoveFromList %x \n",object_tag);

    if(pHead != NULL)
    {
        temp_node = pHead;

        while(temp_node != NULL)
        {
            if(temp_node->objectAcquired->object_tag == object_tag)
            {
                node_found = true;
                break;
            }
            prev_node = temp_node;
            temp_node = temp_node->next;
        }

        if((node_found) && (temp_node != NULL))
        {
            if(prev_node == NULL)
            {
                pHead = temp_node->next;
            }
            else
            {
                prev_node->next = temp_node->next;
            }
            free(temp_node->objectAcquired->obj_ptr);
            free(temp_node->objectAcquired);
            free(temp_node);
            printf("node freed \n");
        }
    }
    else
    {
       printf("removing node failed\n");
    }

}


void GetBufferFromList(OBJ_TAG object_tag,char * buffer)
{
    bool                node_found = false;
    payload_list_node * temp_node;
    payload_list_node * prev_node = NULL;
	int loop;
    printf("entered GETBUFFER %x \n",object_tag);

    if(pHead != NULL)
    {
        temp_node = pHead;

        while(temp_node != NULL)
        {
            if(temp_node->objectAcquired->object_tag == object_tag)
            {
                node_found = true;
				printf("GetBufferFromList: buff addr: %x \n", temp_node->objectAcquired->obj_ptr);

				memcpy(buffer,temp_node->objectAcquired->obj_ptr,temp_node->objectAcquired->object_size);
                break;
            }
            prev_node = temp_node;
            temp_node = temp_node->next;
        }

        if((node_found) && (temp_node != NULL))
        {
            if(prev_node == NULL)
            {
                pHead = temp_node->next;
            }
            else
            {
                prev_node->next = temp_node->next;
            }

            printf("node retrieve \n");
        }
    }
    else
    {
       printf("retrive  node failed\n");
    }

}

/******************************************************************************
 * Function:
 ******************************************************************************/
 /*!
 *
 * \brief      .
 *
 *
 * \param[in]  .
 *
 * \param[in]  .
 *
 * \return     .
 *
 *
 ******************************************************************************/
 char* ReadFile(char *name, ULONG * bytes_read)
{
    FILE *file;
    char *buffer;
    unsigned long fileLen;

    file = fopen(name, "rb");
    if (!file)
    {
        printf("Unable to open file %s \n", name);
        return;
    }

    fseek(file, 0, SEEK_END);
    fileLen=ftell(file);
    fseek(file, 0, SEEK_SET);
//    rewind (file);

    buffer=(char *)malloc(sizeof(char)*fileLen);
    if (!buffer)
    {
        printf("Memory error! \n");
        fclose(file);
        return;
    }

    *bytes_read = fread(buffer, 1,fileLen, file);
    fclose(file);

    printf("filelen: %d *bytes_read: %d\n",fileLen,*bytes_read);
    return buffer;
}


/******************************************************************************
 * Function:
 ******************************************************************************/
 /*!
 *
 * \brief      .
 *
 *
 * \param[in]  .
 *
 * \param[in]  .
 *
 * \return     .
 *
 *
 ******************************************************************************/
 char* SeekAndReadFile(char *name, ULONG seek_value,ULONG * bytes_read)
{
    FILE *file;
    char *buffer;
    unsigned long fileLen;
	int loop;
	int temp_bytes_read;

    file = fopen(name, "rb");
    if (!file)
    {
        printf("Unable to open file %s \n", name);
        return;
    }

    fseek(file, seek_value, SEEK_CUR);

    buffer=(char *)malloc(sizeof(char)* (*bytes_read));
    if (!buffer)
    {
        printf("Memory error! \n");
        fclose(file);
        return;
    }

    temp_bytes_read = fread(buffer, 1,*bytes_read, file);
    *bytes_read = temp_bytes_read;


    fclose(file);
    printf("filelen: %d *bytes_read: %d\n",temp_bytes_read,*bytes_read);
    return buffer;
}

/******************************************************************************
 * Function:
 ******************************************************************************/
 /*!
 *
 * \brief      .
 *
 *
 * \param[in]  .
 *
 * \param[in]  .
 *
 * \return     .
 *
 *
 ******************************************************************************/
int write_data(void *ptr, int size, int nmemb, void *stream)
{
  int written = fwrite(ptr, size, nmemb, (FILE *)stream);
  return written;
}

/******************************************************************************
 * Function:
 ******************************************************************************/
 /*!
 *
 * \brief      .
 *
 *
 * \param[in]  .
 *
 * \param[in]  .
 *
 * \return     .
 *
 *
 ******************************************************************************/
PL_OFS_OBJECT_ACQUIRED* Add_to_List(OBJ_TAG object_tag, char* buf, ULONG size)
{
    payload_list_node *tempNode;
    payload_list_node *newNode = NULL;
    newNode = (payload_list_node*)malloc(sizeof(payload_list_node));
    newNode->objectAcquired = (PL_OFS_OBJECT_ACQUIRED*)malloc(sizeof(PL_OFS_OBJECT_ACQUIRED));
    //newNode->objectAcquired->obj_ptr = (char*)malloc(sizeof(size));

    if(NULL!=buf)
    {
        newNode->objectAcquired->object_tag = object_tag;
        newNode->objectAcquired->object_size = size;
        //strncpy(newNode->objectAcquired->obj_ptr,buf,size);
        newNode->objectAcquired->obj_ptr = buf;
    }
    else
    {
       printf("Add_to_List:values passed are bad.. \n");
    }

    newNode->next = NULL;

    if(pHead == NULL)
    {
        pHead = newNode;
    }
    else
    {
        tempNode = pHead;
        while(tempNode->next != NULL)
        {
            tempNode = tempNode->next;
        }
        tempNode->next = newNode;
    }
    return (newNode->objectAcquired);
}


/******************************************************************************
 * Function:
 ******************************************************************************/
 /*!
 *
 * \brief      .
 *
 *
 * \param[in]  .
 *
 * \param[in]  .
 *
 * \return     .
 *
 *
 ******************************************************************************/
void MDM_MOCK_OFS_updateEthernetStatus(
                             MODEM_CONNECTION   modem_state)
{
    PL_OFS_COMM_LINK_STATUS    pl_ethernet_status = {0};

    pl_ethernet_status.conx_state = modem_state;

    if(open_fun_callback)
    {
        open_fun_callback(EV_OFS_COMM_LINK_STATUS,
                                    (void*)&pl_ethernet_status,
                                    sizeof(pl_ethernet_status));
    }
}


STATUS OFSOpen(const UBYTE *object_name, UBYTE *open_mode, ULONG object_size,
    OBJ_TAG *p_object_tag, OS_EVENT *client_ev_queue)

{
STATUS  status = OK;
int     free_index = 0;
int     str_len = 0;
FILE *  file_pointer = NULL;
int index =0 , *ptr;

free_index = MDM_MOCK_OFS_GetFreeTagIndex();
if(MDM_MOCK_OFS_INVALID_INDEX == free_index)
{
    printf("APIOfsObjectOpen failed due to insufficient Indexes\n");
    return NOT_OK;
}

f_obj_tag_list[free_index].object_tag = f_object_tag;

*p_object_tag = f_object_tag;

f_object_tag++;

if(!strncmp((const char *)object_name,(const char *)"bfs://",6))
{
    printf("OPEN:BFS File Open Call\n");

    str_len = strlen(object_name+6+2); /* 2 for b: removal */

    f_obj_tag_list[free_index].obj_name = (char *)malloc(str_len+1);

    strcpy((char *)f_obj_tag_list[free_index].obj_name,(char *)(object_name+8));

    printf("file_name: %s\n",f_obj_tag_list[free_index].obj_name);

    if ((file_pointer = fopen(f_obj_tag_list[free_index].obj_name, open_mode)) == NULL)
    {
        printf("OPEN:File Open failed for file_name: %s\n",
                    f_obj_tag_list[free_index].obj_name);
        return NOT_OK;
    }

    f_obj_tag_list[free_index].file_pointer = file_pointer;

}

else if(!strncmp((const char *)object_name,(const char *)"hdd://",6))
{
    str_len = strlen(object_name+12); /* Remove hdd://MDMTN\ */

    	if(!strcmp(object_name, "hdd://MDMCL"))
	{
    f_obj_tag_list[free_index].obj_name = (char *)malloc(str_len+1+13); /* 18 for "./HDD/" string */
	memset(f_obj_tag_list[free_index].obj_name,0,sizeof(str_len+1+13));
    sprintf(f_obj_tag_list[free_index].obj_name,"./HDD/MDMTNL/%s",object_name+13);

            ptr =   f_obj_tag_list[free_index].obj_name;

	while(*ptr != NULL)
	{
		printf("%c",f_obj_tag_list[free_index].obj_name[index]);
		if (f_obj_tag_list[free_index].obj_name[index]=='\\')
		{
			f_obj_tag_list[free_index].obj_name[index] ='/';
		}
		index++;
		ptr++;
	}
	}
	else
	{
	f_obj_tag_list[free_index].obj_name = (char *)malloc(str_len+1+6); /* 18 for "./HDD/" string */
    sprintf(f_obj_tag_list[free_index].obj_name,"./HDD/%s",object_name+12);
	}

    printf("OPEN:file_name:%s\n",f_obj_tag_list[free_index].obj_name);

    if ((file_pointer = fopen(f_obj_tag_list[free_index].obj_name, open_mode)) == NULL)
    {
        printf("OPEN:File Open failed for file_name: %s\n",
                    f_obj_tag_list[free_index].obj_name);
        return NOT_OK;
    }

    printf("free_index:%x file_pointer:0x%X", free_index, file_pointer);

    f_obj_tag_list[free_index].file_pointer = file_pointer;
}
else if(!strncmp((const char *)object_name,(const char *)"file://",7))
{
        str_len = strlen(object_name+12); /* Remove hdd://MDMTN\ */

    f_obj_tag_list[free_index].obj_name = (char *)malloc(str_len+1+8); /* 18 for "./HDD/" string */

    sprintf(f_obj_tag_list[free_index].obj_name,"./Logos/%s",object_name+13);

    printf("OPEN:file_name:%s\n",f_obj_tag_list[free_index].obj_name);

    if ((file_pointer = fopen(f_obj_tag_list[free_index].obj_name, open_mode)) == NULL)
    {
        printf("OPEN:File Open failed for file_name: %s\n",
                    f_obj_tag_list[free_index].obj_name);
        return NOT_OK;
    }

    printf("free_index:%x file_pointer:0x%X", free_index, file_pointer);

    f_obj_tag_list[free_index].file_pointer = file_pointer;
}
else
{
    printf("OPEN:ERROR: Invalid File System\n");
}

return (status);
}


STATUS OFSWrite (OBJ_TAG object_tag, void *buffer, ULONG bytes_to_write,
                            ULONG *bytes_written,
                            BOOLEAN sync_flag)
{
    STATUS  status = OK;
    FILE *  fp;
    int     write_index = 0;

    do
    {
        write_index = MDM_MOCK_OFS_GetTagIndex(object_tag);
        if(MDM_MOCK_OFS_INVALID_INDEX == write_index)
        {
            printf("MDM_MOCK_OFS_GetTagIndex failed due to insufficient Indexes\n");
            status = NOT_OK;
            break;
        }

        *bytes_written = fwrite(
                        buffer,
                        1,
                        bytes_to_write,
                        f_obj_tag_list[write_index].file_pointer);
        if(*bytes_written != bytes_to_write)
        {
            printf("fwrite failed for file_name: %s\n",
            f_obj_tag_list[write_index].obj_name);
            status = NOT_OK;
            break;
        }
		fflush(f_obj_tag_list[write_index].file_pointer);

    } while(false);

    return (status);
}

STATUS OFSClose (OBJ_TAG object_tag)
{
    STATUS status = OK;

    int index = 0;

    for(; index < MDM_MOCK_OFS_MAX_OPEN; index++)
    {
        if(object_tag == f_obj_tag_list[index].object_tag)
        {
            f_obj_tag_list[index].object_tag = MDM_MOCK_OFS_INVALID_OBJ_TAG;

            if(0 != fclose(f_obj_tag_list[index].file_pointer))
            {
                printf("ERROR: fclose Failed for filename: %s\n",
                            f_obj_tag_list[index].obj_name);
            }

            free(f_obj_tag_list[index].obj_name);
            f_obj_tag_list[index].obj_name      = NULL;

            f_obj_tag_list[index].file_pointer  = NULL;

        }
    }

    return (status);
}


STATUS OFSReadObject(OBJ_TAG object_tag, UBYTE* buffer, ULONG bytes_to_read, ULONG *length_sucessfully_read, BOOLEAN sync_flag)
{

    STATUS  status = OK;
    FILE *  fp;
    int     index = 0;
    ULONG bytes_read=0;
    PL_OFS_CHUNK_ACQUIRED pl_chunk_obj= {0};
    do
    {
        index = MDM_MOCK_OFS_GetTagIndex(object_tag);
        if(MDM_MOCK_OFS_INVALID_INDEX == index)
        {
            printf("MDM_MOCK_OFS_GetTagIndex failed due to insufficient Indexes\n");
            status = NOT_OK;
            break;
        }

        if ( f_obj_tag_list[index].range_bytes_set == true)
        {
            printf("111MDM_MOCK_OFS_GetTagIndex failed due to insufficient Indexes\n");

            GetBufferFromList(object_tag,buffer);
            pl_chunk_obj.object_tag = object_tag;
            pl_chunk_obj.chunk_start_address = buffer;//DUMMY NOT USED IN OUR CODE
            pl_chunk_obj.chunk_size = bytes_to_read;//DUMMY NOT USED IN OUR CODE
            open_fun_callback(
                    EV_OFS_CHUNK_ACQUIRED,
                    (void*)&pl_chunk_obj,
                       sizeof(pl_chunk_obj));
        }
        else
        {

            *length_sucessfully_read = fread(
                            buffer,
                            1,
                            bytes_to_read,
                            f_obj_tag_list[index].file_pointer);
            if(*length_sucessfully_read != bytes_to_read)
            {
                printf("fread failed for file_name: %s\n",
                f_obj_tag_list[index].obj_name);
                status = NOT_OK;
                break;
            }
            printf("fread 1 for file_name: %s, size %d %d, position %d\n",
                                       f_obj_tag_list[index].obj_name,
                                       *length_sucessfully_read,
                                       bytes_to_read,
                                       ftell(f_obj_tag_list[index].file_pointer));

        }
    } while(false);

    return (status);
}



STATUS OFSRemove (const UBYTE *object_name)
{
    int             str_len = 0,index=0;
    char *          temp_pfilePath = NULL,*ptr = NULL;

    if(!strncmp((const char *)object_name,(const char *)"bfs://",6))
    {
        printf("BFS File Open Call\n");

        str_len = strlen(object_name+6+2); /* 2 for b: removal */

        temp_pfilePath = (char *)malloc(str_len+1);

        strcpy((char *)temp_pfilePath,(char *)(object_name+8));

        printf("file_name: %s\n",temp_pfilePath);

        if(remove(temp_pfilePath))
        {
            printf("Remove Failed for filename: %s\n",temp_pfilePath);
        }

    }

    else if(!strncmp((const char *)object_name,(const char *)"hdd://",6))
    {
        if (!strncmp((const char *)object_name,(const char *)"hdd://MDMTNL",6))
        {
            str_len = strlen(object_name+13); /* Remove hdd://MDMTN\ */

            temp_pfilePath = (char *)malloc(str_len+1+13); /* 18 for "./HDD/" string */

            sprintf(temp_pfilePath,"./HDD/MDMTNL/%s",(object_name+13));

           printf("Remove for filename: %s\n",temp_pfilePath);

            if (strcmp(temp_pfilePath,"./HDD/MDMTNL/Mlist"))
                {

            ptr = temp_pfilePath;

            while(*ptr != NULL)
            {
                printf("%c",*ptr);
                if (*ptr == 92)
                {
                    *ptr ='/';
                }
                index++;
                ptr++;
            }
                }
           printf("Remove for filename: %s\n",temp_pfilePath);
            if(remove(temp_pfilePath))
            {
                printf("Remove Failed for filename: %s\n",temp_pfilePath);
            }

            free(temp_pfilePath);
            temp_pfilePath = NULL;

        }
        else
        {
            str_len = strlen(object_name+12); /* Remove hdd://MDMTN\ */

            temp_pfilePath = (char *)malloc(str_len+1+6); /* 18 for "./HDD/" string */

            sprintf(temp_pfilePath,"./HDD/%s",object_name+12);

            printf("remove hdd file_name:%s\n",temp_pfilePath);

            if(remove(temp_pfilePath))
            {
                printf("Remove Failed for filename: %s\n",temp_pfilePath);
            }

            free(temp_pfilePath);
            temp_pfilePath = NULL;
            /* remove bfs also */
            if(!strncmp((const char *)object_name,(const char *)"hdd://MDMCL",11))
            {
                /* remove bfs image information also */
                str_len = strlen(object_name+12) + strlen("./OFS_Images/")+ strlen(".jpg"); /* Remove hdd://MDMCL\\ */

                temp_pfilePath = (char *)malloc(str_len+1);

                sprintf(temp_pfilePath,"./OFS_Images/%s.jpg",object_name+12);

                printf("remove ram file_name:%s\n",temp_pfilePath);

                if(remove(temp_pfilePath))
                {
                    printf("Remove Failed for filename: %s\n",temp_pfilePath);
                }
                free(temp_pfilePath);
                temp_pfilePath = NULL;
            }
        }
    }
    else
    {
        printf("ERROR: Invalid File System\n");
    }

    return OK;
}
STATUS OfsGetQuotaObject(LONG sam_client_id, MW_LONG64 *size)
{
    return OK;
}

STATUS OfsGetQuotaUsedSizeObject(LONG sam_client_id, MW_LONG64 	*mw_quota_used_size)
{
    return OK;
}



/******************************************************************************
 * Function:
 ******************************************************************************/
 /*!
 *
 * \brief      .
 *
 *
 * \param[in]  .
 *
 * \param[in]  .
 *
 * \return     .
 *
 *
 ******************************************************************************/
PUBFUNC XSTATUS DEVICEMAN_SetClientPowerNeed(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
												   _in_ DEVICEMAN_DEVICE device,
												   _in_ XBOOL isPowerNeeded)
{
    return X_OK;
}

/******************************************************************************
 * Function:
 ******************************************************************************/
 /*!
 *
 * \brief      .
 *
 *
 * \param[in]  .
 *
 * \param[in]  .
 *
 * \return     .
 *
 *
 ******************************************************************************/
PUBFUNC XSTATUS XCLIENT_RegisterBroadcast(_in_ XUCHAR * client_name                                                 /* \XRPC IN SIZENULL SIZECONST(XCLIENT_MAX_NAME_LEN) */ ,
										_in_ XCLIENT_NOTIFY_TYPE notify_type,
										_in_ XCLIENT_notifyFUNC func                                             /* \XRPC CALLBACK(300) */)
{
    return X_OK;
}

/******************************************************************************
 * Function:
 ******************************************************************************/
 /*!
 *
 * \brief      .
 *
 *
 * \param[in]  .
 *
 * \param[in]  .
 *
 * \return     .
 *
 *
 ******************************************************************************/
PUBFUNC XSTATUS DEVICEMAN_RegisterClient(_in_ XCHAR * clientName                          /* \XRPC IN SIZENULL SIZECONST(256)*/ ,
                                         _in_ XULONG notifyDevices,
                                         _in_ DEVICEMAN_NOTIFY_CALLBACK notifyFunc        /* \XRPC CALLBACK(10) */ ,
                                         _in_ void * clientData                           /* \XRPC IN */ ,
                                         _out_ DEVICEMAN_CLIENT_HANDLE * phClient         /* \XRPC OUT */ )
{
    return X_OK;
}

/******************************************************************************
 * Function:
 ******************************************************************************/
 /*!
 *
 * \brief      .
 *
 *
 * \param[in]  .
 *
 * \param[in]  .
 *
 * \return     .
 *
 *
 ******************************************************************************/
PUBFUNC XSTATUS DEVICEMAN_SetClientPowerSave(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
                                                   _in_ DEVICEMAN_DEVICE device,
                                                   _in_ XBOOL isPowerSaving)
{
    return X_OK;
}


/******************************************************************************
 * Function:
 ******************************************************************************/
 /*!
 *
 * \brief      .
 *
 *
 * \param[in]  .
 *
 * \param[in]  .
 *
 * \return     .
 *
 *
 ******************************************************************************/
XSTATUS XDEVMAN_GetConnectedDevices(XDEVMAN_LOGICAL_DEVICE_TYPE deviceType,
									XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevices /* \XRPC OUT */,
									XUSHORT* pReturnedDevicesNum /* \XRPC OUT */)
{
    return X_OK;
}

/******************************************************************************
 * Function:
 ******************************************************************************/
 /*!
 *
 * \brief      .
 *
 *
 * \param[in]  .
 *
 * \param[in]  .
 *
 * \return     .
 *
 *
 ******************************************************************************/
XSTATUS XDEVMAN_GetDeviceInfo(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
							  XDEVMAN_LOGICAL_DEVICE_INFO* pDeviceInfo /* \XRPC OUT */)
{
    pDeviceInfo->nCapabilitiesFlags = XDEVMAN_LD_CAPABILITY_PVR;

    return X_OK;
}


STATUS APIOfsObjectOpenSync (const UBYTE *object_name, UBYTE *open_mode, UBYTE **file_base, ULONG *size, OBJ_TAG *object_tag)
{
    ULONG * bytes_read;
    UBYTE *file_base1;

#if 0
    static unsigned char file12[] = {
60,
63,120,109,108,32,118,101,114,115,105,111,110,61,34,49,46,
48,34,32,63,62,13,10,60,67,104,97,110,110,101,108,76,
111,103,111,77,97,112,112,105,110,103,32,120,109,108,110,115,
61,34,117,114,110,58,110,100,115,58,100,121,110,58,97,100,
115,58,99,104,97,110,110,101,108,76,111,103,111,34,32,118,
101,114,115,105,111,110,61,34,49,46,48,34,32,120,109,108,
110,115,58,120,115,100,61,34,104,116,116,112,58,47,47,119,
119,119,46,119,51,46,111,114,103,47,50,48,48,49,47,88,
77,76,83,99,104,101,109,97,34,62,13,10,60,67,104,97,
110,110,101,108,76,111,103,111,115,32,118,101,114,115,105,111,
110,61,34,49,34,62,13,10,32,32,60,99,104,97,110,110,
101,108,76,111,103,111,62,13,10,32,32,32,32,60,97,99,
116,105,118,97,116,105,111,110,68,97,116,101,84,105,109,101,
62,53,54,51,55,49,60,47,97,99,116,105,118,97,116,105,
111,110,68,97,116,101,84,105,109,101,62,13,10,32,32,32,
32,60,100,118,98,84,114,105,112,108,101,116,32,115,101,114,
118,105,99,101,73,100,61,34,57,48,34,32,116,115,73,100,
61,34,49,55,34,32,110,101,116,119,111,114,107,73,100,61,
34,56,54,34,47,62,13,10,9,60,83,116,97,116,105,99,
73,109,97,103,101,70,105,108,101,68,101,116,97,105,108,115,
84,121,112,101,62,13,10,32,32,32,32,32,32,60,115,111,
117,114,99,101,102,105,108,101,110,97,109,101,62,49,46,106,
112,103,60,47,115,111,117,114,99,101,102,105,108,101,110,97,
109,101,62,13,10,32,32,32,32,60,47,83,116,97,116,105,
99,73,109,97,103,101,70,105,108,101,68,101,116,97,105,108,
115,84,121,112,101,62,13,10,32,32,60,47,99,104,97,110,
110,101,108,76,111,103,111,62,13,10,32,32,60,99,104,97,
110,110,101,108,76,111,103,111,62,13,10,32,32,32,32,60,
97,99,116,105,118,97,116,105,111,110,68,97,116,101,84,105,
109,101,62,53,54,51,55,49,60,47,97,99,116,105,118,97,
116,105,111,110,68,97,116,101,84,105,109,101,62,13,10,32,
32,32,32,60,100,118,98,84,114,105,112,108,101,116,32,115,
101,114,118,105,99,101,73,100,61,34,57,49,34,32,116,115,
73,100,61,34,49,55,34,32,110,101,116,119,111,114,107,73,
100,61,34,56,54,34,47,62,13,10,9,60,83,116,97,116,
105,99,73,109,97,103,101,70,105,108,101,68,101,116,97,105,
108,115,84,121,112,101,62,13,10,32,32,32,32,32,32,60,
115,111,117,114,99,101,102,105,108,101,110,97,109,101,62,50,
46,106,112,103,60,47,115,111,117,114,99,101,102,105,108,101,
110,97,109,101,62,13,10,32,32,32,32,60,47,83,116,97,
116,105,99,73,109,97,103,101,70,105,108,101,68,101,116,97,
105,108,115,84,121,112,101,62,13,10,32,32,60,47,99,104,
97,110,110,101,108,76,111,103,111,62,13,10,60,47,67,104,
97,110,110,101,108,76,111,103,111,115,62,13,10,60,47,67,
104,97,110,110,101,108,76,111,103,111,77,97,112,112,105,110,
103,62,
};
#endif /* if 0 */



    if(!strcmp("file://channel_logo_sample.xml", object_name))
    {
        uint32_t loop_index;
#if 1
        *file_base  =  ReadFile("./channel_logo_sample.xml", &bytes_read);
        file_base1  = *file_base;
        *size       = bytes_read;

#if 0
printf("\n**************************************\n");
        for(loop_index = 0U; loop_index < bytes_read; ++loop_index )
        {
            printf("%d,", file_base1[loop_index]);
        }

    printf("\n**************************************\n");


printf("\n**************************************\n");
        for(loop_index = 0U; loop_index < bytes_read; ++loop_index )
        {
            printf("%c", file_base1[loop_index]);
        }

printf("\n**************************************\n");
#endif /* if 0 */


#else
        *file_base  = file12;
         *size      = sizeof(file12);
#endif /* if 0 */
        printf("file_name:channel_logo_sample file_base:%u size:%u", *file_base,*size);
    }
    return OK;
}


STATUS OfsRemoveDirectoryAsync(OFS_DIRECTORY_PARAMS * dir_params,void *DelDir_Clbk,void *payload)
{
   {
    int             str_len = 0;
    char *          temp_pfilePath = NULL;

    if(!strncmp((const char *)dir_params->remove_dir.pdir_delete_path,(const char *)"bfs://",6))
    {
        printf("BFS File Open Call\n");

        str_len = strlen(dir_params->remove_dir.pdir_delete_path+6+2); /* 2 for b: removal */

        temp_pfilePath = (char *)malloc(str_len+1);

        strcpy((char *)temp_pfilePath,(char *)(dir_params->remove_dir.pdir_delete_path+8));

        printf("file_name: %s\n",temp_pfilePath);

        if(remove(temp_pfilePath))
        {
            printf("Remove Failed for filename: %s\n",temp_pfilePath);
        }

    }

    else if(!strncmp((const char *)dir_params->remove_dir.pdir_delete_path,(const char *)"hdd://",6))
    {
        str_len = strlen(dir_params->remove_dir.pdir_delete_path+12); /* Remove hdd://MDMTN\ */

        temp_pfilePath = (char *)malloc(str_len+1+6); /* 18 for "./HDD/" string */

        sprintf(temp_pfilePath,"./HDD/%s",dir_params->remove_dir.pdir_delete_path+12);

        printf("remove hdd file_name:%s\n",temp_pfilePath);

        if(remove(temp_pfilePath))
        {
            printf("Remove Failed for filename: %s\n",temp_pfilePath);
        }

        free(temp_pfilePath);
        temp_pfilePath = NULL;
        /* remove bfs also */
        if(!strncmp((const char *)dir_params->remove_dir.pdir_delete_path,(const char *)"hdd://MDMCL",11))
        {
            /* remove bfs image information also */
            str_len = strlen(dir_params->remove_dir.pdir_delete_path+12) + strlen("./OFS_Images/")+ strlen(".jpg"); /* Remove hdd://MDMCL\\ */

            temp_pfilePath = (char *)malloc(str_len+1);

            sprintf(temp_pfilePath,"./OFS_Images/%s.jpg",dir_params->remove_dir.pdir_delete_path+12);

            printf("remove ram file_name:%s\n",temp_pfilePath);

            if(remove(temp_pfilePath))
        {
            printf("Remove Failed for filename: %s\n",temp_pfilePath);
        }
            free(temp_pfilePath);
            temp_pfilePath = NULL;
        }
    }
    else
    {
        printf("ERROR: Invalid File System\n");
    }

    return OK;
}
}

XINIT_COMMAND_FUNCS *command_function;

XSTATUS XINIT_RegisterCommandFuncs(_in_ XCHAR* clientName/* \XRPC IN */, _in_ XINIT_COMMAND_FUNCS command_funcs, _in_ XULONG user_data, _out_ XINIT_USER_HANDLE* phXinitUser/* \XRPC OUT */)
{

    XSTATUS return_status = NOT_OK;

    if(NULL == command_function)
    {
        if( MDM_INT_STATUS_OK == MDM_CTRL_AllocateMemory(sizeof(XINIT_COMMAND_FUNCS), (void**)&command_function))
        {
            return_status = OK;

            memcpy(command_function, &command_funcs, sizeof(XINIT_COMMAND_FUNCS));
            command_function->entering_mode_func(SYSTEM_MODE_FULL_PVR, NULL);
        }
    }

    return return_status;
}

XSTATUS XINIT_GetCurrentMode(_out_ XINIT_MODE_BITMASK *pMode /* \XRPC OUT */)
{
      *pMode = XINIT_MODE_FULL_PVR;
    return OK;

}

PUBFUNC XSTATUS DEVICEMAN_CommandStatusCallback(DEVICEMAN_CLIENT_HANDLE hClient,
												XUSHORT commandTag,
												DEVICEMAN_COMMAND_STATUS commandStatus)
{
    return OK;
}


/*******************************************************************************
 *
 *  Function Name : OfsRemoveDirectoryWithCallback
 *  Description   : Removes a directory (or dir tree)in the USB mass
 *                  storage device in the path provided as input.
 *                  The directory should not be in use.
 *                  If the directory contains subdirs, files etc. the entire tree
 *                  with all contents will be removed.
 *
 *  Parameters    :INPUT:
 *
 *                  UBYTE *pPath    : Absolute path of the directory
 *                                    to be removed.
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS OfsRemoveDirectoryWithCallback(UBYTE *object_name, void *pCallbackFn, void *payload)
{
    SAMRmDirPL temp_payload = {0};
    Sam_RmDirCb del_directory_cbk;

    system("rm -fr ./HDD/*");
    strcpy(temp_payload.dirPath,(object_name + 6));
    del_directory_cbk = pCallbackFn;

    del_directory_cbk(OK, &temp_payload);

    return OK;
}

