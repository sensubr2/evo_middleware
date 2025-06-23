
/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  GirgitManager                                       *
*  Task/Module Name    :  UpdateManager                                       *
*  File Name           :  updatemanager.c                                     *
*  Author              :  Pranay J                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. Clear Case for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:           $$Author:                   $$Date:                 $ *
*                                                                             *
*******************************************************************************/
#include "gimtypes.h"
#include "gimadapter.h"
#include "gimutil.h"

#include "girgitcontrol.h"
#include "girgitconfig.h"
#include "girgitparser.h"
#include "loaderfactory.h"
#include "girgitmanager.h"
#include "updatemanager.h"
#include "triggerhandler.h"
#include "persistencecontroller.h"


UBYTE* GiMLOG_GirgitManagerState(ULONG girgit_state)
{
    switch(girgit_state)
    {
        case GIRGIT_MANAGER_STATE_INVALID:
            return (UBYTE*)"GIRGIT_MANAGER_STATE_INVALID";
            break;

        case GIRGIT_MANAGER_STATE_INIT:
            return (UBYTE*)"GIRGIT_MANAGER_STATE_INIT";
            break;

        case GIRGIT_MANAGER_STATE_READY:
            return (UBYTE*)"GIRGIT_MANAGER_STATE_READY";
            break;

        case GIRGIT_MANAGER_STATE_BUSY:
            return (UBYTE*)"GIRGIT_MANAGER_STATE_BUSY";
            break;

        case GIRGIT_MANAGER_STATE_IDLE:
            return (UBYTE*)"GIRGIT_MANAGER_STATE_IDLE";
            break;

        default:
            return (UBYTE*)"unknown state";
            break;
    }
}

UBYTE* GiMLOG_Status(USHORT status)
{
    switch(status)
    {
        case GiM_OK:
            return (UBYTE*)"GiM_OK";
            break;

        case GiM_ASYNCHRONOUS:
            return (UBYTE*)"GiM_ASYNCHRONOUS";
            break;

        case GiM_BUSY:
            return (UBYTE*)"GiM_BUSY";
            break;

        case GiM_ERROR:
            return (UBYTE*)"GiM_ERROR";
            break;

        case GiM_NOT_SUPPORTED:
            return (UBYTE*)"GiM_NOT_SUPPORTED";
            break;

        case GiM_NO_MEMORY:
            return (UBYTE*)"GiM_NO_MEMORY";
            break;

        case GiM_FILE_SIZE_ERROR:
            return (UBYTE*)"GiM_FILE_SIZE_ERROR";
            break;

        case GiM_INVLID_HANDLE:
            return (UBYTE*)"GiM_INVLID_HANDLE";
            break;

        case GiM_INVALID_ARG:
            return (UBYTE*)"GiM_INVALID_ARG";
            break;

        case GiM_FILE_NOT_FOUND:
            return (UBYTE*)"GiM_FILE_NOT_FOUND";
            break;

        case GiM_FILE_OUT_OF_SPACE:
            return (UBYTE*)"GiM_FILE_OUT_OF_SPACE";
            break;

        case GiM_CATALOG_SYNTAX_MISMATCH:
            return (UBYTE*)"GiM_CATALOG_SYNTAX_MISMATCH";
            break;

        case GiM_CATALOG_ALREADY_SAVED:
            return (UBYTE*)"GiM_CATALOG_ALREADY_SAVED";
            break;

        case GiM_NV_ITEM_NOT_AVAILABLE:
            return (UBYTE*)"GiM_NV_ITEM_NOT_AVAILABLE";
            break;

        default:
            return (UBYTE*)"unknown status";
            break;
    }
}

UBYTE* GiMLOG_RPStatus(ULONG status)
{
    switch(status)
    {
        case GIRGIT_RP_NOT_AVAILABE:
            return (UBYTE*)"GIRGIT_RP_NOT_AVAILABE";
            break;

        case GIRGIT_RP_BUSY:
           return (UBYTE*)"GIRGIT_RP_BUSY";
           break;

        case GIRGIT_RP_READY:
            return (UBYTE*)"GIRGIT_RP_READY";
            break;

        case GIRGIT_RP_NO_LANGUAGE_LOADED:
            return (UBYTE*)"GIRGIT_RP_NO_LANGUAGE_LOADED";
            break;

        default:
            return (UBYTE*)"unknown status";
            break;
    }
}

