#include <string.h>
#include "tr069_rpa.h"
#include "tr069_cfg.h"
#include "pan_dynamic_dm.h"
#include "pan_params.h"

/***************************************************************************************/
/*****DATA MODEL FUNCTIONS**************************************************************/

static DataModelItem_t* pItems; 
static DataModelItem_t *pItem = NULL;
static void fillItemAccess(char* strAccess, uint8_t* flags);

/**************************************************************************************/


int getTotalItemsNum()
{
    return  g_tr069CfgParamList.num+g_tr069CfgObjectList.len+g_tr069CfgNumberParamsList.len;
}

SYSTEM_STATUS PAN_DM_Init()
{
	PANOS_DECLARE_FUNCTION("PAN_DM_Init");
	PANOS_LOG_INFO("enter");
    pItems = PANOS_CAlloc(getTotalItemsNum(), sizeof(DataModelItem_t));
    pItem = pItems;
    return PAN_STATUS_OK;
}

/*********************************************************************************************/
/*This function goes over the static lists, done for consistency with upc dynamic data model**/
/*********************************************************************************************/


DataModelItem_t* getNextDataModelItem(void)
{
    DataModelItem_t* next = pItem;
    static int i = 0;
    static DataModelItemType_t curItemType= DM_PARAM;
    
    PANOS_DECLARE_FUNCTION("getNextDataModelItem");

    switch (curItemType)
    {
        case DM_PARAM:
        {
            if (i < g_tr069CfgParamList.num)
            {
                pItem->name = PANOS_StrDup(g_tr069CfgParamList.param[i].name);
                pItem->param = g_tr069CfgParamList.param[i].param;
                fillItemAccess(g_tr069CfgParamList.param[i].access, &(pItem->dmFlags));
                if (g_tr069CfgParamList.param[i].supportActive)
                {
                    pItem->dmFlags |= DM_FLAG_NOTIFICATION_SUPPORTED;
                }
                if (g_tr069CfgParamList.param[i].forcedInform)
                {
                    pItem->dmFlags |= DM_FLAG_FORCED_INFORM;
                }
                pItem->type = DM_PARAM;
                PANOS_LOG_INFO("loaded param name: %s", pItem->name);
                i++;
            }
            if (i == g_tr069CfgParamList.num)
            {
                curItemType = DM_OBJECT;
                i = 0;
            }
            break;
        }
        case DM_OBJECT:
        {
            if (i < g_tr069CfgObjectList.len)
            {
                pItem->name = PANOS_StrDup(g_tr069CfgObjectList.objects[i].name);
                pItem->param = g_tr069CfgObjectList.objects[i].instanceResolver;
                pItem->instanceResolverIdx = g_tr069CfgObjectList.objects[i].instanceResolverIdx;
                if (g_tr069CfgObjectList.objects[i].supportActive)
                {
                    pItem->dmFlags |= DM_FLAG_NOTIFICATION_SUPPORTED;
                }
                pItem->type = DM_OBJECT;
                PANOS_LOG_INFO("loaded object name: %s", pItem->name);
                i++;
            }
            if (i == g_tr069CfgObjectList.len)
            {
                curItemType = DM_NUMBER_PARAM;
                i = 0;
            }
            break;
        }
        case DM_NUMBER_PARAM:
        {
            if (i < g_tr069CfgNumberParamsList.len)
            {
                pItem->name = PANOS_StrDup(g_tr069CfgNumberParamsList.params[i].name);
                pItem->param = g_tr069CfgNumberParamsList.params[i].instanceResolver;
                pItem->instanceResolverIdx = g_tr069CfgNumberParamsList.params[i].instanceResolverIdx;
                pItem->type = DM_NUMBER_PARAM;
                PANOS_LOG_INFO("loaded number param name: %s", pItem->name);
                i++;
            }
            if (i == g_tr069CfgNumberParamsList.len)
            {
                curItemType = DM_UNDEFINED; //for the next read
                i=0;
            }
            break;
        }
        case DM_UNDEFINED:    
        {
			PANOS_LOG_INFO("no more parameters to load");
			next=NULL;
			curItemType = DM_PARAM;
            break;
        }    
            
    }
    pItem++;
    return next;

}

static void fillItemAccess(char* strAccess, uint8_t* flags)
{
    char* ptr;
    PANOS_DECLARE_FUNCTION("fillItemAccess");

    for(ptr = strAccess ; *ptr != '\0' ; ptr++)
    {
        switch(*ptr)
        {
            case 'r':
            case 'R':
                *flags |= DM_FLAG_ACCESS_READ;
                break;
            case 'w':
            case 'W':
                *flags |= DM_FLAG_ACCESS_WRITE;
                break;
            default:
                PANOS_LOG_WARN("Unexpected access identifier %c", *ptr);
                break;
        }
    }
}


void PAN_DM_Term(void)
{
    int i;
    DataModelItem_t* next = pItems;
	PANOS_DECLARE_FUNCTION("PAN_DM_Term");
	PANOS_LOG_INFO("enter");
    int total = g_tr069CfgParamList.num+g_tr069CfgObjectList.len+g_tr069CfgNumberParamsList.len;
    for(i=0; i< total; i++)
    {
        PANOS_VZFree(next->name);
        next++;
    }
    PANOS_VZFree(pItems);
    pItems = NULL;
    return;
}


void getPanParamFromDMTable(const char* strPanParam, PAN_PARAM* param)
{
    int i;
    PANOS_DECLARE_FUNCTION("getPanParamFromDMTable");
    /*taking the static table in case order of initialization would be different:*/
    *param = PAN_PARAM_NULL;
    if ((strPanParam != NULL) && (strcmp(strPanParam, "PAN_PARAM_NULL") != 0))
    {
        for (i = 0U ; i < g_tr069CfgParamList.num ; i++)
        {
            if (strcmp(strPanParam, g_tr069CfgParamList.param[i].name) == 0)
            {
                *param =  g_tr069CfgParamList.param[i].param;
                 break;
            }
        }

        if (*param == PAN_PARAM_NULL) /*We haven't found the param in the standard pparameters table, now check virtual:*/
        {
                PANOS_LOG_INFO("COULDN'T RESOLVE STATIC PARAM %s in list:", strPanParam);
        }    
    }
    
    return;
    
}

SYSTEM_STATUS getPanParamFromDCFTable(const char* strPanParam, PAN_PARAM* param);
SYSTEM_STATUS getPanParamFromDCFTable(const char* strPanParam, PAN_PARAM* param)
{
	getPanParamFromDMTable(strPanParam, param);
	return PAN_STATUS_OK;
}

