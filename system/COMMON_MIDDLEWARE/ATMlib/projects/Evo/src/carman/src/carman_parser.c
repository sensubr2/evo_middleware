/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include "systemtime.h"

/* project include files */
#include "atmlib_os_wl.h"
#include "atm_internal.h"
#include "carman.h" 
#include "atm_debug.h"
#include "carman_parser.h"
#include "carman_mgr.h"
#include "systemconfig.h"
#include "atmlib_common.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

#define CARMAN_SYNTAX_VERSION				0x0001U
#define CARMAN_SYNTAX_VERSION_POS			0U
#define CARMAN_COLLECTION_SET_LENGTH_POS	0U
#define CARMAN_FIRST_COLLECTION_POS			4U	/* Position in collection set */

#define CARMAN_COLLECTION_LENGTH_POS		0U	/* Position in collection */

typedef uint8_t* CARMAN_POSITION;

/*Collection Set*/
typedef struct _COLLECTION_SET
{
    /*Collection Set*/
    CARMAN_POSITION base_collection_set; /*pointer to beginning of collection-set*/ 
    uint32_t coll_set_length;            /*length of the collection-set*/
    
    /*Collection*/
    CARMAN_POSITION current_collection;  /*pointer to current collection*/
    uint32_t current_collection_length;  /*length of the current collection*/
    
    /*Instances*/
    CARMAN_POSITION base_instance;       /*pointer to beginning of instance*/ 
    uint8_t num_instances;               /*total num of instances*/
    CARMAN_POSITION current_instance;    /*pointer to current instance*/
    uint8_t instances_counter;           /*counts num of instances*/

    /*Main Descriptor*/
    CARMAN_POSITION base_main_desc;       /*pointer to beginning of main-desc*/ 
    uint16_t main_length;                 /*length of the main-descriptors*/

    /*Campaign Descriptor*/
    CARMAN_POSITION base_camp_desc;       /*pointer to beginning of camp-desc*/ 
    uint32_t camp_length;                 /*length of the campaign-descriptors*/
}COLLECTION_SET;

/*Collection Set Client*/
typedef struct _COLLECTION_SET_CLIENT
{
    CARMAN_DESCRIPTOR_HANDLE coll_set_handle;  /*collection set handle*/
    CARMAN_RESOURCE_HANDLE resource_handle;    /*resource_handle*/
    CARMAN_CLIENT_HANDLE client_handle;        /*client_handle*/
    COLLECTION_SET coll_set;                   /*collection set*/
    bool is_cloned;                            /*indicates that this collection set has been cloned*/
}COLLECTION_SET_CLIENT;

/*these defines can be increased if we deal with more than one resource, and multiple clients*/
#define DEFAULT_MAX_NUM_COLLECTION_SETS     1U

/*increase this define if needed*/
#define MAX_NUM_CLONED_COLLECTIONS  5U  

/*For creating handles. All handles consist of 
    4  LSB: position in the array
    28 MSB: sequential number*/
#define INDEX_SIZE			4
#define INDEX_BITMASK		 (0x0000000fU)
#define MAX_SEQ_NUM         ~(INDEX_BITMASK)

/*!< @brief Diff in days between the following 2 dates:
  MJD  = 17 November 1858
  Unix = 1 January 1970*/

#define DIFF_MJD_UNIX_TIME  40587U
#define SECS_IN_MIN         (60U)  /*!< @brief Seconds in a minute. */
#define SECS_IN_HOUR        (SECS_IN_MIN * 60U)
#define SECS_IN_DAY         (SECS_IN_HOUR * 24U)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*array of collection-sets (for multi-threading & cloning)*/
static COLLECTION_SET_CLIENT      *Coll_Set_Array;

static uint32_t	MaxCollectionSets = 0U;	

/*Holds the address of current processing campaign*/
static CARMAN_POSITION pCollectionData = NULL;
	
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void CreateCollSetHandle(uint32_t i, CARMAN_DESCRIPTOR_HANDLE* coll_set_handle);