UBYTE* GiMLOG_BooleanStatus(BOOLEAN status)
{
    switch(status)
    {
        case TRUE:
            return (UBYTE*)"TRUE";
            break;

        case FALSE:
            return (UBYTE*)"FALSE";
            break;

        default:
            return (UBYTE*)"unknown status";
            break;
    }
}

UBYTE* GiMLOG_UpdateMode(ULONG mode)
{
   switch(mode)
    {
        case GIRGIT_UPDATE_MODE_FORCE:
            return (UBYTE*)"GIRGIT_UPDATE_MODE_FORCE";
            break;

        case GIRGIT_UPDATE_MODE_SNOOZE:
            return (UBYTE*)"GIRGIT_UPDATE_MODE_SNOOZE";
            break;

        case GIRGIT_UPDATE_MODE_STANDBY:
            return (UBYTE*)"GIRGIT_UPDATE_MODE_STANDBY";
            break;

        default:
            return (UBYTE*)"unknown update mode";
            break;
    }
}

UBYTE* GiMLOG_UpdateAction(ULONG action)
{
   switch(action)
    {
        case ACTION_INVALID:
            return (UBYTE*)"ACTION_INVALID";
            break;

        case ACTION_LOAD:
            return (UBYTE*)"ACTION_LOAD";
            break;

        case ACTION_UNLOAD:
            return (UBYTE*)"ACTION_UNLOAD";
            break;

        case ACTION_HANDLE_ACTIVITY:
            return (UBYTE*)"ACTION_HANDLE_ACTIVITY";
            break;

        default:
            return (UBYTE*)"unknown update action";
            break;
    }
}

UBYTE* GiMLOG_GirgitEvent(ULONG event)
{
    switch(event)
    {
        case GiM_EV_GIRGIT_EMM:
            return (UBYTE*)"GiM_EV_GIRGIT_EMM";
            break;

        case GiM_EV_GIRGIT_URL:
            return (UBYTE*)"GiM_EV_GIRGIT_URL";
            break;

        case GiM_EV_FILE_ACQUIRED:
            return (UBYTE*)"GiM_EV_FILE_ACQUIRED";
            break;

        case GiM_EV_FILE_NOT_ACQUIRED:
            return (UBYTE*)"GiM_EV_FILE_NOT_ACQUIRED";
            break;

        case GiM_EV_NEW_TDT_SUB_TABLE:
            return (UBYTE*)"GiM_EV_NEW_TDT_SUB_TABLE";
            break;

        case GiM_EV_EXECUTE_UPDATE:
            return (UBYTE*)"GiM_EV_EXECUTE_UPDATE";
            break;

        default:
            return (UBYTE*)"unknown event";
            break;
    }
}

UBYTE* GiMLOG_GiMStatus(ULONG status)
{
    switch(status)
    {
        case GiM_STATUS_FAILURE:
            return (UBYTE*)"GiM_STATUS_FAILURE";
            break;

        case GiM_STATUS_SUCCESS:
            return (UBYTE*)"GiM_STATUS_SUCCESS";
            break;

        case GiM_STATUS_PENDING:
            return (UBYTE*)"GiM_STATUS_PENDING";
            break;

        case GiM_STATUS_PARTIAL:
            return (UBYTE*)"GiM_STATUS_PARTIAL";
            break;

        default:
            return (UBYTE*)"unknown status";
            break;
    }
}

UBYTE* GiMLOG_LoaderType(ULONG loaderType)
{
    switch(loaderType)
    {
        case LOADER_SKIN:
            return (UBYTE*)"LOADER_SKIN";
            break;

        case LOADER_SKIN_CATALOG:
            return (UBYTE*)"LOADER_SKIN_CATALOG";
            break;

        default:
            return (UBYTE*)"unknown loader type";
            break;
    }
}

