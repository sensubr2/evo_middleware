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
*  File Name           :  Respool.h                                           *
*  Author              :  Arunkumar C                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Application Resource pool    *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.2  $$Author:   latishg  $$Date:   Nov 17 2006 18:26:02  $ *
*                                                                             *
******************************************************************************/

#ifndef _RESPOOL_H_
#define _RESPOOL_H_

#ifdef FEATURE_GIRGIT_1_0

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

#define FLASH (1)
#define DSMCC (2)
#define FFS (3)
#define HTTP (4)
#define DISK (5)
#define USB (6)

#define FILE_SCHEME_TAG    ("file:")   /*e.g. file:/home.htm*/
#define FILE_SCHEME_TAG_LENGTH    (5)  /*Number of characters in FILE_SCHEME_TAG*/

/* Defines for Resource Type*/
typedef enum
{
    ID_ALL,
    /* Resource information for base type of resources */
    ID_SCREENS,
    ID_IMAGES,
    ID_STRINGS,
    ID_GRAPHICS,
    ID_GLBCFG,
    ID_CONFIG,
    ID_ANIMATION_SCHEMES,
    ID_ANIMATION_MAP,
    ID_URL,
    ID_STYLES,
    /*For new resources, add base type just above this line and link type as the last element of this enum.
       Also, add link type for every new resource even if the resource file does not support link type*/

    /* Resource information for link type of resources */
    ID_SCREENS_LINK,
    ID_IMAGES_LINK,
    ID_STRINGS_LINK,
    ID_GRAPHICS_LINK,
    ID_GLBCFG_LINK,
    ID_CFG_LINK,
    ID_ANIMATION_SCHEMES_LINK,
    ID_ANIMATION_MAP_LINK,
    ID_URL_LINK,
    ID_STYLES_LINK
}RESPOOL_TYPE;

/*DUIF will pass the RESOURCE_POOL_ID_ADIMAGES identifier as a resourceIDType to
  * identify the AD Image Resource, when DUIF create a Canvas for an AD Image
  */
#define ID_ADIMAGES			(100)

/* Link offset is the start index of the resource type */
#define LINK_OFFSET (ID_SCREENS_LINK-ID_SCREENS)

/*Resource count */
#define NO_OF_RESOURCE (LINK_OFFSET)

/* Increment this value only if a resource parsed by Engine supports split files*/
#define NUM_RES_PARSED_IN_ENGINE (3)

#define FULL_RES_DATA_ID    (0)

#define APP_CACHE_FLAG                  (1)

#define MAX_URL_LEN                     (64)
#define MAX_THEME_NAME_LEN              (30)

/* Resource file name and DSMCC Url include the theme name also. */
#ifdef WIN32
/* This is to support acquisition of thidx.bin for simulator, since simulator can be installed anywhere on the system and
   the URL length in this case will exceed the maximum URL length used for STB */
#define MAX_DSMCC_URL_LEN               (256)
#else
#define MAX_DSMCC_URL_LEN               (128)
#endif

#define MAX_RES_FILE_NAME_LEN           (16 + MAX_THEME_NAME_LEN)

#define SUCCEEDED                       (0)
#define FAILED                          (1)

#define LINK_TYPE_BASE                  (0)

/* To add another resolution use 2^n order, as each bit signifies one resoulution type*/
#define LINK_TYPE_SD                    (1)
#define LINK_TYPE_HD                    (2)
#define MAX_RESOLUTION                  (2)
#define RESOLUTIONS_TO_ACQUIRE          (0xFF)

/* Constant to indicate file type. Resource file can be base or link */
#define NUM_RES_FILE_TYPE   (2)

/* Constant to indicate number of skin types. EPG can have base skin loaded from Flash
   and updates loaded from DSMCC, FFS or Disk */
#define NUM_SKIN_TYPE   (2)

/* Constant to indicate the total number of resource types. This is internal to Engine and it considers
   base and link types of a resource as distinct resource types */
