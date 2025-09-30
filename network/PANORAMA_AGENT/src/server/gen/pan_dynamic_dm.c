/*
Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/



#include <string.h>
#include <stdio.h>
#include "tr069_rpa.h"
#include "tr069_cfg.h"
#include "pan_params.h"
#include "rg_conf_entries.h"
#include "mwds.h"
#include "dcf.h"
#include "pan_conf.h"
#include "pan_dynamic_dm.h"

/*------------------------------------------------------------------*/
/*---------Run Time Data Model functions----------------------------*/
/*------------------------------------------------------------------*/

#define PARAM_SECTION "params"
#define NUMBER_PARAM_SECTION "numberParams"
#define OBJECTS_SECTION "objects"

/*according to the spec (TR106) the maximum length of a parameter name is 256,
therefore setting the length of CSV file line to 400 - seems like param name
length + pan_param length + some flags*/
#define MAX_DM_LINE_LENGTH (400U)
/*length of section name in the CSV file - needed to get the items type*/
#define MAX_DM_SECTION_NAME_LENGTH (30U)

static DataModelItemType_t getCurrentItemType(const char* strName);
static SYSTEM_STATUS readDataModelInput(void);
static SYSTEM_STATUS openDMFile(void);
static void closeDMFile(void);
static SYSTEM_STATUS fillItemFlags(char* strAccess, uint8_t* flags);
static SYSTEM_STATUS fillItemFromLine(char* line, DataModelItem_t* pItem);

static FILE* file = NULL;
static int totalDMItemsNum = 0;
static DataModelItem_t* pItems = NULL;  /*array to hold the DM items*/
static int dmArrIndex = 0;
static DataModelItem_t* pNextDMItem = NULL;
static const char defaultDMFilePath[] = "/NDS/config/pan_data_model.csv";

/****************************************************************************************
PUBLIC FUNCTION THAT SHOULD BE CALLED TO RETURN TOTAL NUMBER OF ITEMS OF DATA MODEL
 ***************************************************************************************/
int getTotalItemsNum(void)
{
    return totalDMItemsNum;
}

/**************************************************************************************
PUBLIC FUNCTION: INTIALIZE DATA MODEL: open file, allocate space, read file.
**************************************************************************************/

SYSTEM_STATUS PAN_DM_Init(void)
{
    SYSTEM_STATUS stat = PAN_STATUS_OK;
    PANOS_DECLARE_FUNCTION("initDataModelProcessing");
    dmArrIndex = 0;
    totalDMItemsNum = 0;
    stat = openDMFile();
    E(stat);
    if (totalDMItemsNum > 0)
    {
        pItems = PANOS_CAlloc(totalDMItemsNum, sizeof(DataModelItem_t));
        E_SET(pItems != NULL, stat, PAN_STATUS_FAILURE);
        memset(pItems, 0, sizeof(pItems));
        pNextDMItem = pItems;
    }
    stat = readDataModelInput();
    
E_EXIT:
    closeDMFile();
    if (!SYSTEM_STATUS_IS_OK(stat)) 
    {
        PANOS_LOG_WARN("Unable to read Data Model file");
        PAN_DM_Term();
    }
    return stat;
}

/*********************************************************************************************************
PRIVATE FUNCTION: open the data model file and read the first line: number of items
**********************************************************************************************************/

static SYSTEM_STATUS openDMFile(void)
{
    SYSTEM_STATUS stat = PAN_STATUS_OK;
    int ret = 0;
    
    PANOS_DECLARE_FUNCTION("initFile");

    if (strcmp(PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_S_GENERIC__DM_FILE_NAME)->ds.string.buf, "") != 0)
    {
        file = fopen(PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_S_GENERIC__DM_FILE_NAME)->ds.string.buf, "r");
        PANOS_LOG_INFO("opening file: %s", PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_S_GENERIC__DM_FILE_NAME)->ds.string.buf);
    }
    else 
    {
        file = fopen(defaultDMFilePath, "r");
        PANOS_LOG_INFO("opening file: %s", defaultDMFilePath);
    }
    E_SET(file != NULL, stat, PAN_STATUS_FAILURE);
    /*read the number of sections and the total number of itemsin the file:*/
    ret = fscanf(file, "%d\n", &totalDMItemsNum);
    E_SET(ret > 0, stat, PAN_STATUS_FAILURE);
    PANOS_LOG_INFO("Successfully opened file, total Items: %d", totalDMItemsNum);

E_EXIT:    
    return stat;
}

/***********************************************************************************************/

static void closeDMFile(void)
{
    if (file)
    {
        fclose(file);
        file = NULL;
    }
}

/************************************************************************************************
PRIVATE FUNCTION: read the data model file line by line. get items and their properties
In case of any curruption return false 
(consequently DM arrays will be terminated and Panorama will come up without data model)
*************************************************************************************************/