UBYTE* GiMLOG_LoaderState(ULONG loaderSate)
{
    switch(loaderSate)
    {
        case LOADER_STATE_NONE:
            return (UBYTE*)"LOADER_STATE_NONE";
            break;

        case LOADER_STATE_READY:
            return (UBYTE*)"LOADER_STATE_READY";
            break;

        case LOADER_STATE_LOAD:
            return (UBYTE*)"LOADER_STATE_LOAD";
            break;

        case LOADER_STATE_UNLOAD:
            return (UBYTE*)"LOADER_STATE_UNLOAD";
            break;

        case LOADER_STATE_PERSIST:
            return (UBYTE*)"LOADER_STATE_PERSIST";
            break;

        case LOADER_STATE_DELETE:
            return (UBYTE*)"LOADER_STATE_DELETE";
            break;

        case LOADER_STATE_SUCCESS:
            return (UBYTE*)"LOADER_STATE_SUCCESS";
            break;

        case LOADER_STATE_FAIL:
            return (UBYTE*)"LOADER_STATE_FAIL";
            break;

        default:
            return (UBYTE*)"unknown loader state";
            break;
    }

}

UBYTE* GiMLOG_ProjectType(ULONG projectType)
{
    switch(projectType)
    {
        case GIRGIT_PROJECT_BASE_THEME:
            return (UBYTE*)"GIRGIT_PROJECT_BASE_THEME";
            break;

        case GIRGIT_PROJECT_BASE_DU:
            return (UBYTE*)"GIRGIT_PROJECT_BASE_DU";
            break;

        case GIRGIT_PROJECT_DERIVED_THEME:
            return (UBYTE*)"GIRGIT_PROJECT_DERIVED_THEME";
            break;

        case GIRGIT_PROJECT_THEME_DU:
            return (UBYTE*)"GIRGIT_PROJECT_THEME_DU";
            break;

        case GIRGIT_PROJECT_ODU:
            return (UBYTE*)"GIRGIT_PROJECT_ODU";
            break;

        case GIRGIT_PROJECT_LANGUAGE_PACK:
            return (UBYTE*)"GIRGIT_PROJECT_LANGUAGE_PACK";
            break;

        case GIRGIT_PROJECT_BASE_EPG_UPDATE:
            return (UBYTE*)"GIRGIT_PROJECT_BASE_EPG_UPDATE";
            break;

        case GIRGIT_PROJECT_EPG_UPDATE_DU:
            return (UBYTE*)"GIRGIT_PROJECT_EPG_UPDATE_DU";
            break;


        default:
            return (UBYTE*)"unknown project type";
            break;
    }
}

UBYTE* GiMLOG_HouseKeepingActivity(ULONG activity)
{
    switch(activity)
    {
        case GIRGIT_HOUSEKEEPING_ACTIVITY_INVALID:
            return (UBYTE*)"ACTIVITY_INVALID";
            break;

        case GIRGIT_HOUSEKEEPING_ACTIVITY_RESOLUTION_CHANGE:
            return (UBYTE*)"ACTIVITY_RESOLUTION_CHANGE";
            break;

        case GIRGIT_HOUSEKEEPING_ACTIVITY_LANGUAGE_CHANGE:
            return (UBYTE*)"ACTIVITY_LANGUAGE_CHANGE";
            break;

        case GIRGIT_HOUSEKEEPING_ACTIVITY_HANDLE_PENDING_UPDATES:
            return (UBYTE*)"ACTIVITY_HANDLE_PENDING_UPDATES";
            break;

        case GIRGIT_HOUSEKEEPING_ACTIVITY_LOAD_PERSISTED_UPDATES:
            return (UBYTE*)"ACTIVITY_LOAD_PERSISTED_UPDATES";
            break;

        case GIRGIT_HOUSEKEEPING_ACTIVITY_HANDLE_EXPIRED_UPDATES:
            return (UBYTE*)"ACTIVITY_HANDLE_EXPIRED_UPDATES";
            break;

        default:
            return (UBYTE*)"unknown house keeping activity";
            break;
    }
}

