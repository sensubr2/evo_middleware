/******************************************************************************
*           Copyright (c) 2008       : NDS - News Digital Systems
*
*            P R O P R I E T A R Y       C O N F I D E N T I A L
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name         :  MHC_SDLM
*  Task/Module Name     :  SDLM_MHC_CLIENT
*  File Name            :  sdlm_appinfo.h
*  Author               :  Keerthana Rupanagudi
*  Originated           :  27/10/2016
*  Description          :  Application Information management for SDLM_MHC_CLIENT
*
*
*******************************************************************************/

#ifndef INC_SDLM_APP_INFO_
#define INC_SDLM_APP_INFO_

/* @brief  This defines are used by MHC_SDLM_CLIENT to parse the PAIT.xml
 *            recieved from MHC
 *           The defines to store the node values in an application information list*/

/*@brief max number of editorial decriptors to be present in application tag*/
#define MAX_EDITORIAL_DESC_ENTRIES 3


/*----------------------- Structures --------------------------*/

/*This enumerates the different application signalling controls*/
/*should be inline with the PAIT spec */
typedef enum APP_CONTROL_TAG
{
    APP_CONTROL_AUTO_START = 1,
    APP_CONTROL_PRESENT    = 2
}APP_CONTROL;

/*structure to store the type of transport protocol */
typedef enum TRANSPORT_PROTOCOL_TAG
{
    TRANSPORT_PROTOCOL_HTTP,  /* 0 */
    /* If protocol is HTTP*/
    TRANSPORT_PROTOCOL_DSMCC, /* 1 */
    /* If protcol is DSMCC */
    TRANSPORT_PROTOCOL_MHC,   /* 2 */
    /* If protocol is MHC */
    TRANSPORT_PROTOCOL_HDD    /* 3 */
    /* If package is already part of HDD (download not required) */
#ifdef SDLM_FLASH
    ,TRANSPORT_PROTOCOL_FLASH    /* 4 */
    /* if protocol is Flash */
#endif
}TRANSPORT_PROTOCOL;

/*structure to store the specified location of the application*/
typedef enum APP_STORAGE_LOCATION_TAG
{
    APP_STORAGE_LOCATION_FLASH, /* 0 */
    /* Storage location is Flash */
    APP_STORAGE_LOCATION_DISK   /* 1 */
    /* Storage location is disk */
}APP_STORAGE_LOCATION;

/*structure to store the type of dataSource from which the application is received*/
typedef enum APP_DATA_SOURCE_TAG
{
    APP_DATA_SOURCE_LOCAL, /* 0 */
    APP_DATA_SOURCE_DSMCC, /* 1 */
    APP_DATA_SOURCE_HTTP,  /* 2 */
    APP_DATA_SOURCE_MHC    /* 3 */
}APP_DATA_SOURCE;

/* PAIT descriptor definitions */

/*Editorial decriptor definitions*/
typedef struct APP_EDITORIAL_NAME_TAG
{
    UBYTE*  name;
    UBYTE*  langCode;
}APP_EDITORIAL_NAME;

typedef struct APP_EDITORIAL_DESC_TAG
{
    UBYTE*  desc;
    UBYTE*  langCode;
}APP_EDITORIAL_DESC;

typedef struct APP_EDITORIAL_ICON_TAG
{
    ULONG   height;
    ULONG   width;
    UBYTE*  location;
}APP_EDITORIAL_ICON;

typedef struct APP_EDITORIAL_DESCRIPTOR_TAG
{
    ULONG                 numIconInfos;
    ULONG                 numDescInfos ;
    ULONG                 numNameInfos;
    APP_EDITORIAL_NAME   *names;
    APP_EDITORIAL_DESC   *descriptions;
    APP_EDITORIAL_ICON   *IconInfos;
}APP_EDITORIAL_DESCRIPTOR;

/*transportDescriptor Definition*/
typedef struct APP_TRANSPORT_DESC_TAG
{
    TRANSPORT_PROTOCOL  protocol;
    UBYTE*              URI;
    UBYTE*              startObject;
    UBYTE*              rootDir;
}APP_TRANSPORT_DESC;

/*Storage Descriptor definition*/
typedef struct APP_STORAGE_DESC_TAG
{
    APP_STORAGE_LOCATION  location;
    ULONG                 size;
    UBYTE*                expiryDate;
    UBYTE                 isRequired;/*specifies if storage is required or not */
}APP_STORAGE_DESC;

