/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Resource pool module                                *
*  File Name           :  Respool.c                                           *
*  Author              :  Arunkumar C                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG Resource pool            *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.8  $$Author:   latishg  $$Date:   Nov 17 2006 18:26:02  $   *
*                                                                             *
******************************************************************************/

#include <string.h>

#ifdef FEATURE_GIRGIT_1_0

#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtvtypes.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "api_cmm.h"
#include "apievent.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apigui.h"
#include "apisienq.h"
#include "apidld.h"
#include "apimodem.h"
#include "apicagen.h"
#include "apicontext.h"
#include "locator.h"
#include "appmgr.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "streamstate.h"
#include "onsim.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "respool.h"
#include "clientdef.h"

/* For Logging */
#include "applog.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_RESPOOL_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* Macro to check if memory has been allocated for the global resource structure*/
#define IS_MEMORY_ALLOCATED_FOR_RESOURCE(X, Y, Z) (((((X)->res[Y-1].rdata) + Z) != NULL) ? TRUE : FALSE)

/*number of node between node for which APP_CACHE_FLAG bit set */

static ULONG f_imageCacheSize =0;

/*Start pointer of the image resource map*/
static IMAGE_RESOURCE_MAP_ENTRY  *f_imageResMap = NULL;

/*Start pointer of the screen resource map*/
static RESOURCE_MAP_ENTRY  *f_scrResMap = NULL;

/*Start pointer of the string resource map*/
static RESOURCE_MAP_ENTRY  *f_strResMap = NULL;

/*Start pointer of the animation scheme resource map*/
static RESOURCE_MAP_ENTRY  *f_schemeResMap = NULL;

/*Start pointer of the animation map*/
static ANIMATIONMAP_ENTRY  *f_animationMap = NULL;

/*Start pointer of the styles resource map*/
static RESOURCE_MAP_ENTRY  *f_stylesResMap = NULL;

static ULONG f_num_animation_maps = 0;


/*Start pointer of the image resource map*/
static IMAGE_RESOURCE_MAP_ENTRY  *f_adImageResMap = NULL;

/*Start pointer of the screen resource map*/
static RESOURCE_MAP_ENTRY  *f_adScrResMap = NULL;

/*Start pointer of the string resource map*/
static RESOURCE_MAP_ENTRY  *f_adStrResMap = NULL;

/*Start pointer of the animation scheme resource map*/
static RESOURCE_MAP_ENTRY  *f_adSchemeResMap = NULL;

/*Start pointer of the animation map*/
static ANIMATIONMAP_ENTRY  *f_adAnimationMap = NULL;

/*Start pointer of the styles resource map*/
static RESOURCE_MAP_ENTRY  *f_adStylesResMap = NULL;

static ULONG f_num_ad_animation_maps = 0;

#define GET_SCREN_RESOURCE_MAP(__X__)		(__X__ == RESOURCE_TYPE_AD) ? f_adScrResMap : f_scrResMap
#define GET_IMAGE_RESOURCE_MAP(__X__)		(__X__ == RESOURCE_TYPE_AD) ? f_adImageResMap : f_imageResMap
#define GET_STRINGS_RESOURCE_MAP(__X__)		(__X__ == RESOURCE_TYPE_AD) ? f_adStrResMap : f_strResMap
#define GET_ANIMATION_SCHEMES(__X__)			(__X__ == RESOURCE_TYPE_AD) ? f_adSchemeResMap : f_schemeResMap
#define GET_ANIMATION_MAP(__X__)				(__X__ == RESOURCE_TYPE_AD) ? f_adAnimationMap : f_animationMap
#define GET_STYLES_RESOURCE_MAP(__X__)  (__X__ == RESOURCE_TYPE_AD) ? f_adStylesResMap : f_stylesResMap

/*Link type for image resource, 1 indicates SD, 2 indicates HD*/
static UBYTE f_link_type;

/*Structure containing the link resource info present in the base file. Engine does not parse Graphics.
But, link information for Graphics also has to be maintainedin this structure, because DUIF calls
saveToPersistentStore() only once for Graphics and there is no other way for Engine to know if the
link file for Graphics is present than to update this variable when DUIF makes a loadFromNetwork()
for Graphics with link type as 1 or 2. For global cfg, the boolean variable link_file_present will
be FALSE, since Global cfg does not have link file*/
static LINK_RESOURCE_INFO  f_link_resource_info[NO_OF_RESOURCE][MAX_RESOLUTION];

/* Language Type for Strings */
static UBYTE f_StringLanguageType = 0;

/* Engine File list */
static ENG_FILE_LIST_ENTRY *f_eng_file_list = NULL;

/* Global resource */
static RESOURCE_POOL f_resource_pool[TOTAL_NUM_RES][MAX_RESOLUTION];

/*f_is_first_split_file is used to check if the file to be parsed is the first base or link file of the resource.
  This is done because split file info should be updated from the first resource file and
  should not be overridden from the other files. Note: we needs to MAX_RESOLUTION + 1 for BASE, SD and HD */
static BOOLEAN f_is_first_split_file[NUM_RES_PARSED_IN_ENGINE][MAX_RESOLUTION + 1];

/* DSMCC Url from which the DU or Theme is to be loaded. This is needed because DUIF calls load APIs
   only for the first base file in case of screens, images and strings and Engine has to internally load
   the base and link split files for these resources*/
static UBYTE f_dsmcc_url[MAX_DSMCC_URL_LEN];

/* Array to store dir path for FLASH / Persistentstore files */
static UBYTE f_resp_dir_url[MAX_RES_FILE_NAME_LEN];

/*Theme will not be stored in Flash.Still,we need to have the Theme global structure
  for Flash so that code maintainability becomes easier*/
static RESOURCE_POOL f_theme[TOTAL_NUM_RES][MAX_RESOLUTION];

/* Ad resource */
static RESOURCE_POOL f_ad[TOTAL_NUM_RES][MAX_RESOLUTION];

static ULONG f_num_images = 0;

/* static structure used in corefile handler to allocate the memory for base and linked files*/
static  USHORT f_load_count_res[NO_OF_RESOURCE];

static  BYTE  f_num_base_files_opened[NO_OF_RESOURCE];

static  BYTE  f_num_link_files_opened[NO_OF_RESOURCE][MAX_RESOLUTION];

/*Callback function to notify RP change */
static RPChangeCallback NotifyRPChangeHandler = NULL;

/*Static declaration section*/

/* check the file is belonging to engine */
static ENG_FILE_LIST_ENTRY*
COREFILE_EngineFileGetFileFromTag(_in_ OBJ_TAG object_tag);

/* Close the file and free the resource allocated for it */
static void
COREFILE_Close(_in_ ULONG file_tag);

/* Get the Flash File Handle for the file name passed as parameter */
static UBYTE*
COREFLASHFILE_FileHandle(_in_ UBYTE *resp_file_name, _out_ ULONG *resp_file_size);

/* Load the requested resource  */
static STATUS
loadFile(_in_ RESOURCE_POOL *resp, _in_ UBYTE resp_type, _in_ UBYTE resp_location, _in_ UBYTE *resp_data, _in_ ULONG resp_size, _in_ UBYTE link_type, _in_ BYTE split_count,  _in_ BYTE resp_action, _in_ BYTE girgit_action);

/* Parse the Resource Structure and Fill the Related Data Structure */
static STATUS
parseResource(_out_ RESOURCE_POOL *resp, _in_ UBYTE resp_type, _in_ UBYTE resp_location, _in_ UBYTE *resp_data, _in_ ULONG resp_size);

/* Parse the Image Structure and Create the Image Map */
/* Code support only image updates. Adding new images at runtime needs to be suported */
static STATUS
parseImageResource(_out_ RESOURCE_POOL *resp, _in_ UBYTE resp_location, _in_ UBYTE *resp_data, _in_ ULONG resp_size,_in_ UBYTE link_type, _in_ BYTE split_count,  _in_ BYTE resp_action, _in_ BYTE girgit_action);

/* Add Image Resource element to the map table */
static void
AddEntryToImageResMap(_in_ IMAGE_RESOURCE_MAP_ENTRY *resm_entry, _in_ IMAGE_RESOURCE_MAP_ENTRY **resm_head);

/*Functions common to strings and screens*/
static void
AddEntryToResMap(_in_ RESOURCE_MAP_ENTRY *resm_entry, _in_out_ RESOURCE_MAP_ENTRY **resm_head);

static void
UpdateResourceMap(_in_ RESOURCE_MAP_ENTRY *resm_entry, _in_out_ RESOURCE_MAP_ENTRY **resm_head);

static void
FreeResMap(_in_ UBYTE link_type, _in_out_ RESOURCE_MAP_ENTRY **resm_head);

static RESOURCE_MAP_ENTRY *
GetEntryFromResMap(_in_ ULONG resource_id, _in_ RESOURCE_MAP_ENTRY *resm_head);

static STATUS
getResDataFromId(_in_ ULONG res_id, _in_ RESOURCE_MAP_ENTRY *resm_head, _out_ UBYTE **res_data, _out_ ULONG *res_size);

/*Update the image resource map*/
static void
UpdateImageResourceMap(_in_ IMAGE_RESOURCE_MAP_ENTRY *resm_entry, _in_ IMAGE_RESOURCE_MAP_ENTRY **resm_head, _in_ ULONG serial_version);

/* Free the resource map */
static void
FreeImageResMap(_in_ UBYTE link_type, _in_ IMAGE_RESOURCE_MAP_ENTRY **resm_head);

/* Get Image Resource element from the map table */

static IMAGE_RESOURCE_MAP_ENTRY *
GetEntryFromImageResMap(_in_ ULONG resource_id, _in_ IMAGE_RESOURCE_MAP_ENTRY *resm_head);

/* get resource data type */
static STATUS
getResDataFromType(_in_ BYTE girgit_action, _in_ UBYTE resp_type, _in_ UBYTE resp_location, _out_ UBYTE **res_data, _out_ ULONG *res_size, _in_ UBYTE link_type);

/* get image data from the id*/
static STATUS
getImageResDataFromId(_in_ ULONG res_id, _out_ UBYTE **res_data, _out_ ULONG *res_size, _out_ UBYTE *res_cache, _in_ IMAGE_RESOURCE_MAP_ENTRY *resm_head,_in_ ULONG serial_version);

static void
FreeAllStrResMap(_in_ BYTE girgit_action);

/* String Resource Parser */
static STATUS
parseStringResource(_in_ RESOURCE_POOL *resp, _in_ UBYTE resp_location,
                    _in_ UBYTE *resp_data, _in_ ULONG resp_size, BOOLEAN update,_in_ UBYTE link_type, _in_ BYTE split_count,  _in_ BYTE resp_action, _in_ BYTE girgit_action);

/* Endian exchange code */
static void
ChangeEndian(ULONG *data);

/* Infrastructure callback function declaration for native layer */
static ResourcePoolEventHandler NotifyResPoolEventHandler;

/* Get the dsmcc url */
static STATUS
parseScreenResource(_out_ RESOURCE_POOL *resp, _in_ UBYTE resp_location, _in_ UBYTE *resp_data, _in_ ULONG resp_size,_in_ UBYTE link_type, _in_ BYTE split_count,  _in_ BYTE resp_action, _in_ BYTE girgit_action);

/* Open the file from DSMCC  */
static STATUS
COREFILE_Open(_in_ UBYTE *resp_file_name, _in_ COREFILE_Callback resp_file_handler, _in_ UBYTE resp_type,
              _in_ ULONG resp_listener_id, _in_ UBYTE link_type, _in_ BYTE girgit_action);

/* Callback Function to OFS Module */
static void
COREFILE_Handler(_in_ UBYTE resp_type, _in_ ULONG resp_listener_id, _in_ UBYTE *file_name, _in_ UBYTE resp_file_ret_code,
                 _in_ UBYTE *resp_file_data, _in_ ULONG resp_file_size,_in_ UBYTE link_type, _in_ BYTE girgit_action);

/*Load all split files of the resource*/
static STATUS loadResource(_in_ UBYTE resp_type, _in_ UBYTE link_type, _in_ UBYTE * resp_file_name, _in_ UBYTE resp_location,  _in_ BYTE resp_action, _in_ BYTE girgit_action);

/*Save the split files to FFS*/
STATUS saveSplitFiles(_in_ RESOURCE_POOL *resp, _in_ UBYTE resp_location);

/*Get info about split files from the binary*/
static STATUS populateSplitFileInfo(_out_ RESOURCE_POOL *resp, _in_ UBYTE *resp_data,  _in_ RESOURCE_HEADER *res_header, _in_ UBYTE resp_type, _in_ UBYTE resp_location,_in_ UBYTE link_type, _in_out_ USHORT *num_of_byte_to_skip, _in_ BYTE resp_action, _in_ BYTE girgit_action);

/*Allocate memory for split file structure*/
static STATUS allocateMemoryForResourceData(_in_ SPLIT_RESOURCE *split_res);

/*Update the name of the first base or link file.This will be used to store the names of the files requested for load by DUIF*/
static STATUS updateFirstFileName(_in_ SPLIT_RESOURCE *split_res, _in_ UBYTE *resp_file_name);

/*Free all the split file structures of the resource.This will be called in case of parse failure*/
static void freeResourceData(_in_ RESOURCE_POOL *resp, _in_ UBYTE resp_location);

static STATUS loadSplitFiles(_in_ RESOURCE_POOL *resp, _in_ UBYTE resp_type, _in_ UBYTE link_type, _in_ UBYTE resp_location, _in_ BYTE resp_action, _in_ BYTE girgit_action);

STATUS loadDSMCC(_in_ SPLIT_RESOURCE *split_res, _in_ UBYTE resp_type, _in_ UBYTE link_type, _in_ ULONG resp_listener_id, _in_ BYTE *num_files_opened, _in_ BYTE girgit_action);

static ULONG
GetLoadedResourceList(_in_ BYTE girgit_action, _in_ UBYTE resp_location, _in_ UBYTE link_type);

static void parseHeader(_out_ RESOURCE_HEADER *res_header, _in_ UBYTE *resp_data, _out_ USHORT *num_of_byte_to_skip);

/*Check the serialisation version of the file with the corresponding macro defined in respool.h*/
static BOOLEAN validateVersion(_in_ UBYTE resp_type,  _in_ RESOURCE_HEADER *res_header);

static void parseLinkInfo(_in_ UBYTE resp_type, _in_ RESOURCE_HEADER *res_header, _in_ UBYTE *resp_data, _in_ USHORT *num_of_byte_to_skip);

static void getFileNameFromUrl(_in_ UBYTE *url, _out_ UBYTE *file_name);

static void getResourceFileNames(RESOURCE_POOL *resp, UBYTE *file_name, BYTE *split_count, BYTE arr_index);

static void doResourceMapEntryFromGirgitAction(_in_ BYTE girgit_action, _in_ UBYTE resp_type, _in_out_ void *resm_head, _in_ BYTE resm_action);

static void getResourcePoolStructureFromGirgitAction(_in_ BYTE girgit_action, _in_ UBYTE resp_type, _in_ UBYTE link_type, _out_ RESOURCE_POOL **resp);

static void getSplitResourceStructureFromResLocation(_in_ RESOURCE_POOL *resp, _in_ UBYTE resp_location, _out_ SPLIT_RESOURCE **split_res);

static void ResetTempData(_in_ UBYTE resp_type);

static void ResetLinkData(_in_ UBYTE resp_type);

static void
getUrlFromString(_in_ UBYTE *url, _out_ UBYTE *resp_file_name);

/*Add new node to animation map table*/
static void
AddEntryToAnimationMap(_in_ BYTE girgit_action, _in_ ANIMATIONMAP_ENTRY *resm_entry, _in_ ANIMATIONMAP_ENTRY **resm_head);

/* Free the Aniamtion map */
static void
FreeAnimationMap(_in_ BYTE girgit_action, _in_ UBYTE link_type, _in_ ANIMATIONMAP_ENTRY **resm_head);

/* get image data */
static STATUS
getAnimationMapDataFromId(_in_ BYTE girgit_action, _in_ ULONG res_id, _out_ UBYTE **res_data, _out_ ULONG *res_size,
                      _in_ ANIMATIONMAP_ENTRY *resm_head, _in_ ULONG serial_version);

static STATUS
parseAnimationScheme(_out_ RESOURCE_POOL *resp, _in_ UBYTE resp_location, _in_ UBYTE *resp_data, _in_ ULONG resp_size,_in_ UBYTE link_type, _in_ BYTE resp_action, _in_ BYTE girgit_action);

static STATUS
parseAnimationMap(_out_ RESOURCE_POOL *resp, _in_ UBYTE resp_location, _in_ UBYTE *resp_data, _in_ ULONG resp_size,_in_ UBYTE link_type, _in_ BYTE resp_action, _in_ BYTE girgit_action);

static STATUS parseStylesResource(_out_ RESOURCE_POOL *resp,
    _in_ UBYTE resp_location, _in_ UBYTE *resp_data, _in_ ULONG resp_size,
    _in_ UBYTE link_type, _in_ BYTE resp_action, _in_ BYTE girgit_action);

static BOOLEAN IsLinkResourceParsedInEngine(_in_ UBYTE resp_type);

static void getNumAnimationMapFromGirgitAction(_in_ BYTE girgit_action, _out_ ULONG **num_animation_maps);

static BOOLEAN IsParsingCompleted(_in_ UBYTE resp_type,_in_ BYTE girgit_action,_in_ USHORT num_files_parsed);

static void CloseOFSFile(_in_ UBYTE res_type, _in_ UBYTE link_type,_in_ BYTE girgit_action);

static STATUS LoadStringResource(_in_ BYTE girgit_action, _in_ UBYTE resp_location);

/*********************External Functions exposed*****************************/

void
ENGAPIResourcePoolRegisterResourcePoolEventHandler(_in_ ResourcePoolEventHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIResourcePoolRegisterResourcePoolEventHandler()"));
    EPGE_DBG(("ENGAPIResourcePoolRegisterResourcePoolEventHandler() handler =[0x%x]",handler));

    NotifyResPoolEventHandler = handler;

    EPGE_EXIT_DBG(("ENGAPIResourcePoolRegisterResourcePoolEventHandler()"));
}

STATUS ENGAPIResourcePoolLoadFLASHResource(_in_ UBYTE resp_type, _in_ UBYTE* resp_file_path,_in_ UBYTE link_type)
{
    STATUS         status = ERROR;
    RESOURCE_POOL  *resp  = NULL;
    UBYTE resp_file_name[MAX_RES_FILE_NAME_LEN] = {0};
    UBYTE temp_file_path[MAX_RES_FILE_NAME_LEN]  = {0};


    EPGE_ENTRY_DBG(("ENGAPIResourcePoolLoadFLASHResource()"));

    EPGE_DBG(("ENGAPIResourcePoolLoadFLASHResource() <input params> resp_type =[%u] resp_file_path=[%s] link_type=[%u]",
                    resp_type,
                    resp_file_path,
                    link_type));

	/*Clear the previous dir url*/
	memset(f_resp_dir_url, '\0', MAX_RES_FILE_NAME_LEN);

    /*When link file has to be loaded, add LINK_OFFSET to resp_type.This condition will be satisfied
    only for loading graphics link file*/
    if(link_type != LINK_TYPE_BASE && (resp_type == ID_GRAPHICS || resp_type == ID_URL ))
    {
        resp_type += LINK_OFFSET;
        EPGE_DBG(("ENGAPIResourcePoolLoadFLASHResource() <Resource type is changed to link resource type> resp_type =[%d]",resp_type));
    }

    getResourcePoolStructureFromGirgitAction(RESOURCE_TYPE_DU, resp_type, link_type, &resp);

    EPGE_DBG(("ENGAPIResourcePoolLoadFLASHResource() <out param of getResourcePoolStructureFromGirgitAction()> resp =[0x%x]",resp));
    /* On launching EPG after ITV transition and on selecting base theme from Themes menu,
    Engine should free the resource map and load the map on parsing the data present in the
    global resource structure, which was allocated on box bootup. */
    if(IS_MEMORY_ALLOCATED_FOR_RESOURCE(resp, FLASH, 0))
    {
        EPGE_DBG(("ENGAPIResourcePoolLoadFLASHResource() <Memory is ALLOCATED for the given resource map>"));

        /* Free the resource map*/
        EPGE_DBG(("ENGAPIResourcePoolLoadFLASHResource() <Freeing the resource map>"));
        status = loadSplitFiles(resp, resp_type, link_type, FLASH, RESPOOL_ACTION_FREE, RESOURCE_TYPE_DU);

        /* Create resource map from global resource data*/
        EPGE_DBG(("ENGAPIResourcePoolLoadFLASHResource() <Creating the resource map from golbal resource data>"));
        status |= loadSplitFiles(resp, resp_type, link_type, FLASH, RESPOOL_ACTION_RELOAD, RESOURCE_TYPE_DU);

        if(TRUE == IsLinkResourceParsedInEngine(resp_type))
        {
            if(status == OK && f_link_resource_info[resp_type-1][f_link_type - 1].link_present)
            {
                EPGE_DBG(("ENGAPIResourcePoolLoadFLASHResource() <Link file is PRESENT for given resource type>"));

                /* Free the link data */
                EPGE_DBG(("ENGAPIResourcePoolLoadFLASHResource() <Freeing the link resource data>"));
                getResourcePoolStructureFromGirgitAction(RESOURCE_TYPE_DU, resp_type+LINK_OFFSET, f_link_type, &resp);
                status = loadSplitFiles(resp, resp_type+LINK_OFFSET, f_link_resource_info[resp_type-1][f_link_type - 1].link_type, FLASH, RESPOOL_ACTION_FREE, RESOURCE_TYPE_DU);

                /*load the link data from global resource data*/
                EPGE_DBG(("ENGAPIResourcePoolLoadFLASHResource() <Creating the link resource map from golbal resource data>"));
                status |= loadSplitFiles(resp, resp_type+LINK_OFFSET, f_link_resource_info[resp_type-1][f_link_type - 1].link_type, FLASH, RESPOOL_ACTION_RELOAD, RESOURCE_TYPE_DU);
            }
            else
            {
                EPGE_DBG(("ENGAPIResourcePoolLoadFLASHResource() <Link file is NOT PRESENT for given resource type>"));
            }
            /* Reset the link resource info*/
            ResetLinkData(resp_type);
        }
    }
    /* On box bootup,memory would not have been allocated for the resource structures.
    In this case, load the resource from Flash and update the resource map and structures.*/
    else
    {
        EPGE_DBG(("ENGAPIResourcePoolLoadFLASHResource() <Memory is NOT ALLOCATED for the given resource map>"));

	 /* Deriving file name and file dir path from resp_file_path */
	 strncpy((char *)temp_file_path, (char *)resp_file_path, MAX_RES_FILE_NAME_LEN-1);
	 getUrlFromString(temp_file_path, f_resp_dir_url);
     	 getFileNameFromUrl(temp_file_path, resp_file_name);
 	 EPGE_DBG(("ENGAPIResourcePoolLoadFLASHResource() <Out param of getUrlFromString()> f_resp_dir_url[%s] \t resp_file_name[%s]", f_resp_dir_url,resp_file_name));

        /*Load the resource from Flahs*/
        EPGE_DBG(("ENGAPIResourcePoolLoadFLASHResource() <Loading the resource from Flash>"));
        status = loadResource(resp_type, link_type, resp_file_name, FLASH, RESPOOL_ACTION_LOAD, RESOURCE_TYPE_DU);
        /*Load the link file from Flash if the base file is parsed successfully and the resource type is
        images,screens or strings.*/
        if(TRUE == IsLinkResourceParsedInEngine(resp_type))
        {
            if(status == OK && f_link_resource_info[resp_type-1][f_link_type-1].link_present)
            {
                EPGE_DBG(("ENGAPIResourcePoolLoadFLASHResource() <Link file is PRESENT for given resource type>"));

                /*load the link data from Flash*/
                EPGE_DBG(("ENGAPIResourcePoolLoadFLASHResource() <Loading the link resource from Flash>"));
                status = loadResource(resp_type+LINK_OFFSET, f_link_resource_info[resp_type-1][f_link_type-1].link_type, f_link_resource_info[resp_type-1][f_link_type-1].link_file_name, FLASH, RESPOOL_ACTION_LOAD, RESOURCE_TYPE_DU);

            }
            else
            {
                EPGE_DBG(("ENGAPIResourcePoolLoadFLASHResource() <Link file is NOT PRESENT for given resource type>"));
            }
            /* Reset the link resource info*/
            ResetLinkData(resp_type);
        }
    }
    ResetTempData(resp_type);

    EPGE_DBG(("ENGAPIResourcePoolLoadFLASHResource: Return status =[%u]",status));
    EPGE_EXIT_DBG(("ENGAPIResourcePoolLoadFLASHResource()"));
    return status;
}

/*resp_location is not being used currently because code has been made generic to get the URL from resp_file_name and this URL
  can be used to request Core to open the subsequent resource files */