UBYTE *GiMLOG_STBOperatingMode(ULONG mode)
{
    switch(mode)
    {
        case STB_MODE_NORMAL:
            return (UBYTE*)"STB_MODE_NORMAL";
            break;

        case STB_MODE_STANDBY:
            return (UBYTE*)"STB_MODE_STANDBY";
            break;

        case STB_MODE_SHUTDOWN:
            return (UBYTE*)"STB_MODE_SHUTDOWN";
            break;

        case STB_MODE_PASSIVE_STANDBY:
            return (UBYTE*)"STB_MODE_PASSIVE_STANDBY";
            break;

        default:
            return (UBYTE*)"unknown STB operating mode";
            break;
    }
}

UBYTE *GiMLOG_GirgitAction(ULONG action)
{
    switch(action)
    {
        case GIRGIT_ACTION_LOAD_DU:
            return (UBYTE*)"GIRGIT_ACTION_LOAD_DU";
            break;

        case GIRGIT_ACTION_REMOVE_DU:
            return (UBYTE*)"GIRGIT_ACTION_REMOVE_DU";
            break;

        case GIRGIT_ACTION_LOAD_EPG_UPDATE:
            return (UBYTE*)"GIRGIT_ACTION_LOAD_EPG_UPDATE";
            break;
        
        case GIRGIT_ACTION_REMOVE_EPG_UPDATE:
            return (UBYTE*)"GIRGIT_ACTION_REMOVE_EPG_UPDATE";
            break;

        case GIRGIT_ACTION_LOAD_THEME:
            return (UBYTE*)"GIRGIT_ACTION_LOAD_THEME";
            break;

        case GIRGIT_ACTION_REMOVE_THEME:
            return (UBYTE*)"GIRGIT_ACTION_REMOVE_THEME";
            break;

        case GIRGIT_ACTION_CHANGE_THEME_CATALOG_SERVICE:
            return (UBYTE*)"GIRGIT_ACTION_CHANGE_THEME_CATALOG_SERVICE";
            break;

        case GIRGIT_ACTION_LOAD_LANGUAGE_PACK:
            return (UBYTE*)"GIRGIT_ACTION_LOAD_LANGUAGE_PACK";
            break;

        case GIRGIT_ACTION_REMOVE_LANGUAGE_PACK:
            return (UBYTE*)"GIRGIT_ACTION_REMOVE_LANGUAGE_PACK";
            break;

        case GIRGIT_ACTION_INVALID:
            return (UBYTE*)"GIRGIT_ACTION_INVALID";
            break;

        default:
            return (UBYTE*)"unknown girgit action";
            break;
    }
}

UBYTE *GiMLOG_EMMActionStatus(UBYTE action_status)
{
    switch(action_status)
    {
        case E_GiM_ACTION_INVALID:
            return (UBYTE*)"ACTION_INVALID";
            break;

        case E_GiM_ACTION_PENDING:
            return (UBYTE*)"ACTION_PENDING";
            break;

        case E_GiM_ACTION_EXECUTED:
            return (UBYTE*)"ACTION_EXECUTED";
            break;

        default :
            return (UBYTE*)"unknown action status";
            break;
    }
}

UBYTE *GiMLOG_LocateMode(UBYTE mode)
{
    switch(mode)
    {
        case GIRGIT_LOCATE_MODE_BAT:
            return (UBYTE*)"LOCATE_MODE_BAT";
            break;

        case GIRGIT_LOCATE_MODE_NIT:
            return (UBYTE*)"LOCATE_MODE_NIT";
            break;

        case GIRGIT_LOCATE_MODE_SERVICE_REF:
            return (UBYTE*)"LOCATE_MODE_SERVICE_REF";
            break;

        case GIRGIT_LOCATE_MODE_URI_REF:
            return (UBYTE*)"LOCATE_MODE_URI_REF";
            break;

        default:
            return (UBYTE*)"unknown value";
            break;
    }
}