static SYSTEM_STATUS AllocateNewCollectionSet(uint32_t * indx);

static SYSTEM_STATUS FindCollectionSetIndex(CARMAN_DESCRIPTOR_HANDLE collset_handle, uint32_t *indx);

static SYSTEM_STATUS ResetCollectionSetArrayElement(uint32_t i);

static void CalcFromConfigValues(uint32_t *pMaxCollectionSets);

extern bool GetQMTSecondPassFlagStatus(void);
extern SYSTEM_STATUS GetCampaignDataFromCacheFile(uint8_t** campaign, uint32_t * length);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/
/*===========================================================================*/

void CARMAN_ParserRunLevelRequest(ATM_RUN_LEVEL_REQUEST_STATE run_level_request)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_ParserRunLevelRequest)

	uint32_t i;
    SYSTEM_STATUS status = CARMAN_STATUS_OK;
    MEMMAN_API_MemoryPoolHandle* CARMAN_MemPool = NULL;


	switch (run_level_request)
	{
	case E_ATM_RUN_LEVEL_REQUEST_STATE_INIT:

		CalcFromConfigValues(&MaxCollectionSets);

		status = ATMLIB_OS_WL_GetMemPool(E_ATMLIB_COMP_ID_CARMAN, &CARMAN_MemPool);
		ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

		/* allocate the collection sets array */
		Coll_Set_Array = MEMMAN_API_CallocStaticP(CARMAN_MemPool, 
												MaxCollectionSets,
												sizeof(COLLECTION_SET_CLIENT));
		ATM_XERR_CHECK_RAISE( Coll_Set_Array != NULL, status, CARMAN_STATUS_ERROR);

		/*reset collection set array*/
		for(i=0U; i<MaxCollectionSets; i++)
		{
			(void)ResetCollectionSetArrayElement(i);
		}
		break;

	case E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN:
		if (Coll_Set_Array != NULL)
		{
			status = ATMLIB_OS_WL_GetMemPool(E_ATMLIB_COMP_ID_CARMAN, &CARMAN_MemPool);
			ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

			status = MEMMAN_API_FreeStaticP(CARMAN_MemPool, Coll_Set_Array);
			ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", CARMAN_STATUS_ERROR);	
		}
		break;

	default:
		break;
	}

    ATM_EXIT_POINT
    return;    
}
/*===========================================================================*/
SYSTEM_STATUS CARMAN_CreateCollectionSet(CARMAN_RESOURCE_HANDLE resource_handle,
                                         CARMAN_CLIENT_HANDLE client_handle,
                                         CARMAN_DESCRIPTOR_HANDLE *coll_set_handle)                                        
{
    ATM_DEBUG_DEFINE_FUNC(CreateCollectionSet)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;
    uint32_t i = 0U;
    
    status = AllocateNewCollectionSet(&i);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    CreateCollSetHandle(i, coll_set_handle);

    Coll_Set_Array[i].coll_set_handle = (*coll_set_handle);
    Coll_Set_Array[i].resource_handle = resource_handle;
    Coll_Set_Array[i].client_handle   = client_handle;
   
    status = CARMAN_GetResourceParams(resource_handle, 
                                     &(Coll_Set_Array[i].coll_set.base_collection_set),
                                     &(Coll_Set_Array[i].coll_set.coll_set_length));
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    /*update resource that a coll_set has been created*/
    status = CARMAN_UpdateResourceUsers(resource_handle, true);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));    
    
    ATM_EXIT_POINT
    return status;    
}
/*===========================================================================*/
SYSTEM_STATUS CARMAN_FreeCollectionsSet(CARMAN_DESCRIPTOR_HANDLE collset_handle)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_FreeCollectionsSet)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;
    CARMAN_CLIENT_HANDLE resource_handle;
    uint32_t i = 0U;

    ATM_XERR_GO(collset_handle != CARMAN_HANDLE_INVALID);

    status = FindCollectionSetIndex(collset_handle, &i);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    /*store resource handle before resetting collection set*/
    resource_handle = Coll_Set_Array[i].resource_handle;

    status = ResetCollectionSetArrayElement(i);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    status = CARMAN_UpdateResourceUsers(resource_handle, false);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    ATM_EXIT_POINT
    return status;
}
/*===========================================================================*/
SYSTEM_STATUS CARMAN_MoveToNextCollectionDescriptor(CARMAN_DESCRIPTOR_HANDLE collset_handle)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_MoveToNextCollectionDescriptor)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;
    uint32_t coll_set_length;
    uint32_t i = 0U;
    uint8_t	 coll_version = 0U;
    bool emptyMetadataCheck;

    status = FindCollectionSetIndex(collset_handle, &i);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    /*first collection*/
    if (Coll_Set_Array[i].coll_set.current_collection == NULL)
    {
        coll_set_length = ((uint32_t)Coll_Set_Array[i].coll_set.base_collection_set[CARMAN_COLLECTION_SET_LENGTH_POS]<<24) +
                          ((uint32_t)Coll_Set_Array[i].coll_set.base_collection_set[CARMAN_COLLECTION_SET_LENGTH_POS + 1U]<<16) +
                          ((uint32_t)Coll_Set_Array[i].coll_set.base_collection_set[CARMAN_COLLECTION_SET_LENGTH_POS + 2U]<<8)  +
                           (Coll_Set_Array[i].coll_set.base_collection_set[CARMAN_COLLECTION_SET_LENGTH_POS + 3U]); 

        emptyMetadataCheck = ATMLIB_GetEmptyMetadataCheckState();

        if((0U == coll_set_length) && (emptyMetadataCheck))
        {
            status = CARMAN_STATUS_ERROR;
            ATM_XERR_GO_ZERO("Campiagn manifest is empty.");
        }
        else
        {
            if(GetQMTSecondPassFlagStatus() == false)
            {
                Coll_Set_Array[i].coll_set.current_collection = Coll_Set_Array[i].coll_set.base_collection_set + CARMAN_FIRST_COLLECTION_POS;
                
                Coll_Set_Array[i].coll_set.current_collection_length = (((uint32_t)Coll_Set_Array[i].coll_set.current_collection[CARMAN_COLLECTION_LENGTH_POS]  & 0x0FU) << 8) + 
                                                                                  (Coll_Set_Array[i].coll_set.current_collection[CARMAN_COLLECTION_LENGTH_POS + 1U]);
                
                ATM_XERR_CHECK_RAISE((Coll_Set_Array[i].coll_set.coll_set_length == (coll_set_length+CARMAN_FIRST_COLLECTION_POS)), status, CARMAN_STATUS_ERROR);
            }
            /* For second parse read the data from the file*/
            else
            {
                Coll_Set_Array[i].coll_set.current_collection = Coll_Set_Array[i].coll_set.base_collection_set;
                Coll_Set_Array[i].coll_set.current_collection_length = (((uint32_t)Coll_Set_Array[i].coll_set.current_collection[CARMAN_COLLECTION_LENGTH_POS]  & 0x0FU) << 8) + 
                                                                                  (Coll_Set_Array[i].coll_set.current_collection[CARMAN_COLLECTION_LENGTH_POS + 1U]);       
            }
        }

        ATM_LOG_HIGH_REPORT_2("Coll_Set_Array[i].coll_set.coll_set_length:%u,coll_set_length:%u",Coll_Set_Array[i].coll_set.coll_set_length,coll_set_length);
    }
    else
    {
        if(GetQMTSecondPassFlagStatus() == false)
        {
            /*there is a next collection if we do not exceed the length of the collecion-set*/
		/*add 2 for syntaxVersion (4 bits) & length (12 bits)*/
            if ((Coll_Set_Array[i].coll_set.current_collection + Coll_Set_Array[i].coll_set.current_collection_length + 2) < 
                (Coll_Set_Array[i].coll_set.base_collection_set + Coll_Set_Array[i].coll_set.coll_set_length)) /*lint !e946 pointers all from same object */
            {
                /* jump 2 (4 bits of version + 12 bits of length) for next collection */
                Coll_Set_Array[i].coll_set.current_collection = Coll_Set_Array[i].coll_set.current_collection + 2 + Coll_Set_Array[i].coll_set.current_collection_length; 

                /*12 bits for length*/
                Coll_Set_Array[i].coll_set.current_collection_length = (((uint32_t)Coll_Set_Array[i].coll_set.current_collection[0]  & 0x0FU) << 8) + 
                                                                        (Coll_Set_Array[i].coll_set.current_collection[1]);
            }
            else
            {
                /*reached end of collection-set*/
                status = CARMAN_STATUS_END_OF_LIST;
                ATM_XJMP_GO_S(status != CARMAN_STATUS_END_OF_LIST);
            }
        }
        /* For second parse read the data from the file*/
        else
        {
            Coll_Set_Array[i].coll_set.current_collection = Coll_Set_Array[i].coll_set.base_collection_set;
            Coll_Set_Array[i].coll_set.current_collection_length = (((uint32_t)Coll_Set_Array[i].coll_set.current_collection[CARMAN_COLLECTION_LENGTH_POS]  & 0x0FU) << 8) + 
                                                                     (Coll_Set_Array[i].coll_set.current_collection[CARMAN_COLLECTION_LENGTH_POS + 1U]);
        }
    }

    /* Check syntax version 4 bits. version = '0001'*/
    coll_version = (Coll_Set_Array[i].coll_set.current_collection[CARMAN_SYNTAX_VERSION_POS]) >> 4;
    ATM_XERR_CHECK_RAISE_P(coll_version, CARMAN_SYNTAX_VERSION, status, CARMAN_STATUS_VERSION_NOT_SUPPORTED);

    ATM_EXIT_POINT
    return status;
}
  