#define TOTAL_NUM_RES  (NUM_RES_FILE_TYPE * NO_OF_RESOURCE)

/*No. of split files*/
#define MAX_SPLIT_FILES (10)

/*Temporary change till all EPGs use the new generator with split file support*/
#define SERIALISATION_VERSION_GENERAL   (1)

#define SERIALISATION_VERSION_STRINGS    (2)
#define SERIALISATION_VERSION_GRAPHICS  (2)
#define SERIALISATION_VERSION_GLBCFG      (2)
#define SERIALISATION_VERSION_ANIMATION_MAP    (1)

typedef enum
{
	SERIALISATION_VERSION_IMAGES = 2,
	SERIALISATION_VERSION_IMAGES_SPLIT_FILES,	/* Serialisation version of image binary in split file format*/
	SERIALISATION_VERSION_IMAGES_IMAGE_TYPE,	/* Serialisation version of image binary with image type*/

/* ALL Image's Serialisation Version should be added before IMAGES_MAX_SERIALISATION_VERSION */
	IMAGES_MAX_SERIALISATION_VERSION
}IMAGES_SERIALISATION_VERSION;

typedef enum
{
	SERIALISATION_VERSION_ANIMATION_SCHEMES	= 1,
	SERIALISATION_VERSION_ANIMATION_SCHEMES_LINK_FILE,	/* Serialisation version of animation scheme binary with link file support*/

/* ALL animation schemes's Serialisation Version should be added before ANIMATION_SCHEMES_MAX_SERIALISATION_VERSION */
	ANIMATION_SCHEMES_MAX_SERIALISATION_VERSION
}ANIMATION_SCHEMES_SERIALISATION_VERSION;

#define RESOURCE_ID_ALL_IMAGES (0xFFFFFFFF)

/* Resource Pool Actions
   RESPOOL_ACTION_FREE_LOAD indicates that resource is freed from DSMCC and loaded from Flash */
typedef enum
{
    RESPOOL_ACTION_LOAD,
    RESPOOL_ACTION_FREE,
    RESPOOL_ACTION_RELOAD
}RESPOOL_ACTION;

/* Resource Map Actions*/
typedef enum
{
    RESOURCE_MAP_GET,
    RESOURCE_MAP_PUT
}RESOURCE_MAP_ACTION;

/* Types of Resource Version*/
typedef enum
{
    SERIAL_VERSION,
    FILE_VERSION
}RESOURCE_VERSION;

typedef enum
{
    RESOURCE_TYPE_DU,
    RESOURCE_TYPE_THEMES,
    RESOURCE_TYPE_AD
}RESOURCE_TYPE;

/*Resource elements for screen,string and schemes*/
typedef struct
_RESOURCE
{
    ULONG  res_id;
    ULONG  res_size;
    ULONG  res_ref;
    } RESOURCE;

/* Image Resource elements */
typedef struct
_IMAGE_RESOURCE
{
    RESOURCE res;
    UBYTE  res_cache;
    UBYTE  image_type;
} IMAGE_RESOURCE;

/* Animationmap elements */
typedef struct
_ANIMATIONMAP_RESOURCE
{
    ULONG  widget_id;
    ULONG  scheme_id;
 } ANIMATIONMAP_RESOURCE;

/* Resource pool header */
typedef struct
_RESOURCE_POOL_HEADER
{
    ULONG serVersion;
    ULONG fileVersion;
    } RESOURCE_POOL_HEADER;

/* resource element */

typedef struct
_RESOURCE_HEADER
{
    ULONG       serVersion;
    ULONG       fileVersion;
    BYTE        linkPresent;/*This is B/L*//*link_present*/
    BYTE        linkCount;/*link_count*/
    } RESOURCE_HEADER;

/*Resource Map for strings,screens and schemes*/
typedef struct
_RESOURCE_MAP_ENTRY
{
    struct _RESOURCE_MAP_ENTRY *next;
    RESOURCE res;
    UBYTE link_type;
    } RESOURCE_MAP_ENTRY;