UBYTE *GiMLOG_Notification(UBYTE notification)
{
    switch(notification)
    {
        case NOTIFICATION_URL:
            return (UBYTE*)"NOTIFICATION_URL";
            break;

        case NOTIFICATION_FILE:
            return (UBYTE*)"NOTIFICATION_FILE";
            break;

        case NOTIFICATION_STATUS:
            return (UBYTE*)"NOTIFICATION_STATUS";
            break;

        case NOTIFICATION_PERSISTED:
            return (UBYTE*)"NOTIFICATION_PERSISTED";
            break;

        case NOTIFICATION_PERSISTED_DELETED:
            return (UBYTE*)"NOTIFICATION_PERSISTED_DELETED";
            break;

        default:
            return (UBYTE*)"unknown notification";
            break;
    }
}

UBYTE *GiMLOG_LoaderProperty(ULONG property)
{
    switch(property)
    {
        case LOADER_PROPERTY_SKIN_CATEGORY:
            return (UBYTE*)"LOADER_PROPERTY_SKIN_CATEGORY";
            break;

        case LOADER_PROPERTY_GIRGIT_ACTION:
            return (UBYTE*)"LOADER_PROPERTY_GIRGIT_ACTION";
            break;

        case LOADER_PROPERTY_UPDATE_MODE:
            return (UBYTE*)"LOADER_PROPERTY_UPDATE_MODE";
            break;

        case LOADER_PROPERTY_SKIN_ID:
            return (UBYTE*)"LOADER_PROPERTY_SKIN_ID";
            break;

        case LOADER_PROPERTY_RESOLUTIONS_MODIFIED:
            return (UBYTE*)"LOADER_PROPERTY_RESOLUTIONS_MODIFIED";
            break;

        case LOADER_PROPERTY_RESOLUTIONS_ACQUIRED:
            return (UBYTE*)"LOADER_PROPERTY_RESOLUTIONS_ACQUIRED";
            break;

        case LOADER_PROPERTY_NUMBER_OF_SKINS:
            return (UBYTE*)"LOADER_PROPERTY_NUMBER_OF_SKINS";
            break;

        default:
            return (UBYTE*)"unknown loader property";
            break;
    }
}

UBYTE *GiMLOG_GirgitContent(UBYTE type)
{
    switch(type)
    {
        case GIRGIT_CONTENT_UPDATE_CTRL:
            return (UBYTE*)"GIRGIT_CONTENT_UPDATE_CTRL";
            break;

        case GIRGIT_CONTENT_THEME_CATALOG:
            return (UBYTE*)"GIRGIT_CONTENT_THEME_CATALOG";
            break;

        case GIRGIT_CONTENT_DU_CFG:
            return (UBYTE*)"GIRGIT_CONTENT_DU_CFG";
            break;

        case GIRGIT_CONTENT_THEME_CFG:
            return (UBYTE*)"GIRGIT_CONTENT_THEME_CFG";
            break;

        case GIRGIT_RESOURCE_CONTENT_URL:
            return (UBYTE*)"GIRGIT_RESOURCE_CONTENT_URL";
            break;

        case GIRGIT_RESOURCE_CONTENT_FONT:
            return (UBYTE*)"GIRGIT_RESOURCE_CONTENT_FONT";
            break;

        case GIRGIT_RESOURCE_CONTENT_COLOR:
            return (UBYTE*)"GIRGIT_RESOURCE_CONTENT_COLOR";
            break;

        case GIRGIT_RESOURCE_CONTENT_STRING:
            return (UBYTE*)"GIRGIT_RESOURCE_CONTENT_STRING";
            break;

        case GIRGIT_RESOURCE_CONTENT_IMAGE:
            return (UBYTE*)"GIRGIT_RESOURCE_CONTENT_IMAGE";
            break;

        case GIRGIT_RESOURCE_CONTENT_SCREEN:
            return (UBYTE*)"GIRGIT_RESOURCE_CONTENT_SCREEN";
            break;

        case GIRGIT_RESOURCE_CONTENT_ANIMATIONMAP:
            return (UBYTE*)"GIRGIT_RESOURCE_CONTENT_ANIMATIONMAP";
            break;

        case GIRGIT_RESOURCE_CONTENT_ANIMATIONSCHEME:
            return (UBYTE*)"GIRGIT_RESOURCE_CONTENT_ANIMATIONSCHEME";
            break;

        case GIRGIT_RESOURCE_CONTENT_STYLE:
            return (UBYTE*)"GIRGIT_RESOURCE_CONTENT_STYLE";
            break;

        case GIRGIT_RESOURCE_CONTENT_GROUP:
            return (UBYTE*)"GIRGIT_RESOURCE_CONTENT_GROUP";
            break;

        case GIRGIT_RESOURCE_CONTENT_FONT_DATA:
            return (UBYTE*)"GIRGIT_RESOURCE_CONTENT_FONT_DATA";
            break;

        case GIRGIT_RESOURCE_CONTENT_CUSTOM:
            return (UBYTE*)"RESOURCE_CONTENT_CUSTOM";
            break;
            
        default :
            return (UBYTE*)"unknown resource content";
            break;
    }
}