/*===========================================================================*/
SYSTEM_STATUS CARMAN_ParseCollectionDescriptor(CARMAN_DESCRIPTOR_HANDLE collset_handle,
                                               CARMAN_COLLECTION* pCollection)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_ParseCollectionDescriptor)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;
    uint32_t i = 0U;
    uint32_t j;
    uint16_t content_descriptor_length;
    CARMAN_POSITION pos; 

    status = FindCollectionSetIndex(collset_handle, &i);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
  
    ATM_XERR_CHECK_RAISE(Coll_Set_Array[i].coll_set.current_collection != NULL,status,CARMAN_STATUS_WRONG_CALLING_ORDER);


    /*Holds the address of the current processing campaign*/   
    pCollectionData = &(Coll_Set_Array[i].coll_set.current_collection[0]);
    

    /*version: #3 byte*/   
    pCollection->m_nVersion = Coll_Set_Array[i].coll_set.current_collection[2];   
    
    /*applicationId: #4 byte*/
	pCollection->m_nApplicationId = Coll_Set_Array[i].coll_set.current_collection[3];

    /*collectionId: #5-8 byte*/
	pCollection->m_nCollectionID = ((uint32_t)Coll_Set_Array[i].coll_set.current_collection[4]<<24) +
                                   ((uint32_t)Coll_Set_Array[i].coll_set.current_collection[5]<<16) +
                                   ((uint32_t)Coll_Set_Array[i].coll_set.current_collection[6]<<8)  +
                                   (Coll_Set_Array[i].coll_set.current_collection[7]); 
    
    /*extensionClassId: #9 byte*/
	pCollection->m_nExtensionClassId = Coll_Set_Array[i].coll_set.current_collection[8];        
	
    /*startDateTime: #10-14 byte*/
    CARMAN_ConvertDVBTimeToSystemTime(&(Coll_Set_Array[i].coll_set.current_collection[9]), &(pCollection->m_nStartDate));
    
    /*endDateTime: #15-19 byte*/
    CARMAN_ConvertDVBTimeToSystemTime(&(Coll_Set_Array[i].coll_set.current_collection[14]), &(pCollection->m_nEndDate));
		
    /*numContentInstances - #20 byte*/ 
    Coll_Set_Array[i].coll_set.num_instances = Coll_Set_Array[i].coll_set.current_collection[19];
       
    /*base instance - #21 byte*/
    Coll_Set_Array[i].coll_set.base_instance = &(Coll_Set_Array[i].coll_set.current_collection[20]);

    /*we need to use a pointer to keep track where we are*/
    pos = Coll_Set_Array[i].coll_set.base_instance; 
    /*loop over all instances and count the total size*/
    for (j=0U ; j<Coll_Set_Array[i].coll_set.num_instances ; j++)
    {
        /*4 bytes UPID; 4 bits reserved; length - 12 bits = 6 bytes*/
        content_descriptor_length = (uint16_t)(((uint16_t)pos[4] & 0x0FU) << 8) + (pos[5]);
        /*header of instance = 6 bytes*/
        pos = pos + 6 + content_descriptor_length;
    }

    /*main descriptor*/
    Coll_Set_Array[i].coll_set.main_length = (uint16_t)(((uint16_t)pos[0] & 0x0FU) << 8) + (pos[1]);
	
	if ( Coll_Set_Array[i].coll_set.main_length > 0U)
	{
		/*+2 for reserved (4 bits & length (12 bits*/
		Coll_Set_Array[i].coll_set.base_main_desc = pos + 2;
	}

    /*move pos to extension class*/
    pos = pos + 2 + Coll_Set_Array[i].coll_set.main_length;

    /*extension class id = 0x02 is for Copy Rotation Campaigns*/
    if ((pCollection->m_nExtensionClassId == 0x01U) || (pCollection->m_nExtensionClassId == 0x02U))
    {
        /*4 bits reserved*/
        /*length - 12 bits*/
        Coll_Set_Array[i].coll_set.camp_length = (uint32_t)(((uint32_t)pos[0] & 0x0FU) << 8) + (pos[1]);                                     
        Coll_Set_Array[i].coll_set.base_camp_desc = pos;
        pCollection->m_pExtensionClass = Coll_Set_Array[i].coll_set.base_camp_desc;
    }
    
    ATM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS CARMAN_MoveToNextInstanceDescriptor(CARMAN_DESCRIPTOR_HANDLE collset_handle)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_MoveToNextInstanceDescriptor)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;
    uint32_t i = 0U;
    uint16_t content_descriptor_length = 0U;

    status = FindCollectionSetIndex(collset_handle, &i);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    /*first instance*/
    if (Coll_Set_Array[i].coll_set.current_instance == NULL)
    {
        Coll_Set_Array[i].coll_set.current_instance = Coll_Set_Array[i].coll_set.base_instance;
        Coll_Set_Array[i].coll_set.instances_counter++;
    }
    else 
    {
        if (Coll_Set_Array[i].coll_set.instances_counter < Coll_Set_Array[i].coll_set.num_instances)
        {
            /*4 bytes UPID + 4 bits reserved + 12 bits length = 6 bytes*/
            content_descriptor_length = (uint16_t)(((uint16_t)Coll_Set_Array[i].coll_set.current_instance[4] & 0x0FU) << 8) + 
                                         (Coll_Set_Array[i].coll_set.current_instance[5]);
            Coll_Set_Array[i].coll_set.current_instance = Coll_Set_Array[i].coll_set.current_instance + 6 + content_descriptor_length;
            Coll_Set_Array[i].coll_set.instances_counter++;
        }
        else
        {
            status = CARMAN_STATUS_END_OF_LIST;
			/* no more instances - reset collection instance variables */
            Coll_Set_Array[i].coll_set.current_instance = NULL;
            Coll_Set_Array[i].coll_set.instances_counter = 0U;
        }
    }
    ATM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS CARMAN_ParseInstanceDescriptor(CARMAN_DESCRIPTOR_HANDLE collset_handle,
											 CARMAN_INSTANCE* pInstance)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_ParseInstanceDescriptor)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;
    uint32_t i = 0U;

    status = FindCollectionSetIndex(collset_handle, &i);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    /*check current-instance*/
    ATM_XERR_CHECK_RAISE(Coll_Set_Array[i].coll_set.current_instance != NULL, status, CARMAN_STATUS_WRONG_CALLING_ORDER);
   
    /*UPID - 4 bytes*/
    pInstance->m_nUPID = ((uint32_t)Coll_Set_Array[i].coll_set.current_instance[0] << 24) + 
                         ((uint32_t)Coll_Set_Array[i].coll_set.current_instance[1] << 16) +
                         ((uint32_t)Coll_Set_Array[i].coll_set.current_instance[2] << 8)  +
                         (Coll_Set_Array[i].coll_set.current_instance[3]); 
    
    /*4 bits for reserved, 12 bits for length*/
   	pInstance->m_nContentDescriptorLength = (uint16_t)(((uint16_t)Coll_Set_Array[i].coll_set.current_instance[4] & 0x0FU) << 8) + 
                                             (Coll_Set_Array[i].coll_set.current_instance[5]);
   
    /*7th byte is pointer to Content descriptors*/
	pInstance->m_pContentDescriptors = &(Coll_Set_Array[i].coll_set.current_instance[6]);  
    
    ATM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS CARMAN_CloneCollectionSet(CARMAN_DESCRIPTOR_HANDLE cs_handle,
										CARMAN_DESCRIPTOR_HANDLE* cs_handle_cloned)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_CloneCollectionSet)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;
    uint32_t i = 0U;

    status = FindCollectionSetIndex(cs_handle, &i);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    status = CARMAN_CreateCollectionSet(Coll_Set_Array[i].resource_handle, Coll_Set_Array[i].client_handle, cs_handle_cloned);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    /*turn on 'is_cloned' bit flag*/
    status = FindCollectionSetIndex((*cs_handle_cloned), &i);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    Coll_Set_Array[i].is_cloned = true;

    ATM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS CARMAN_RestartCollectionSet(CARMAN_DESCRIPTOR_HANDLE cs_handle)
{
	ATM_DEBUG_DEFINE_FUNC(CARMAN_RestartCollectionSet)
	SYSTEM_STATUS	status;
	uint32_t		i;

	status = FindCollectionSetIndex(cs_handle, &i);
	ATM_XERR_GO_P(status, CARMAN_STATUS_OK);

	Coll_Set_Array[i].coll_set.current_collection = NULL;
	Coll_Set_Array[i].coll_set.current_instance = NULL;

	ATM_EXIT_POINT
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS CARMAN_FreeClientCollectionSets(CARMAN_CLIENT_HANDLE client_handle)
{
    SYSTEM_STATUS status = CARMAN_STATUS_OK;
    uint32_t i;

    for (i=0U; i<MaxCollectionSets; i++)
    {
        if (Coll_Set_Array[i].client_handle == client_handle)
        {
            status = CARMAN_FreeCollectionsSet(Coll_Set_Array[i].coll_set_handle);
        }
    }
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS CARMAN_GetCollectionInfo(uint8_t** CollectionData, uint32_t*pCollectionln)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_GetCollectionInfo)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;

    /*Retreive the campaign info*/
    *CollectionData = pCollectionData;
    *pCollectionln = CAL_CAMPAIGN_LENGTH(pCollectionData);

    ATM_LOG_LOW_REPORT_1("CARMAN_GetCollectionInfo : payload ln = <%d>",*pCollectionln);

    return status;
}
/*===========================================================================*/
SYSTEM_STATUS CARMAN_GetCollectionSetIndex(CARMAN_DESCRIPTOR_HANDLE collset_handle, uint32_t *pCollSetIndex)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_GetCollectionSetIndex)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;

    status = FindCollectionSetIndex(collset_handle, pCollSetIndex);

    ATM_LOG_LOW_REPORT_2("CARMAN_GetCollectionSetIndex : Collsetindex = <%d> status 0x%x", *pCollSetIndex, status);

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS CARMAN_GetCollectionDatafromFile(uint32_t collsetindex)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_GetCollectionDatafromFile)
    SYSTEM_STATUS status;

    /*Retreive the campaign length and campaign info from the file*/
    status = GetCampaignDataFromCacheFile(&(Coll_Set_Array[collsetindex].coll_set.base_collection_set), &(Coll_Set_Array[collsetindex].coll_set.coll_set_length));

    if(SYSTEM_STATUS_IS_OK(status))
    {
        status = CARMAN_STATUS_OK;
    }
    else
    {
        status = CARMAN_STATUS_ERROR;
    }

    return status;
}