STATUS
ENGAPIResourcePoolLoadFromNetwork( _in_ BYTE girgit_action, _in_ UBYTE resp_location, _in_ UBYTE resp_type, _in_ _in_ UBYTE *resp_file_name,
                                   _in_ ULONG resp_listener_id, _in_ UBYTE link_type)
{
    STATUS status = ERROR;
    UBYTE url[MAX_DSMCC_URL_LEN]    = {0};

    EPGE_ENTRY_DBG(("ENGAPIResourcePoolLoadFromNetwork()"));

    EPGE_DBG(("ENGAPIResourcePoolLoadFromNetwork() <input params> girgit_action =[%d] resp_location=[%d]\n"
                    "resp_type=[%d] resp_file_name =[%s] resp_listener_id =[0x%x] link_type =[%d]",
                    girgit_action,
                    resp_location,
                    resp_type,
                    resp_file_name,
                    resp_listener_id,
                    link_type));

    /*Clear the previous dsmcc url*/
    if(TRUE == IsLinkResourceParsedInEngine(resp_type))
    {
        memset(f_dsmcc_url, '\0', MAX_DSMCC_URL_LEN);
    }
    /* Free the previous update*/
    EPGE_DBG(("ENGAPIResourcePoolLoadFromNetwork() <Freeing the previous chched update>"));
    status = ENGAPIResourcePoolFreeResourceCache(girgit_action, DSMCC, resp_type, link_type);

    if(link_type != LINK_TYPE_BASE && (resp_type == ID_GRAPHICS || resp_type == ID_URL))
    {
        /*Update link information for Graphics to be used in ENGAPIResourcePoolSaveToPersistentStore()*/
        f_link_resource_info[resp_type-1][link_type - 1].link_present = TRUE;
        resp_type += LINK_OFFSET;
        EPGE_DBG(("ENGAPIResourcePoolLoadFromNetwork() <Resource type is changed to link resource type> resp_type =[%d]",resp_type));

    }

    /* Request Core to open the resource file*/
    EPGE_DBG(("ENGAPIResourcePoolLoadFromNetwork() <Requesting Core to open the resource file>"));
    status = COREFILE_Open(resp_file_name, (COREFILE_Callback)COREFILE_Handler, resp_type, resp_listener_id,
                           link_type, girgit_action);
    /*Store the url in case of screens, images and strings*/
    if(status == OK && (TRUE == IsLinkResourceParsedInEngine(resp_type)))
    {
        strncpy((char *)url, (char *)resp_file_name, MAX_DSMCC_URL_LEN-1);
        getUrlFromString(url, f_dsmcc_url);
        EPGE_DBG(("ENGAPIResourcePoolLoadFromNetwork() <Out param of getUrlFromString()> f_dsmcc_url[%s]", f_dsmcc_url));
    }

    EPGE_DBG(("ENGAPIResourcePoolLoadFromNetwork() Return Status =[%u]",status));
    EPGE_EXIT_DBG(("ENGAPIResourcePoolLoadFromNetwork()"));
    return status;
}

STATUS ENGAPIResourcePoolGetResourceDataEx(_in_ RESOURCE_INFO *resource_info, _out_ RESOURCE_DATA_EX *res_data_ex)
{
    STATUS  status  = ERROR;
    RESOURCE_POOL       *resp               = NULL;
    UBYTE               res_cache           = 0;

    EPGE_ENTRY_DBG(("ENGAPIResourcePoolGetResourceDataEx()"));

    if ((NULL != resource_info) && (NULL != res_data_ex))
    {
        if (ID_IMAGES == resource_info->resp_type)
        {
            getResourcePoolStructureFromGirgitAction(resource_info->girgit_action,
                ID_IMAGES, resource_info->link_type, &resp);
            status = getImageResDataFromId(resource_info->res_id,
                        &res_data_ex->resource,  &res_data_ex->res_size,
                        &res_cache, GET_IMAGE_RESOURCE_MAP(resource_info->girgit_action),
                        resp->serial_version);

            res_data_ex->extra_info = res_cache;
        }
        else
        {
            status = ENGAPIResourcePoolGetResourceData(resource_info->girgit_action,
                        resource_info->resp_type,resource_info->resp_location, resource_info->res_id,
                        &res_data_ex->resource, &res_data_ex->res_size, resource_info->link_type);
        }
    }

    EPGE_EXIT_DBG(("ENGAPIResourcePoolGetResourceDataEx()"));
    return status;
}

/*Method to return the resource data for the resource id requested by DUIF.*/
STATUS
ENGAPIResourcePoolGetResourceData(_in_ BYTE girgit_action, _in_ UBYTE resp_type, _in_ UBYTE resp_location,
                                  _in_ ULONG res_id, _out_ UBYTE **res_data, _out_ ULONG *res_size, _in_ UBYTE link_type)
{
    RESOURCE_POOL       *resp               = NULL;
    STATUS              status              = ERROR;
    UBYTE               res_cache           = 0;

    /* For Images, screens and strings, resp_location is ignored as Engine is parsing these resources */
    EPGE_ENTRY_DBG(("ENGAPIResourcePoolGetResourceData()"));

    EPGE_DBG(("ENGAPIResourcePoolGetResourceData() <input params> girgit_action =[%d]\n"
                "resp_type=[%d] resp_location =[%d] res_id =[%d] link_type =[%d]",
                girgit_action, resp_type, resp_location, res_id, link_type));

    switch(resp_type)
    {
        case ID_SCREENS:
            status = getResDataFromId(res_id, GET_SCREN_RESOURCE_MAP(girgit_action), res_data, res_size);
            EPGE_DBG(("ENGAPIResourcePoolGetResourceData() <Out param of getResDataFromId()> res_size[%d]", *res_size));
            break;

        case ID_IMAGES:
            getResourcePoolStructureFromGirgitAction(girgit_action, ID_IMAGES, link_type, &resp);
            status = getImageResDataFromId(res_id, res_data, res_size, &res_cache, GET_IMAGE_RESOURCE_MAP(girgit_action), resp->serial_version);
            EPGE_DBG(("ENGAPIResourcePoolGetResourceData() <Out param of getImageResDataFromId()> res_size[%d]", *res_size));
            break;

        case ID_STRINGS:
            status = getResDataFromId(res_id, GET_STRINGS_RESOURCE_MAP(girgit_action), res_data, res_size);
            EPGE_DBG(("ENGAPIResourcePoolGetResourceData() <Out param of getResDataFromId()> res_size[%d]", *res_size));
            break;

        case ID_ANIMATION_SCHEMES:
            status = getResDataFromId(res_id, GET_ANIMATION_SCHEMES(girgit_action), res_data, res_size);
            EPGE_DBG(("ENGAPIResourcePoolGetResourceData() <Out param of getResDataFromId()> res_size[%d]", *res_size));
            break;

        case ID_ANIMATION_MAP:
            getResourcePoolStructureFromGirgitAction(girgit_action, ID_ANIMATION_MAP, link_type, &resp);
            status = getAnimationMapDataFromId(girgit_action, res_id, res_data, res_size, GET_ANIMATION_MAP(girgit_action), resp->serial_version);
            EPGE_DBG(("ENGAPIResourcePoolGetResourceData() <Out param of getResDataFromId()> res_size[%d]", *res_size));
            break;

        case ID_STYLES:
            status = getResDataFromId(res_id, GET_STYLES_RESOURCE_MAP(girgit_action), res_data, res_size);
            EPGE_DBG(("ENGAPIResourcePoolGetResourceData() <Out param of getResDataFromId()> res_size[%d]", *res_size));
            break;

        default:
            /* Girgit Action is required because Engine has to return the file data in case of
             * graphics and global cfg, and the file data for DU and Themes are stored in different
             * global structures, which can only be differentiated using girgit action.
             */
            resp_location = (resp_location == FLASH) ? FLASH : DSMCC;
            status = getResDataFromType(girgit_action, resp_type, resp_location, res_data, res_size, link_type);
            EPGE_DBG(("ENGAPIResourcePoolGetResourceData() <Out param of getResDataFromType()> res_size[%d]", *res_size));
            break;
    }

    EPGE_DBG(("ENGAPIResourcePoolGetResourceData() Return status =[%u]", status));
    EPGE_EXIT_DBG(("ENGAPIResourcePoolGetResourceDatas()"));
    return status;
}

/*Method to return the version of the resources files loaded*/
STATUS
ENGAPIResourcePoolGetResourceVersion(_in_ BYTE girgit_action, _in_ BYTE version_type, _in_ UBYTE resp_type, _out_ ULONG *resp_version)
{
    RESOURCE_POOL *resp = NULL;
    STATUS status = OK;

    EPGE_ENTRY_DBG(("ENGAPIResourcePoolGetResourceVersion()"));

    EPGE_DBG(("ENGAPIResourcePoolGetResourceVersion() <input params>\n"
                "girgit_action =[%d] version_type =[%d] resp_type =[%d]",
                girgit_action,
                version_type,
                resp_type ));

    if(resp_type > LINK_OFFSET)
    {
        EPGE_ERROR_DBG(("ENGAPIResourcePoolGetResourceVersion: resp_type is Invalid"));
    }

    /* Version will be there in base file only, so always pass link type as Base */
    getResourcePoolStructureFromGirgitAction(girgit_action, resp_type, LINK_TYPE_BASE, &resp);
    switch(version_type)
    {
        case SERIAL_VERSION:
            *resp_version = resp->serial_version;
            break;

        case FILE_VERSION:
            *resp_version = resp->file_version;
            break;

        default:
            EPGE_DBG(("getResourcePoolStructureFromGirgitAction() <INVALID Versioni Type>"));
            status = ERROR;
            break;
    }

    EPGE_EXIT_DBG(("ENGAPIResourcePoolGetResourceVersion()"));
    return status;
}

/*API to free the loaded resources. If the resources loaded from network are freed, the base
resources from Flash are loaded.
CAUTION: link_type argument to the API will be something other than LINK_TYPE_BASE only for Graphics.
This is because Engine frees both the base and link in case of screens, images and graphics. Also,
global cfg and cfg.bin do not have link file. */
STATUS ENGAPIResourcePoolFreeResourceCache(_in_ BYTE girgit_action, _in_ UBYTE resp_location, _in_ UBYTE resp_type, _in_ UBYTE link_type)
{
    STATUS          status  = OK;
    RESOURCE_POOL   *resp   = NULL;
    UBYTE         resolution_type = 0;
    BOOLEAN 	  link_resource_freed = FALSE;

    EPGE_ENTRY_DBG(("ENGAPIResourcePoolFreeResourceCache()"));

    EPGE_DBG(("ENGAPIResourcePoolFreeResourceCache() <input params>\n"
                "girgit_action =[%d] resp_location =[%d] resp_type =[%d] link_type=[%d]",
                girgit_action,
                resp_location,
                resp_type,
                link_type ));

    if(link_type != LINK_TYPE_BASE && (resp_type == ID_GRAPHICS || resp_type == ID_URL))
    {
        resp_type += LINK_OFFSET;
        EPGE_DBG(("ENGAPIResourcePoolFreeResourceCache() <Resource type is changed to link resource type> resp_type =[%d]",resp_type));
    }

    resp_location = (resp_location == FLASH) ? FLASH : DSMCC;
    getResourcePoolStructureFromGirgitAction(girgit_action, resp_type, link_type, &resp);

    /*If memory has been allocated for the resource,it has to be freed.*/
    if(IS_MEMORY_ALLOCATED_FOR_RESOURCE(resp, resp_location, 0))
    {
        EPGE_DBG(("ENGAPIResourcePoolFreeResourceCache() <Memory is ALLOCATED for the given resource map>"));

        /* If File url start with "File:\\" and girgit action was DU then memory was not
         * allocateed for resource pool and also OFS file was not closed
         * Close that OFS file now with file tag on free resource It is done
         * for VODSHOP's.
         */
        if (resp_location != FLASH && girgit_action == RESOURCE_TYPE_DU)
        {
            CloseOFSFile(resp_type,link_type,girgit_action);
        }
        status = loadSplitFiles(resp, resp_type, link_type, resp_location, RESPOOL_ACTION_FREE, girgit_action);
        freeResourceData(resp, resp_location);

        /*Free the link data in case of images,screens and strings only if memory has been allocated for link file.
        For example, in a DU,if base file is acquired from Core and memory has been allocated for it and link file
        is not acquired from Core, then free API is called for the resource. In this case, we should not try to free
        the link data. */

        if(TRUE == IsLinkResourceParsedInEngine(resp_type))
        {
            for(resolution_type = LINK_TYPE_SD ; resolution_type <= MAX_RESOLUTION ; resolution_type++)
            {
                getResourcePoolStructureFromGirgitAction(girgit_action, resp_type + LINK_OFFSET, resolution_type, &resp);
                if(IS_MEMORY_ALLOCATED_FOR_RESOURCE(resp, resp_location, 0))
                {
                    EPGE_DBG(("ENGAPIResourcePoolFreeResourceCache() <Freeing the link resource data>"));
                    status = loadSplitFiles(resp, resp_type + LINK_OFFSET, resolution_type, resp_location, RESPOOL_ACTION_FREE, girgit_action);
                    freeResourceData(resp ,resp_location);
                    if(resolution_type == f_link_type)
                    {
                         link_resource_freed = TRUE;
                    }
                }
            }
        }
        /*If resource freed is DSMCC then the BASE resource needs to be loaded OR
       	If resource freed is THEME from FLASH then BASE resource needs to be loaded
	*/
 	if((resp_location == DSMCC) || ((girgit_action == RESOURCE_TYPE_THEMES) && (resp_location == FLASH)))
        {
            EPGE_DBG(("ENGAPIResourcePoolFreeResourceCache() <DSMCC resource freed. Lode the FLASH (Base) resource>"));

            if(girgit_action == RESOURCE_TYPE_THEMES)
            {
                /*If a theme is freed, we need to get the global structure for DU, since
                base EPG info is a part of the global DU structure. The file data from this
                structure has to be loaded from Flash*/
                girgit_action = RESOURCE_TYPE_DU;
            }
            /*Get the global resource structure for DU*/
            getResourcePoolStructureFromGirgitAction(girgit_action, resp_type, link_type, &resp);
            /* Load the base EPG from Flash*/
            if(IS_MEMORY_ALLOCATED_FOR_RESOURCE(resp, FLASH, 0))
            {
                EPGE_DBG(("ENGAPIResourcePoolFreeResourceCache() <Memory is ALLOCATED for the given resource map>"));

                status = loadSplitFiles(resp, resp_type, link_type, FLASH, RESPOOL_ACTION_RELOAD, girgit_action);
                /* Load BASE link resource only if link resource freed already*/
                if((TRUE == IsLinkResourceParsedInEngine(resp_type)) && (TRUE == link_resource_freed))
                {
                    if(status == OK && f_link_resource_info[resp_type-1][f_link_type- 1].link_present)
                    {
                        getResourcePoolStructureFromGirgitAction(girgit_action, resp_type + LINK_OFFSET, f_link_type, &resp);
                        status = loadSplitFiles(resp, resp_type+LINK_OFFSET, f_link_resource_info[resp_type-1][f_link_type - 1].link_type, FLASH, RESPOOL_ACTION_RELOAD, girgit_action);
                    }
                }
                ResetLinkData(resp_type);
                ResetTempData(resp_type);
            }
            else
            {
                EPGE_DBG(("ENGAPIResourcePoolFreeResourceCache() <Memory is NOT ALLOCATED for the given resource map>"));
            }
        }
    }
    else
    {
        EPGE_DBG(("ENGAPIResourcePoolFreeResourceCache() <Memory is NOT ALLOCATED for the given resource map>"));
    }

    EPGE_DBG(("ENGAPIResourcePoolFreeResourceCache() Return status =[%u]", status));
    EPGE_EXIT_DBG(("ENGAPIResourcePoolFreeResourceCache()"));
    return status;
}

/*Check for loaded status of Each Resource pool*/
ULONG ENGAPIResourcePoolIsResourceLoaded(_in_ BYTE girgit_action, _in_ UBYTE resp_location, _in_ UBYTE link_type)
{
    ULONG loaded_resources_mask = 0;

    EPGE_ENTRY_DBG(("ENGAPIResourcePoolIsResourceLoaded()"));

    EPGE_DBG(("ENGAPIResourcePoolIsResourceLoaded() <input params>\n"
                "girgit_action =[%d] resp_location =[%d] link_type =[%d]",
                girgit_action,
                resp_location,
                link_type));

    if(link_type == LINK_TYPE_BASE)
    {
        loaded_resources_mask = GetLoadedResourceList(girgit_action, resp_location, link_type);
    }
    /*Since resource pool type for link = resource pool type for base + (LINK_OFFSET),
    right shift the loaded resources mask by LINK_OFFSET to convert all values to base.
    This is because DUIF is aware of only the base types.*/
    loaded_resources_mask |= ((GetLoadedResourceList(girgit_action, resp_location, f_link_type)) >> LINK_OFFSET);

    EPGE_DBG(("ENGAPIResourcePoolIsResourceLoaded() loaded_resources_mask =[%d]",loaded_resources_mask));
    EPGE_EXIT_DBG(("ENGAPIResourcePoolIsResourceLoaded()"));
    return loaded_resources_mask;
}

/*Getting the link type value from application and setting it to link resource type*/
void
ENGAPIResourcePoolSetLinkType(_in_ UBYTE link_type)
{
    EPGE_ENTRY_DBG(("ENGAPIResourcePoolSetLinkType()"));
    EPGE_DBG(("ENGAPIResourcePoolSetLinkType() <input params> link_type =[%d]", link_type));

    f_link_type = link_type;

    EPGE_EXIT_DBG(("ENGAPIResourcePoolSetLinkType()"));
}

STATUS
ENGAPIResourcePoolGetResourceDataOffset(_in_ BYTE girgit_action, _in_ UBYTE resp_type, _in_ UBYTE resp_location,
                                        _in_ ULONG res_id, _out_ UBYTE **res_data, _out_ ULONG *res_size, _in_ UBYTE link_type,
                                        _in_ ULONG offset, _in_ ULONG size)
{
    STATUS              status              = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIResourcePoolGetResourceDataOffset()"));

    EPGE_DBG(("ENGAPIResourcePoolGetResourceDataOffset() <input params>\n"
                "girgit_action =[%d] resp_type =[%d] resp_location =[%d]\n"
                "res_id =[%d] link_type =[%d] offset =[%d] size =[%d]",
                girgit_action, resp_type, resp_location, res_id, link_type, offset, size));

	EPGE_DBG(("ENGAPIResourcePoolGetResourceDataOffset() <Getting the resource data from type offset>"));
	status = ENGAPIResourcePoolGetResourceData(girgit_action, resp_type, resp_location, res_id,res_data, res_size, link_type);
	if((status == OK) && (offset < *res_size))
	{
		if(offset + size <= *res_size)
		{
		   *res_size = size ;
		}
		else if (offset + size > *res_size)
		{
		   *res_size = *res_size - offset;
		}
		EPGE_DBG(("ENGAPIResourcePoolGetResourceDataOffset() resource size = %d",*res_size));
		*res_data += offset;
	}
	else
	{
		status = ERROR;
	}

    EPGE_DBG(("ENGAPIResourcePoolGetResourceDataOffset() Return status =[%u]",status));
    EPGE_EXIT_DBG(("ENGAPIResourcePoolGetResourceDataOffset()"));
    return status;
}

/*Method to persist the dynamic update in Persistent store like FFS,Disk*/
BOOLEAN ENGAPIResourcePoolSaveToPersistentStore(_in_ BYTE girgit_action, _in_ UBYTE resp_location, _in_ UBYTE resp_type, _in_  UBYTE* resp_file_name, _in_ UBYTE link_type)
{
    STATUS      status          = ERROR;
    BOOLEAN     bResult         = FALSE;
    RESOURCE_POOL *resp         = NULL;
    UBYTE       resolution_type = 0;

    EPGE_ENTRY_DBG(("ENGAPIResourcePoolSaveToPersistentStore()"));
    EPGE_DBG(("ENGAPIResourcePoolSaveToPersistentStore() <input params> girgit_action =[%d]\n"
        " resp_location =[%d] resp_type =[%d] resp_file_name =[%s] link_type =[%d]",
        girgit_action, resp_location, resp_type, resp_file_name, link_type));

    getResourcePoolStructureFromGirgitAction(girgit_action, resp_type, link_type, &resp);

    /*Save the base files*/
    EPGE_DBG(("ENGAPIResourcePoolSaveToPersistentStore() <Saving the base file resource in PersistentStore>"));
    status  = saveSplitFiles(resp, resp_location);
    /*Save the link files if the resource has a link file.This boolean variable would
    have been updated when the update was loaded from the network*/

    if(CLIENT_GetResolutionsToAcquire() == RESOLUTIONS_TO_ACQUIRE)
    {
        for(resolution_type = LINK_TYPE_SD; resolution_type <= MAX_RESOLUTION; resolution_type++)
        {
            if((status == FFS_ERR_OK) && (f_link_resource_info[resp_type-1][resolution_type-1].link_present == TRUE))
            {
                EPGE_DBG(("ENGAPIResourcePoolSaveToPersistentStore() <Saving the link file resource in PersistentStore>"));
                getResourcePoolStructureFromGirgitAction(girgit_action, resp_type+LINK_OFFSET, resolution_type, &resp);
                status = saveSplitFiles(resp, resp_location);
            }
        }
    }
    else
    {
        resolution_type = f_link_type;
        if((status == FFS_ERR_OK) && (f_link_resource_info[resp_type-1][resolution_type-1].link_present == TRUE))
        {
            EPGE_DBG(("ENGAPIResourcePoolSaveToPersistentStore() <Saving the link file resource in PersistentStore>"));
            getResourcePoolStructureFromGirgitAction(girgit_action, resp_type+LINK_OFFSET, resolution_type, &resp);
            status = saveSplitFiles(resp, resp_location);
        }
    }

    ResetLinkData(resp_type);
    if(status == OK)
    {
        bResult = TRUE;
    }

    EPGE_DBG(("ENGAPIResourcePoolSaveToPersistentStore() status =[%d] bResult =[%d]",status, bResult));
    EPGE_EXIT_DBG(("ENGAPIResourcePoolSaveToPersistentStore()"));
    return bResult;
}

/*Method to load the resource files from Persistent store. This will be called by the application
when it finds that an update is available in Persistent store*/
STATUS ENGAPIResourcePoolLoadFromPersistentStore(_in_ BYTE girgit_action, _in_ UBYTE resp_location, _in_  UBYTE resp_type, _in_ UBYTE* resp_file_path, _in_ UBYTE link_type)
{
    STATUS              status      = OK;
    RESOURCE_POOL *resp = NULL;
    UBYTE resp_file_name[MAX_RES_FILE_NAME_LEN] = {0};
    UBYTE temp_file_path[MAX_RES_FILE_NAME_LEN]  = {0};

    EPGE_ENTRY_DBG(("ENGAPIResourcePoolLoadFromPersistentStore()"));

    EPGE_DBG(("ENGAPIResourcePoolLoadFromPersistentStore() <input params>\n"
    "girgit_action =[%d] resp_location =[%d] resp_file_path =[%s] link_type =[%d]\n",
    girgit_action, resp_location, resp_file_path, link_type));

	/*Clear the previous dir url*/
	memset(f_resp_dir_url, '\0', MAX_RES_FILE_NAME_LEN);

	/*When link file has to be loaded, add LINK_OFFSET to resp_type.This condition will be satisfied
			only for loading graphics/URL link file*/
	if(link_type != LINK_TYPE_BASE && (resp_type == ID_GRAPHICS || resp_type == ID_URL ))
	{
		resp_type += LINK_OFFSET;
		EPGE_DBG(("ENGAPIResourcePoolLoadFromPersistentStore() <Resource type is changed to link resource type> resp_type =[%d]",resp_type));
	}

    getResourcePoolStructureFromGirgitAction(girgit_action, resp_type,link_type, &resp);
    EPGE_DBG(("ENGAPIResourcePoolLoadFromPersistentStore() <out param of getResourcePoolStructureFromGirgitAction()> resp =[0x%x]",resp));

    if(IS_MEMORY_ALLOCATED_FOR_RESOURCE(resp, resp_location, 0))
    {
        /* Create resource map from global resource data*/
	  EPGE_DBG(("ENGAPIResourcePoolLoadFromPersistentStore() <Creating the resource map from golbal resource data>"));
        status |= loadSplitFiles(resp, resp_type, link_type, resp_location, RESPOOL_ACTION_RELOAD, girgit_action);
         if((status == OK)
		&& (TRUE == IsLinkResourceParsedInEngine(resp_type))
		&& ( f_link_resource_info[resp_type-1][f_link_type- 1].link_present))
            {
                   getResourcePoolStructureFromGirgitAction(girgit_action, resp_type + LINK_OFFSET, f_link_type, &resp);
			/*load the link data from global resource data*/
			EPGE_DBG(("ENGAPIResourcePoolLoadFromPersistentStore() <Creating the link resource map from golbal resource data>"));
			status |= loadSplitFiles(resp, resp_type+LINK_OFFSET, f_link_resource_info[resp_type-1][f_link_type- 1].link_type, resp_location, RESPOOL_ACTION_RELOAD, girgit_action);

			/* Reset the link resource info*/
			ResetLinkData(resp_type);
		}
		else
		{
			EPGE_DBG(("ENGAPIResourcePoolLoadFromPersistentStore() <Link file is NOT PRESENT / NOT PARSED for given resource type>"));
		}
    }
    else
    {
  	    EPGE_DBG(("ENGAPIResourcePoolLoadFromPersistentStore() <freeing the loaded resources>"));

          status = ENGAPIResourcePoolFreeResourceCache(girgit_action, resp_location, resp_type, link_type);

	    if(status == OK)
	    {
		    	 /* Deriving file name and file dir path from resp_file_path */
			 if(strstr((const char *)resp_file_path,"file:///") != NULL)
			 {
				strncpy((char *)temp_file_path, (char *)(resp_file_path + 8), MAX_RES_FILE_NAME_LEN-9);
			 }
			 else if(strstr((const char *)resp_file_path,"file://") != NULL)
			 {
				strncpy((char *)temp_file_path, (char *)(resp_file_path + 7), MAX_RES_FILE_NAME_LEN-8);
			 }
			 else if(strstr((const char *)resp_file_path,"file:/") != NULL)
			 {
				strncpy((char *)temp_file_path, (char *)(resp_file_path + 6), MAX_RES_FILE_NAME_LEN-7);
			 }
			 else
			 {
				 strncpy((char *)temp_file_path, (char *)resp_file_path, MAX_RES_FILE_NAME_LEN-1);
			 }
			getUrlFromString(temp_file_path, f_resp_dir_url);
			getFileNameFromUrl(temp_file_path, resp_file_name);
			EPGE_DBG(("ENGAPIResourcePoolLoadFromPersistentStore() <Out param of getUrlFromString()> f_resp_dir_url[%s] \t resp_file_name[%s]", f_resp_dir_url,resp_file_name));

			/*Load the resource from persistentstore*/
			EPGE_DBG(("ENGAPIResourcePoolLoadFromPersistentStore() <Loading the resource from persistentstore>"));
			status = loadResource(resp_type, link_type, resp_file_name, resp_location, RESPOOL_ACTION_LOAD, girgit_action);

		        /*Load the link file from Flash if the base file is parsed successfully and the resource type is
	      		  images,screens or strings.*/
			if((status == OK)
			&& (TRUE == IsLinkResourceParsedInEngine(resp_type))
			&& (f_link_resource_info[resp_type-1][f_link_type- 1].link_present))
			{
				EPGE_DBG(("ENGAPIResourcePoolLoadFromPersistentStore() <Link file is PRESENT for given resource type>"));

				/*load the link data from persistentstore*/
				EPGE_DBG(("ENGAPIResourcePoolLoadFromPersistentStore() <Loading the link resource from persistentstore>"));
	            		status = loadResource(resp_type+LINK_OFFSET, f_link_resource_info[resp_type-1][f_link_type- 1].link_type, f_link_resource_info[resp_type-1][f_link_type- 1].link_file_name, resp_location, RESPOOL_ACTION_LOAD, girgit_action);

				/* Reset the link resource info*/
	            		ResetLinkData(resp_type);
	      		}
	            else
	            {
				EPGE_DBG(("ENGAPIResourcePoolLoadFromPersistentStore() <Link file is NOT PRESENT / NOT PARSEDfor given resource type>"));
	            }
    		}
		else
		{
			EPGE_DBG(("ENGAPIResourcePoolLoadFromPersistentStore() <ERROR unable to free the loaded resources>"));
		}
    	}
	ResetTempData(resp_type);

    EPGE_DBG(("ENGAPIResourcePoolLoadFromPersistentStore() resp_type =[%d], Return status =[%d]",resp_type, status));
    EPGE_EXIT_DBG(("ENGAPIResourcePoolLoadFromPersistentStore()"));
    return status;
}