UBYTE *GiMLOG_SecondaryState(UBYTE state)
{
    switch(state)
    {
        case SECONDARY_STATE_ERROR:
            return (UBYTE*)"SECONDARY_STATE_ERROR";
            break;

        case INIT_STATE_OPEN_PERSISTED_MASTER_THEME_CATALOG_FILE:
            return (UBYTE*)"INIT_STATE_OPEN_SAVED_MASTER_THEME_CATALOG_FILE";
            break;

        case INIT_STATE_OPEN_RESIDENT_THEME_CATALOG_FILE:
            return (UBYTE*)"INIT_STATE_OPEN_RESIDENT_THEME_CATALOG_FILE";
            break;

        case INIT_STATE_OPEN_PERSISTED_SKIN_CATALOG_FILE:
            return (UBYTE*)"INIT_STATE_OPEN_PERSISTED_SKIN_CATALOG_FILE";
            break;

        case INIT_STATE_OPEN_PERSISTED_LANGUAGE_PACK_CONTROL_FILE:
            return (UBYTE*)"INIT_STATE_OPEN_PERSISTED_LANGUAGE_PACK_CONTROL_FILE";
            break;

        case INIT_STATE_DELETE_INVALID_ENTRIES:
            return (UBYTE*)"INIT_STATE_DELETE_INVALID_ENTRIES";
            break;

        case INIT_STATE_LAST:
            return (UBYTE*)"INIT_STATE_LAST";
            break;

        case PERSIST_SKIN_CREATE_CATALOG_FILE:
            return (UBYTE*)"PERSIST_SKIN_CREATE_CATALOG_FILE";
            break;

        case PERSIST_SKIN_OPEN_CATALOG_FILE:
            return (UBYTE*)"PERSIST_SKIN_OPEN_CATALOG_FILE";
            break;

        case PERSIST_SKIN_PERSIST_CONTROL_FILE:
            return (UBYTE*)"PERSIST_SKIN_PERSIST_CONTROL_FILE";
            break;

        case PERSIST_SKIN_PERSIST_CONFIG_FILE:
            return (UBYTE*)"PERSIST_SKIN_PERSIST_CONFIG_FILE";
            break;

        case PERSIST_SKIN_PERSIST_RESOURCE_FILES:
            return (UBYTE*)"PERSIST_SKIN_PERSIST_RESOURCE_FILES";
            break;

        case PERSIST_SKIN_UPDATE_CATALOG_FILE:
            return (UBYTE*)"PERSIST_SKIN_UPDATE_CATALOG_FILE";
            break;

        case PERSIST_LAST:
            return (UBYTE*)"PERSIST_LAST";
            break;

        case DELETE_SKIN_OPEN_CATALOG_FILE:
            return (UBYTE*)"DELETE_SKIN_OPEN_CATALOG_FILE";
            break;

        case DELETE_SKIN_OPEN_CONTROL_FILE:
            return (UBYTE*)"DELETE_SKIN_OPEN_CONTROL_FILE";
            break;

        case DELETE_SKIN_OPEN_CONFIG_FILE:
            return (UBYTE*)"DELETE_SKIN_OPEN_CONFIG_FILE";
            break;

        case DELETE_SKIN_LIST_RESOURCE_FILES:
            return (UBYTE*)"DELETE_SKIN_LIST_RESOURCE_FILES";
            break;

        case DELETE_SKIN_DELETE_RESOURCE_FILES:
            return (UBYTE*)"DELETE_SKIN_DELETE_RESOURCE_FILES";
            break;

        case DELETE_SKIN_DELETE_CONFIG_FILE:
            return (UBYTE*)"DELETE_SKIN_DELETE_CONFIG_FILE";
            break;

        case DELETE_SKIN_DELETE_CONTROL_FILE:
            return (UBYTE*)"DELETE_SKIN_DELETE_CONTROL_FILE";
            break;

        case DELETE_SKIN_UPDATE_CATALOG_FILE:
            return (UBYTE*)"DELETE_SKIN_UPDATE_CATALOG_FILE";
            break;

        case DELETE_LAST:
            return (UBYTE*)"DELETE_LAST";
            break;

        case SECONDARY_STATE_DONE:
            return (UBYTE*)"SECONDARY_STATE_DONE";
            break;

        default:
            return (UBYTE*)"unknown secondary state";
            break;
    }
}