/*Depends descriptor definition */
typedef struct APP_DEPENDS_DESC_TAG
{
    UBYTE*    platformVariant;
    UBYTE*    platformVersion;
    UBYTE*    apiVersion;
}APP_DEPENDS_DESC;

/*Signalling descriptor definition*/
typedef struct APP_SIGNALLING_DESC_TAG
{
    APP_CONTROL                control;
    APP_TRANSPORT_DESC         transportData;
}APP_SIGNALLING_DESC;

/*structure to store Application type */
typedef enum APP_TYPE_TAG
{
    APP_TYPE_JAVA    = 1,
    APP_TYPE_HTML    = 2,
    APP_TYPE_UNKNOWN = 3
}APP_TYPE;

/*definition of the list of errors*/
typedef enum LIST_STATUS_TAG
{
    LIST_STATUS_OK,    /* 0 */
    LIST_STATUS_ERROR, /* 1 */
    LIST_STATUS_EMPTY, /* 2 */
    LIST_STATUS_NULL   /* 3 */
}LIST_STATUS;

/*definition of the list of Application Package Actions;
   By default App package will be installed, in case an Application is removed from
   MHC, it will be notified as uninstall message to sdlm_service.*/
typedef enum APP_PACKAGE_ACTION_TAG
{
    APP_PACKAGE_ACTION_INSTALL,    /* 0 */
    APP_PACKAGE_ACTION_UNINSTALL,  /* 1 */
    APP_PACKAGE_ACTION_DESTROY,    /* 2 */
    APP_PACKAGE_ACTION_UNKNOWN     /* 3 */
}APP_PACKAGE_ACTION;


/*The main application decriptor definition that has all related decriptor fields in an application*/
typedef struct APPLICATION_DESCRIPTOR_TAG
{
    APP_TYPE                  type; /* type of application */
    ULONG                     providerID; /* Orgainisation Id */
    UBYTE*                    appID; /* application Id */
    UBYTE*                    version; /* version */
    UBYTE*                    genre;
    UBYTE*                    softwareType;/* type of software (application/system) */
    UBYTE*                    downloadType;/* type of download (immediate/background )*/
    APP_PACKAGE_ACTION        action;      /* App package to be installed or uninstalled*/
    APP_EDITORIAL_DESCRIPTOR  editorialData;
    APP_DEPENDS_DESC          dependsData;
    APP_SIGNALLING_DESC       signallingData;
    APP_STORAGE_DESC          storageData;
}APPLICATION_DESC;

typedef APPLICATION_DESC APPLICATION_INFO;

/*definition of an appinfo node*/
typedef struct APP_INFO_NODE_TAG
{
    APPLICATION_INFO*           appInfo;
    struct APP_INFO_NODE_TAG*   next;
    struct APP_INFO_NODE_TAG*   prev;
}APP_INFO_NODE;

/*definition of application Information List*/
typedef struct APP_INFO_LIST_TAG
{
    APP_INFO_NODE*   head;
    APP_INFO_NODE*   tail;
    APP_INFO_NODE*   current;
    ULONG            listSize;
    UBYTE            version;

}APP_INFO_LIST;

/*****************************************************************************
 *  Function Name : SDLM_AppInfoList_Create
 ****************************************************************************/
 /*!
 *  @brief          This function is the main function that creates the application information list
 *
 *  @param[in]   APP_INFO_LIST pointer
 *
 *  @return         Returns the LIST_LIST_STATUS
 *                  Possible values are
 *                   LIST_STATUS_OK,..     List created successfully.
 *                   LIST_STATUS_ERROR,     Eror in creating the list.
 *                   LIST_STATUS_EMPTY,    List is empty.
 *                   LIST_STATUS_NULL......List is completed and its null.
 *
 *****************************************************************************/

LIST_STATUS SDLM_AppInfoList_Create(APP_INFO_LIST** list);

/*****************************************************************************
 *  Function Name : SDLM_AppInfoList_Destroy
 ****************************************************************************/
 /*!
 *  @brief     This function is the main function that destroys the entire application information list
 *
 *  @param[in]   APP_INFO_LIST pointer
 *
 *  @return         Returns the LIST_STATUS
 *                  Possible values are
 *                  LIST_STATUST_OK,..     List created successfully.
 *                  LIST_STATUS_ERROR,     Eror in creating the list.
 *                  LIST_STATUS_EMPTY,     List is empty.
 *                  LIST_STATUS_NULL.......List is completed and its null.
 *
 *****************************************************************************/