STATUS ENGAPIResourcePoolDeleteFromFFS(_in_ UBYTE *file_name)
{
    FFS_ERROR   status          = FFS_ERR_NOT_SUPPORTED;
    EPGE_ENTRY_DBG(("ENGAPIResourcePoolDeleteFromFFS()"));

    EPGE_DBG(("ENGAPIResourcePoolDeleteFromFFS() <input params> file_name =[%s]", file_name));

#ifdef FEATURE_FFS
    status = ENGAPIStorageDeleteFile(file_name);
#endif /* FEATURE_FFS */

    EPGE_DBG(("ENGAPIResourcePoolDeleteFromFFS() Return status =[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIResourcePoolDeleteFromFFS()"));
   return status;
}


/*Method to return the number of resource files loaded from DSMCC*/
BYTE ENGAPIResourcePoolGetNumResourceFiles( _in_ BYTE girgit_action, _in_ UBYTE resp_type)
{
    RESOURCE_POOL *resp = NULL;
    BYTE num_files = 0;
    UBYTE resolution_type = 0;

    EPGE_ENTRY_DBG(("ENGAPIResourcePoolGetNumResourceFiles()"));

    EPGE_DBG(("ENGAPIResourcePoolGetNumResourceFiles() <input params> girgit_action =[%d] resp_type =[%d]",
                girgit_action, resp_type));

    getResourcePoolStructureFromGirgitAction(girgit_action, resp_type, LINK_TYPE_BASE, &resp);
    num_files = resp->res[DSMCC-1].num_files;
    /*Get number of base and link split files from global resource structure*/
    if(CLIENT_GetResolutionsToAcquire() == RESOLUTIONS_TO_ACQUIRE)
    {
         for(resolution_type = LINK_TYPE_SD; resolution_type <= MAX_RESOLUTION; resolution_type++)
         {
            getResourcePoolStructureFromGirgitAction(girgit_action, resp_type + LINK_OFFSET, resolution_type, &resp);
            num_files += resp->res[DSMCC-1].num_files;
         }
    }
    else
    {
        resolution_type = f_link_type;
        getResourcePoolStructureFromGirgitAction(girgit_action, resp_type + LINK_OFFSET, resolution_type, &resp);
        num_files += resp->res[DSMCC-1].num_files;
    }

    EPGE_DBG(("ENGAPIResourcePoolGetNumResourceFiles() <Total number of resource file> num_files =[%d]", num_files));
    EPGE_EXIT_DBG(("ENGAPIResourcePoolGetNumResourceFiles()"));
    return num_files;
}

/*Method to return the resource files loaded from DSMCC.
All the base and link split files will be returned.
*/
void ENGAPIResourcePoolGetResourceFileNames( _in_ BYTE girgit_action, _in_ UBYTE resp_type, _out_ UBYTE *file_name, _out_ BYTE *num_files)

{
    RESOURCE_POOL *resp = NULL;
    BYTE base_split_count = 0,link_split_count = 0;
    UBYTE resolution_type = 0;

    EPGE_ENTRY_DBG(("ENGAPIResourcePoolGetResourceFileNames()"));
    EPGE_DBG(("ENGAPIResourcePoolGetResourceFileNames() <input params> girgit_action =[%d] resp_type =[%d]",
        girgit_action, resp_type));

    getResourcePoolStructureFromGirgitAction(girgit_action, resp_type, LINK_TYPE_BASE, &resp);
    /* Get the base split file names */
    getResourceFileNames(resp, file_name, &base_split_count, 0);
     *num_files = base_split_count;
    /* Get the link split file names */
    if(CLIENT_GetResolutionsToAcquire() == RESOLUTIONS_TO_ACQUIRE)
    {
        for(resolution_type = LINK_TYPE_SD; resolution_type <= MAX_RESOLUTION; resolution_type++)
        {
            link_split_count = 0;
            getResourcePoolStructureFromGirgitAction(girgit_action, resp_type + LINK_OFFSET, resolution_type, &resp);
            getResourceFileNames(resp, file_name, &link_split_count, *num_files);
            *num_files +=link_split_count;
        }
    }
    else
    {
        resolution_type = f_link_type;
        link_split_count = 0;
        getResourcePoolStructureFromGirgitAction(girgit_action, resp_type + LINK_OFFSET, resolution_type, &resp);
        getResourceFileNames(resp, file_name, &link_split_count, *num_files);
        *num_files +=link_split_count;
    }

    EPGE_DBG(("ENGAPIResourcePoolGetResourceFileNames() <out params> num_files =[%d]", *num_files));
    EPGE_EXIT_DBG(("ENGAPIResourcePoolGetResourceFileNames()"));
}

STATUS ENGAPIResourcePoolSetStringLanguageType(_in_ BYTE girgit_action, _in_ UBYTE langType, _in_ UBYTE update)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("ENGAPIResourcePoolSetStringLanguageType()"));
    EPGE_DBG(("ENGAPIResourcePoolSetStringLanguageType() <input params>\n"
                "girgit_action =[%d] langType =[%d] update =[%d]",
                girgit_action, langType, update));

    f_StringLanguageType = langType;

    if (update == TRUE)
    {
        EPGE_DBG(("ENGAPIResourcePoolSetStringLanguageType() <Freeing all the String resource map>"));
        FreeAllStrResMap(girgit_action);

        if (girgit_action == RESOURCE_TYPE_AD)
        {
            /* Loading ad string from Flash */
            EPGE_DBG(("ENGAPIResourcePoolSetStringLanguageType() <Loading ad string from Flash>"));
            status = LoadStringResource(RESOURCE_TYPE_AD, FLASH);

            /* Loading ad string from DSMCC */
            EPGE_DBG(("ENGAPIResourcePoolSetStringLanguageType() <Loading ad string from DSMCC>"));
            status |= LoadStringResource(RESOURCE_TYPE_AD, DSMCC);
        }
        else
        {
            /* Loading Base string from Flash */
            EPGE_DBG(("ENGAPIResourcePoolSetStringLanguageType() <Loading Base string from Flash>"));
            status = LoadStringResource(RESOURCE_TYPE_DU, FLASH);

            /* Loading DU string from DSMCC */
            EPGE_DBG(("ENGAPIResourcePoolSetStringLanguageType() <Loading DU string from DSMCC>"));
            status |= LoadStringResource (RESOURCE_TYPE_DU, DSMCC);

            /* Loading Theme string from DSMCC */
            EPGE_DBG(("ENGAPIResourcePoolSetStringLanguageType() <Loading Theme string from DSMCCs>"));
            status |= LoadStringResource (RESOURCE_TYPE_THEMES, DSMCC);
        }
    }

    EPGE_DBG(("ENGAPIResourcePoolSetStringLanguageType() Return status =[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIResourcePoolSetStringLanguageType()"));
    return status;
}

STATUS ENGAPIResourcePoolGetStringResource(_in_ BYTE girgit_action, _in_ ULONG res_id , _out_ UBYTE ** res_data, _out_ ULONG *res_len)
{
    RESOURCE_MAP_ENTRY *entryStrRes = NULL;
    STATUS status       = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIResourcePoolGetStringResource()"));
    EPGE_DBG(("ENGAPIResourcePoolGetStringResource() <input params> girgit_action =[%d] res_id=[%d]", girgit_action, res_id ));

    entryStrRes = GetEntryFromResMap(res_id, GET_STRINGS_RESOURCE_MAP(girgit_action));
    if (entryStrRes != NULL)
    {
        EPGE_DBG(("ENGAPIResourcePoolGetStringResource() <element FOUND in map table>"));
        *res_data = (void *)(entryStrRes->res.res_ref); /* Some work needs to be happen here */
        *res_len = entryStrRes->res.res_size;
        status      = OK;
    }
    else
    {
        EPGE_DBG(("ENGAPIResourcePoolGetStringResource() <element NOT FOUND in map table>"));
    }
    EPGE_DBG(("ENGAPIResourcePoolGetStringResource() Return status =[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIResourcePoolGetStringResource()"));
    return status;
}

UBYTE ENGAPIResourcePoolGetLinkType(void)
{
    EPGE_DBG(("ENGAPIResourcePoolGetLinkType() <Link/resolution Type> f_link_type =[%d]", f_link_type));
    return  f_link_type;
}

void ENGAPIResourcePoolAbortLoadFromNetwork(_in_ BYTE girgit_action)
{
    OBJ_TAG file_data_tag = 0;
    ENG_FILE_LIST_ENTRY *file_list_entry = f_eng_file_list;

    EPGE_ENTRY_DBG(("ENGAPIResourcePoolAbortLoadFromNetwork()"));
    EPGE_DBG(("ENGAPIResourcePoolAbortLoadFromNetwork() <Aborting all the files loaded from Network> girgit_action=%d",girgit_action));

    while(file_list_entry != NULL)
    {
        if(file_list_entry->girgit_action == girgit_action)
        {
            file_data_tag   = file_list_entry->file_data_tag;
            file_list_entry = file_list_entry->next;
            COREFILE_Close(file_data_tag);
            EPGE_DBG(("ENGAPIResourcePoolAbortLoadFromNetwork COREFILE_Close called for file_data_tag=0x%x ",file_data_tag));
        }
        else
        {
            file_list_entry = file_list_entry->next;
        }
    }
    /*Reset the static file configuration*/
    memset(f_num_base_files_opened, 0, sizeof(f_num_base_files_opened));
    memset(f_num_link_files_opened, 0, sizeof(f_num_link_files_opened));
    memset(f_load_count_res, 0, sizeof(f_load_count_res));
    memset(f_is_first_split_file, 0,sizeof(f_is_first_split_file));
    memset(f_link_resource_info, 0, sizeof(f_link_resource_info));

    EPGE_EXIT_DBG(("ENGAPIResourcePoolAbortLoadFromNetwork()"));
}

STATUS ENGAPIResourcePoolReLoad(_in_ BYTE girgit_action)
{
    STATUS status   = ERROR;
    UBYTE resp_type  = ID_SCREENS;
      RESOURCE_POOL *resp = NULL;
    ULONG   loaded_resources_mask = 0;
    UBYTE resp_location = DSMCC;

    EPGE_ENTRY_DBG(("ENGAPIResourcePoolReLoad()"));
    EPGE_DBG(("ENGAPIResourcePoolReLoad() <input params> girgit_action =[%d]",girgit_action));

    /* Get the list of base files loaded for given girgit_action at DSMCC location */
    loaded_resources_mask = GetLoadedResourceList(girgit_action,DSMCC,LINK_TYPE_BASE);
    loaded_resources_mask |= GetLoadedResourceList(girgit_action, DSMCC, f_link_type);

    /* If no update is loaded at DSMCC,then get the list of base files loaded for RESOURCE_TYPE_THEMES at FLASH location*/
    if((loaded_resources_mask == 0) && (girgit_action == RESOURCE_TYPE_THEMES))
    {
        loaded_resources_mask = GetLoadedResourceList(girgit_action,FLASH,LINK_TYPE_BASE);
        loaded_resources_mask |= GetLoadedResourceList(girgit_action, FLASH, f_link_type);

        resp_location = FLASH;
    }

    if(loaded_resources_mask != 0)
    {
        EPGE_DBG(("ENGAPIResourcePoolReLoad()  girgit_action=[%d]\tloaded_resources_mask =[%d]\tresp_location[%d]",girgit_action,loaded_resources_mask,resp_location));
        status = OK;

        while((status == OK) && (resp_type <= NO_OF_RESOURCE))
        {
            if((loaded_resources_mask & (1 << (resp_type-1))) && (TRUE == IsLinkResourceParsedInEngine(resp_type)))
            {
                  getResourcePoolStructureFromGirgitAction(girgit_action, resp_type,LINK_TYPE_BASE, &resp);
                  EPGE_DBG(("ENGAPIResourcePoolReLoad() <out param of getResourcePoolStructureFromGirgitAction()> resp_type=[%d]\tresp =[0x%x]",resp_type,resp));

                /* Create resource map from global resource data*/
                EPGE_DBG(("ENGAPIResourcePoolReLoad() <Creating the resource map from golbal resource data>"));
                status = loadSplitFiles(resp, resp_type, LINK_TYPE_BASE, resp_location, RESPOOL_ACTION_RELOAD, girgit_action);

                 if((status == OK)  && ( f_link_resource_info[resp_type-1][f_link_type- 1].link_present))
                 {
                    if (loaded_resources_mask & (1 << (resp_type + LINK_OFFSET - 1)))
                    {
                        getResourcePoolStructureFromGirgitAction(girgit_action, resp_type + LINK_OFFSET, f_link_type, &resp);
                        /*load the link data from global resource data*/
                        EPGE_DBG(("ENGAPIResourcePoolReLoad() <Creating the link resource map from golbal resource data>"));
                        status = loadSplitFiles(resp, resp_type+LINK_OFFSET,
                                    f_link_resource_info[resp_type-1][f_link_type- 1].link_type,
                                    resp_location, RESPOOL_ACTION_RELOAD, girgit_action);
                    }
                    else
                    {
                        EPGE_DBG(("ENGAPIResourcePoolReLoad() <Link file is present "
                            "BUT resource[%d] NOT YET ACQUIRED!!!! Can not reload>", resp_type));
                        status = ERROR;
                    }
                }
                else
                {
                    EPGE_DBG(("ENGAPIResourcePoolReLoad() <Link file is NOT PRESENT for resource type[%d]>",resp_type));
                }
                /* Reset the link resource info*/
                ResetLinkData(resp_type);
                ResetTempData(resp_type);
            }
            resp_type++;
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
        EPGE_DBG(("ENGAPIResourcePoolReLoad() <No update is present in respool for given girgit action>"));
    }

    EPGE_DBG(("ENGAPIResourcePoolReLoad() status=[%d]",status));
    EPGE_EXIT_DBG(("ENGAPIResourcePoolReLoad()"));
    return status;
}


STATUS ENGAPIResourcePoolRegisterForChangeNotification(_in_ ULONG RPID, _in_ ULONG resp_type, _in_ RPChangeCallback handler)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIResourcePoolRegisterForChangeNotification()"));

    if (NULL != handler)
    {
        if (ID_IMAGES == resp_type)
        {
            NotifyRPChangeHandler = handler;
			status = OK;
            EPGE_DBG(("ENGAPIResourcePoolRegisterForChangeNotification() <Registered successfully> "));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIResourcePoolRegisterForChangeNotification() <invalid resoure type> resp_type = %d", resp_type));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIResourcePoolRegisterForChangeNotification() <invalid handler>"));
    }
    EPGE_EXIT_DBG(("ENGAPIResourcePoolRegisterForChangeNotification() <return status> status = %d", status));
    return status;
}

STATUS ENGAPIResourcePoolUnRegisterForChangeNotification (_in_ RPChangeCallback handler)
{
    EPGE_ENTRY_DBG(("ENGAPIResourcePoolUnRegisterForChangeNotification()"));

    NotifyRPChangeHandler = NULL;

    EPGE_EXIT_DBG(("ENGAPIResourcePoolUnRegisterForChangeNotification()"));
    return OK;
}

/**************************AppEngine functions*****************************/

/* Function to initialize unitialized global variables */
void
    RESPOOL_InitGlobals(void)
{
    EPGE_ENTRY_DBG((" RESPOOL_InitGlobals "));

    memset( f_link_resource_info, 0, sizeof(f_link_resource_info));

    memset( f_resource_pool, 0, sizeof(f_resource_pool));

    memset( f_is_first_split_file, 0, sizeof(f_is_first_split_file));

    memset( f_dsmcc_url, 0, sizeof(f_dsmcc_url));

    memset( f_theme, 0,  sizeof(f_theme));

    memset( f_ad, 0, sizeof(f_ad));

    memset(f_num_base_files_opened, 0 , sizeof(f_num_base_files_opened));

    memset(f_num_link_files_opened, 0 , sizeof(f_num_link_files_opened));

    memset(f_load_count_res, 0 , sizeof(f_load_count_res));

    EPGE_EXIT_DBG((" RESPOOL_InitGlobals "));
}

STATUS
RESPOOL_Handler(_in_ ULONG event, _in_ void *payload)
{
    STATUS                  ret_status  = STATUS_CONTINUE;
    ENG_FILE_LIST_ENTRY     *file_entry = NULL;

    EPGE_ENTRY_DBG(("RESPOOL_Handler()"));

	EPGE_DBG(("RESPOOL_Handler() <input params> event =[%u]", event));

    switch (event)
    {
        case EV_OFS_OBJECT_ACQUIRED:
        {
            PL_OFS_OBJECT_ACQUIRED *oa_payload = (PL_OFS_OBJECT_ACQUIRED *)payload;
            file_entry = COREFILE_EngineFileGetFileFromTag(oa_payload->object_tag);
            if (file_entry != NULL)
            {
                EPGE_DBG(("RESPOOL_Handler() <file data FOUND>"));
                file_entry->handler(file_entry->resp_type, file_entry->resp_listener_id, file_entry->file_name, SUCCEEDED, (UBYTE *)(oa_payload->obj_ptr), oa_payload->object_size,file_entry->link_type, file_entry->girgit_action);

                /* Ref. CQ 793054. update the file_entry as it might be invalid after the callback */
                file_entry = COREFILE_EngineFileGetFileFromTag(oa_payload->object_tag);
                RESPOOL_COREFILEClose(file_entry);
            }
            else
            {
                EPGE_DBG(("RESPOOL_Handler() <file data NOT FOUND>"));
            }
        }
        break;
        case EV_OFS_OBJECT_NOT_ACQUIRED:
        {
            PL_OFS_OBJECT_NOT_ACQUIRED *ona_payload = (PL_OFS_OBJECT_NOT_ACQUIRED *)payload;
            file_entry = COREFILE_EngineFileGetFileFromTag(ona_payload->object_tag);
            if (file_entry != NULL)
            {
				EPGE_DBG(("RESPOOL_Handler() <file data FOUND>"));
                file_entry->handler(file_entry->resp_type, file_entry->resp_listener_id, file_entry->file_name, FAILED, NULL, 0,file_entry->link_type, file_entry->girgit_action);
                COREFILE_Close(ona_payload->object_tag);
            }
            else
            {
				EPGE_DBG(("RESPOOL_Handler() <file data NOT FOUND>"));
            }
        }
        break;
        case EV_OFS_MONITORED_OBJECT_UPDATED:
        /* There is no monitoring as of now for resource pool object */
            break;
        default:
            break;
    }
    EPGE_EXIT_DBG(("RESPOOL_Handler()"));

    return ret_status;
}

/*A wrapper function for handling the DSMCC data from carousal*/

ENG_FILE_LIST_ENTRY*
RESPOOL_GetEngFileListEntry(_in_ OBJ_TAG object_tag)
{

	EPGE_DBG(("RESPOOL_GetEngFileListEntry() <input params> object_tag =[%u]", object_tag));

    return COREFILE_EngineFileGetFileFromTag(object_tag);
}

/*A wrapper function for closing the file*/
void
RESPOOL_COREFILEClose(_in_ ENG_FILE_LIST_ENTRY* eng_file)
{
    if(eng_file != NULL)
    {
        if (strncmp((char*)eng_file->file_name, (const char*)FILE_SCHEME_TAG, FILE_SCHEME_TAG_LENGTH) == 0
            && eng_file->girgit_action == RESOURCE_TYPE_DU)
        {
            /* As there was no memory allocation for any file whose url starts with
            * file:\\" and with girgit action DU from DSMCC, so dont close the file. Close it during free
            * resource call using CloseOFSFile()
            */
            EPGE_DBG(("RESPOOL_COREFILEClose() File not Closeed FileName = %s res_type = %d "
             "link_type = %d girgit_action = %d",eng_file->file_name, eng_file->resp_type,
             eng_file->link_type, eng_file->girgit_action));
        }
        else
        {
            COREFILE_Close(eng_file->file_data_tag);
        }
    }
}

/****************************Static Functions *************************************/
static void
ChangeEndian(ULONG *data)
{
    #ifndef CPU_BIG_ENDIAN
        ULONG tmp32;
        tmp32 = *data;
        ((UBYTE *)data)[3] = ((UBYTE *)&tmp32)[0];
        ((UBYTE *)data)[2] = ((UBYTE *)&tmp32)[1];
        ((UBYTE *)data)[1] = ((UBYTE *)&tmp32)[2];
        ((UBYTE *)data)[0] = ((UBYTE *)&tmp32)[3];
    #endif
}

/* Load the requested resource  */
static STATUS
loadFile(_in_ RESOURCE_POOL *resp, _in_ UBYTE resp_type, _in_ UBYTE resp_location, _in_ UBYTE *resp_data, _in_ ULONG resp_size, _in_ UBYTE link_type, _in_ BYTE split_count, _in_ BYTE girgit_action, _in_ BYTE resp_action)
{
    STATUS  status  = ERROR;

	EPGE_DBG(("loadFile() resp_type =[%d]", resp_type));

    switch(resp_type)
    {
        case ID_SCREENS:
        case ID_SCREENS_LINK:
            status = parseScreenResource(resp, resp_location, resp_data, resp_size, link_type, split_count, girgit_action, resp_action);
            break;

        case ID_IMAGES:
        case ID_IMAGES_LINK:
            status = parseImageResource(resp, resp_location, resp_data, resp_size, link_type, split_count, girgit_action, resp_action);
            break;

        case ID_STRINGS:
        case ID_STRINGS_LINK:
            status = parseStringResource(resp, resp_location, resp_data, resp_size, FALSE, link_type, split_count, girgit_action, resp_action);
            break;

        case ID_GRAPHICS:
        case ID_GRAPHICS_LINK:
        case ID_GLBCFG:
        case ID_GLBCFG_LINK:
        case ID_CONFIG:
        case ID_URL:
        case ID_URL_LINK:
            status = parseResource(resp, resp_type, resp_location, resp_data, resp_size);
            break;

	 case ID_ANIMATION_SCHEMES:
	 case ID_ANIMATION_SCHEMES_LINK:
            status = parseAnimationScheme(resp, resp_location, resp_data, resp_size, link_type, girgit_action, resp_action);
            break;

	 case ID_ANIMATION_MAP:
	 case ID_ANIMATION_MAP_LINK:
            status = parseAnimationMap(resp, resp_location, resp_data, resp_size, link_type, girgit_action, resp_action);
            break;

        case ID_STYLES:
        case ID_STYLES_LINK:
            status = parseStylesResource(resp, resp_location, resp_data, resp_size, link_type, girgit_action, resp_action);
            break;

        default:
			EPGE_DBG(("loadFile() <Invalid resource type>"));
            break;
    }

    EPGE_DBG(("loadFile() Resource type =[%d], status =[%d]", resp_type, status));
    return status;
}

/* Parse the Resource Structure and Fill the Related Data Structure */
static STATUS
parseResource(_out_ RESOURCE_POOL *resp, _in_ UBYTE resp_type, _in_ UBYTE resp_location, _in_ UBYTE *resp_data, _in_ ULONG resp_size)
{
    STATUS                  status      = ERROR;
    RESOURCE_POOL_HEADER    resp_header = {0};

	EPGE_DBG(("parseResource() resp_data =[0x%x] resp_location =[%d]", resp_data, resp_location));

    if(resp_data != NULL)
    {
        /* Extract the header from the file data */
        memcpy(&resp_header, resp_data, sizeof(RESOURCE_POOL_HEADER));
        resp->res[resp_location-1].num_files = 1;

        ChangeEndian(&(resp_header.serVersion));
        ChangeEndian(&(resp_header.fileVersion));
    }

    switch(resp_location)
    {
        case FLASH:
            if(resp_data!=NULL)
            {
                resp->res[FLASH-1].rdata->pFiledata = resp_data;
                resp->res[FLASH-1].rdata->size = resp_size;
            }
            resp->file_version = resp_header.fileVersion;
            resp->serial_version = resp_header.serVersion;
            status = OK;
            break;

        case DSMCC:
            if(resp->res[DSMCC-1].rdata->pFiledata)
            {
                APIFree(resp->res[DSMCC-1].rdata->pFiledata);
            }
            resp->res[DSMCC-1].rdata->pFiledata = resp_data;
            resp->res[DSMCC-1].rdata->size = resp_size;
            resp->file_version = resp_header.fileVersion;
            resp->serial_version = resp_header.serVersion;
            status = OK;
            break;

        default:
            EPGE_DBG(("parseResource() <Invalid Resource pool location>"));
            break;
    }
    EPGE_DBG(("parseResource() file_version[%d] serial_version[%d] status =[%u]",
    		resp->file_version, resp->serial_version, status));

    return status;
}