/* Image resource Map element */
typedef struct
_IMAGE_RESOURCE_MAP_ENTRY
{
    struct _IMAGE_RESOURCE_MAP_ENTRY *next;
    IMAGE_RESOURCE imageRes;
    UBYTE link_type;
    } IMAGE_RESOURCE_MAP_ENTRY ;

/* AnimationMap resource Map element */
typedef struct
_ANIMATIONMAP_ENTRY
{
    struct _ANIMATIONMAP_ENTRY *next;
    ANIMATIONMAP_RESOURCE animationmapRes;
    UBYTE link_type;
    } ANIMATIONMAP_ENTRY ;

/* DSMCC : file listener callback */
typedef void    (*COREFILE_Callback)(UBYTE resp_type,
                                     ULONG resp_listener_id,
                                     UBYTE *file_name,
                                     UBYTE resp_file_ret_code,
                                     UBYTE *resp_file_data,
                                     ULONG resp_file_size,
                                     UBYTE link_type,
                                     BYTE  girgit_action
									 );

/* Engine File list structue for Resource pool */
typedef struct
_ENG_FILE_LIST_ENTRY
{
    struct _ENG_FILE_LIST_ENTRY *next;
    UBYTE                       *file_name;
    UBYTE                       resp_type; /* This is Optional */
    UBYTE                       file_flag;
    OBJ_TAG                     file_data_tag;
    ULONG                       resp_listener_id;
    COREFILE_Callback           handler;
    UBYTE                       link_type;
    BYTE                        girgit_action;
    BOOLEAN                     in_use;
} ENG_FILE_LIST_ENTRY;

/*Image Link resource info*/
typedef struct
_LINK_RESOURCE_INFO
{
    BOOLEAN     link_present;
    UBYTE       link_type;
    UBYTE       link_file_name[MAX_RES_FILE_NAME_LEN];
	} LINK_RESOURCE_INFO;

typedef struct _RESOURCE_DATA
{
    UBYTE *pFiledata;
    ULONG size;
    UBYTE  pFileName[MAX_RES_FILE_NAME_LEN];
}RESOURCE_DATA;

/*num_files denotes the number of split files for the resource. If a resource binary is not in split file format,
   num_files will be taken as 1 to unify the code for all resources parsed by Engine.*/
typedef struct _SPLIT_RESOURCE
{
    BYTE num_files;
    RESOURCE_DATA *rdata;
}SPLIT_RESOURCE;

/*res is defined as an array to store the data for FLASH and DSMCC. Resource data loaded from
  FFS, XTV-FS and DSMCC occupy the same area res[1] in the global structure to represent the
  updates. */
typedef struct _RESOURCE_POOL
{
    ULONG serial_version;
    ULONG file_version;
	SPLIT_RESOURCE res[NUM_SKIN_TYPE];
}RESOURCE_POOL;

typedef struct _RESOURCE_INFO
{
    ULONG       res_id;
    UBYTE       girgit_action;
    UBYTE       resp_type;
    UBYTE       resp_location;
    UBYTE       link_type;
} RESOURCE_INFO;

typedef struct _RESOURCE_DATA_EX
{
    UBYTE       *resource;
    ULONG       res_size;
    ULONG       extra_info; /* for image, this field is used to know the cache property  */
} RESOURCE_DATA_EX;

typedef struct _CHANGE_SUMMARY
{
    ULONG size;   /* if size == 0, that means it's a complete change */
    ULONG *resourceID; /* Array of resource IDs */
} CHANGE_SUMMARY;

/* Callback function for resource change notification */
typedef ULONG (*RPChangeCallback)(CHANGE_SUMMARY* summary, void* user_data);
typedef void (*ResourcePoolEventHandler)(UBYTE resp_type, STATUS status, ULONG resp_listener_id) ;

/*********************External Functions exposed*****************************/