UBYTE *GiMLOG_primaryState(UBYTE state)
{
    switch(state)
    {
        case PRIMARY_STATE_INVALID:
            return (UBYTE*)"PRIMARY_STATE_INVALID";
            break;

        case PRIMARY_STATE_INIT:
            return (UBYTE*)"PRIMARY_STATE_INIT";
            break;

        case PRIMARY_STATE_PERSIST:
            return (UBYTE*)"PRIMARY_STATE_PERSIST";
            break;

        case PRIMARY_STATE_DELETE:
            return (UBYTE*)"PRIMARY_STATE_DELETE";
            break;

        case PRIMARY_STATE_GET_UPDATE_LIST:
            return (UBYTE*)"PRIMARY_STATE_GET_UPDATE_LIST";
            break;

        case PRIMARY_STATE_IDLE:
            return (UBYTE*)"PRIMARY_STATE_IDLE";
            break;

        default:
            return (UBYTE*)"unknown primary state";
            break;
    }
}

UBYTE *GiMLOG_PCNotification(UBYTE notification)
{
    switch(notification)
    {
        case PERSISTENCE_NOTIFY_INIT_DONE:
            return (UBYTE*)"PERSISTENCE_NOTIFY_INIT_DONE";
            break;

        case PERSISTENCE_NOTIFY_PERSIST_DONE:
            return (UBYTE*)"PERSISTENCE_NOTIFY_PERSIST_DONE";
            break;

        case PERSISTENCE_NOTIFY_DELETE_DONE:
            return (UBYTE*)"PERSISTENCE_NOTIFY_DELETE_DONE";
            break;

        case PERSISTENCE_NOTIFY_LIST_DONE:
            return (UBYTE*)"PERSISTENCE_NOTIFY_LIST_DONE";
            break;

        case PERSISTENCE_NOTIFY_TDT_DONE:
            return (UBYTE*)"PERSISTENCE_NOTIFY_TDT_DONE";
            break;

        default:
            return (UBYTE*)"unknown persistence notification";
            break;
    }
}

UBYTE *GiMLOG_TDTStatus(UBYTE status)
{
    switch(status)
    {
        case TDT_NOT_RECEIVED:
            return (UBYTE*)"TDT_NOT_RECEIVED";
            break;

        case TDT_PENDING:
            return (UBYTE*)"TDT_PENDING";
            break;

        case TDT_PROCESSED_OK:
            return (UBYTE*)"TDT_PROCESSED_OK";
            break;

        case TDT_PROCESSED_ERROR:
            return (UBYTE*)"TDT_PROCESSED_ERROR";
            break;

        default:
            return (UBYTE*)"unknown tdt status";
            break;
    }
}