/* Add Image Resource element to the map table.If the cache bit is set to APP_CACHE_FLAG then
Node is added in the start else add in the end */
static void
AddEntryToImageResMap(_in_ IMAGE_RESOURCE_MAP_ENTRY *resm_entry, _in_ IMAGE_RESOURCE_MAP_ENTRY **resm_head)
{
    if (resm_entry != NULL && resm_head != NULL)
    {
        if (*resm_head == NULL)
        {
            resm_entry->next = NULL;
        }
        else
        {
            resm_entry->next = *resm_head;
        }
        /*Increment the cache node size*/
        if(resm_entry->imageRes.res_cache == APP_CACHE_FLAG)
        {
            f_imageCacheSize++;
        }
        *resm_head = resm_entry;
        f_num_images++;

        EPGE_DBG(("AddEntryToImageResMap() <Successfully added image resource in map table>"));
    }
    else
    {
    	EPGE_DBG(("AddEntryToImageResMap() <INVALID input> resm_entry =[0x%x] resm_head =[0x%x]", resm_entry, resm_head));
    }
}

/*Update the image resource map table if there is a new node in the DSMCC*/
/*If the cache bit is changed with the update then delete the old node and add it according to the cache bit*/
static void
UpdateImageResourceMap(_in_ IMAGE_RESOURCE_MAP_ENTRY *resm_entry, _in_ IMAGE_RESOURCE_MAP_ENTRY **resm_head, _in_ ULONG serial_version)
{
    if(resm_head != NULL)
    {
        IMAGE_RESOURCE_MAP_ENTRY *entryImageResTemp = *resm_head;

        while (entryImageResTemp != NULL)
        {
            if (entryImageResTemp->imageRes.res.res_id == resm_entry->imageRes.res.res_id)
            {
                if (entryImageResTemp->imageRes.res_cache != resm_entry->imageRes.res_cache)
                {
                    if(resm_entry->imageRes.res_cache== APP_CACHE_FLAG)
                    {
                        f_imageCacheSize++;
                    }
                    else if(entryImageResTemp->imageRes.res_cache == APP_CACHE_FLAG)
                    {
                        f_imageCacheSize--;
                    }
                    entryImageResTemp->imageRes.res_cache = resm_entry->imageRes.res_cache;
                }
                entryImageResTemp->imageRes.res.res_ref     = resm_entry->imageRes.res.res_ref;
                entryImageResTemp->imageRes.res.res_size    = resm_entry->imageRes.res.res_size;
                entryImageResTemp->link_type                = resm_entry->link_type;

				EPGE_DBG(("UpdateImageResourceMap() <Successfully updated image resource in map table>"));

                if(serial_version == SERIALISATION_VERSION_IMAGES_IMAGE_TYPE)
                {
                    entryImageResTemp->imageRes.image_type      = resm_entry->imageRes.image_type;
                }
                if(resm_entry != NULL)
                {
                    APIFree(resm_entry);
                    resm_entry = NULL;
                }
                break;
            }
            entryImageResTemp = entryImageResTemp->next;
        }
        /* If a new EPG resource is added, create a new node in the resource map */
        if(entryImageResTemp ==NULL && resm_entry != NULL && resm_head != NULL)
        {
			EPGE_DBG(("UpdateImageResourceMap() <Resource ID not found to update. Add it into the resource map>"));
            AddEntryToImageResMap(resm_entry, resm_head);
        }
    }
    else
    {
    	EPGE_DBG(("UpdateImageResourceMap() <INVALID input> resm_head =[0x%x]", resm_head));
    }
}

/* Get Image Resource element from the map table */
static IMAGE_RESOURCE_MAP_ENTRY *
GetEntryFromImageResMap(_in_ ULONG resource_id, _in_ IMAGE_RESOURCE_MAP_ENTRY *resm_head)
{
    IMAGE_RESOURCE_MAP_ENTRY  *resEntryTemp = resm_head;

	EPGE_DBG(("GetEntryFromImageResMap() resource_id =[%d]", resource_id));

    while(resEntryTemp !=NULL)
    {
        if (resEntryTemp->imageRes.res.res_id == resource_id)
        {
			EPGE_DBG(("GetEntryFromImageResMap() <Resource ID found>"));

            break;
        }
        resEntryTemp = resEntryTemp->next;
    }

    return resEntryTemp;
}

/* Free the image resource map.
If the resource freed has a cache bit set then decrement the no of cache resource*/
static void
FreeImageResMap(_in_ UBYTE link_type, _in_ IMAGE_RESOURCE_MAP_ENTRY **resm_head)
{
    IMAGE_RESOURCE_MAP_ENTRY  *entryImageResPrev = NULL;
    IMAGE_RESOURCE_MAP_ENTRY  *entryImageResTemp = NULL;
    if(resm_head != NULL)
    {
        IMAGE_RESOURCE_MAP_ENTRY  *entryImageRes = *resm_head;

    	EPGE_DBG(("FreeImageResMap() link_type =[%d]", link_type));

        while (entryImageRes != NULL)
        {
            if(entryImageRes->link_type == link_type)
            {
                if (entryImageRes == *resm_head)
                {
                    *resm_head = (*resm_head)->next;
                    entryImageResPrev = *resm_head;
                }
                else
                {
                    entryImageResPrev->next = entryImageRes->next;
                }
                /*If cache bit is set the decrement the cache count */
                if(entryImageRes->imageRes.res_cache == APP_CACHE_FLAG)
                {
                    f_imageCacheSize--;
                }

                entryImageResTemp = entryImageRes;
                entryImageRes = entryImageRes->next;
                if(entryImageResTemp != NULL)
                {
					EPGE_DBG(("FreeImageResMap() <Image freed> res_id=[%d] f_num_images =[%d]", entryImageResTemp->imageRes.res.res_id, f_num_images));

                    APIFree(entryImageResTemp);
                    entryImageResTemp = NULL;
                    f_num_images--;
                }
            }
            else
            {
                entryImageResPrev = entryImageRes;
                entryImageRes = entryImageRes->next;
            }
        }
    }
    else
    {
    	EPGE_DBG(("FreeImageResMap() <INVALID input> resm_head =[0x%x]", resm_head));
    }
}

/* Parse the Image Structure and Create the Image Map */
static STATUS parseImageResource(_out_ RESOURCE_POOL *resp, _in_ UBYTE resp_location, _in_ UBYTE *resp_data, _in_ ULONG resp_size,_in_ UBYTE link_type, _in_ BYTE split_count, _in_ BYTE resp_action, _in_ BYTE girgit_action)
{
    STATUS  status  = ERROR;
    USHORT  size    = 0;
    USHORT  image_index   = 0;
    IMAGE_RESOURCE            *img_resp_data      = NULL;
    IMAGE_RESOURCE            *img_resp_data_start  = NULL;
    IMAGE_RESOURCE_MAP_ENTRY   *resm_entry         = NULL;
    IMAGE_RESOURCE_MAP_ENTRY   *resm_head         = NULL;
    USHORT              num_of_byte_to_skip = 0;
    ULONG               num_of_images       = 0;
    RESOURCE_HEADER res_header = {0};
    BOOLEAN is_valid_version = TRUE;
    ULONG   image_cache = 0;

    EPGE_DBG(("parseImageResource() <input param> resp_location =[%d] resp_data =[0x%x] resp_size =[%d]\n"
                "link_type =[%d] split_count =[%d] resp_action =[%d] girgit_action =[%d]",
                resp_location, resp_data, resp_size, link_type, split_count, resp_action, girgit_action));

    doResourceMapEntryFromGirgitAction(girgit_action, ID_IMAGES, &resm_head, RESOURCE_MAP_GET);
    if(resp_data != NULL)
    {
        /* Move the pointer by num_of_byte_to_skip */
        parseHeader(&res_header, resp_data, &num_of_byte_to_skip);
        is_valid_version = validateVersion(ID_IMAGES, &res_header);
        if(is_valid_version == TRUE)
        {
            if(res_header.linkPresent == LINK_TYPE_BASE)
            {
                EPGE_DBG(("parseImageResource() <Parsing the Base file>"));
                num_of_byte_to_skip +=  sizeof(UBYTE);
                parseLinkInfo(ID_IMAGES, &res_header, resp_data, &num_of_byte_to_skip);
            }

            EPGE_DBG(("parseImageResource() <Image Serialisation Version> serVersion =[0x%x]", res_header.serVersion));
            /* Parse the split file info in the image binary if it supports split file format*/
            if((res_header.serVersion == SERIALISATION_VERSION_IMAGES_SPLIT_FILES) || (res_header.serVersion == SERIALISATION_VERSION_IMAGES_IMAGE_TYPE))
            {
                status = populateSplitFileInfo(resp, resp_data, &res_header, ID_IMAGES, resp_location,link_type, &num_of_byte_to_skip, resp_action, girgit_action);
            }
            else
            {
                /* Since split files are not supported, store number of files as 1,
                since only 1 base or link file is present*/
                resp->res[resp_location-1].num_files = 1;
            }

            /* Extract the no. of images present in the binary */
            memcpy(&num_of_images, (resp_data+num_of_byte_to_skip), sizeof(ULONG));
            num_of_byte_to_skip += sizeof(ULONG);

            /* Endian Conversion */
            ChangeEndian(&(num_of_images));
            EPGE_DBG(("parseImageResource() <total number of images> num_of_images =[%d]", num_of_images));

            size = (USHORT)((sizeof(RESOURCE) + sizeof(ULONG)) * num_of_images);

            if((size != 0) && ((link_type == f_link_type) || (LINK_TYPE_BASE == link_type)))
            /*Currently,base file does not have any image data.So,size will be 0 for base files*/
            {
                /* Allocate memory for the total no.of images */
                img_resp_data = APIMalloc(size);

                if(img_resp_data != NULL)
                {
                    EPGE_DBG(("parseImageResource() <Malloc succes> size =[%d] img_resp_data =[0x%x]", size, img_resp_data));
                    img_resp_data_start = img_resp_data;

                    /* Iterate through the Image Header and Update the Links */
                    for(image_index = 0; image_index < num_of_images; image_index++)
                    {
                        /* */
                        resm_entry = NULL;
                        memcpy(&(img_resp_data->res.res_id), resp_data + num_of_byte_to_skip, sizeof(ULONG));
                        num_of_byte_to_skip += sizeof(ULONG);
                        memcpy(&(img_resp_data->res.res_size), resp_data + num_of_byte_to_skip, sizeof(ULONG));
                        num_of_byte_to_skip += sizeof(ULONG);
                        memcpy(&(img_resp_data->res.res_ref), resp_data + num_of_byte_to_skip, sizeof(ULONG));
                        num_of_byte_to_skip += sizeof(ULONG);

                        /* Endian Conversion */
                        ChangeEndian(&(img_resp_data->res.res_id));
                        ChangeEndian(&(img_resp_data->res.res_size));
                        ChangeEndian(&(img_resp_data->res.res_ref));
                        if(res_header.serVersion != SERIALISATION_VERSION_IMAGES_IMAGE_TYPE)
                        {
                            memcpy(&image_cache, resp_data + num_of_byte_to_skip, sizeof(ULONG));
                            num_of_byte_to_skip += sizeof(ULONG);
                            ChangeEndian(&image_cache);
                            img_resp_data->res_cache = (UBYTE)image_cache;
                        }
                        else
                        {
                            img_resp_data->res_cache = *(resp_data + num_of_byte_to_skip);
                            num_of_byte_to_skip += sizeof(UBYTE);
                            img_resp_data->image_type = *(resp_data + num_of_byte_to_skip);
                            num_of_byte_to_skip += sizeof(UBYTE);
                        }
                        EPGE_DBG(("parseImageResource() %d. res_id =[%d] res_size =[%d] res_ref[0x%x]",
                                image_index, img_resp_data->res.res_id, img_resp_data->res.res_size, img_resp_data->res.res_ref));

                        resm_entry = APIMalloc(sizeof(IMAGE_RESOURCE_MAP_ENTRY ));
                        if (resm_entry !=NULL)
                        {
                            EPGE_DBG(("parseImageResource() <Malloc succes> size =[%d] resm_entry =[0x%x]",
                                    sizeof(IMAGE_RESOURCE_MAP_ENTRY), resm_entry));
                            resm_entry->imageRes.res.res_id = img_resp_data->res.res_id;
                            resm_entry->imageRes.res_cache = img_resp_data->res_cache;
                            resm_entry->imageRes.res.res_size = img_resp_data->res.res_size;
                            resm_entry->imageRes.res.res_ref = (img_resp_data->res.res_ref) + (ULONG)resp_data ;
                            resm_entry->link_type = link_type;
                            if(res_header.serVersion == SERIALISATION_VERSION_IMAGES_IMAGE_TYPE)
                            {
                                resm_entry->imageRes.image_type = img_resp_data->image_type;
                            }
                            resm_entry->next=NULL;
                        }
                        else
                        {
                            EPGE_FATAL_DBG(("parseImageResource() <Malloc failed> size=[%d]", sizeof(IMAGE_RESOURCE_MAP_ENTRY)));
                            break;
                        }
                        if(resp_location == DSMCC)
                        {
                            EPGE_DBG(("parseImageResource() <Updating the resource map>"));
                            UpdateImageResourceMap(resm_entry, &resm_head, res_header.serVersion);
                        }
                        else
                        {
                            EPGE_DBG(("parseImageResource() <Adding the new entry into the resource map>"));
                            AddEntryToImageResMap(resm_entry, &resm_head);
                        }
                        img_resp_data++;
                    }
                    if(img_resp_data_start != NULL)
                    {
                        APIFree(img_resp_data_start);
                        img_resp_data_start = NULL;
                    }

                    APPMGRHandleLowMemory();
                    /* Notify the resource change status */
                    if (NULL != NotifyRPChangeHandler)
                    {
                        CHANGE_SUMMARY  summary = {0};

                        summary.size = 0;
                        NotifyRPChangeHandler(&summary, NULL);
                    }

                }
                else
                {
                    EPGE_FATAL_DBG(("parseImageResource() <Malloc failed> size=[%d]", size));
                }
            }
            resp->file_version = res_header.fileVersion;
            resp->serial_version = res_header.serVersion;
            EPGE_DBG(("parseImageResource() file_version =[%d] serial_version =[%d]", resp->file_version, resp->serial_version));
        }
    }

    if(is_valid_version == TRUE)
    {
        if(resp_action != RESPOOL_ACTION_RELOAD)
        {
            switch(resp_location)
            {
                case FLASH:
                    if (resp_data == NULL)
                    {
                        EPGE_DBG(("parseImageResource() <Freeing FLASH the resource data>"));
                        FreeImageResMap(link_type, &resm_head);
                    }
                    else
                    {
                        EPGE_DBG(("parseImageResource() <loading the FLASH resource data>"));
                        ((resp->res[FLASH-1].rdata) + split_count)->pFiledata = resp_data;
                        ((resp->res[FLASH-1].rdata) + split_count)->size = resp_size;
                    }
                    break;

                case DSMCC:
                    if (resp_data == NULL)
                    {
                        EPGE_DBG(("parseImageResource() <Freeing the DSMCC resource data>"));
                        FreeImageResMap(link_type, &resm_head);
                        if(((resp->res[DSMCC-1].rdata) + split_count)->pFiledata)
                        {
                            APIFree(((resp->res[DSMCC-1].rdata) + split_count)->pFiledata);
                        }
                        ((resp->res[DSMCC-1].rdata) + split_count)->pFiledata  = NULL;
                        ((resp->res[DSMCC-1].rdata) + split_count)->size = 0;
                    }
                    else
                    {
                        EPGE_DBG(("parseImageResource() <loading the DSMCC resource data>"));
                        if(((resp->res[DSMCC-1].rdata) + split_count)->pFiledata)
                        {
                            APIFree(((resp->res[DSMCC-1].rdata) + split_count)->pFiledata);
                        }
                        ((resp->res[DSMCC-1].rdata) + split_count)->pFiledata  = resp_data;
                        ((resp->res[DSMCC-1].rdata) + split_count)->size = resp_size;
                    }
                    break;
            }
        }
        status = OK;
        doResourceMapEntryFromGirgitAction(girgit_action, ID_IMAGES, &resm_head, RESOURCE_MAP_PUT);
    }

    EPGE_DBG(("parseImageResource() resp_location =[%u] return status =[%u]",resp_location, status));
    return status;
}

/*Calculate the number of bytes to be skipped in the binary file and update the link file name.*/
static STATUS populateSplitFileInfo(_out_ RESOURCE_POOL *resp, _in_ UBYTE *resp_data,  _in_ RESOURCE_HEADER *res_header,
                                    _in_ UBYTE resp_type, _in_ UBYTE resp_location,_in_ UBYTE link_type, _in_out_ USHORT *num_of_byte_to_skip,
                                    _in_ BYTE resp_action, _in_ BYTE girgit_action)
{
    STATUS      status = OK;
    USHORT          split_index = 0;
    UBYTE       split_file_name_size = 0;
    BYTE            split_count = 0;

    EPGE_DBG(("populateSplitFileInfo() <Populating split file infromation> resp_type =[%d]", resp_type));

    split_count = *(resp_data + *num_of_byte_to_skip);
    (*num_of_byte_to_skip)++;

    EPGE_DBG(("populateSplitFileInfo() split_count =[%d]", split_count));

    /* Parse the split file name size and split file names from the binary if it is the
    first base/link split file of the resource */
    if(!f_is_first_split_file[resp_type-1][link_type])
    {
        f_is_first_split_file[resp_type-1][link_type] = TRUE;
        /* Total no. of split files includes the first file and the split count in the first file */
        resp->res[resp_location-1].num_files = split_count + 1;
        if(split_count != 0)
        {
            /*If the resource has to be loaded from Flash after freeing the data loaded
            earlier from the network, memory should not be reallocated for split files
            since it would have been allocated when the resource was loaded initially
            from Flash. In this case, just find the number of bytes to be skipped. */
            if(resp_action != RESPOOL_ACTION_RELOAD)
            {
                resp->res[resp_location-1].rdata = APIRealloc(resp->res[resp_location-1].rdata, resp->res[resp_location-1].num_files * sizeof(RESOURCE_DATA));
                if(resp->res[resp_location-1].rdata  != NULL)
                {
                    /* Memset the memory reallocated leaving the data of the first split file intact. */
                    memset((resp->res[resp_location-1].rdata) + 1, 0 , (resp->res[resp_location-1].num_files - 1) * sizeof(RESOURCE_DATA));
                    /*First file name was already updated and only the split file names need to be updated here.So,we loop from 1 to split count*/
                    for(split_index = 1; split_index <= split_count; split_index++)
                    {
                        split_file_name_size = *(resp_data + *num_of_byte_to_skip);
                        *num_of_byte_to_skip += sizeof(UBYTE);
                        memcpy(((resp->res[resp_location-1].rdata)+split_index)->pFileName, (resp_data + *num_of_byte_to_skip), split_file_name_size);
                        ((resp->res[resp_location-1].rdata)+split_index)->pFileName[split_file_name_size] = '\0';
                        *num_of_byte_to_skip += split_file_name_size;
                        EPGE_DBG(("populateSplitFileInfo() SplitFileName =[%s]",((resp->res[resp_location-1].rdata)+split_index)->pFileName));
                    }
                }
                else
                {
                    EPGE_FATAL_DBG(("populateSplitFileInfo() <Realloc failed> size=[%d]", resp->res[resp_location-1].num_files * sizeof(RESOURCE_DATA)));
                    status = ERROR;
                }
            }
            else
            {
                for(split_index = 1; split_index <= split_count; split_index++)
                {
                    split_file_name_size = *(resp_data + *num_of_byte_to_skip);
                    *num_of_byte_to_skip += sizeof(UBYTE) + split_file_name_size;
                }
            }
        }
    }
    else
    {
        EPGE_DBG(("populateSplitFileInfo() <This is not the first base/link split file of the resource. Split File Info not generated>"));
    }

    EPGE_DBG(("populateSplitFileInfo() resp_type =[%u] return status =[%u]", resp_type, status));
    return status;
}

/* get resource data type */
static STATUS getResDataFromType(_in_ BYTE girgit_action, _in_ UBYTE resp_type, _in_ UBYTE resp_location, _out_ UBYTE **res_data, _out_ ULONG *res_size, _in_ UBYTE link_type)
{
    STATUS          status      = ERROR;
    RESOURCE_POOL   *temp_resp  = NULL;
    SPLIT_RESOURCE  *split_res   = NULL;

    EPGE_DBG(("getResDataFromType() link_type =[%d] resp_type status =[%d]", link_type, resp_type));

    if(link_type != LINK_TYPE_BASE && (resp_type == ID_GRAPHICS || resp_type == ID_URL ))
    {
        resp_type += LINK_OFFSET;
    }
    getResourcePoolStructureFromGirgitAction(girgit_action, resp_type, link_type, &temp_resp);
    if(IS_MEMORY_ALLOCATED_FOR_RESOURCE(temp_resp, resp_location, 0))
    {
        EPGE_DBG(("getResDataFromType() <Memory is ALLOCATED for the given resource map>"));

        getSplitResourceStructureFromResLocation(temp_resp, resp_location, &split_res);
        *res_size = split_res->rdata->size;
        *res_data = (void *)(split_res->rdata->pFiledata);
        status = OK;
    }
    EPGE_DBG(("getResDataFromType() return status =[%d]", status));

    return status;
}

/* get image data */
static STATUS
getImageResDataFromId(_in_ ULONG res_id, _out_ UBYTE **res_data, _out_ ULONG *res_size, _out_ UBYTE *res_cache,
                      _in_ IMAGE_RESOURCE_MAP_ENTRY *resm_head, _in_ ULONG serial_version)
{
    STATUS              status              = ERROR;
    IMAGE_RESOURCE_MAP_ENTRY   *resm_entry         = NULL;
    ULONG		                count               = 0;
    ULONG               cache_count         = 0;
    ULONG                       resource_id         = 0;

    EPGE_DBG(("getImageResDataFromId() <input param> res_id =[%d] serial_version =[%d]", res_id, serial_version));

    if(res_id == RESOURCE_ID_ALL_IMAGES)
    {
        if(serial_version == SERIALISATION_VERSION_IMAGES_IMAGE_TYPE)
        {
            *res_size = ((sizeof(ULONG)+ sizeof(UBYTE)) * f_num_images) + sizeof(ULONG);

			EPGE_DBG(("getImageResDataFromId() f_num_images =[%d] res_size =[%d] ", f_num_images, *res_size ));

            *res_data = APIMalloc((size_t)(*res_size));
            if(*res_data != NULL)
            {
                ((ULONG *)*res_data)[count] = f_num_images;
                ChangeEndian((ULONG *)*res_data);
                count += sizeof(ULONG);
                if(resm_head != NULL)
                {
                    resm_entry = resm_head;
                    while(resm_entry != NULL)
                    {
                    	   resource_id = resm_entry->imageRes.res.res_id;
                        ChangeEndian((ULONG *)&resource_id);
                        memcpy(*res_data + count, &resource_id, sizeof(ULONG));

                        count += sizeof(ULONG);
                        (*res_data)[count] = resm_entry->imageRes.image_type;
                        count += sizeof(UBYTE);
                        resm_entry = resm_entry->next;
                    }
                }
                status = OK;
            }
            else
            {
				EPGE_FATAL_DBG(("getImageResDataFromId() <Malloc failed> size=[%ld]", *res_size));
            }
        }
    }
    else if(res_id == FULL_RES_DATA_ID)
    {
        *res_size = (f_imageCacheSize + 1) * sizeof(ULONG);

		EPGE_DBG(("getImageResDataFromId() f_imageCacheSize =[%d] res_size =[%d] ", f_imageCacheSize, *res_size ));

	    *res_data = APIMalloc((size_t)(*res_size));
	    if(*res_data != NULL)
        {
            ((ULONG *)*res_data)[0] = f_imageCacheSize;
	        ChangeEndian((ULONG *)*res_data);
            if(resm_head != NULL &&  f_imageCacheSize != 0)
            {
                resm_entry = resm_head;
    	        while(resm_entry != NULL)
    	        {
    	            if(resm_entry->imageRes.res_cache == APP_CACHE_FLAG)
    	            {
    	                ((ULONG *)*res_data)[++cache_count] = resm_entry->imageRes.res.res_id;
    	                ChangeEndian(&(((ULONG *)*res_data)[cache_count]));
    	            }
    	            resm_entry = resm_entry->next;
    	        }
            }
	        status = OK;
	    }
	    else
	    {
			EPGE_FATAL_DBG(("getImageResDataFromId() <Malloc failed> size=[%ld]", *res_size));
	    }
    }
    else
    {
        resm_entry = GetEntryFromImageResMap(res_id, resm_head);
        if(resm_entry != NULL)
        {
            *res_data = (void *)(resm_entry->imageRes.res.res_ref);
            *res_size = resm_entry->imageRes.res.res_size;
            *res_cache = resm_entry->imageRes.res_cache;
			EPGE_DBG(("getImageResDataFromId() res_size =[%d] ", *res_size ));
            status = OK;
        }
    }

    EPGE_DBG(("getImageResDataFromId() return status =[%d]", status));
    return status;
}

/* Free the all string resource map */
static void
FreeAllStrResMap(_in_ BYTE girgit_action)
{
    RESOURCE_MAP_ENTRY *entryStrRes = GET_STRINGS_RESOURCE_MAP(girgit_action);
    RESOURCE_MAP_ENTRY **strResMap = NULL;

    EPGE_DBG(("FreeAllStrResMap() <input param> girgit_action =[%d]", girgit_action));

	if (girgit_action == RESOURCE_TYPE_AD)
	{
		strResMap = &f_adStrResMap;
	}
	else
	{
		strResMap = &f_strResMap;
	}

    while (entryStrRes != NULL)
    {
        *strResMap  = (*strResMap)->next;
        APIFree(entryStrRes);
        entryStrRes = *strResMap;
    }
}