/*********************************************************************/
/* Function: ENGAPIResourcePoolRegisterResourcePoolEventHandler      */
/*                                                                   */
/* Description:  Callback handler from the Resource pool             */
/*               infrastructure level                                */
/*                                                                   */
/* Returns:                                                          */
/*   void                        .                                   */
/*                                                                   */
/* Parameters:                                                       */
/*  ResourcePoolEventHandler handler   IN  The callback function      */
/*********************************************************************/
void
ENGAPIResourcePoolRegisterResourcePoolEventHandler(_in_ ResourcePoolEventHandler handler);


/*********************************************************************/
/* Function: ENGAPIResourcePoolLoadFLASHResource                     */
/*                                                                   */
/* Description:  Load and Create the Resource Map in Memory of       */
/*               infrastructure level                                */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      : loaded successfully.                       */
/*                      : error in loading.                          */
/* Parameters:                                                       */
/*  UBYTE       resp_type           IN  type of the resource         */
/*  UBYTE*      resp_file_path      IN  resource file path           */
/*  UBYTE       link_type           IN  link type whether base       */
/*                                  or link                          */
/*********************************************************************/
STATUS
ENGAPIResourcePoolLoadFLASHResource(_in_ UBYTE resp_type, _in_ UBYTE* resp_file_path,
                                    _in_ UBYTE linkType);

/*********************************************************************/
/* Function: ENGAPIResourcePoolGetResourceData                       */
/*                                                                   */
/* Description:  Get the Resource associated with the Resource Id    */
/*                passed as parameter                                */
/*                                                                   */
/* Returns:                                                          */
/*          STATUS                                                   */
/*                                                                   */
/* Parameters:                                                       */
/*  UBYTE       resp_location       IN  resource file location       */
/*  UBYTE       resp_type           IN  type of the resource         */
/*  UBYTE       res_id              IN  id of the resource or 0      */
/*  ULONG*      res_data            OUT Data of the associated       */
/*      res_id OR entire resource(resource_id == 0) of the           */
/*      resp_type.                                                   */
/*  ULONG*      resource_size       OUT size of the resource         */
/*  UBYTE       link_type           IN  link type whether base       */
/*                                  or link                          */
/*********************************************************************/
STATUS
ENGAPIResourcePoolGetResourceData(_in_ BYTE girgit_action, _in_ UBYTE resp_type, _in_ UBYTE resp_location,
                                  _in_ ULONG res_id, _out_ UBYTE **res_data,
                                  _out_ ULONG *res_size, _in_ UBYTE linkType);

/*********************************************************************/
/* Function: ENGAPIResourcePoolGetResourceDataOffset                 */
/*                                                                   */
/* Description:  Get the Resource  data associated with the Resource */
/*               Id passed as parameter from a given offset of the   */
/*               specified size                                      */
/*                                                                   */
/* Returns:                                                          */
/*          STATUS                                                   */
/*                                                                   */
/* Parameters:                                                       */
/*  UBYTE       resp_type           IN  type of the resource         */
/*  UBYTE       resp_location       IN  resource file location       */
/*  UBYTE       res_id              IN  id of the resource or 0      */
/*  ULONG*      res_data            OUT Data of the associated       */
/*      res_id OR entire resource(resource_id == 0) of the           */
/*      resp_type.                                                   */
/*  ULONG*      resource_size       OUT size of the resource         */
/*  UBYTE       link_type           IN  link type whether base       */
/*                                  or link                          */
/*********************************************************************/
STATUS
ENGAPIResourcePoolGetResourceDataOffset(_in_ BYTE girgit_action, _in_ UBYTE resp_type, _in_ UBYTE resp_location,
                                        _in_ ULONG res_id, _out_ UBYTE **res_data, _out_ ULONG *res_size,
                                        _in_ UBYTE link_type, _in_ ULONG offset, _in_ ULONG size);