LIST_STATUS SDLM_AppInfoList_Destroy(APP_INFO_LIST** list);


/*****************************************************************************
 *  Function Name : SDLM_AppInfoList_AddElement
 ****************************************************************************/
 /*!
*  @brief     This function is used to add elements into the application information list
*
*  @param[in]    APP_INFO_LIST pointer and APPLICATION_INFO pointer
*
*  @return         Returns the LIST_STATUS
*                  Possible values are
*                  LIST_STATUS_OK,..      List created successfully.
*                  LIST_STATUS_ERROR,     Eror in creating the list.
*                  LIST_STATUS_EMPTY,     List is empty.
*                  LIST_STATUS_NULL.......List is completed and its null.
*
*****************************************************************************/

LIST_STATUS SDLM_AppInfoList_AddElement(APP_INFO_LIST* list, APPLICATION_INFO* appInfo);


/*****************************************************************************
 *  Function Name : SDLM_AppInfoList_DeleteCurrentElement
 ****************************************************************************/
 /*!
*  @brief     This function is used to delete current from the application information list
*
*  @param[in]    APP_INFO_LIST pointer
*
*  @return         Returns the LIST_STATUS
*                  Possible values are
*                  LIST_STATUS_OK,..      Element deleted successfully.
*                  LIST_STATUS_ERROR     Eror in deleting the list.
*
*****************************************************************************/

LIST_STATUS SDLM_AppInfoList_DeleteCurrentElement(APP_INFO_LIST* list);


/****************************************************************************
*
*  Function Name : SDLM_CloneString
*
*******************************************************************************/
/*!
*  \brief   : This function is used to clone the string and store it in another memory location
*                   for future use
*
*  \param[in]  Destinatin charecter pointer and the source charecter pointer that is cloned to
*                      store at the destination
*
*  \return   void
*
******************************************************************************/

void SDLM_CloneString(char** dst, char* src);

/*****************************************************************************
 *  Function Name : SDLM_AppInfo_Destroy
 ****************************************************************************/
 /*!
 *  @brief     This function is the main function that destroys the application info that calls the
 *                   SDLM_AppInfoList_Destroy internally to destroy the entire list
 *
 *  @param[in] APPLICATION_INFO pointer
 *
 *  @return     system status
 *
 *****************************************************************************/

STATUS SDLM_AppInfo_Destroy(APPLICATION_INFO* appInfo);

/*****************************************************************************
 *  Function Name : SDLM_GetAppInfoList
 ****************************************************************************/
 /*!
 *  @brief     This function retrieves the Application Info list which is
 *              current Appcatlog in MHC broadcast.
 *
 *  @param    none
 *
 *  @return  APP_INFO_LIST pointer
 *
 *****************************************************************************/

APP_INFO_LIST** SDLM_GetAppInfoList(void);

/*****************************************************************************
 *  Function Name : SDLM_GetAppInfoListToUnInstall
 ****************************************************************************/
 /*!
 *  @brief     This function retrieves the Application Info list which was the
 *             previous Appcatalog in MHC broadcast.
 *
 *  @param    none
 *
 *  @return  APP_INFO_LIST pointer
 *
 *****************************************************************************/

APP_INFO_LIST** SDLM_GetAppInfoListToUnInstall(void);

/*****************************************************************************
 *  Function Name : SDLM_MarkApplicationsToUnInstall
 ****************************************************************************/
 /*!
 *  @brief     This function compares the previous and current Application
*              catalog and marks the previous Appcatalog that needs to be
*              uninstalled.
 *
 *  @param    none
 *
 *  @return  none
 *
 *****************************************************************************/

void SDLM_MarkApplicationsToUnInstall(void);

/*****************************************************************************
 *  Function Name : SDLM_SortAppInfoList_CriticalFirst
 ****************************************************************************/
 /*!
 *  @brief     This function sorts application info list
 *
 *  @param    APP_INFO_LIST** list
 *
 *  @return         Returns the LIST_LIST_STATUS
 *                  Possible values are
 *                   LIST_STATUS_OK,..     List created successfully.
 *                   LIST_STATUS_ERROR,     Eror in creating the list.
 *                   LIST_STATUS_EMPTY,    List is empty.
 *                   LIST_STATUS_NULL......List is completed and its null.
 *
 *****************************************************************************/
LIST_STATUS SDLM_SortAppInfoList_CriticalFirst(APP_INFO_LIST** list);

#endif /* INC_SDLM_APP_INFO_ */