/*Method to get the dsmcc or HTTP url*/
static void
getUrlFromString(_in_ UBYTE *url, _out_ UBYTE *resp_file_name)
{
    UBYTE length = 0;
	UBYTE *temp_url = NULL;

    EPGE_DBG(("getUrlFromString() <input param> url =[%s]", url));

    temp_url = (UBYTE *)strrchr((char *)url, '/');
	if(temp_url != NULL)
	{
		length = temp_url - url + 1;
    	strncpy((char*)resp_file_name, (char *)url, length);
    	resp_file_name[length] = '\0';
	}
    EPGE_DBG(("getUrlFromString() <out param> resp_file_name =[%s]", resp_file_name));
}

/* Open the file from DSMCC  */
static STATUS COREFILE_Open(_in_ UBYTE *resp_file_name, _in_ COREFILE_Callback resp_file_handler, _in_ UBYTE resp_type,
              _in_ ULONG resp_listener_id, _in_ UBYTE link_type, _in_ BYTE girgit_action)
{
    ENG_FILE_LIST_ENTRY     *file_entry = NULL;
    STATUS                  status      = ERROR;

    EPGE_DBG(("COREFILE_Open() <input param> resp_file_name =[%s] resp_type =[%d]",
                resp_file_name, resp_type));
    EPGE_DBG(("COREFILE_Open() <input param> resp_listener_id =[%d] ] link_type =[%d] girgit_action =[%d]",
                    resp_listener_id, link_type, girgit_action));

    file_entry = APIMalloc(sizeof(ENG_FILE_LIST_ENTRY));
    if(file_entry != NULL)
    {
        file_entry->file_data_tag = 0;
        status = APIOfsObjectOpen(resp_file_name, (UBYTE *)"r", 0, &(file_entry->file_data_tag));
        EPGE_DBG(("COREFILE_Open() <status of APIOfsObjectOpen> status =[%d]", status));
        if (status == OK)
        {
            file_entry->next    = f_eng_file_list;
            f_eng_file_list     = file_entry;

            file_entry->file_name = APIMalloc(strlen((char*)resp_file_name) + 1);
            if(file_entry->file_name != NULL)
            {
                strcpy((char*)(file_entry->file_name), (char*)resp_file_name);
            }
            else
            {
                EPGE_FATAL_DBG(("COREFILE_Open() <Malloc failed> size=[%d]", strlen((char*)resp_file_name) + 1));
            }
            file_entry->handler         = resp_file_handler;
            file_entry->resp_type       = resp_type;
            file_entry->resp_listener_id= resp_listener_id;
            file_entry->link_type       = link_type;
            file_entry->girgit_action  = girgit_action;
            /* Any URL with file:\\ with DU girgit action is consider as VODSHOP URL.
             * For this file will be closed on next free resource call
             */
            if (strncmp((char*)resp_file_name, (const char*)FILE_SCHEME_TAG, FILE_SCHEME_TAG_LENGTH) == 0
                && girgit_action == RESOURCE_TYPE_DU)
            {
                EPGE_DBG(("COREFILE_Open file_entry->in_use is TRUE"));
                file_entry->in_use = TRUE;
            }
            else
            {
                EPGE_DBG(("COREFILE_Open file_entry->in_use is FALSE"));
                file_entry->in_use = FALSE;
            }
        }
        else
        {
            APIFree(file_entry);
            file_entry = NULL;
            EPGE_ERROR_DBG(("COREFILE_Open() Unable to open file"));
        }
    }
    else
    {
        EPGE_FATAL_DBG(("COREFILE_Open() <Malloc failed> size=[%d]", sizeof(ENG_FILE_LIST_ENTRY)));
    }

    EPGE_DBG(("COREFILE_Open() return status =[%d]", status));
    return status;
}

/* Check the file is belonging to engine */
static ENG_FILE_LIST_ENTRY*
COREFILE_EngineFileGetFileFromTag(_in_ OBJ_TAG object_tag)
{
    ENG_FILE_LIST_ENTRY     *file_entry = f_eng_file_list;

	EPGE_DBG(("COREFILE_EngineFileGetFileFromTag() <Searching the  file data>"));

    /* Find the linked list entry that relates to this file */
    while(file_entry != NULL)
    {
        if (file_entry->file_data_tag == object_tag)
        {
			EPGE_DBG(("COREFILE_EngineFileGetFileFromTag() <file data FOUND>"));
            break;  /* from while */
        }
        file_entry = file_entry->next;
    }

    return file_entry;
}