/*********************************************************************/
/* Function: ENGAPIResourcePoolGetResourceVersion                    */
/*                                                                   */
/* Description:  Get the Resource version associated with the        */
/*                resp_type                                          */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     Version number of the resource                       */
/*                                                                   */
/* Parameters:                                                       */
/*  UBYTE       resp_type           IN  type of the resource         */
/*  ULONG *     resp_version        OUT type of the resource         */
/*********************************************************************/
STATUS
ENGAPIResourcePoolGetResourceVersion(_in_ BYTE girgit_action, _in_ BYTE version_type, _in_ UBYTE resp_type, _out_ ULONG *resp_version);

/*********************************************************************/
/* Function: ENGAPIResourcePoolFreeResourceCache                     */
/*                                                                   */
/* Description:  Free the resource associated with the               */
/*                resp_type                                          */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     Version number of the resource                       */
/*                                                                   */
/* Parameters:                                                       */
/*  UBYTE       resp_location       IN  type of the resource location*/
/*  UBYTE       resp_type           IN  type of the resource         */
/*  UBYTE       link_type           IN  link type whether base       */
/*                                  or link                          */
/*********************************************************************/
STATUS
ENGAPIResourcePoolFreeResourceCache(_in_ BYTE girgit_action, _in_ UBYTE resp_location, _in_ UBYTE resp_type, _in_ UBYTE link_type);

/*********************************************************************/
/* Function: ENGAPIResourcePoolIsResourceLoaded                      */
/*                                                                   */
/* Description:  Determine which resources have been loaded at the   */
/*               specified location                                  */
/*                                                                   */
/* Returns:                                                          */
/*   ULONG       Each Bit of this will indicate loaded status of     */
/*               each resource.                                      */
/*                                                                   */
/* Parameters:                                                       */
/*  UBYTE       resp_location   IN  type of the resource location    */
/*  UBYTE       link_type                                            */
/*********************************************************************/
ULONG
ENGAPIResourcePoolIsResourceLoaded(_in_ BYTE girgit_action, _in_ UBYTE resp_location, _in_ UBYTE link_type);

/****************Functions Internal To AppEngine ******************************/

/*********************************************************************/
/* Function: RESPOOL_Handler                                         */
/*                                                                   */
/* Description:  Event handler                                       */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*  ULONG       event               IN                               */
/*  void*       payload             IN                               */
/*********************************************************************/
STATUS
RESPOOL_Handler(_in_ ULONG event, _in_ void *payload);

/*********************************************************************/
/* Function: ENGAPIResourcePoolSetLinkType                           */
/*                                                                   */
/* Description:  Sets the event type for the image resource          */
/*                                                                   */
/* Returns:                                                          */
/*   void               :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*  USHORT      link_type           IN link type whether base        */
/*                                     or link                       */
/*********************************************************************/
void ENGAPIResourcePoolSetLinkType(_in_ UBYTE link_type);

/*********************************************************************/
/* Function: RESPOOL_GetEngFileListEntry                             */
/*                                                                   */
/* Description:  Wrapper for the DSMCC function to get the Engine    */
/*              File list entry                                      */
/*                                                                   */
/* Returns:                                                          */
/*   ENG_FILE_LIST_ENTRY            :                                */
/*                      :                                            */
/* Parameters:                                                       */
/*  OBJ-TAG      object_tag           IN object_tag                  */
/*                                                                   */
/*********************************************************************/

ENG_FILE_LIST_ENTRY*
RESPOOL_GetEngFileListEntry(_in_ OBJ_TAG object_tag);

/*********************************************************************/
/* Function: RESPOOL_COREFILEClose                                   */
/*                                                                   */
/* Description:  Wrapper for closing the DSMCC file associated with  */
/*              the specified tag                                    */
/*                                                                   */
/* Returns:                                                          */
/*   ENG_FILE_LIST_ENTRY            :                                */
/*                      :                                            */
/* Parameters:                                                       */
/*  OBJ-TAG      object_tag           IN object_tag                  */
/*                                                                   */
/*********************************************************************/
void RESPOOL_COREFILEClose(_in_ ENG_FILE_LIST_ENTRY* eng_file);