/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
 static void CreateCollSetHandle(uint32_t i, CARMAN_DESCRIPTOR_HANDLE* coll_set_handle)
 {
     static uint32_t coll_set_handle_seq_num = 1U; 
     
     /*need an assert if coll_set_handle_seq_num > 2^28*/

     *coll_set_handle = (coll_set_handle_seq_num << INDEX_SIZE) + i;
     
     coll_set_handle_seq_num++;  
 }

 /*---------------------------------------------------------------------------*/
static SYSTEM_STATUS AllocateNewCollectionSet(uint32_t * indx)
{
    ATM_DEBUG_DEFINE_FUNC(AllocateNewCollectionSet)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;
	SYSTEM_STATUS lock_status = CARMAN_STATUS_OK;
    uint32_t i = 0U;
    bool is_lock = false;
   
    LOCK_CARMAN(lock_status, is_lock);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(lock_status));

    /*find first empty position in array*/
    while(( i < MaxCollectionSets) && 
          (Coll_Set_Array[i].coll_set_handle != CARMAN_HANDLE_INVALID))
    {
        i++;
    }

    if (i < MaxCollectionSets)
	{
        *indx = i;
    }
    else
	{
		status = CARMAN_STATUS_OUT_OF_RESOURCES;
	}

	
	ATM_EXIT_POINT
    UNLOCK_CARMAN(lock_status, is_lock);

    return status;   
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS FindCollectionSetIndex(CARMAN_DESCRIPTOR_HANDLE collset_handle, uint32_t *indx)
{
    ATM_DEBUG_DEFINE_FUNC(FindCollectionSetIndex)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;

    uint32_t i;

   	i = (collset_handle & INDEX_BITMASK);

    ATM_XERR_CHECK_RAISE ((i < MaxCollectionSets), status, CARMAN_STATUS_INVALID_PARAMS);
    ATM_XERR_CHECK_RAISE ((Coll_Set_Array[i].coll_set_handle == collset_handle), status, CARMAN_STATUS_INVALID_PARAMS);
	*indx = i;

    ATM_EXIT_POINT
    return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ResetCollectionSetArrayElement(uint32_t i)
{
    ATM_DEBUG_DEFINE_FUNC(ResetCollectionSetArrayElement)
    SYSTEM_STATUS status = CARMAN_STATUS_OK;

    ATM_XERR_CHECK_RAISE ((i < MaxCollectionSets), status, CARMAN_STATUS_INVALID_PARAMS);
     
    /*yonit: maybe memset???*/
    Coll_Set_Array[i].coll_set_handle = CARMAN_HANDLE_INVALID;
    Coll_Set_Array[i].resource_handle = CARMAN_HANDLE_INVALID;
    Coll_Set_Array[i].client_handle   = CARMAN_HANDLE_INVALID;
    Coll_Set_Array[i].coll_set.base_collection_set = NULL;        
    Coll_Set_Array[i].coll_set.coll_set_length = 0U;                 
    Coll_Set_Array[i].coll_set.current_collection = NULL;        
    Coll_Set_Array[i].coll_set.base_instance = NULL;       
    Coll_Set_Array[i].coll_set.num_instances = 0U;
    Coll_Set_Array[i].coll_set.current_instance = NULL;
    Coll_Set_Array[i].coll_set.instances_counter = 0U;
    Coll_Set_Array[i].coll_set.base_main_desc = NULL;
    Coll_Set_Array[i].coll_set.main_length = 0U;
    Coll_Set_Array[i].coll_set.base_camp_desc = NULL;
    Coll_Set_Array[i].coll_set.camp_length = 0U;
    
    ATM_EXIT_POINT
    return status;
}

/*---------------------------------------------------------------------------*/
 void CARMAN_ConvertDVBTimeToSystemTime(const uint8_t* buffer, SYSTEMTIME_TIMEDATE *timedate)
 {
     uint32_t days;
     uint16_t hours;
     uint16_t minutes;
     uint16_t seconds;

     *timedate = 0U;

     /*Date: first 2 bytes in buffer, in days from MJD*/
     days = (((uint32_t)buffer[0] << 8) + (buffer[1]));

    /*If Date is not equal to 0 then in days from MJD*/
    if(days != 0U)
    {
        days = (days - (DIFF_MJD_UNIX_TIME));
    }

     /*check that we do <1970)*/
     
     /*Time: 3 bytes coded as 6 digits in 4-bit BCD e.g. 18:45:00*/
     hours   = ((((uint16_t)buffer[2] & 0xF0U) >> 4)* 10U) + ((uint16_t)buffer[2] & 0x0FU);
     minutes = ((((uint16_t)buffer[3] & 0xF0U) >> 4)* 10U) + ((uint16_t)buffer[3] & 0x0FU);
     seconds = ((((uint16_t)buffer[4] & 0xF0U) >> 4)* 10U) + ((uint16_t)buffer[4] & 0x0FU);

     /*add time to days*/
     *timedate = (days * SECS_IN_DAY) + ((uint32_t)hours * SECS_IN_HOUR) + ((uint32_t)minutes * SECS_IN_MIN) + (uint32_t)seconds;

     /*TBD add debug*/
}


/*---------------------------------------------------------------------------*/
 static void CalcFromConfigValues(uint32_t *pMaxCollectionSets)
 {
    ATM_DEBUG_DEFINE_FUNC(CalcFromConfigValues)
	
	SYSTEM_STATUS		 tmpStatus;
	SYSTEM_STATUS		 status;
	SYSTEMCONFIG_HANDLE  file_handle = SYSTEMCONFIG_HANDLE_INVALID;
	uint32_t			 maxNumClients;
	uint32_t			 maxNumCollections;
	uint32_t			 maxNumOfModulesSupported = 0U;

	/* read number of collections from config file */
	status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_ERROR);	

	status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                         CARMAN_CONFIG_SECTION_NAME, 
										 CARMAN_CONFIG_NUM_CLIENTS_KEYWORD,
										 &maxNumClients);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read MAX_NUM_CLIENTS from config, use default");
		maxNumClients = DEFAULT_MAX_NUM_CLIENTS;
	}

	status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                         CARMAN_CONFIG_SECTION_NAME, 
										 CARMAN_CONFIG_NUM_COLLECTIONS_KEYWORD,
										 &maxNumCollections);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read MAX_NUM_COLLECTION_SETS from config, use default");
		maxNumCollections = DEFAULT_MAX_NUM_COLLECTION_SETS;
	}

    /* Read Number of Multiple Modules value from Config file*/
    status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                          CARMAN_CONFIG_SECTION_NAME, 
                                          "MAX_NUM_OF_CAMPAIGN_MODULES_SUPPORTED",
                                          &maxNumOfModulesSupported);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        ATM_LOG_ERROR_0("failed to read MAX_NUM_OF_CAMPAIGN_MODULES_SUPPORTED from config, using default ");
        maxNumOfModulesSupported = DEFAULT_MAX_CMP_MODULES_SUPPORTED;
    }

    maxNumClients = maxNumOfModulesSupported + 2U;
        
	*pMaxCollectionSets = (maxNumCollections * maxNumClients) + MAX_NUM_CLONED_COLLECTIONS;

	ATM_EXIT_POINT

	if (file_handle != SYSTEMCONFIG_HANDLE_INVALID)
	{
		tmpStatus = SYSTEMCONFIG_CloseFile(file_handle);
		ATM_XDEBUG_CHECK_P(tmpStatus, SYSTEMCONFIG_STATUS_OK);
	}

 }