/* Callback Function to OFS Module */
static void COREFILE_Handler(_in_ UBYTE resp_type, _in_ ULONG resp_listener_id, _in_ UBYTE *dsmcc_url,
                 _in_ UBYTE resp_file_ret_code,  _in_ UBYTE *resp_file_data, _in_ ULONG resp_file_size, _in_ UBYTE link_type, _in_ BYTE girgit_action)
{
    UBYTE   *cache_file_data = NULL;
    STATUS  status           = ERROR;
    BOOLEAN notify                      = FALSE;
    BYTE *num_files_opened                                                                    = NULL;
    RESOURCE_POOL * resp                                                                     = NULL;
    SPLIT_RESOURCE *split_res = NULL;
    UBYTE resp_file_name[MAX_RES_FILE_NAME_LEN] = {0};
    UBYTE  temp_url[MAX_DSMCC_URL_LEN]  = {0};

    EPGE_DBG(("COREFILE_Handler() <input param> resp_type =[%d] resp_listener_id =[%d] dsmcc_url =[%s]",
                resp_type, resp_listener_id, dsmcc_url));
    EPGE_DBG(("COREFILE_Handler() <input param> resp_file_ret_code =[%d] resp_file_size =[%d] link_type =[%d] girgit_action =[%d]",
                    resp_file_ret_code, resp_file_size, link_type, girgit_action));

    getResourcePoolStructureFromGirgitAction(girgit_action, resp_type, link_type, &resp);
    /* Get the DSMCC area in the global resource structure */
    split_res = &(resp->res[DSMCC-1]);
    if(resp_file_ret_code == 0)
    {
        /* If File url start with "File:\\" and girgit action is DU [that means
         * it is VODSHOP case]then dont allocate the memory for resource pool.
         * use the same data pointer passed by core also dont close the file after
         * parsing.close file during free resource data call.
         */
        if (strncmp((char*)dsmcc_url, (const char*)FILE_SCHEME_TAG, FILE_SCHEME_TAG_LENGTH) == 0 &&
            girgit_action == RESOURCE_TYPE_DU)
        {
            cache_file_data = resp_file_data;
        }
        else
        {
            cache_file_data = APIMalloc((size_t)resp_file_size);
            if(cache_file_data != NULL)
            {
                memcpy((void *)cache_file_data, (const void *)resp_file_data, (size_t)resp_file_size);
            }
            else
            {
                EPGE_FATAL_DBG(("COREFILE_Handler() <Malloc failed> size=[%d]", resp_file_size));
            }
        }

        if(cache_file_data != NULL)
        {
            /* Get a common pointer to point to the number of base or link files opened.*/
            if(link_type == LINK_TYPE_BASE)
            {
                num_files_opened = &f_num_base_files_opened[resp_type-1];
            }
            else
            {
                num_files_opened = &f_num_link_files_opened[resp_type-1-LINK_OFFSET][link_type-1];
            }

            EPGE_DBG(("COREFILE_Handler() num_files_opened =[%d]", *num_files_opened));

            /* Memory has to be allocated only for the first base/link split file here, since
               memory for the split files will be reallocated on parsing the first split file. */
            if(*num_files_opened == 0)
            {
                status = allocateMemoryForResourceData(split_res);
                if(status == OK)
                {
                    strncpy((char *)temp_url, (char *)dsmcc_url, MAX_DSMCC_URL_LEN-1);
                    getFileNameFromUrl(temp_url, resp_file_name);
                    /*Update the name of the file acquired in the global resource structure*/
                    status = updateFirstFileName(split_res, resp_file_name);
                }
            }
            /*Parse the file acquired from Core*/
            status = loadFile(resp, resp_type, DSMCC, cache_file_data, resp_file_size, link_type, *num_files_opened, RESPOOL_ACTION_LOAD, girgit_action);
            if(status == OK)
            {
                (*num_files_opened)++;
                /*Request Core to open the next file*/
                status = loadDSMCC(split_res, resp_type, link_type, resp_listener_id, num_files_opened, girgit_action);
            }
            if(link_type != LINK_TYPE_BASE)
            {
                /*Get the global resource structure for the base type of the resource*/
                resp_type -= LINK_OFFSET;
                link_type = LINK_TYPE_BASE;
                getResourcePoolStructureFromGirgitAction(girgit_action, resp_type, link_type, &resp);
            }

            if(status == OK)
            {
                switch (resp_type)
                {
                    case ID_SCREENS:
                    case ID_IMAGES:
                    case ID_STRINGS:
                    case ID_ANIMATION_SCHEMES:
                    case ID_ANIMATION_MAP:
                    case ID_STYLES:
                    {
                        EPGE_DBG(("COREFILE_Handler() <This resource parsed by Engine> resp_type =[%d]", resp_type));

                        /*Update the number of files opened for this resource*/
                        f_load_count_res[resp_type-1]++;

                        /*The first two conditions are used to avoid notification to application
                        when the first base or link file is acquired from Core and parsed */
                        if(IsParsingCompleted(resp_type,girgit_action,f_load_count_res[resp_type-1]) == TRUE)
                        {
                            EPGE_DBG(("COREFILE_Handler() <Mark to notify>"));
                            notify = TRUE;
                        }
                    }
                    break;

                    default:
                        EPGE_DBG(("COREFILE_Handler() <This resource not parsed by Engine> resp_type =[%d]", resp_type));
                        notify = TRUE;
                        break;
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("COREFILE_Handler() <cache_file_data is NULL>"));
        }
    }
    else
    {
        EPGE_DBG(("COREFILE_Handler() File Not acquired from Core"));
        notify = TRUE; /* Failure - so notify directly */
    }

    if(status != OK)
    {
        EPGE_FATAL_DBG(("COREFILE_Handler() <handle error case>"));

        if(link_type != LINK_TYPE_BASE)
        {
            resp_type -= LINK_OFFSET;
            /* Link type has to be made LINK_TYPE_BASE, because failure in acquiring a link file
            means that memory has been allocated for the global structure for the base file
            and has to be freed. Also, ENGAPIResourcePoolFreeResourceCache() API expects that
            link type other than LINK_TYPE_BASE will be called only for Graphics resource. */
            link_type = LINK_TYPE_BASE;
            getResourcePoolStructureFromGirgitAction(girgit_action, resp_type, link_type, &resp);
        }
        ResetTempData(resp_type);
        ENGAPIResourcePoolFreeResourceCache(girgit_action, DSMCC, resp_type, link_type);
        /* If the base file has been parsed successfully and the link file parsing fails,
        then global link data information will be incorrect and so should be reset */
        ResetLinkData(resp_type);
        notify = TRUE;
    }

    if(notify == TRUE)
    {
        /*Reset the temporary data if application is to be notified. This means that either all
        the resource files have been successfully parsed or any file parsing has failed in between*/
        ResetTempData(resp_type);
        /*Reset the static variables used in the Handler*/
        f_num_base_files_opened[resp_type-1] = 0;
        f_num_link_files_opened[resp_type-1][LINK_TYPE_SD - 1] = 0;
        f_num_link_files_opened[resp_type-1][LINK_TYPE_HD - 1] = 0;
        f_load_count_res[resp_type-1] = 0;
    }

    EPGE_DBG(("COREFILE_Handler() resp_type =[%u]",resp_type));

    if(notify == TRUE && NotifyResPoolEventHandler != NULL)
    {
        EPGE_DBG(("COREFILE_Handler() <Notify to Client> status =[%d] resp_listener_id =[%d]", status, resp_listener_id));
        NotifyResPoolEventHandler(resp_type, status, resp_listener_id);
    }
}


/* Close the file and free the resource allocated for it */
static void
COREFILE_Close(_in_ ULONG file_tag)
{
    ENG_FILE_LIST_ENTRY *current = f_eng_file_list;
    ENG_FILE_LIST_ENTRY *prev    = NULL;

	EPGE_DBG(("COREFILE_Close() <Close the file and free the resource allocated for it>"));

    /* Remove this listener from our list */
    while (current != NULL)
    {
        if(current->file_data_tag == file_tag)
        {
            if (current == f_eng_file_list)
            {
                /* reset the list of the head */
                f_eng_file_list = current->next;
            }
            else
            {
                /* re link the list around this node that will be removed */
                prev->next = current->next;
            }
            /* The close code may be called from the finalizer before the file
            has been acquired. In this case the tag is not yet valid. */
            APIOfsObjectClose(current->file_data_tag);

            if(current->file_name)
            {
				EPGE_DBG(("COREFILE_Close() <file closed successfully> file_name =[%s] file_data_tag =[%d]",
					current->file_name, current->file_data_tag));
                APIFree(current->file_name);
                current->file_name = NULL;
            }
            APIFree(current);
            current = NULL;
            break;  /* from while */
        }
        prev    = current;
        current = current->next;
    }
}


/* Get the Flash File Handle for the file name passed as parameter */
static UBYTE*
COREFLASHFILE_FileHandle(_in_ UBYTE *resp_file_name, _out_ ULONG *resp_file_size)
{
    /* Todo: Update code when Fix is given in Simulator */
    #if defined(WIN32)
        extern FAT winfilesys[];
        FAT *file_system = winfilesys;
    #else
        extern const FAT filesys[];
        FAT *file_system = (FAT*)filesys;
    #endif
    UBYTE *file_data = NULL;
    UBYTE file_count = 0;

	EPGE_DBG(("COREFLASHFILE_FileHandle() <Getting the Flash File Handle for the given file name> resp_file_name =[%s]", resp_file_name));

    *resp_file_size = 0;
    /* Loop until to file system EOF */
    while((file_system != NULL) && (file_system->filename != NULL) && (resp_file_name != NULL))
    {
        /*Temp App Fix: Fix need to be Removed after file protocal supports */
        if((file_system->filename)[0] == '/')
        {
            file_count = 1;
        }

        if(strncmp((char*)&(file_system->filename[file_count]), (const char*)resp_file_name, MAX_RES_FILE_NAME_LEN) == 0)
        {
            file_data = (UBYTE*)(file_system->file_start);
            *resp_file_size = file_system->file_length;
            EPGE_DBG(("COREFLASHFILE_FileHandle() <Fetched file handle successfully>"));
            break;
        }
        file_system++;
    }

    return file_data;
}

/* Parse the String Structure and Create the String Map */
static STATUS parseStringResource(_in_ RESOURCE_POOL *resp, _in_ UBYTE resp_location,
    _in_ UBYTE *resp_data, _in_ ULONG resp_size, BOOLEAN update,_in_ UBYTE link_type,
    _in_ BYTE split_count, _in_ BYTE resp_action, _in_ BYTE girgit_action)
{
    STATUS status = ERROR;
    USHORT string_index = 0;
    ULONG offset = 0;
    UBYTE langType = 0;
    ULONG strRID = 0;
    ULONG offsetLang = 0;
    ULONG strLen = 0;
    USHORT num_of_byte_to_skip=0;
    ULONG LangCnt =0;
    ULONG StrCnt  =0;
    RESOURCE_MAP_ENTRY  *entryStrRes = NULL;
    RESOURCE_MAP_ENTRY *resm_head = NULL;
    RESOURCE_HEADER res_header = {0};
    BOOLEAN  is_valid_version = TRUE;
    BOOLEAN  is_lang_type_matched   = FALSE;

    EPGE_DBG(("parseStringResource() <input param> resp_location =[%d] resp_data =[0x%x] resp_size =[%d]\n"
                "link_type =[%d] split_count =[%d] resp_action =[%d] girgit_action =[%d]",
                resp_location, resp_data, resp_size, link_type, split_count, resp_action, girgit_action));

    doResourceMapEntryFromGirgitAction(girgit_action, ID_STRINGS, &resm_head, RESOURCE_MAP_GET);
    if (resp_data != NULL)
    {
        parseHeader(&res_header, resp_data, &num_of_byte_to_skip);
        is_valid_version = validateVersion(ID_STRINGS, &res_header);
        if(is_valid_version == TRUE)
        {
            status = OK;
            if(res_header.linkPresent == LINK_TYPE_BASE)
            {
                EPGE_DBG(("parseStringResource() <Parsing the Base file>"));
                num_of_byte_to_skip +=  sizeof(UBYTE);
                parseLinkInfo(ID_STRINGS, &res_header, resp_data, &num_of_byte_to_skip);
            }
            resp->res[resp_location-1].num_files = 1;

            offset=num_of_byte_to_skip;
            if((link_type == f_link_type) || (LINK_TYPE_BASE == link_type))
            {
                /* Extract the string header from the file data */
                memcpy(&LangCnt, (resp_data+offset), sizeof(ULONG));
                offset+=sizeof(ULONG);
                memcpy(&StrCnt, (resp_data+offset), sizeof(ULONG));
                offset+=sizeof(ULONG);

                /* Endian Conversion */
                ChangeEndian(&(LangCnt));
                ChangeEndian(&(StrCnt));
                EPGE_DBG(("parseStringResource() <total number of Language> LangCnt =[%d]", LangCnt));
                EPGE_DBG(("parseStringResource() <total number of String> StrCnt =[%d]", StrCnt));

                /* Instead of creating many structure, we can proceed data retrieval in a loop and for the
                   memcpy() we need to have offset adjusted accordingly */

                /* Proceeding Lang Sub Header */
                for (string_index = 1; string_index <= LangCnt; string_index++)
                {
                    langType = *(resp_data + offset);
                    /* Endian Conversion */
                    if (langType == f_StringLanguageType)
                    {
                        is_lang_type_matched = TRUE;
                        EPGE_DBG(("parseStringResource() <Language Type matched> langType =[%d]", langType));

                        /* The Language Type Id size is added along with offset */
                        memcpy(&offsetLang, (resp_data + offset + sizeof(UBYTE)), sizeof(ULONG));
                        /* Don't break the loop even if the condition is met, the offset is to be adjusted + it is a small loop of max 10 iteration  */
                    }
                    offset += sizeof(UBYTE);    /* Language Type Id */
                    offset += sizeof(ULONG);    /* Offset Address */
                }

                if ((FALSE == is_lang_type_matched) && (0 < StrCnt))
                {
                    EPGE_ERROR_DBG(("parseStringResource() <Required language Type not found>"));
                    status = ERROR;
                }
                else
                {
                    /* Change Endian of the language offset need to happen */
                    ChangeEndian(&(offsetLang));

                    /* All RID are lined one after other. Get it and fill it up. In one loop, we get both RID & String Info */
                    for (string_index = 1; string_index <= StrCnt; string_index++)
                    {
                        /* Read the RID & Copy it */
                        memcpy(&strRID, (resp_data + offset), sizeof(ULONG));

                        /* Read the String Len */
                        memcpy(&strLen, (resp_data + offsetLang), sizeof(ULONG));

                        /* Do the Endian Conversion */
                        ChangeEndian(&strRID);
                        ChangeEndian(&strLen);

                        /* Allocate Mem for the Linked List Data Item & Set it */
                        entryStrRes = APIMalloc(sizeof(RESOURCE_MAP_ENTRY));
                        if (entryStrRes != NULL)
                        {
                            entryStrRes->res.res_id = strRID;
                            entryStrRes->res.res_size = strLen;
                            entryStrRes->res.res_ref = (ULONG)resp_data + offsetLang + sizeof(ULONG);
                            entryStrRes->link_type =link_type;
                            /*Update the str map table if the resource type is DSMCC */
                            if (resp_location == DSMCC)
                            {
                                EPGE_DBG(("parseStringResource() <Updating the resource map>"));
                                UpdateResourceMap(entryStrRes, &resm_head);
                            }
                            else
                            {
                                EPGE_DBG(("parseStringResource() <Adding the new entry into the resource map>"));
                                /* Add to the language offset, the length to the base file address */
                                AddEntryToResMap(entryStrRes, &resm_head);
                            }
                            EPGE_DBG(("parseStringResource() %d. res_id =[%d] res_size =[%d] res_ref[0x%x]",
                                string_index, entryStrRes->res.res_id, entryStrRes->res.res_size, entryStrRes->res.res_ref));

                            status = OK;
                        }
                        else
                        {
                            /* Mem alloc failure - just log an message and don't add an entry */
                            EPGE_FATAL_DBG(("parseStringResource() <Malloc failed> size=[%d]", sizeof(RESOURCE_MAP_ENTRY)));
                            status = ERROR;
                            break;
                        }


                        /* Updates the offset & offsetLang */
                        offset += sizeof(ULONG);
                        offsetLang += (sizeof(ULONG) + strLen);
                    }
                }
            }
            resp->file_version = res_header.fileVersion;
            resp->serial_version = res_header.serVersion;
            EPGE_DBG(("parseStringResource() file_version =[%d] serial_version =[%d]", resp->file_version, resp->serial_version));
        }
    }

    /* Only when it is called from load, we need to set the structures. For Update, we are using the data from the structures */
    if(is_valid_version == TRUE)
    {
        if (update == FALSE)
        {
            if(resp_action != RESPOOL_ACTION_RELOAD)
            {
                switch(resp_location)
                {
                    case FLASH:
                        if (resp_data == NULL)
                        {
                            EPGE_DBG(("parseScreenResource() <Freeing FLASH the resource data>"));
                            FreeResMap(link_type, &resm_head);
                        }
                        else
                        {
                            EPGE_DBG(("parseScreenResource() <loading the FLASH resource data>"));
                            ((resp->res[FLASH-1].rdata) + split_count)->pFiledata = resp_data;
                            ((resp->res[FLASH-1].rdata) + split_count)->size = resp_size;
                        }
                        break;

                    case DSMCC:
                        if (resp_data == NULL)
                        {
                            EPGE_DBG(("parseScreenResource() <Freeing the DSMCC resource data>"));
                            FreeResMap(link_type, &resm_head);
                            if (((resp->res[DSMCC-1].rdata) + split_count)->pFiledata)
                            {
                                APIFree(((resp->res[DSMCC-1].rdata) + split_count)->pFiledata);
                            }
                            ((resp->res[DSMCC-1].rdata) + split_count)->pFiledata = NULL;
                            ((resp->res[DSMCC-1].rdata) + split_count)->size = 0;
                        }
                        else
                        {
                            EPGE_DBG(("parseScreenResource() <loading the DSMCC resource data>"));
                            if (((resp->res[DSMCC-1].rdata) + split_count)->pFiledata)
                            {
                                APIFree(((resp->res[DSMCC-1].rdata) + split_count)->pFiledata);
                            }
                            ((resp->res[DSMCC-1].rdata) + split_count)->pFiledata = resp_data;
                            ((resp->res[DSMCC-1].rdata) + split_count)->size = resp_size;
                        }
                        break;
                }
            }
        }
        status = OK;
        doResourceMapEntryFromGirgitAction(girgit_action, ID_STRINGS, &resm_head, RESOURCE_MAP_PUT);
    }

    EPGE_DBG(("parseStringResource() resp_location =[%u] return status =[%u]",resp_location, status));
    return status;
}

/* Get Screen or String Resource element from the corresponding map table */
static RESOURCE_MAP_ENTRY *
GetEntryFromResMap(_in_ ULONG resource_id, _in_ RESOURCE_MAP_ENTRY *resm_head)
{
    RESOURCE_MAP_ENTRY  *resEntryTemp = resm_head;

	EPGE_DBG(("GetEntryFromResMap() <Searching the element>"));

    while(resEntryTemp !=NULL)
    {
        if (resEntryTemp->res.res_id == resource_id)
        {
			EPGE_DBG(("GetEntryFromResMap() <element found in map table>"));
            break;
        }
        resEntryTemp = resEntryTemp->next;
    }
    return resEntryTemp;
}

/* Get screen or string data */
static STATUS
getResDataFromId(_in_ ULONG res_id, _in_ RESOURCE_MAP_ENTRY *resm_head, _out_ UBYTE **res_data, _out_ ULONG *res_size)
{
    STATUS              status              = ERROR;
    RESOURCE_MAP_ENTRY   *resm_entry         = NULL;

	EPGE_DBG(("getResDataFromId() <Input Param> res_id =[%d] resm_head =[0x%x]", res_id, resm_head));

    resm_entry = GetEntryFromResMap(res_id, resm_head);
    if(resm_entry != NULL)
    {
        *res_data = (void *)(resm_entry->res.res_ref);
        *res_size = resm_entry->res.res_size;
        status = OK;
		EPGE_DBG(("getResDataFromId() <Resource Data found>"));
    }
    else
    {
		EPGE_DBG(("getResDataFromId() <Resource Data not found>"));
    }
    return status;
}

/*Add new node to string or screen map table*/
static void
AddEntryToResMap(_in_ RESOURCE_MAP_ENTRY *resm_entry, _in_ RESOURCE_MAP_ENTRY **resm_head)
{
	EPGE_DBG(("AddEntryToResMap() <Adding resource in resource map>"));

    if(resm_entry != NULL && resm_head != NULL)
    {
        if (*resm_head == NULL)
        {
            resm_entry->next = NULL;
        }
        else
        {
            resm_entry->next = *resm_head;
        }
        *resm_head = resm_entry;
    }
    else
    {
    	EPGE_DBG(("AddEntryToResMap() <INVALID input> resm_entry =[%x0x] resm_head =[0x%x]", resm_entry, resm_head));
    }
}


/*Update the resource map table if there is a new node in the DSMCC*/
static void
UpdateResourceMap(_in_ RESOURCE_MAP_ENTRY *resm_entry, _in_ RESOURCE_MAP_ENTRY **resm_head)
{
	EPGE_DBG(("UpdateResourceMap() <Freeing the resource map>"));

    if(resm_head)
    {
        RESOURCE_MAP_ENTRY *entryScrResTemp = *resm_head;

        while (entryScrResTemp != NULL)
        {
            if (entryScrResTemp->res.res_id == resm_entry->res.res_id)
            {
                entryScrResTemp->res.res_ref    = resm_entry->res.res_ref;
                entryScrResTemp->res.res_size   = resm_entry->res.res_size;
                entryScrResTemp->link_type      = resm_entry->link_type;
                if(resm_entry != NULL)
                {
                    APIFree(resm_entry);
                    resm_entry = NULL;
                }
				EPGE_DBG(("UpdateResourceMap() <Successfully updated resource in map table>"));

                break;
            }
            entryScrResTemp = entryScrResTemp->next;
        }
        if(entryScrResTemp==NULL && resm_entry!=NULL)
        {
			EPGE_DBG(("UpdateImageResourceMap() <Resource ID not found to update. Add it into the resource map>"));
            AddEntryToResMap(resm_entry ,resm_head);
        }
    }
    else
    {
    	EPGE_DBG(("UpdateResourceMap() <INVALID input> resm_head =[0x%x]", resm_head));
    }
}

/*Free the nodes with a specific link type*/
static void
FreeResMap(_in_ UBYTE link_type, _in_ RESOURCE_MAP_ENTRY **resm_head)
{
    RESOURCE_MAP_ENTRY *entryRes = NULL;
    RESOURCE_MAP_ENTRY *entryResPrev = NULL;
    RESOURCE_MAP_ENTRY *entryRestemp=NULL;

    EPGE_DBG(("FreeResMap() <Freeing the resource map> link_type =[%d]", link_type));

    if(resm_head)
    {
        entryRes = *resm_head;

        while(entryRes != NULL)
        {
            if(entryRes->link_type == link_type)
            {
                if (entryRes == *resm_head)
                {
                    *resm_head      = (*resm_head)->next;
                }
                else
                {
                    entryResPrev->next=entryRes->next;
                }
                entryRestemp = entryRes;
                entryRes     = entryRes->next;
                if(entryRestemp != NULL)
                {
                    APIFree(entryRestemp);
                    entryRestemp = NULL;
                }
            }
            else
            {
                entryResPrev = entryRes;
                entryRes     = entryRes->next;
            }
        }
    }
    else
    {
        EPGE_DBG(("FreeResMap() <INVALID input> resm_head =[0x%x]", resm_head));
    }
}

/* Parse the Screen Structure and Create the Screen Map*/
static STATUS parseScreenResource(_out_ RESOURCE_POOL *resp, _in_ UBYTE resp_location, _in_ UBYTE *resp_data, _in_ ULONG resp_size,_in_ UBYTE link_type, _in_ BYTE split_count, _in_ BYTE resp_action, _in_ BYTE girgit_action)
{
    STATUS  status  = ERROR;
    USHORT  size    = 0;
    USHORT  scr_index   = 0;
    RESOURCE            *scr_resp_data      = NULL;
    RESOURCE            *scr_resp_data_start      = NULL;
    RESOURCE_MAP_ENTRY   *resm_entry         = NULL;
    RESOURCE_MAP_ENTRY   *resm_head         = NULL;
    USHORT              num_of_byte_to_skip = 0;
    ULONG               num_of_screens      = 0;
    RESOURCE_HEADER res_header = {0};
    BOOLEAN is_valid_version = TRUE;

    EPGE_DBG(("parseScreenResource() <input param> resp_location =[%d] resp_data =[0x%x] resp_size =[%d]\n"
                "link_type =[%d] split_count =[%d] resp_action =[%d] girgit_action =[%d]",
                resp_location, resp_data, resp_size, link_type, split_count, resp_action, girgit_action));
    doResourceMapEntryFromGirgitAction(girgit_action, ID_SCREENS, &resm_head, RESOURCE_MAP_GET);
    if(resp_data != NULL)
    {
        parseHeader(&res_header, resp_data, &num_of_byte_to_skip);
        is_valid_version = validateVersion(ID_SCREENS, &res_header);
        if(is_valid_version == TRUE)
        {
            if(res_header.linkPresent == LINK_TYPE_BASE)
            {
                EPGE_DBG(("parseScreenResource() <Parsing the Base file>"));
                num_of_byte_to_skip +=  sizeof(UBYTE);
                parseLinkInfo(ID_SCREENS, &res_header, resp_data, &num_of_byte_to_skip);
            }
            resp->res[resp_location-1].num_files = 1;

             /* Extract the no. of screens present in the binary */
            memcpy(&num_of_screens, (resp_data+num_of_byte_to_skip), sizeof(ULONG));
            /* Endian Conversion */
            ChangeEndian(&(num_of_screens));
            EPGE_DBG(("parseScreenResource() <total number of screens> num_of_screens =[%d]", num_of_screens));

            size = (USHORT)(sizeof(RESOURCE) * num_of_screens);

            if((size != 0) && ((link_type == f_link_type) || (LINK_TYPE_BASE == link_type)))
             /*Currently,base file does not have any screen data.So,size will be 0 for base files*/
            {
                /* Allocate memory for the total no.of screens */
                scr_resp_data = APIMalloc(size);
                if(scr_resp_data != NULL)
                {
                    EPGE_DBG(("parseScreenResource() <Malloc succes> size =[%d] scr_resp_data =[0x%x]", size, scr_resp_data));

                    scr_resp_data_start = scr_resp_data;
                    /* Load the Resource Map into Memory */
                    memcpy(scr_resp_data, (resp_data + num_of_byte_to_skip + (sizeof(ULONG))), size);

                    /* Iterate through the Screen Header and Update the Links */
                    for(scr_index = 0; scr_index < num_of_screens; scr_index++)
                    {
                        /* */
                        resm_entry = NULL;

                        /* Endian Conversion */
                        ChangeEndian(&(scr_resp_data->res_id));
                        ChangeEndian(&(scr_resp_data->res_size));
                        ChangeEndian(&(scr_resp_data->res_ref));

                        EPGE_DBG(("parseScreenResource() %d. res_id =[%d] res_size =[%d] res_ref[0x%x]",
                                scr_index, scr_resp_data->res_id, scr_resp_data->res_size, scr_resp_data->res_ref));

                        resm_entry = APIMalloc(sizeof(RESOURCE_MAP_ENTRY));
                        if(resm_entry != NULL)
                        {
                            EPGE_DBG(("parseScreenResource() <Malloc succes> size =[%d] resm_entry =[0x%x]",
                                sizeof(RESOURCE_MAP_ENTRY), resm_entry));

                            resm_entry->res.res_id = scr_resp_data->res_id;
                            resm_entry->res.res_size = scr_resp_data->res_size;
                            resm_entry->res.res_ref = (scr_resp_data->res_ref) + (ULONG)resp_data ;
                            resm_entry->link_type = link_type;
                            resm_entry->next=NULL;

                            if(resp_location == DSMCC)
                            {
                                EPGE_DBG(("parseScreenResource() <Updating the resource map>"));
                                UpdateResourceMap(resm_entry, &resm_head);
                            }
                            else
                            {
                                EPGE_DBG(("parseScreenResource() <Adding the new entry into the resource map>"));
                                AddEntryToResMap(resm_entry, &resm_head);
                            }
                        }
                        else
                        {
                            EPGE_FATAL_DBG(("parseScreenResource() <Malloc failed> size=[%d]", sizeof(RESOURCE_MAP_ENTRY)));
                            break;
                        }
                        scr_resp_data++;
                    }
                    if(scr_resp_data_start != NULL)
                    {
                        APIFree(scr_resp_data_start);
                        scr_resp_data_start = NULL;
                    }
                }
                else
                {
                    EPGE_FATAL_DBG(("parseScreenResource() <Malloc failed> size=[%d]", size));
                }
            }
            resp->file_version = res_header.fileVersion;
            resp->serial_version = res_header.serVersion;
            EPGE_DBG(("parseScreenResource() file_version =[%d] serial_version =[%d]", resp->file_version, resp->serial_version));
        }
    }

    if(is_valid_version == TRUE)
    {
        if(resp_action != RESPOOL_ACTION_RELOAD)
        {
            switch(resp_location)
            {
                case FLASH:
                    if (resp_data == NULL)
                    {
                        EPGE_DBG(("parseScreenResource() <Freeing FLASH the resource data>"));
                        FreeResMap(link_type, &resm_head);
                    }
                    else
                    {
                        EPGE_DBG(("parseScreenResource() <loading the FLASH resource data>"));
                        ((resp->res[FLASH-1].rdata) + split_count)->pFiledata = resp_data;
                        ((resp->res[FLASH-1].rdata) + split_count)->size = resp_size;
                    }
                    break;

                case DSMCC:
                    if (resp_data == NULL)
                    {
                        EPGE_DBG(("parseScreenResource() <Freeing the DSMCC resource data>"));
                        FreeResMap(link_type, &resm_head);
                        if(((resp->res[DSMCC-1].rdata) + split_count)->pFiledata)
                        {
                            APIFree(((resp->res[DSMCC-1].rdata) + split_count)->pFiledata);
                        }
                        ((resp->res[DSMCC-1].rdata) + split_count)->pFiledata = NULL;
                        ((resp->res[DSMCC-1].rdata) + split_count)->size = 0;
                    }
                    else
                    {
                        EPGE_DBG(("parseScreenResource() <loading the DSMCC resource data>"));
                        if(((resp->res[DSMCC-1].rdata) + split_count)->pFiledata)
                        {
                            APIFree(((resp->res[DSMCC-1].rdata) + split_count)->pFiledata);
                            ((resp->res[DSMCC-1].rdata) + split_count)->pFiledata = NULL;
                        }
                        ((resp->res[DSMCC-1].rdata) + split_count)->pFiledata = resp_data;
                        ((resp->res[DSMCC-1].rdata) + split_count)->size = resp_size;
                    }
                    break;
            }
        }
        status = OK;
        doResourceMapEntryFromGirgitAction(girgit_action, ID_SCREENS, &resm_head, RESOURCE_MAP_PUT);
    }

    EPGE_DBG(("parseScreenResource() resp_location =[%u], return status =[%u]",resp_location, status));
    return status;
}

/* Method to allocate memory for the resource data*/
static STATUS allocateMemoryForResourceData(_in_ SPLIT_RESOURCE *split_res)
{
    STATUS status = ERROR;

    split_res->rdata = APIMalloc(sizeof(RESOURCE_DATA));
    if(split_res->rdata != NULL)
    {
		EPGE_DBG(("allocateMemoryForResourceData() <Malloc succes> size =[%d] split_res->rdata =[0x%x]",
			sizeof(RESOURCE_DATA), split_res->rdata));
        memset(split_res->rdata, 0 , sizeof(RESOURCE_DATA));
        status = OK;
    }
    else
    {
		EPGE_FATAL_DBG(("allocateMemoryForResourceData() <Malloc failed> size=[%d]", sizeof(RESOURCE_DATA)));
    }

    return status;
}

static STATUS loadSplitFiles(_in_ RESOURCE_POOL *resp, _in_ UBYTE resp_type, _in_ UBYTE link_type, _in_ UBYTE resp_location, _in_ BYTE resp_action, _in_ BYTE girgit_action)
{
    STATUS status = ERROR;
    ULONG   resp_file_size  = 0;
    UBYTE   *resp_file_data = NULL;
    BYTE     split_count = 0;
    UBYTE           temp_resp_loc       = 0;
    SPLIT_RESOURCE *split_res           = NULL;
    UBYTE           resp_file_path[MAX_RES_FILE_NAME_LEN] = {0};

    EPGE_DBG(("loadSplitFiles() <Input param> resp_type =[%d] link_type =[%d] \n"
                "resp_location =[0x%d] resp_action =[0x%d] girgit_action =[0x%d]",
                resp_type, link_type, resp_location, resp_action, girgit_action));
    getSplitResourceStructureFromResLocation(resp, resp_location, &split_res);

    temp_resp_loc = (resp_location == FLASH) ? FLASH : DSMCC;
    EPGE_DBG(("loadSplitFiles() <Number of Split files> split_res->num_files=[%d]",split_res->num_files));

    do
    {
        if(resp_action == RESPOOL_ACTION_LOAD)
        {
            EPGE_DBG(("loadSplitFiles() <RESPOOL_ACTION_LOAD>"));

		/* constructiong file path to be loaded from dir path and file name */
		strncpy((char*)resp_file_path, (char*)f_resp_dir_url, MAX_RES_FILE_NAME_LEN-1);
             strcat((char*)resp_file_path, (char*)((split_res->rdata)+split_count)->pFileName);

            /* Get the file data from Flash, FFS or XTV-FS*/
            switch(resp_location)
            {
                case FLASH:
                    EPGE_DBG(("loadSplitFiles : FLASH : %s",resp_file_path));
                    resp_file_data = (UBYTE*)COREFLASHFILE_FileHandle(resp_file_path, &resp_file_size);
                    break;
#ifdef FEATURE_FFS
                case FFS:
                    EPGE_DBG(("loadSplitFiles : FFS : %s",resp_file_path));
                    EPGE_DBG(("loadSplitFiles() <Getting the file data from FFS>"));
                    resp_file_data = ENGAPIStorageGetFileData(resp_file_path, &resp_file_size);
                    break;
#endif /* FEATURE_FFS */
                case DISK:
                    /* XTV API to be called here*/
                    break;

                default:
                    break;
            }
        }
        else if(resp_action == RESPOOL_ACTION_RELOAD)
        {
            EPGE_DBG(("loadSplitFiles() <RESPOOL_ACTION_RELOAD>"));
            if (NULL != split_res->rdata)
            {
                /* Get the file data from the global resource structure*/
                resp_file_data = ((split_res->rdata)+split_count)->pFiledata;
                resp_file_size = ((split_res->rdata)+split_count)->size;
            }
        }
        /* loadFile() should be called for loading file using valid file data or for freeing the resource map*/
        if(resp_action == RESPOOL_ACTION_FREE ||resp_file_data != NULL)
        {
            EPGE_DBG(("loadSplitFiles() <Loading the requested resource> resp_file_data =[0x%x", resp_file_data));
            status = loadFile(resp, resp_type, temp_resp_loc, resp_file_data, resp_file_size, link_type, split_count, resp_action, girgit_action);
        }
        else
        {
            status = ERROR;
        }
        split_count++;
    }
    while((status == OK) && (split_count < split_res->num_files));

    EPGE_DBG(("loadSplitFiles() resp_type =[%u], link_type =[%u], return status =[%u]",resp_type,link_type,status));
    return status;
}

/* Method to update the file name in the global resource structure */
static STATUS updateFirstFileName(_in_ SPLIT_RESOURCE *split_res, _in_ UBYTE *resp_file_name)
{
    STATUS status = ERROR;
    BYTE length = 0;

    EPGE_DBG(("updateFirstFileName() <Input Param> resp_file_name =[%s]",resp_file_name));
    if(split_res->rdata != NULL)
    {
		length = strlen((char *)resp_file_name);
		EPGE_DBG(("updateFirstFileName() <Length of the string> length =[%d]",length));

        memcpy(split_res->rdata->pFileName, resp_file_name, length);
        split_res->rdata->pFileName[length] = '\0';
		EPGE_DBG(("updateFirstFileName() <Length of the string> pFileName =[%s]",split_res->rdata->pFileName));
        status = OK;
    }
    else
    {
		EPGE_DBG(("updateFirstFileName() <INVALID input> updateFirstFileName =[0x%x]", updateFirstFileName));
    }

    return status;
}

/* Method to free the memory allocated to the global resource structure */
static void freeResourceData(_in_ RESOURCE_POOL *resp, _in_ UBYTE resp_location)
{
    SPLIT_RESOURCE *split_res = NULL;

	EPGE_DBG(("freeResourceData() <Input Param> resp =[0x%x] resp_location =[%d]", resp, resp_location));

    getSplitResourceStructureFromResLocation(resp, resp_location, &split_res);
    if(split_res->rdata != NULL)
    {
        EPGE_DBG(("freeResourceData() <Resource data freed>"));
        APIFree(split_res->rdata);
        split_res->rdata = NULL;
    }
    else
    {
        EPGE_ERROR_DBG(("freeResourceData split_res->rdata is NULL "));
    }
    /* Reset the data in the global resource structure*/
	EPGE_DBG(("freeResourceData() <Reset the data in global resource structure>"));
    resp->file_version = 0;
    resp->serial_version = 0;
    resp->res[resp_location-1].num_files = 0;
}

/* Method to load/free the resource. In case of failure, memory allocated for the split files is freed internally*/
STATUS loadResource(_in_ UBYTE resp_type, _in_ UBYTE link_type, _in_ UBYTE *file_name, _in_ UBYTE resp_location, _in_ BYTE resp_action, _in_ BYTE girgit_action)
{
    STATUS status = ERROR;
    RESOURCE_POOL *resp = NULL;
    SPLIT_RESOURCE *split_res   = NULL;

    EPGE_DBG(("loadResource() <Input Param> resp_type =[%d] link_type =[%d] file_name =[%s]",
        resp_type, link_type, file_name ));

    EPGE_DBG(("loadResource() <Input Param> resp_location =[%d] resp_action =[%d] girgit_action =[%d]",
        resp_location, resp_action, girgit_action));

    getResourcePoolStructureFromGirgitAction(girgit_action, resp_type, link_type, &resp);
    getSplitResourceStructureFromResLocation(resp, resp_location, &split_res);
    /*Allocate memory for global resource structure*/
    status = allocateMemoryForResourceData(split_res);
    if(status == OK)
    {
        EPGE_DBG(("loadResource() <Updated the file name and load split files>"));

        status = updateFirstFileName(split_res, file_name);
        status = loadSplitFiles(resp, resp_type, link_type, resp_location, resp_action, girgit_action);
    }
    if(status != OK)
    {
        EPGE_DBG(("loadResource() <Load failed. Free the map and global resource structure>"));

        if(link_type != LINK_TYPE_BASE)
        {
            resp_type -= LINK_OFFSET;
            link_type = LINK_TYPE_BASE;
        }
        /* Free the map and the global resource structure in case of load failure*/
        ENGAPIResourcePoolFreeResourceCache(girgit_action, resp_location, resp_type, link_type);
    }

    EPGE_DBG(("loadResource() resp_type =[%u], girgit_action =[%u], return status =[%u]",resp_type,girgit_action,status));
    return status;
}

/* Method to save the base/link split files of the resource*/
STATUS saveSplitFiles(_in_ RESOURCE_POOL *resp, _in_ UBYTE resp_location)
{
    STATUS          status          = FFS_ERR_NOT_SUPPORTED;
#ifdef FEATURE_FFS
    SPLIT_RESOURCE  split_res       = {0};
    UBYTE           *pFile          = NULL;
    ULONG           fSize           = 0;
    ULONG           fileId          = 0;
    BYTE            split_count     = 0;

    /* Support for saving to Disk to be added in future*/
    if(resp != NULL)
    {
        /* Since data loaded from DSMCC is to be saved to FFS, get the global resource
           data loaded from DSMCC. */
        split_res = resp->res[DSMCC - 1];
        do
        {
            if(IS_MEMORY_ALLOCATED_FOR_RESOURCE(resp, DSMCC, split_count))
            {
                pFile = ((split_res.rdata) + split_count)->pFiledata;
                fSize = ((split_res.rdata) + split_count)->size;
                if((pFile != NULL) && fSize > 0)
                {
                    status = ENGAPIStorageGetFile(((split_res.rdata)+split_count)->pFileName, O_RDWR, fSize, TRUE, &fileId);
                    if(FFS_ERR_OK == status)
                    {
                        status =  ENGAPIStorageWriteFile(fileId,0, pFile,fSize);
                        status |= ENGAPIStorageCloseFile(fileId);
                    }
                }
            }
            else
            {
                status = ERROR;
            }
            split_count++;
        }
        while((status == FFS_ERR_OK) && split_count < split_res.num_files);
    }
    else
    {
        EPGE_DBG(("saveSplitFiles() <INVALID input> resp =[0x%x]", resp));
    }
#endif /* FEATURE_FFS */
    EPGE_DBG(("saveSplitFiles() return status =[%u]",status));
    return status;
}

/* Method to request Core to open a file from network, it will also load the link files if present*/
STATUS loadDSMCC(_in_ SPLIT_RESOURCE *split_res, _in_ UBYTE resp_type, _in_ UBYTE link_type, _in_ ULONG resp_listener_id, _in_ BYTE *num_files_opened, _in_ BYTE girgit_action)
{
    STATUS          status          = OK;
    UBYTE           temp_url[MAX_DSMCC_URL_LEN] = {0};
    UBYTE           resolution_type = 0;

    if(resp_type != ID_GRAPHICS && resp_type != ID_GLBCFG && resp_type != ID_GRAPHICS_LINK && resp_type != ID_CONFIG && \
            resp_type != ID_URL && resp_type != ID_URL_LINK)
    {
        /*If the current file acquired from Core is the last base split file and the resource has link files,
        request Core to open the first link split file.*/
        if((link_type == LINK_TYPE_BASE) && (*num_files_opened == split_res->num_files))
        {
            if(CLIENT_GetResolutionsToAcquire() == RESOLUTIONS_TO_ACQUIRE)
            {
                for(resolution_type = LINK_TYPE_SD; resolution_type <= MAX_RESOLUTION; resolution_type++)
                {
                    if(f_link_resource_info[resp_type-1][resolution_type - 1].link_present)
                    {
                        strncpy((char*)temp_url, (char*)f_dsmcc_url, MAX_DSMCC_URL_LEN-1);
                        strcat((char*)temp_url, (char*)f_link_resource_info[resp_type-1][resolution_type - 1].link_file_name);

                        EPGE_DBG(("loadDSMCC() <Request core to open first link split file> temp_url =[%s]", temp_url));

                        status = COREFILE_Open(temp_url, (COREFILE_Callback)COREFILE_Handler, resp_type+LINK_OFFSET, resp_listener_id,
                                           f_link_resource_info[resp_type-1][resolution_type - 1].link_type, girgit_action);

                        memset(temp_url, 0, MAX_DSMCC_URL_LEN);
                    }
                }
            }
            else
            {
                resolution_type = f_link_type;
                if(f_link_resource_info[resp_type-1][resolution_type - 1].link_present)
                {
                    strncpy((char*)temp_url, (char*)f_dsmcc_url, MAX_DSMCC_URL_LEN-1);
                    strcat((char*)temp_url, (char*)f_link_resource_info[resp_type-1][resolution_type - 1].link_file_name);

                    EPGE_DBG(("loadDSMCC() <Request core to open first link split file> temp_url =[%s]", temp_url));

                    status = COREFILE_Open(temp_url, (COREFILE_Callback)COREFILE_Handler, resp_type+LINK_OFFSET, resp_listener_id,
                                       f_link_resource_info[resp_type-1][resolution_type - 1].link_type, girgit_action);

                    memset(temp_url, 0, MAX_DSMCC_URL_LEN);
                }
            }
        }
        /*Request Core to open the next file, if the current file acquired by Core is not the last
        base or link split file for the resource*/
        if(*num_files_opened < split_res->num_files && (status == OK))
        {
            strncpy((char*)temp_url, (char*)f_dsmcc_url, MAX_DSMCC_URL_LEN-1);
            strcat((char*)temp_url, (char*)(((split_res->rdata)+*num_files_opened)->pFileName));

            EPGE_DBG(("loadDSMCC() <Request core to open the next file> temp_url =[%s]", temp_url));

            status = COREFILE_Open(temp_url, (COREFILE_Callback)COREFILE_Handler, resp_type, resp_listener_id,
                                   link_type, girgit_action);
        }
    }

    EPGE_DBG(("loadDSMCC() Resource type =[%d] status =[%u]", resp_type, status));
    return status;
}

static void ResetTempData(_in_ UBYTE resp_type)
{
    UBYTE resolution_type = 0;

    EPGE_DBG(("ResetTempData() <Resetting the split file information> resp_type =[%d]", resp_type));

    /* dsmcc_url is not reset here, since we maintain a common url for all the resources being
    updated in a DU. We need the url for posting file open requests to Core. */
    if(resp_type == ID_SCREENS || resp_type == ID_IMAGES || resp_type == ID_STRINGS)
    {
        for(resolution_type = LINK_TYPE_BASE; resolution_type <= MAX_RESOLUTION; resolution_type++)
        {
            f_is_first_split_file[resp_type-1][resolution_type] = FALSE;
        }
    }
    else
    {
        EPGE_DBG(("ResetTempData() <split file information is NOT Reset since given resource type is not supported>"));
    }
}

/*Reset the link file information */
static void ResetLinkData(_in_ UBYTE resp_type)
{
    UBYTE resolution_type = 0;

    EPGE_DBG(("ResetLinkData() <Resetting the link resource information> resp_type =[%d]", resp_type));

    /*ULive00996277-If this check is not added, the resetting of f_link_resource_info
      will corrupt f_resource_pool*/
    if(TRUE == IsLinkResourceParsedInEngine(resp_type))
    {
        for(resolution_type = LINK_TYPE_SD; resolution_type <= MAX_RESOLUTION; resolution_type++)
        {
            f_link_resource_info[resp_type-1][resolution_type - 1].link_present = FALSE;
            f_link_resource_info[resp_type-1][resolution_type - 1].link_type = 0;
            memset(f_link_resource_info[resp_type-1][resolution_type - 1].link_file_name, '\0', MAX_RES_FILE_NAME_LEN);
        }
    }
}

/* Method to get the loaded resources mask*/
static ULONG GetLoadedResourceList(_in_ BYTE girgit_action, _in_ UBYTE resp_location, _in_ UBYTE link_type)
{
    ULONG loaded_resources_mask = 0;
    BYTE res_index = 0, file_index = 0;
    UBYTE resp_type = ID_SCREENS;
    RESOURCE_POOL *resp = NULL;
    SPLIT_RESOURCE *split_res = NULL;

    EPGE_DBG(("GetLoadedResourceList() <Input Param> girgit_action =[%d] resp_location =[%d] link_type =[%d]",
        girgit_action, resp_location, link_type));

    if(link_type != LINK_TYPE_BASE)
    {
        resp_type += LINK_OFFSET;
        EPGE_DBG(("GetLoadedResourceList() <Resource type is changed to link resource type> resp_type =[%d]",resp_type));

    }
    for(res_index = resp_type; res_index < resp_type+LINK_OFFSET; res_index++)
    {
        getResourcePoolStructureFromGirgitAction(girgit_action, res_index, link_type, &resp);
        getSplitResourceStructureFromResLocation(resp, resp_location, &split_res);
        if(split_res->num_files != 0)
        {
            for(file_index = 0; file_index < split_res->num_files; file_index++)
            {
                /* Check if data of all split files are valid */
                if(((split_res->rdata) + file_index)->pFiledata == NULL)
                {
                    break;
                }
            }
            /* Add the resource mask to loaded_resources_mask if all the split files
            of the resource have been loaded */
            if(file_index == split_res->num_files)
            {
                loaded_resources_mask |= (1 << (res_index-1));
            }
        }
    }
    EPGE_DBG(("GetLoadedResourceList() loaded_resources_mask =[0x%x]",loaded_resources_mask));

    return loaded_resources_mask;
}

/* Method to parse the header information from the resource file */
static void parseHeader(_out_ RESOURCE_HEADER *res_header, _in_ UBYTE *resp_data, _out_ USHORT *num_of_byte_to_skip)
{
	EPGE_DBG(("parseHeader() <Parsing the Header>"));

    memcpy(res_header, resp_data, sizeof(RESOURCE_HEADER));
    ChangeEndian(&(res_header->serVersion));
    ChangeEndian(&(res_header->fileVersion));

	EPGE_DBG(("parseHeader() <out param> serVersion =[%u] serVersion =[%u]", res_header->serVersion, res_header->fileVersion));

    *num_of_byte_to_skip = sizeof(res_header->serVersion) + sizeof(res_header->fileVersion)
    + sizeof(res_header->linkPresent);

	EPGE_DBG(("parseHeader() <out param> linkPresent =[%d] linkCount =[%d]", res_header->linkPresent, res_header->linkCount));
}

/*Method to check if the serial version of the resource file matches the serial version
expected to be parsed by Engine */
static BOOLEAN validateVersion(_in_ UBYTE resp_type,  _in_ RESOURCE_HEADER *res_header)
{
    BOOLEAN is_same_ser_version = FALSE;

	EPGE_DBG(("validateVersion() <input param> resp_type =[%d] serVersion =[%u]",
				resp_type, res_header->serVersion));
	EPGE_DBG(("validateVersion() <Validating the version for given resource>"));

    switch(resp_type)
    {
        case ID_SCREENS:
                /* ULive00493963-EPGEngine 6.3.8-Screen serialization check to be removed from Engine
                Since DUIF can only interpret the screen data, validation can be done by DUIF.
                Hence the validation checks for screen version are removed in engine to avoid the dependency
                on Engine whenever the serialization version has to be updated.
                */
                is_same_ser_version = TRUE;
                EPGE_DBG(("validateVersion() <Valid SCREEN version>"));
            break;

        case ID_IMAGES:
            if(res_header->serVersion >= SERIALISATION_VERSION_IMAGES &&
               res_header->serVersion < IMAGES_MAX_SERIALISATION_VERSION )
            {
                /*Image parser in Engine has to be backward compatible*/
                is_same_ser_version = TRUE;
				EPGE_DBG(("validateVersion() <Valid IMAGE version>"));
            }
            break;

        case ID_STRINGS:
            if(res_header->serVersion == SERIALISATION_VERSION_STRINGS)
            {
                is_same_ser_version = TRUE;
				EPGE_DBG(("validateVersion() <Valid STRING version>"));
            }
            break;

        case ID_GRAPHICS:
        case ID_GRAPHICS_LINK:
            if(res_header->serVersion == SERIALISATION_VERSION_GRAPHICS)
            {
                is_same_ser_version = TRUE;
				EPGE_DBG(("validateVersion() <Valid GRAPHICS version>"));
            }
            break;

        case ID_GLBCFG:
            if(res_header->serVersion == SERIALISATION_VERSION_GLBCFG)
            {
                is_same_ser_version = TRUE;
				EPGE_DBG(("validateVersion() <Valid GLBCFG version>"));
            }
            break;

        case ID_ANIMATION_SCHEMES:
			/* ULive00897874 : Remove version check to avoid dependency of DUIF with Engine */
                is_same_ser_version = TRUE;
                EPGE_DBG(("validateVersion() <Valid ANIMATION SCHEMES version>"));
            break;

	 case ID_ANIMATION_MAP:
            if(res_header->serVersion == SERIALISATION_VERSION_ANIMATION_MAP)
            {
                is_same_ser_version = TRUE;
				EPGE_DBG(("validateVersion() <Valid ANIMATION MAP version>"));
            }
            break;

        case ID_STYLES:
			/* ULive00897874 : Remove version check to avoid dependency of DUIF with Engine */
                is_same_ser_version = TRUE;
                EPGE_DBG(("validateVersion() <Valid STYLES version>"));
            break;

        default:
            break;
    }
    /*Temporary change till all EPGs use the new generator with split file support*/
    if(res_header->serVersion == SERIALISATION_VERSION_GENERAL)
    {
        is_same_ser_version = TRUE;
		EPGE_DBG(("validateVersion() <Valid version>"));
    }

    return is_same_ser_version;
}

/*Method to parse the link information from the base file*/
static void parseLinkInfo(_in_ UBYTE resp_type, _in_ RESOURCE_HEADER *res_header, _in_ UBYTE *resp_data, _in_ USHORT *num_of_byte_to_skip)
{
    USHORT      link_index = 0;
    UBYTE       link_file_name_size = 0;
    UBYTE       link_type = 0;
    EPGE_DBG(("parseLinkInfo() <Parsing the base file>"));

    for(link_index = 0; link_index < res_header->linkCount; link_index++)
    {
        /* Get the link type */
        memcpy(&(link_type), (resp_data + *num_of_byte_to_skip), sizeof(UBYTE));
        *num_of_byte_to_skip += sizeof(UBYTE);

        EPGE_DBG(("parseLinkInfo() %d. link_type =[%d]", link_index, link_type));

        /* Get the link file name length */
        memcpy(&link_file_name_size,(resp_data + *num_of_byte_to_skip),sizeof(UBYTE));
        *num_of_byte_to_skip += sizeof(UBYTE);

        EPGE_DBG(("parseLinkInfo() %d. link_file_name_size =[%d]", link_index, link_file_name_size));

        /* Update the global link info */
        f_link_resource_info[resp_type-1][link_type - 1].link_present = TRUE;
        f_link_resource_info[resp_type-1][link_type - 1].link_type = link_type;
        memcpy(f_link_resource_info[resp_type-1][link_type - 1].link_file_name, (resp_data + *num_of_byte_to_skip), link_file_name_size);
        f_link_resource_info[resp_type-1][link_type - 1].link_file_name[link_file_name_size] = '\0';

        EPGE_DBG(("parseLinkInfo() %d. link_file_name =[%s]", link_index, f_link_resource_info[resp_type-1][link_type-1].link_file_name));

        *num_of_byte_to_skip += link_file_name_size;
    }
}

/* Method to get the resource file name from the URL. */
static void getFileNameFromUrl(_in_ UBYTE *url, _out_ UBYTE *file_name)
{
    UBYTE *temp_file_name = NULL;

	temp_file_name = (UBYTE *)strrchr((char *)url, '/');
	if(temp_file_name != NULL)
	{
		temp_file_name++;
		strcpy((char *)file_name, (char *)temp_file_name);
	}
	else
	{
		strcpy((char *)file_name, (char *)url);
	}
	EPGE_DBG(("getFileNameFromUrl() url =[%s] \t file_name =[%s]", url,file_name));
}

/* Method to get the resource file names*/
static void getResourceFileNames(RESOURCE_POOL *resp, UBYTE *file_name, BYTE *split_count, BYTE arr_index)
{
    SPLIT_RESOURCE          split_res       = {0};
    BYTE                    length          = 0;

    split_res = resp->res[DSMCC-1];

    EPGE_DBG(("getResourceFileNames() <Number of split file> split_res.num_files =[%d]", split_res.num_files));

    while(*split_count < split_res.num_files)
    {
        if(IS_MEMORY_ALLOCATED_FOR_RESOURCE(resp, DSMCC, *split_count))
        {
            /* Get the length of the split file name */
            length = strlen( (char *)((split_res.rdata)+*split_count)->pFileName);
            /* Copy the split file name from global structure to file_name */
            memcpy((char *)(file_name + ((*split_count+arr_index) * MAX_RES_FILE_NAME_LEN)), (char *)(((split_res.rdata)+*split_count)->pFileName), length);
            *(file_name + ((*split_count+arr_index) * MAX_RES_FILE_NAME_LEN) + length) = '\0';
            EPGE_DBG(("getResourceFileNames() file_name =[%s]", file_name + ((*split_count+arr_index) * MAX_RES_FILE_NAME_LEN)));
            (*split_count)++;
        }
    }
}

/*Method to get the global resource map from girgit action */
static void doResourceMapEntryFromGirgitAction(_in_ BYTE girgit_action, _in_ UBYTE resp_type, _in_out_ void *resm_head, _in_ BYTE resm_action)
{
	IMAGE_RESOURCE_MAP_ENTRY	**image_res_map	= NULL;
	RESOURCE_MAP_ENTRY			**res_map		= NULL;
	ANIMATIONMAP_ENTRY			**animation_map	= NULL;

	EPGE_DBG(("doResourceMapEntryFromGirgitAction() <Input Param> girgit_action =[%d] resp_type =[%d] resm_action =[%d]",
			girgit_action, resp_type, resm_action));

	switch(girgit_action)
	{
		case RESOURCE_TYPE_DU:
		case RESOURCE_TYPE_THEMES:
		case RESOURCE_TYPE_AD:
			switch(resp_type)
			{
				case ID_IMAGES:
				{
					IMAGE_RESOURCE_MAP_ENTRY **resm_entry = (IMAGE_RESOURCE_MAP_ENTRY **)resm_head;

					if (girgit_action == RESOURCE_TYPE_AD)
					{
						image_res_map = &f_adImageResMap;
					}
					else
					{
						image_res_map = &f_imageResMap;
					}

					if(resm_action == RESOURCE_MAP_GET)
					{
						*resm_entry = *image_res_map;
					}
					else if(resm_action == RESOURCE_MAP_PUT)
					{
						*image_res_map = *resm_entry;
					}
				}
				break;

				case ID_SCREENS:
				{
					RESOURCE_MAP_ENTRY **resm_entry = (RESOURCE_MAP_ENTRY **)resm_head;

					if (girgit_action == RESOURCE_TYPE_AD)
					{
						res_map = &f_adScrResMap;
					}
					else
					{
						res_map = &f_scrResMap;
					}

					if(resm_action == RESOURCE_MAP_GET)
					{
						*resm_entry = *res_map;
					}
					else if(resm_action == RESOURCE_MAP_PUT)
					{
						*res_map = *resm_entry;
					}
				}
				break;

				case ID_STRINGS:
				{
					RESOURCE_MAP_ENTRY **resm_entry = (RESOURCE_MAP_ENTRY **)resm_head;

					if (girgit_action == RESOURCE_TYPE_AD)
					{
						res_map = &f_adStrResMap;
					}
					else
					{
						res_map = &f_strResMap;
					}

					if(resm_action == RESOURCE_MAP_GET)
					{
						*resm_entry = *res_map;
					}
					else if(resm_action == RESOURCE_MAP_PUT)
					{
						*res_map = *resm_entry;
					}
				}
				break;

				case ID_ANIMATION_SCHEMES:
				{
					RESOURCE_MAP_ENTRY **resm_entry = (RESOURCE_MAP_ENTRY **)resm_head;

					if (girgit_action == RESOURCE_TYPE_AD)
					{
						res_map = &f_adSchemeResMap;
					}
					else
					{
						res_map = &f_schemeResMap;
					}

					if(resm_action == RESOURCE_MAP_GET)
					{
						*resm_entry = *res_map;
					}
					else if(resm_action == RESOURCE_MAP_PUT)
					{
						*res_map = *resm_entry;
					}
				}
				break;

				case ID_ANIMATION_MAP:
				{
					ANIMATIONMAP_ENTRY **resm_entry = (ANIMATIONMAP_ENTRY **)resm_head;

					if (girgit_action == RESOURCE_TYPE_AD)
					{
						animation_map = &f_adAnimationMap;
					}
					else
					{
						animation_map = &f_animationMap;
					}

					if(resm_action == RESOURCE_MAP_GET)
					{
						*resm_entry = *animation_map;
					}
					else if(resm_action == RESOURCE_MAP_PUT)
					{
						*animation_map = *resm_entry;
					}
				}
				break;

                case ID_STYLES:
                {
                    RESOURCE_MAP_ENTRY **resm_entry = (RESOURCE_MAP_ENTRY **)resm_head;

                    if (girgit_action == RESOURCE_TYPE_AD)
                    {
                        res_map = &f_adStylesResMap;
                    }
                    else
                    {
                        res_map = &f_stylesResMap;
                    }

                    if(resm_action == RESOURCE_MAP_GET)
                    {
                        *resm_entry = *res_map;
                    }
                    else if(resm_action == RESOURCE_MAP_PUT)
                    {
                        *res_map = *resm_entry;
                    }
                }
                break;

				default:
					EPGE_DBG(("doResourceMapEntryFromGirgitAction() <Invalid resp_type>"));
					break;

			}
			break;

		default:
			EPGE_DBG(("doResourceMapEntryFromGirgitAction() <Invalid girgit_action>"));
			break;
	}
}

/*Method to get the global resource pool structure from girgit action */
static void getResourcePoolStructureFromGirgitAction(_in_ BYTE girgit_action, _in_ UBYTE resp_type, _in_ UBYTE link_type,_out_ RESOURCE_POOL **resp)
{
    EPGE_DBG(("getResourcePoolStructureFromGirgitAction() <Input Param>\n"
                "girgit_action =[%d] resp_type =[%d]", girgit_action, resp_type));

    if(link_type == LINK_TYPE_BASE)
    {
        link_type = LINK_TYPE_SD;
    }
    switch(girgit_action)
    {
        case RESOURCE_TYPE_DU:
            EPGE_DBG(("getResourcePoolStructureFromGirgitAction() <RESOURCE_TYPE_DU>"));
            *resp = &f_resource_pool[resp_type-1][link_type - 1];
            break;

        case RESOURCE_TYPE_THEMES:
            EPGE_DBG(("getResourcePoolStructureFromGirgitAction() <RESOURCE_TYPE_THEMES>"));
            *resp = &f_theme[resp_type-1][link_type - 1];
            break;

        case RESOURCE_TYPE_AD:
            EPGE_DBG(("getResourcePoolStructureFromGirgitAction() <RESOURCE_TYPE_AD>"));
            *resp = &f_ad[resp_type-1][link_type - 1];
            break;

        default:
            EPGE_DBG(("getResourcePoolStructureFromGirgitAction() <INVALID Girgit Action>"));
            *resp = NULL;
            break;
    }
}

static void getSplitResourceStructureFromResLocation(_in_ RESOURCE_POOL *resp, _in_ UBYTE resp_location, _out_ SPLIT_RESOURCE **split_res)
{
    if(resp != NULL && split_res != NULL)
    {
        /*Since we maintain the same structure for resources loaded from DSMCC,FFS and Disk,
          resp_location should be made DSMCC to access the data loaded from FFS and Disk*/
        resp_location = (resp_location == FLASH) ? FLASH : DSMCC;
        *split_res = &(resp->res[resp_location-1]);
		EPGE_DBG(("getSplitResourceStructureFromResLocation() resp_location =[%d] split_res =[0x%x]", resp_location, split_res));
    }
    else
    {
		EPGE_DBG(("getSplitResourceStructureFromResLocation() <INVALID input> resp =[0x%x] split_res =[0x%x]", resp, split_res));
    }
}

/* Parse the Scheme Structure and Create the Scheme Map*/
static STATUS
parseAnimationScheme(_out_ RESOURCE_POOL *resp, _in_ UBYTE resp_location, _in_ UBYTE *resp_data, _in_ ULONG resp_size, _in_ UBYTE link_type, _in_ BYTE resp_action, _in_ BYTE girgit_action)
{
	STATUS	status	= ERROR;
	USHORT	size	= 0;
	UBYTE  scheme_index   = 0;
	RESOURCE			*scheme_resp_data	   = NULL;
	RESOURCE			*scheme_resp_data_start 	 = NULL;
	RESOURCE_MAP_ENTRY	 *resm_entry		 = NULL;
	RESOURCE_MAP_ENTRY	 *resm_head 		= NULL;
	USHORT				num_of_byte_to_skip = 0;
	UBYTE				num_of_schemes	   = 0;
	RESOURCE_HEADER			res_header		= {0};
	BOOLEAN is_valid_version = TRUE;

	EPGE_DBG(("parseAnimationScheme() <input param> resp_location =[%d]\n"
				"resp_data =[0x%x] resp_size =[%d] resp_action =[%d] girgit_action =[%d]",
				resp_location, resp_data, resp_size, resp_action, girgit_action));

	doResourceMapEntryFromGirgitAction(girgit_action, ID_ANIMATION_SCHEMES, &resm_head, RESOURCE_MAP_GET);
	if(resp_data != NULL)
	{
		memcpy(&res_header, resp_data, sizeof(RESOURCE_POOL_HEADER));
		num_of_byte_to_skip +=sizeof(RESOURCE_POOL_HEADER);

		ChangeEndian(&(res_header.serVersion));
		ChangeEndian(&(res_header.fileVersion));

		is_valid_version = validateVersion(ID_ANIMATION_SCHEMES, &res_header);

		if(is_valid_version == TRUE)
		{
			if(SERIALISATION_VERSION_ANIMATION_SCHEMES_LINK_FILE == res_header.serVersion)
			{
				/* Get the link present flag */
				res_header.linkPresent	= *(resp_data+num_of_byte_to_skip);
				num_of_byte_to_skip += sizeof(UBYTE);

				/* Get the link cont */
				res_header.linkCount	= *(resp_data+num_of_byte_to_skip);

				/* parse and store the list of link file names presented in basefile */
				if(res_header.linkPresent == LINK_TYPE_BASE)
				{
					EPGE_DBG(("parseAnimationScheme() <Parsing the link info from Base file>"));
					num_of_byte_to_skip +=	sizeof(UBYTE);
					parseLinkInfo(ID_ANIMATION_SCHEMES, &res_header, resp_data, &num_of_byte_to_skip);
				}
			}

			resp->res[resp_location-1].num_files = 1;

			/* Extract the no. of schemes present in the binary */
			num_of_schemes = *(resp_data+num_of_byte_to_skip);
			num_of_byte_to_skip += sizeof(UBYTE);

			size = (USHORT)(sizeof(RESOURCE) * num_of_schemes);
			EPGE_DBG(("parseAnimationScheme() num_of_schemes =[%d] size =[%d]", num_of_schemes, size));

			if((size != 0) && ((link_type == f_link_type) || (LINK_TYPE_BASE == link_type)))
			{
				/* Allocate memory for the total no.of screens */
				scheme_resp_data = APIMalloc(size);

				if(scheme_resp_data != NULL)
				{
                    EPGE_DBG(("parseAnimationScheme() <Malloc succes> size =[%d] scheme_resp_data =[0x%x]", size, scheme_resp_data));

					scheme_resp_data_start = scheme_resp_data;
					/* Load the Resource Map into Memory */
					memcpy(scheme_resp_data, (resp_data + num_of_byte_to_skip), size);

					/* Iterate through the scheme Header and Update the Links */
					for(scheme_index = 0; scheme_index < num_of_schemes; scheme_index++)
					{
						/* */
						resm_entry = NULL;

						/* Endian Conversion */
						ChangeEndian(&(scheme_resp_data->res_id));
						ChangeEndian(&(scheme_resp_data->res_size));
						ChangeEndian(&(scheme_resp_data->res_ref));

                        EPGE_DBG(("parseAnimationScheme() %d. res_id =[%d] res_size =[%d] res_ref[0x%x]",
                        		scheme_index, scheme_resp_data->res_id, scheme_resp_data->res_size, scheme_resp_data->res_ref));

						resm_entry = APIMalloc(sizeof(RESOURCE_MAP_ENTRY));
						if(resm_entry != NULL)
						{
                            EPGE_DBG(("parseAnimationScheme() <Malloc succes> size =[%d] resm_entry =[0x%x]",
                            		sizeof(RESOURCE_MAP_ENTRY), resm_entry));

							resm_entry->res.res_id = scheme_resp_data->res_id;
							resm_entry->res.res_size = scheme_resp_data->res_size;
							resm_entry->res.res_ref = (scheme_resp_data->res_ref) + (ULONG)resp_data ;
							resm_entry->link_type = link_type;
							resm_entry->next=NULL;

							if(resp_location == DSMCC)
							{
								UpdateResourceMap(resm_entry, &resm_head);
							}
							else
							{
								AddEntryToResMap(resm_entry, &resm_head);
							}
						}
						else
						{
							EPGE_FATAL_DBG(("parseAnimationScheme() <Malloc failed> size=[%d]", sizeof(RESOURCE_MAP_ENTRY)));
							break;
						}
						scheme_resp_data++;
					}
					if(scheme_resp_data_start != NULL)
					{
						APIFree(scheme_resp_data_start);
						scheme_resp_data_start = NULL;
					}
				}
				else
				{
					EPGE_FATAL_DBG(("parseAnimationScheme() <Malloc failed> size=[%d]", size));
				}
			}
			resp->file_version = res_header.fileVersion;
			resp->serial_version = res_header.serVersion;
			EPGE_DBG(("parseAnimationScheme() file_version =[%d] serial_version =[%d]", resp->file_version, resp->serial_version));
		}
	}

	if(is_valid_version == TRUE)
	{
		if(resp_action != RESPOOL_ACTION_RELOAD)
		{
			switch(resp_location)
			{
				case FLASH:
				if (resp_data == NULL)
				{
					EPGE_DBG(("parseAnimationScheme() <Freeing Animation Map resource store in FLASH>"));
					FreeResMap(0, &resm_head);
				}
				else
				{
					EPGE_DBG(("parseAnimationScheme() <Updating the resource pool of Animation Map store in FLASH>"));
					(resp->res[FLASH-1].rdata)->pFiledata = resp_data;
					(resp->res[FLASH-1].rdata)->size = resp_size;
				}
				break;

				case DSMCC:
				if (resp_data == NULL)
				{
				EPGE_DBG(("parseAnimationScheme() <Freeing Animation Map resource store in global resource>"));

				FreeResMap(0, &resm_head);
				if((resp->res[DSMCC-1].rdata)->pFiledata)
				{
					APIFree((resp->res[DSMCC-1].rdata)->pFiledata);
				}
				(resp->res[DSMCC-1].rdata)->pFiledata = NULL;
				(resp->res[DSMCC-1].rdata)->size = 0;
				}
				else
				{
					EPGE_DBG(("parseAnimationScheme() <Updating the resource pool of Animation Map store in global resource>"));

					if((resp->res[DSMCC-1].rdata)->pFiledata)
					{
						APIFree(((resp->res[DSMCC-1].rdata))->pFiledata);
						(resp->res[DSMCC-1].rdata)->pFiledata = NULL;
					}
					(resp->res[DSMCC-1].rdata)->pFiledata = resp_data;
					(resp->res[DSMCC-1].rdata)->size = resp_size;
				}
				break;
			}
		}
		status = OK;
		doResourceMapEntryFromGirgitAction(girgit_action, ID_ANIMATION_SCHEMES, &resm_head, RESOURCE_MAP_PUT);
	}

	EPGE_DBG(("parseAnimationScheme() resp_location =[%u], return status =[%u]",resp_location, status));
	return status;
}


/* get image data */
static STATUS
getAnimationMapDataFromId(_in_ BYTE girgit_action, _in_ ULONG res_id, _out_ UBYTE **res_data, _out_ ULONG *res_size,
                      _in_ ANIMATIONMAP_ENTRY *resm_head, _in_ ULONG serial_version)
{
    STATUS              status              = ERROR;
    ANIMATIONMAP_ENTRY   *resm_entry         = NULL;
    ULONG		                count               = 0;
    ULONG				*num_animation_maps = NULL;

	EPGE_DBG(("getAnimationMapDataFromId() <Getting Animation Map Data>"));

	getNumAnimationMapFromGirgitAction(girgit_action, &num_animation_maps);

    if(res_id == FULL_RES_DATA_ID && num_animation_maps != NULL)
    {
		if(serial_version == SERIALISATION_VERSION_ANIMATION_MAP)
		{
			*res_size = ((*num_animation_maps) * sizeof(ANIMATIONMAP_RESOURCE)) + sizeof(ULONG);
			*res_data = APIMalloc((size_t)(*res_size));

			if(*res_data != NULL)
			{
				((ULONG *)*res_data)[0] = *num_animation_maps;
				ChangeEndian((ULONG *)*res_data);

				if(resm_head != NULL)
				{
					resm_entry = resm_head;
					while(resm_entry != NULL)
					{
						((ULONG *)*res_data)[++count] = resm_entry->animationmapRes.widget_id;
						ChangeEndian(&(((ULONG *)*res_data)[count]));

						((ULONG *)*res_data)[++count] = resm_entry->animationmapRes.scheme_id;
						ChangeEndian(&(((ULONG *)*res_data)[count]));

						resm_entry = resm_entry->next;
					}
				}
				status = OK;
			}
			else
			{
				EPGE_FATAL_DBG(("getAnimationMapDataFromId() <Malloc failed> size=[%ld]", (*res_size)));
			}
		}
    }

	EPGE_DBG(("getAnimationMapDataFromId() Return Status =[%d]", status));

    return status;
}

/* Free the Aniamtion map */
static void
FreeAnimationMap(_in_ BYTE girgit_action, _in_ UBYTE link_type, _in_ ANIMATIONMAP_ENTRY **resm_head)
{
    ANIMATIONMAP_ENTRY  *entryAnimationMapPrev = NULL;
    ANIMATIONMAP_ENTRY  *entryAnimationMapTemp = NULL;
    ULONG 				*num_animation_maps = NULL;

	EPGE_DBG(("FreeAnimationMap() <Freeing all the Entry in Animation Map> link_type =[%d]", link_type));

	getNumAnimationMapFromGirgitAction(girgit_action, &num_animation_maps);

    if(resm_head != NULL && num_animation_maps != NULL)
    {
        ANIMATIONMAP_ENTRY  *entryAnimationMap = *resm_head;
        while (entryAnimationMap != NULL)
        {
            if(entryAnimationMap->link_type == link_type)
            {
                if (entryAnimationMap == *resm_head)
                {
                    *resm_head = (*resm_head)->next;
                    entryAnimationMapPrev = *resm_head;
                }
                else
                {
                    entryAnimationMapPrev->next = entryAnimationMap->next;
                }

                entryAnimationMapTemp = entryAnimationMap;
                entryAnimationMap = entryAnimationMap->next;
                if(entryAnimationMapTemp != NULL)
                {
                    APIFree(entryAnimationMapTemp);
                    entryAnimationMapTemp = NULL;
                    (*num_animation_maps)--;
                }
            }
            else
            {
                entryAnimationMapPrev = entryAnimationMap;
                entryAnimationMap = entryAnimationMap->next;
            }
        }
    }
    else
    {
		EPGE_ERROR_DBG(("FreeAnimationMap() <FAILED to FREE!!! Invalid param>\n"
					"resm_head =[0x%x] num_animation_maps =[0x%x]",
					resm_head, num_animation_maps));
    }
}

/*Add new node to animation map table*/
static void
AddEntryToAnimationMap(_in_ BYTE girgit_action, _in_ ANIMATIONMAP_ENTRY *resm_entry, _in_ ANIMATIONMAP_ENTRY **resm_head)
{
	ULONG *num_animation_maps = NULL;

	EPGE_DBG(("AddEntryToAnimationMap() <Adding Entry to Animation Map>"));

	getNumAnimationMapFromGirgitAction(girgit_action, &num_animation_maps);

    if(resm_entry != NULL && resm_head != NULL && num_animation_maps != NULL)
    {
        if (*resm_head == NULL)
        {
            resm_entry->next = NULL;
        }
        else
        {
            resm_entry->next = *resm_head;
        }
        *resm_head = resm_entry;
        (*num_animation_maps)++;
    }
    else
    {
		EPGE_ERROR_DBG(("AddEntryToAnimationMap() <FAILED to ADD Entry!!! Invalid param>\n"
					"resm_entry =[0x%x] resm_head =[0x%x] num_animation_maps =[0x%x]",
					resm_entry, resm_head, num_animation_maps));
    }
}

/* Parse the Animation Map Structure and Create the Animation Map*/
static STATUS parseAnimationMap(_out_ RESOURCE_POOL *resp, _in_ UBYTE resp_location, _in_ UBYTE *resp_data, _in_ ULONG resp_size,_in_ UBYTE link_type, _in_ BYTE resp_action, _in_ BYTE girgit_action)
{
    STATUS  status  = ERROR;
    USHORT  size    = 0;
    UBYTE  map_index   = 0;
    ANIMATIONMAP_RESOURCE            *animationmap_data      = NULL;
    ANIMATIONMAP_RESOURCE            *animationmap_data_start      = NULL;
    ANIMATIONMAP_ENTRY   *resm_entry         = NULL;
    ANIMATIONMAP_ENTRY   *resm_head         = NULL;
    USHORT              num_of_byte_to_skip = 0;
    UBYTE               num_of_maps     = 0;
    RESOURCE_HEADER res_header = {0};
    BOOLEAN is_valid_version = TRUE;

    EPGE_DBG(("parseAnimationMap() <input param> resp_location =[%d]\n"
            "resp_data =[0x%x] resp_size =[%d] link_type =[%d] resp_action =[%d] girgit_action =[%d]",
            resp_location, resp_data, resp_size, link_type, resp_action, girgit_action));

    EPGE_DBG(("parseAnimationMap() <Parsing Animation Map>"));

    doResourceMapEntryFromGirgitAction(girgit_action, ID_ANIMATION_MAP, &resm_head, RESOURCE_MAP_GET);
    if(resp_data != NULL)
    {
        parseHeader(&res_header, resp_data, &num_of_byte_to_skip);
        is_valid_version = validateVersion(ID_ANIMATION_MAP, &res_header);
        if(is_valid_version == TRUE)
        {
         if(res_header.linkPresent == LINK_TYPE_BASE)
            {

                EPGE_DBG(("parseAnimationMap() <Parsing the Base file>"));

                num_of_byte_to_skip +=  sizeof(UBYTE);
                parseLinkInfo(ID_ANIMATION_MAP, &res_header, resp_data, &num_of_byte_to_skip);

                /* Free Base and link file maps on Dynamic update and recreate the map */
                EPGE_DBG(("parseAnimationMap() <Freeing the base and link file of Animation Map>"));
                FreeAnimationMap(girgit_action, link_type, &resm_head);
                FreeAnimationMap(girgit_action, f_link_type, &resm_head);
            }
            resp->res[resp_location-1].num_files = 1;

         /* Extract the no. of animation maps present in the binary */
                num_of_maps = *(resp_data+num_of_byte_to_skip);
             num_of_byte_to_skip += sizeof(UBYTE);

            size = (USHORT)(sizeof(ANIMATIONMAP_RESOURCE) * num_of_maps);
            EPGE_DBG(("parseAnimationMap() num_of_maps =[%d] size =[%d]", num_of_maps, size));

            if((size != 0) && ((link_type == f_link_type) || (LINK_TYPE_BASE == link_type)))
            {
                /* Allocate memory for the total no.of maps */
                animationmap_data = APIMalloc(size);
                if(animationmap_data != NULL)
                {
                    animationmap_data_start = animationmap_data;
                    /* Load the Resource Map into Memory */
                    memcpy(animationmap_data, (resp_data + num_of_byte_to_skip), size);

                    /* Iterate through the animation map Header and Update the Links */
                    for(map_index = 0; map_index < num_of_maps; map_index++)
                    {
                        /* */
                        resm_entry = NULL;

                        /* Endian Conversion */
                        ChangeEndian(&(animationmap_data->widget_id));
                        ChangeEndian(&(animationmap_data->scheme_id));

                        EPGE_DBG(("parseScreenResource() %d. widget_id =[%ld] scheme_id =[%ld]",
                                map_index, animationmap_data->widget_id, animationmap_data->scheme_id));

                        resm_entry = APIMalloc(sizeof(ANIMATIONMAP_ENTRY));
                        if(resm_entry != NULL)
                        {
                            resm_entry->animationmapRes.widget_id = animationmap_data->widget_id;
                            resm_entry->animationmapRes.scheme_id = animationmap_data->scheme_id;
                            resm_entry->link_type = link_type;
                            resm_entry->next=NULL;

                            AddEntryToAnimationMap(girgit_action, resm_entry, &resm_head);
                        }
                        else
                        {
                            EPGE_FATAL_DBG(("parseAnimationMap() <Malloc failed> size=[%d]", sizeof(ANIMATIONMAP_ENTRY)));
                            break;
                        }
                        animationmap_data++;
                    }
                    if(animationmap_data_start != NULL)
                    {
                        APIFree(animationmap_data_start);
                        animationmap_data_start = NULL;
                    }
                }
                else
                {
                    EPGE_FATAL_DBG(("parseAnimationMap() <Malloc failed> size=[%d]", size));
                }
            }
            resp->file_version = res_header.fileVersion;
            resp->serial_version = res_header.serVersion;
            EPGE_DBG(("parseAnimationMap() file_version =[%d] serial_version =[%d]", resp->file_version, resp->serial_version));

        }
    }

    if(is_valid_version == TRUE)
    {
        if(resp_action != RESPOOL_ACTION_RELOAD)
        {
            switch(resp_location)
            {
                case FLASH:
                    if (resp_data == NULL)
                    {
                        EPGE_DBG(("parseAnimationMap() <Freeing Animation Map resource store in FLASH>"));
                        FreeAnimationMap(girgit_action, link_type, &resm_head);
                    }
                    else
                    {
                        EPGE_DBG(("parseAnimationMap() <Updating the resource pool of Animation Map store in FLASH>"));
                        (resp->res[FLASH-1].rdata)->pFiledata = resp_data;
                        (resp->res[FLASH-1].rdata)->size = resp_size;
                    }
                    break;

                case DSMCC:
                    if (resp_data == NULL)
                    {
                        EPGE_DBG(("parseAnimationMap() <Freeing Animation Map resource store in global resource>"));

                        FreeAnimationMap(girgit_action, link_type, &resm_head);
                        if((resp->res[DSMCC-1].rdata)->pFiledata)
                        {
                            APIFree((resp->res[DSMCC-1].rdata)->pFiledata);
                        }
                        (resp->res[DSMCC-1].rdata)->pFiledata = NULL;
                        (resp->res[DSMCC-1].rdata)->size = 0;
                    }
                    else
                    {
                        EPGE_DBG(("parseAnimationMap() <Updating the resource pool of Animation Map store in global resource>"));

                        if((resp->res[DSMCC-1].rdata)->pFiledata)
                        {
                            APIFree((resp->res[DSMCC-1].rdata)->pFiledata);
                            (resp->res[DSMCC-1].rdata)->pFiledata = NULL;
                        }
                        (resp->res[DSMCC-1].rdata)->pFiledata = resp_data;
                        (resp->res[DSMCC-1].rdata)->size = resp_size;
                    }
                    break;
            }
        }
        status = OK;
        doResourceMapEntryFromGirgitAction(girgit_action, ID_ANIMATION_MAP, &resm_head, RESOURCE_MAP_PUT);
    }

    EPGE_DBG(("parseAnimationMap() resp_location =[%u], return status =[%u]",resp_location, status));
    return status;
}


/* Parse the Styles Structure and Create the Style Map*/
static STATUS parseStylesResource(_out_ RESOURCE_POOL *resp,
    _in_ UBYTE resp_location, _in_ UBYTE *resp_data, _in_ ULONG resp_size,
    _in_ UBYTE link_type, _in_ BYTE resp_action, _in_ BYTE girgit_action)
{
    STATUS              status                  = ERROR;
    USHORT              size                    = 0;
    UBYTE               style_index             = 0;
    RESOURCE            *style_resp_data        = NULL;
    RESOURCE            *style_resp_data_start  = NULL;
    RESOURCE_MAP_ENTRY  *resm_entry             = NULL;
    RESOURCE_MAP_ENTRY  *resm_head              = NULL;
    USHORT              num_of_byte_to_skip     = 0;
    ULONG               num_of_style            = 0;
    RESOURCE_HEADER     res_header              = {0};
    BOOLEAN             is_valid_version        = TRUE;

    EPGE_DBG(("parseStylesResource() <input param> resp_location =[%d]\n"
            "resp_data =[0x%x] resp_size =[%d] resp_action =[%d] girgit_action =[%d]",
            resp_location, resp_data, resp_size, resp_action, girgit_action));

    doResourceMapEntryFromGirgitAction(girgit_action, ID_STYLES, &resm_head, RESOURCE_MAP_GET);
    if(resp_data != NULL)
    {
        memcpy(&res_header, resp_data, sizeof(RESOURCE_POOL_HEADER));
        num_of_byte_to_skip +=sizeof(RESOURCE_POOL_HEADER);

        ChangeEndian(&(res_header.serVersion));
        ChangeEndian(&(res_header.fileVersion));

        is_valid_version = validateVersion(ID_STYLES, &res_header);

        if(is_valid_version == TRUE)
        {
            /* Get the link present flag */
            res_header.linkPresent  = *(resp_data+num_of_byte_to_skip);
            num_of_byte_to_skip += sizeof(UBYTE);

            /* Get the link cont */
            res_header.linkCount    = *(resp_data+num_of_byte_to_skip);

            /* parse and store the list of link file names presented in basefile */
            if(res_header.linkPresent == LINK_TYPE_BASE)
            {
                EPGE_DBG(("parseStylesResource() <Parsing the link info from Base file>"));
                num_of_byte_to_skip +=  sizeof(UBYTE);
                parseLinkInfo(ID_STYLES, &res_header, resp_data, &num_of_byte_to_skip);
            }

            resp->res[resp_location-1].num_files = 1;

            memcpy(&num_of_style, (resp_data+num_of_byte_to_skip), sizeof(ULONG));
            /* Endian Conversion */
            ChangeEndian(&(num_of_style));

            size = (USHORT)(sizeof(RESOURCE) * num_of_style);
            EPGE_DBG(("parseStylesResource() num_of_style =[%d] size =[%d]",
                    num_of_style, size));

            if((size != 0) && ((link_type == f_link_type) || (LINK_TYPE_BASE == link_type)))
            {
                /* Allocate memory for the total no.of screens */
                style_resp_data = APIMalloc(size);

                if(style_resp_data != NULL)
                {
                    EPGE_DBG(("parseStylesResource() <Malloc succes> size =[%d] "
                        "style_resp_data =[0x%x]", size, style_resp_data));

                    style_resp_data_start = style_resp_data;
                    /* Load the Resource Map into Memory */
                    memcpy(style_resp_data, (resp_data + num_of_byte_to_skip + (sizeof(ULONG))), size);

                    /* Iterate through the scheme Header and Update the Links */
                    for(style_index = 0; style_index < num_of_style; style_index++)
                    {
                        resm_entry = NULL;

                        /* Endian Conversion */
                        ChangeEndian(&(style_resp_data->res_id));
                        ChangeEndian(&(style_resp_data->res_size));
                        ChangeEndian(&(style_resp_data->res_ref));

                        EPGE_DBG(("parseStylesResource() %d. res_id =[%d] res_size =[%d] res_ref[0x%x]",
                                style_index, style_resp_data->res_id,
                                style_resp_data->res_size, style_resp_data->res_ref));

                        resm_entry = APIMalloc(sizeof(RESOURCE_MAP_ENTRY));
                        if(resm_entry != NULL)
                        {
                            EPGE_DBG(("parseStylesResource() <Malloc succes> size =[%d] resm_entry =[0x%x]",
                                    sizeof(RESOURCE_MAP_ENTRY), resm_entry));

                            resm_entry->res.res_id = style_resp_data->res_id;
                            resm_entry->res.res_size = style_resp_data->res_size;
                            resm_entry->res.res_ref = (style_resp_data->res_ref) + (ULONG)resp_data ;
                            resm_entry->link_type = link_type;
                            resm_entry->next=NULL;

                            if(resp_location == DSMCC)
                            {
                                UpdateResourceMap(resm_entry, &resm_head);
                            }
                            else
                            {
                                AddEntryToResMap(resm_entry, &resm_head);
                            }
                        }
                        else
                        {
                            EPGE_FATAL_DBG(("parseStylesResource() <Malloc failed> size=[%d]", sizeof(RESOURCE_MAP_ENTRY)));
                            break;
                        }
                        style_resp_data++;
                    }
                    if(style_resp_data_start != NULL)
                    {
                        APIFree(style_resp_data_start);
                        style_resp_data_start = NULL;
                    }
                }
                else
                {
                    EPGE_FATAL_DBG(("parseStylesResource() <Malloc failed> size=[%d]", size));
                }
            }
            resp->file_version = res_header.fileVersion;
            resp->serial_version = res_header.serVersion;
            EPGE_DBG(("parseStylesResource() file_version =[%d] serial_version =[%d]", resp->file_version, resp->serial_version));
        }
    }

    if(is_valid_version == TRUE)
    {
        if(resp_action != RESPOOL_ACTION_RELOAD)
        {
            switch(resp_location)
            {
                case FLASH:
                if (resp_data == NULL)
                {
                    EPGE_DBG(("parseStylesResource() <Freeing Styles resource store in FLASH>"));
                    FreeResMap(0, &resm_head);
                }
                else
                {
                    EPGE_DBG(("parseStylesResource() <Updating the resource pool of Styles store in FLASH>"));
                    (resp->res[FLASH-1].rdata)->pFiledata = resp_data;
                    (resp->res[FLASH-1].rdata)->size = resp_size;
                }
                break;

                case DSMCC:
                if (resp_data == NULL)
                {
                EPGE_DBG(("parseStylesResource() <Freeing Styles resource store in global resource>"));

                FreeResMap(0, &resm_head);
                if((resp->res[DSMCC-1].rdata)->pFiledata)
                {
                    APIFree((resp->res[DSMCC-1].rdata)->pFiledata);
                }
                (resp->res[DSMCC-1].rdata)->pFiledata = NULL;
                (resp->res[DSMCC-1].rdata)->size = 0;
                }
                else
                {
                    EPGE_DBG(("parseStylesResource() <Updating the resource pool of Styles store in global resource>"));

                    if((resp->res[DSMCC-1].rdata)->pFiledata)
                    {
                        APIFree(((resp->res[DSMCC-1].rdata))->pFiledata);
                        (resp->res[DSMCC-1].rdata)->pFiledata = NULL;
                    }
                    (resp->res[DSMCC-1].rdata)->pFiledata = resp_data;
                    (resp->res[DSMCC-1].rdata)->size = resp_size;
                }
                break;
            }
        }
        status = OK;
        doResourceMapEntryFromGirgitAction(girgit_action, ID_STYLES, &resm_head, RESOURCE_MAP_PUT);
    }

    EPGE_DBG(("parseStylesResource() resp_location =[%u], return status =[%u]",resp_location, status));
    return status;
}

/* Method will return TRUE, if the resource link type parsed by engine */
static BOOLEAN IsLinkResourceParsedInEngine(_in_ UBYTE resp_type)
{
	BOOLEAN ret = FALSE;

     if(resp_type == ID_SCREENS ||
        resp_type == ID_IMAGES ||
        resp_type == ID_STRINGS ||
        resp_type == ID_ANIMATION_MAP ||
        resp_type == ID_ANIMATION_SCHEMES ||
        resp_type == ID_STYLES )
	 {
		ret = TRUE;
		EPGE_DBG(("IsLinkResourceParsedInEngine() <Given resource type is PARSED in Engine> resp_type =[%d]", resp_type));
	 }
	 else
	 {
		EPGE_DBG(("IsLinkResourceParsedInEngine() <Given resource type is NOT PARSED in Engine> resp_type =[%d]", resp_type));
	 }
	 return ret;
}

static void getNumAnimationMapFromGirgitAction(_in_ BYTE girgit_action, _in_out_ ULONG **num_animation_maps)
{

	if (num_animation_maps != NULL)
	{
		if ((girgit_action == RESOURCE_TYPE_THEMES) || (girgit_action == RESOURCE_TYPE_DU))
		{
			*num_animation_maps = &f_num_animation_maps;
		}
		else if (girgit_action == RESOURCE_TYPE_AD)
		{
			*num_animation_maps = &f_num_ad_animation_maps;
		}
		EPGE_DBG(("getNumAnimationMapFromGirgitAction() girgit_action =[%d] num_animation_maps =[%u]",
				girgit_action, *num_animation_maps));
	}
	else
	{
		EPGE_DBG(("getNumAnimationMapFromGirgitAction() <invalid param>"));
	}
}

static BOOLEAN IsParsingCompleted(_in_ UBYTE resp_type,_in_ BYTE girgit_action,_in_ USHORT num_files_parsed)
{
    BOOLEAN ret = FALSE;
    UBYTE resolution_type = 0;
    RESOURCE_POOL* resp = NULL;
    USHORT  numOfFilesInResPool = 0;

    getResourcePoolStructureFromGirgitAction(girgit_action,resp_type,LINK_TYPE_BASE,&resp);

    if(resp->res[DSMCC-1].num_files != 0)
    {
        /* Base file parsed */
        numOfFilesInResPool = resp->res[DSMCC-1].num_files;
        if(CLIENT_GetResolutionsToAcquire() == RESOLUTIONS_TO_ACQUIRE)
        {
            for(resolution_type = LINK_TYPE_SD; resolution_type <= MAX_RESOLUTION; resolution_type++)
            {
                getResourcePoolStructureFromGirgitAction(girgit_action,resp_type + LINK_OFFSET,resolution_type,&resp);
                if((f_link_resource_info[resp_type-1][resolution_type-1].link_present == FALSE) || (resp->res[DSMCC-1].num_files != 0))
                {
                    /* Link file parsed or No Link */
                    numOfFilesInResPool += resp->res[DSMCC-1].num_files;
                }
                else
                {
                    /* Link file not parsed yet */
                    break;
                }

            }

            if((resolution_type > MAX_RESOLUTION) && (num_files_parsed == numOfFilesInResPool))
            {
                /* Base, all Link files are parsed and all files includiong spilit files are parsed */
                ret = TRUE;
            }
        }
        else
        {
            resolution_type = f_link_type;
            getResourcePoolStructureFromGirgitAction(girgit_action,resp_type + LINK_OFFSET,resolution_type,&resp);
            if((f_link_resource_info[resp_type-1][resolution_type-1].link_present == FALSE) || (resp->res[DSMCC-1].num_files != 0))
            {
                numOfFilesInResPool += resp->res[DSMCC-1].num_files;
                if(num_files_parsed == numOfFilesInResPool)
                {
                    ret = TRUE;
                }
            }
        }
    }
    return ret;
}

/* Incase of any load with url "file:\\" from DSMCC with girgit action DU engine is not allocating memory
 * for respool data as this load is from FLASH and core return the data pointer of
 * resource fron RAM copy. Same pointer can be used to access the data during parsing.
 * Usually we close all the core file after getting EV_OFS_OBJECT_ACQUIRE but in this
 * case as engine is not keeping the copy of core data
 * we need to close the file during free load resouce only.
 */
static void
CloseOFSFile(_in_ UBYTE res_type, _in_ UBYTE link_type, _in_ BYTE girgit_action)
{
    ENG_FILE_LIST_ENTRY *current = f_eng_file_list;
    ENG_FILE_LIST_ENTRY *prev   = NULL;
    ENG_FILE_LIST_ENTRY *temp   = NULL;
    RESOURCE_POOL   *resp       = NULL;
    SPLIT_RESOURCE *split_res   = NULL;
    BOOLEAN node_found = FALSE;
    USHORT res_index = 0;

    EPGE_DBG(("CloseOFSFile() Input params res_type = %d link_type = %d girgit_action=%d ",
            res_type, link_type, girgit_action));
    /* Remove this listener from our list */
    while (current != NULL)
    {
        if (((current->resp_type == res_type) || (current->resp_type == res_type +LINK_OFFSET ))
            && current->girgit_action == girgit_action && current->in_use)
        {
            if (current == f_eng_file_list)
            {
                /* reset the list of the head */
                f_eng_file_list = current->next;
            }
            else
            {
                /* re link the list around this node that will be removed */
                prev->next = current->next;
            }
            /* close the file*/
            EPGE_DBG(("CloseOFSFile  current->resp_type = %d current->girgit_action=%d ",
                current->resp_type, current->girgit_action));

            APIOfsObjectClose(current->file_data_tag);
            EPGE_DBG(("CloseOFSFile() APIOfsObjectClose Tag = 0x%x file_name = %s ",
                    current->file_data_tag, current->file_name));
            node_found = TRUE;
            if (current->file_name)
            {
                APIFree(current->file_name);
                current->file_name = NULL;
            }
            temp    = current;
            current = current->next;
            APIFree(temp);
            /*We are not breaking loop here as we need to go through all the node with macting resource type and girgit action and need to close the OFS file.*/
        }
        else
        {
            prev    = current;
            current = current->next;
        }
    }
    if (node_found)
    {
        getResourcePoolStructureFromGirgitAction(girgit_action, res_type, link_type,& resp);
        getSplitResourceStructureFromResLocation(resp, DSMCC, &split_res);
        EPGE_DBG(("CloseOFSFile() Nullified pFiledata for split_res->num_files=%d link_type = %d "
            "girgit_action=%d",split_res->num_files, link_type, girgit_action));
        for (res_index = 0; res_index < split_res->num_files; res_index++)
        {
            split_res->rdata[res_index].pFiledata = NULL;
        }
    }
}

static STATUS LoadStringResource(_in_ BYTE girgit_action, _in_ UBYTE resp_location)
{
    STATUS status = OK;
    RESOURCE_POOL *resp = NULL;

    EPGE_DBG(("LoadStringResource() <input params> girgit_action =[%d] resp_location =[%d]",
                girgit_action, resp_location));

    getResourcePoolStructureFromGirgitAction(girgit_action, ID_STRINGS, LINK_TYPE_BASE, &resp);
    if (IS_MEMORY_ALLOCATED_FOR_RESOURCE(resp, resp_location, 0)
        && resp->res[resp_location-1].rdata->pFiledata != NULL)
    {
        EPGE_DBG(("LoadStringResource() <Memory is ALLOCATED for the given base resource map>"));

        EPGE_DBG(("LoadStringResource() <Loading the String resource from Flash>"));
        status = parseStringResource(
                        resp, resp_location,
                        resp->res[resp_location-1].rdata->pFiledata,
                        resp->res[resp_location-1].rdata->size,
                        TRUE,LINK_TYPE_BASE, 0, RESPOOL_ACTION_LOAD,
                        girgit_action);
    }
    else
    {
        EPGE_DBG(("LoadStringResource() <Memory is NOT ALLOCATED for the given base resource map>"));
    }

    getResourcePoolStructureFromGirgitAction(girgit_action, ID_STRINGS_LINK, f_link_type, &resp);
    if (IS_MEMORY_ALLOCATED_FOR_RESOURCE(resp, resp_location, 0)
        && (resp->res[resp_location-1].rdata->pFiledata != NULL))
    {
        EPGE_DBG(("LoadStringResource() <Memory is ALLOCATED for the given link resource map>"));

        EPGE_DBG(("LoadStringResource() <Loading the String link resource from Flash>"));
        status = parseStringResource(
                    resp, resp_location,
                    resp->res[resp_location-1].rdata->pFiledata,
                    resp->res[resp_location-1].rdata->size,
                    TRUE,f_link_resource_info[ID_STRINGS-1][f_link_type -1].link_type,
                    0, RESPOOL_ACTION_LOAD, girgit_action);
    }
    else
    {
        EPGE_DBG(("LoadStringResource() <Memory is NOT ALLOCATED for the given link resource map>"));
    }
    return status;
}
#endif /* FEATURE_GIRGIT_1_0 */