/*********************************************************************/
/* Function: ENGAPIResourcePoolSetStringLanguageType                 */
/*                                                                   */
/* Description:Method used to set the Language type.This API needs   */
/* to be called before Load Resource call is made.Otherwise String   */
/* Load will fail.The langType passed as param is GIGO to Engines.   */
/* Returns:                                                          */
/*   status :                                                        */
/*          OK: Sucess                                               */
/*          ERROR: Faliure                                           */
/* Parameters langType                                               */
/*              The language type of the string                      */
/*          update                                                   */
/*              True: The language is changed                        */
/*              False: intialize the language type                   */
/*********************************************************************/
STATUS

ENGAPIResourcePoolSetStringLanguageType(_in_ BYTE girgit_action, _in_ UBYTE langType, _in_ UBYTE update);
/*********************************************************************/
/* Function: ENGAPIResourcePoolGetStringResource                     */
/*                                                                   */
/* Description: Method used to get the string for a resource Id      */
/* Returns:                                                          */
/*   status :                                                        */
/*          OK: Sucess                                               */
/*          ERROR: Faliure                                           */
/* Parameters                                                        */
/*          res_id                                                   */
/*              The Id of the string required                        */
/*          res_data                                                 */
/*             Data of the associated res_id                         */
/*          resource_size                                            */
/*              size of the resource                                 */
/*********************************************************************/
STATUS
ENGAPIResourcePoolGetStringResource(_in_ BYTE girgit_action, _in_ ULONG res_id , _out_ UBYTE ** res_data, _out_ ULONG *res_len);

/*********************************************************************/
/* Function: ENGAPIResourcePoolDeleteFromFFS                         */
/*                                                                   */
/* Description: Method used to delete the file from FFS              */
/* Returns:                                                          */
/*   status :                                                        */
/*          OK      : Success                                        */
/*          ERROR   : Failure                                        */
/* Parameters                                                        */
/*          file_name:                                               */
/*              name of the file which you want to delete            */
/*                                                                   */
/*********************************************************************/
STATUS
ENGAPIResourcePoolDeleteFromFFS(_in_ UBYTE *file_name);

/*********************************************************************/
/* Function: ENGAPIResourcePoolGetResourceFileName                   */
/*                                                                   */
/* Description: Method used to resource file name                    */
/* Returns:                                                          */
/*   status :                                                        */
/*          OK      : Success                                        */
/*          ERROR   : Failure                                        */
/* Parameters                                                        */
/*          resp_type       :                                        */
/*              like image,string...                                 */
/*          file_name                                                */
/*              name of the file                                     */
/*                                                                   */
/*                                                                   */
/*********************************************************************/
void
ENGAPIResourcePoolGetResourceFileNames( _in_ BYTE girgit_action, _in_ UBYTE resp_type, _out_ UBYTE *file_name, _out_ BYTE *num_files);

BYTE
ENGAPIResourcePoolGetNumResourceFiles( _in_ BYTE girgit_action, _in_ UBYTE resp_type);

STATUS
ENGAPIResourcePoolLoadFromNetwork( _in_ BYTE girgit_action, _in_ UBYTE resp_location, _in_ UBYTE resp_type, _in_ _in_ UBYTE *resp_file_name,
                                   _in_ ULONG resp_listener_id, _in_ UBYTE link_type);

BOOLEAN ENGAPIResourcePoolSaveToPersistentStore(_in_ BYTE girgit_action, _in_ UBYTE resp_location, _in_ UBYTE resp_type, _in_  UBYTE* resp_file_name, _in_ UBYTE link_type);

STATUS
ENGAPIResourcePoolLoadFromPersistentStore(_in_ BYTE girgit_action, _in_ UBYTE resp_location, _in_  UBYTE resp_type, _in_ UBYTE* resp_file_path, _in_ UBYTE link_type);