static SYSTEM_STATUS readDataModelInput(void)
{
    DataModelItemType_t curItemType=DM_UNDEFINED;    /*to hold the relevant section in CSV file: params/objects/etc*/
    DataModelItem_t *pItem = pItems;
    int ret = 0;
    char* res;

    /* variables for reading the file*/
    char line[MAX_DM_LINE_LENGTH];
    
    int itemsNumInSection = 0; /*total amount of items in a section*/
    int indexWithinSection=0; /*iterates the items within one section only*/
    SYSTEM_STATUS stat = PAN_STATUS_FAILURE;

    PANOS_DECLARE_FUNCTION("readDataModelInput");

    while (!feof(file) && !ferror(file)) /**/
    {   
        if (indexWithinSection == itemsNumInSection)  /*if we are at the end of the section or beginning of the first section*/
        {
            char sectionName[MAX_DM_SECTION_NAME_LENGTH];
            indexWithinSection = 0;
            memset(sectionName, 0, sizeof(sectionName));
            ret = fscanf(file, "%30[^,], %d\n", sectionName, &itemsNumInSection); /*read the name of the section and number of items in the section:*/
			if (!feof(file)) /* Possible that the last section was ended, no next section */
			{
				E_CND(ret > 0);
				curItemType = getCurrentItemType(sectionName);
				E_CND(curItemType != DM_UNDEFINED);
				PANOS_LOG_INFO("next section: %s, items %d, type %d", sectionName, itemsNumInSection, curItemType);
			}
        }
        else /*if (indexWithinSection < itemsNumInSection)*/
        {
            memset(line, 0, MAX_DM_LINE_LENGTH);        
            res = fgets(line, MAX_DM_LINE_LENGTH, file);
            E_CND(res != NULL);
            while ((line[strlen(line)-1]=='\r') || (line[strlen(line)-1]=='\n'))
            {
                line[strlen(line)-1]='\0';
            }
            E_CND((line != NULL) && (strlen(line) > 0));
            switch (curItemType)
            {
                case DM_PARAM:
                case DM_NUMBER_PARAM:
                case DM_OBJECT:    
                {
                    pItem->type = curItemType;
                    stat = fillItemFromLine(line, pItem);
                    E(stat);
                    pItem++;
                    break;
                }
                case DM_UNDEFINED:
				default:
                    E_SET(false, stat, PAN_STATUS_FAILURE);
                    break;
            }
            indexWithinSection++;
        }
    }
    PANOS_LOG_INFO("Reached the end of the file");

E_EXIT:
    return stat;
}
/*************************************************************************************/
static SYSTEM_STATUS fillItemFromLine(char* line, DataModelItem_t* pItem)
{
    char* token = NULL;
    char* separator = ",";
    char* lasts;
    SYSTEM_STATUS stat = PAN_STATUS_OK;
    PANOS_DECLARE_FUNCTION("fillItemFromLine");
    /* name */
    token = strtok_r(line, separator, &lasts);
    E_SET(token != NULL, stat, PAN_STATUS_FAILURE);
    pItem->name = PANOS_StrDup(token);
    E_SET(pItem->name != NULL, stat, PAN_STATUS_FAILURE);
    /* access and notification*/
    token = strtok_r(NULL, separator, &lasts);
    E_SET(token != NULL, stat, PAN_STATUS_FAILURE);
    stat = fillItemFlags(token, &(pItem->dmFlags));
    E(stat);
    /*pan_param*/
    token = strtok_r(NULL, separator, &lasts);
    E_SET(token != NULL, stat, PAN_STATUS_FAILURE);
    stat = getPanParamFromDCFTable(token, &(pItem->param));
    E(stat);
    /*instance resolver idx*/
    if ((pItem->type ==  DM_NUMBER_PARAM) || (pItem->type == DM_OBJECT))
    {
        token = strtok_r(NULL, separator, &lasts);
        E_SET(token != NULL, stat, PAN_STATUS_FAILURE);
        pItem->instanceResolverIdx = atoi(token);
    }
    PANOS_LOG_INFO("name: %s, param: %d, flags: %d, instResIdx: %d", pItem->name, pItem->param, pItem->dmFlags, pItem->instanceResolverIdx);

E_EXIT:
    return stat;
}

/*************************************************************************************/
static SYSTEM_STATUS fillItemFlags(char* strAccess, uint8_t* flags)
{
    char* ptr;
    SYSTEM_STATUS stat = PAN_STATUS_FAILURE;

    PANOS_DECLARE_FUNCTION("fillItemFlags");
    if (strAccess != NULL)
    {
        for(ptr = strAccess ; *ptr != '\0' ; ptr++)
        {
            switch(*ptr)
            {
                case 'r':
                case 'R':
                    *flags |= DM_FLAG_ACCESS_READ;
                    stat = PAN_STATUS_OK;
                    break;
                case 'w':
                case 'W':
                    *flags |= DM_FLAG_ACCESS_WRITE;
                    stat = PAN_STATUS_OK;
                    break;
                case 'n':
                    *flags |= DM_FLAG_NOTIFICATION_SUPPORTED;
                    break;
                case 'i':    
                    *flags |= DM_FLAG_FORCED_INFORM;
                    break;
                default:
                    PANOS_LOG_WARN("Unexpected access identifier %c", *ptr);
                    break;
            }
        }
    }
    return stat;
}

/*************************************************************************************/

static DataModelItemType_t getCurrentItemType(const char* strName)
{
    PANOS_DECLARE_FUNCTION("getCurrentItemType");
    DataModelItemType_t type = DM_UNDEFINED;
    if (strName != NULL)
    {
        if (strncmp(strName, PARAM_SECTION, strlen(PARAM_SECTION))== 0)
        {
            type = DM_PARAM;
        }
        else if (strncmp(strName, OBJECTS_SECTION, strlen(OBJECTS_SECTION))== 0)
        {
            type = DM_OBJECT;
        }
        else if (strncmp(strName, NUMBER_PARAM_SECTION, strlen(NUMBER_PARAM_SECTION))== 0)
        {
            type = DM_NUMBER_PARAM;
        }
        else
        {
            PANOS_LOG_INFO("Couldn't recognize section name, %s", strName);
            type = DM_UNDEFINED;
        }
    }
    return type;
}

/*************************************************************************************/

SYSTEM_STATUS getPanParamFromDCFTable(const char* strPanParam, PAN_PARAM* param)
{
    SYSTEM_STATUS stat = PAN_STATUS_OK;
    int i;
    PANOS_DECLARE_FUNCTION("getPanParamFromDCFTable");
    /*taking the static table in case order of initialization would be different:*/
    *param = PAN_PARAM_NULL;
    if ((strPanParam != NULL) && (strcmp(strPanParam, "PAN_PARAM_NULL") != 0))
    {
        for (i = 0U ; i < g_panParamMetadataTable.numRows ; i++)
        {
            if (strcmp(strPanParam, g_panParamMetadataTable.rows[i].name) == 0)
            {
                *param =  g_panParamMetadataTable.rows[i].param;
            }
        }

        if (*param == PAN_PARAM_NULL) /*We haven't found the param in the standard pparameters table*/
        {
            stat = PAN_STATUS_FAILURE;
            PANOS_LOG_INFO("COULDN'T RESOLVE PARAM %s in list:", strPanParam);            
        }    
    }
    
    return stat;
}


/****************************************************************************************
PUBLIC FUMCTIONS THAT GO OVER ARRAYS AND RETURN NEXT ITEM. 
****************************************************************************************/

DataModelItem_t* getNextDataModelItem(void)
{   
    DataModelItem_t* next = NULL;
    if (dmArrIndex < totalDMItemsNum)
    {
        next =  pNextDMItem;
        pNextDMItem++;
        dmArrIndex++;
    }
    
    return next;
}

/**************************************************************************************/
void PAN_DM_Term(void)
{
    int i;
    DataModelItem_t* pItem = pItems;
    PANOS_DECLARE_FUNCTION("DM_Term");
    PANOS_LOG_INFO("Terminating Data Model, totalItems: %d", totalDMItemsNum);
    if (pItems != NULL)
    {
        for(i=0; i< totalDMItemsNum; i++)
        {
            PANOS_VZFree(pItem->name);
            pItem++;
        }
        PANOS_VZFree(pItems);
        pItems = NULL;
    }
}
/*************************************************************************************/
void getPanParamFromDMTable(const char* strPanParam, PAN_PARAM* param)
{
    int i;
    PANOS_DECLARE_FUNCTION("getPanParamFromDMTable");
    /*taking the static table in case order of initialization would be different:*/
    *param = PAN_PARAM_NULL;
    if ((strPanParam != NULL) && (strcmp(strPanParam, "PAN_PARAM_NULL") != 0))
    {
        for (i = 0U ; i < totalDMItemsNum ; i++)
        {
            if (strcmp(strPanParam, pItems[i].name) == 0)
            {
                *param =  pItems[i].param;
                 break;
            }
        }

        if (*param == PAN_PARAM_NULL) /*We haven't found the param in the standard pparameters table, now check virtual:*/
        {
                PANOS_LOG_INFO("COULDN'T RESOLVE PARAM %s in list:", strPanParam);
        }    
    }
    
    return;
    
}