/*********************************************************************/
/* Function: ENGAPIResourcePoolGetLinkType                           */
/*                                                                   */
/* Description:  Gets the event type for the image resource          */
/*                                                                   */
/* Returns:                                                          */
/*                  : link_type                                      */
/*                  :                                                */
/*                                                                   */
/*********************************************************************/
UBYTE
ENGAPIResourcePoolGetLinkType(void);

/*********************************************************************/
/* Function: ENGAPIResourcePoolAbortLoadFromNetwork                  */
/*                                                                   */
/* Description:  Aborts the girgit action in progress                */
/*                                                                   */
/* Returns:                                                          */
/*                  :                                                */
/*                  :                                                */
/*                                                                   */
/*********************************************************************/
void
ENGAPIResourcePoolAbortLoadFromNetwork(_in_ BYTE girgit_action);

/*********************************************************************/
/* Function: ENGAPIResourcePoolReLoad                  */
/*                                                                   */
/* Description: Reloads all the resources parsed by engine for the given girgit Action from respool cache*/
/*                                                                   */
/* Returns:                                                          */
/*                  :  ERROR - If load fails                                              */
/*                  :  ILLEGAL_PARAMETER - If respool cache is not available for given girgit action      */
/*                  :  OK - If reload is success                                              */
/*                                                                   */
/*********************************************************************/
STATUS
ENGAPIResourcePoolReLoad(_in_ BYTE girgit_action);

/****************************************************************************************/
/* Function: RESPOOL_InitGlobals																*/
/*																						*/
/* Description: Function To Initialize Unitialized global variables 									*/
/*			   																			*/
/* Returns: 																				*/
/*																						*/
/*Parameters: 																			*/
/*			 																			*/
/*****************************************************************************************/
void
	RESPOOL_InitGlobals(void);

/****************************************************************************************/
/* Function: ENGAPIResourcePoolUnRegisterForChangeNotification                          */
/*                                                                                      */
/* Description: Registration API to get Notifications about RP changes                  */
/*                                                                                      */
/* Returns:                                                                             */
/*                                                                                      */
/* Parameters                                                                           */
/*          RPID        : Resource pool id                                              */
/*          resp_type   : Type of resoruce                                              */
/*          handler     : Callback function to notify                                   */
/****************************************************************************************/
STATUS ENGAPIResourcePoolRegisterForChangeNotification(_in_ ULONG RPID, _in_ ULONG resp_type, _in_ RPChangeCallback handler);


/****************************************************************************************/
/* Function: ENGAPIResourcePoolUnRegisterForChangeNotification                          */
/*                                                                                      */
/* Description: Unregister API about RP changes                                         */
/*                                                                                      */
/*   status :                                                                           */
/*          OK      : Success                                                           */
/*          ERROR   : Failure                                                           */
/*                                                                                      */
/* Parameters                                                                           */
/*          RPChangeCallback       : handler to un-register                             */
/*                                                                                      */
/****************************************************************************************/
STATUS ENGAPIResourcePoolUnRegisterForChangeNotification (_in_ RPChangeCallback handler);

/****************************************************************************************/
/* Function: ENGAPIResourcePoolGetResourceDataEx                                        */
/*                                                                                      */
/* Description:   to return the resource data for the resource id                       */
/*                                                                                      */
/* Returns:                                                                             */
/*          OK      : Success                                                           */
/*          ERROR   : Failure                                                           */
/* Parameters                                                                           */
/*             resource_info :   resource information                                   */
/*             res_data_ex :     Data of the associated resource_info                   */
/*               :                                                                      */
/****************************************************************************************/


STATUS ENGAPIResourcePoolGetResourceDataEx(_in_ RESOURCE_INFO *resource_info,
		_out_ RESOURCE_DATA_EX *res_data_ex);

#endif /* _RESPOOL_H_ */

#endif /* FEATURE_GIRGIT_1_0 */

