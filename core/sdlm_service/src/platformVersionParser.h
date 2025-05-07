/*
 * Copyright Synamedia, All rights reserved
 */
/*
*
*  Project Name        :CMAF
*  Task/Module Name    :SDLM_Service
*  File Name           :PlatformVersionParser.h
*  Author              :Keerthana Rupanagudi
*  Originated          :4/04/2017
*
*  Description         :This file contains all the defines and meathods of Platform
*                       Version Parser
*
******************************************************************************/
#ifndef PLATFORM_VERSION_PARSER_H
#define PLATFORM_VERSION_PARSER_H

#include <QString>
#include "msc_interface.h"

#define SIZE_OF_PLATFORM_VERSION        9        /*no of platform version fields*/
#define PLATFORM_COMPONENT_NAME_INDEX   2        /*platform version component name field index*/
#define PLATFORM_OBJECT_VERSION_INDEX   3        /*platform version object version field index*/
#define PLATFORM_VERSION_INDEX          4        /*platform version version field index */
#define PLATFORM_TARGET_INDEX           5        /*platform version target field name index*/
#define PLATFORM_BUILDTYPE_INDEX        6        /*platform version buildtype field index*/
#define PLATFORM_DATE_TIME_INDEX        7        /*platform version date time field index*/

#define SIZE_OF_VERSION_FIELD           4        /*no of version field parts*/
#define PLATFORM_VERSION_TAG_INDEX      0        /*version field tag index*/
#define PLATFORM_VERSION_MAJOR_INDEX    1        /*version field major version index*/
#define PLATFORM_VERSION_MINOR_INDEX    2        /*version field minor version index*/
#define PLATFORM_VERSION_PATCH_INDEX    3        /*version field patch version index*/

class PlatformVersionParser{
public:
    /*!
    *  \brief Structure to store the platform Version field  coming through vsCVT and Core API
    *            The structure is used to compare the platform versions fields and validate it.
    */
    typedef struct
    {
         QString tag;
         unsigned int    major_ver;
         unsigned int    minor_ver;
         unsigned int    patch_num;
    }Platform_Version;

    /*@@MH Core@ObjectVer@CI.28.29.03@REF_BCM7346_LNUX_02@release@Jul 16 2015 14:17:13@*/
    /*!
    *  \brief Structure to store the platform Version string coming through vsCVT and Core API
    *            The structure is used to compare the platform versions and validate it.
    */
    typedef struct
    {
        QString                   comp_name;
        QString                   obj_ver;
        QString                   pltfrm_ver;
        Platform_Version          platform_string;
        QString                   target_name;
        QString                   buildtype;
        QString                   date_string;
    }SDLM_service_platform_version;

/*PlatformVersionParser is a construction with QString parameter that takes in Platform Version 
.*and stores in a member variable of the class PlatformVersionParser */
    PlatformVersionParser(QString& version);

    /*******************************************************************************
    *  Function Name : platformVerParser
    ******************************************************************************/
    /*!
    *  \brief      This API is to parse platform version and store in the
    *              platform version structure
    *
    *  \param[in]  QString platform version recieved through dbus and vsCVT
    *
    *  \param[out]  Platform version struct
    *
    *  \return     true if parsing is success else false
    ******************************************************************************/
    bool platformVerParser( QString ver,SDLM_service_platform_version *curr_platform_ver_info );

    /*******************************************************************************
    *  Function Name : isPlatformVersionSame
    ******************************************************************************/
    /*!
    *  \brief      This API is to check if the vsCVT Platform Version is greater
    *                  than or equal to the Platform Version obtained through
    *                  core API
    *  \param[in]   Core Platform version and version received from
    *               MHC PAIT
    *  \return      true if success else false
    ******************************************************************************/
    bool isPlatformVersionSame(const QString& ver_str);

    private:

    /*******************************************************************************
    *  Function Name : getPlatformVerFromString
    ******************************************************************************/
    /*!
    *  \brief      This API is to convert the version field into integer
    *               and store in the Platform version field structure
    *  \param[in]   QString Version field
    *
    *  \param[out]  Platform version field structure
    *
    *  \return     true if parsing is success else false
    ******************************************************************************/
    bool getPlatformVerFromString( QString version_field,Platform_Version *curr_platform_ver_info );

    /*******************************************************************************
    *  Function Name : validatePlatformVersionField
    ******************************************************************************/
    /*!
    *  \brief      This API is to check if the current platform version and
    *              platform version obtained through PAIT are same
    *
    *  \param[in]  Platform Version Field Structures of both vsCVT and Core
    *
    *  \return     true if success else false
    ******************************************************************************/
     bool validatePlatformVersionField( Platform_Version *pait_platform_ver,Platform_Version *curr_platform_ver );

    /*******************************************************************************
    *  Function Name : validatePlatformDateTime
    ******************************************************************************/
    /*!
    *  \brief      This API is to check if the current platform date field and
    *              pait platform date field is same
    *
    *  \param[in]  current date and date field obtained through PAIT
    *
    *  \return     true if success else false
    ******************************************************************************/
    bool validatePlatformDateTime( QString pait_date_time,QString curr_date_time );

    /*******************************************************************************
    *  Function Name : comparePlatformVersion
    ******************************************************************************/
    /*!
    *  \brief      This API is to check if the vsCVT Platform Version is greater
    *                  than or equal to the Platform Version obtained through
    *                  core API
    *  \param[in]   Platform Version Structure filled after parsing the Core Platform
    *                Version and obtained from vsCVT
    *  \return      true if success else false
    ******************************************************************************/
    bool comparePlatformVersion( SDLM_service_platform_version *core_platform_ver,
                                             SDLM_service_platform_version *pait_platform_ver );

    /*******************************************************************************
    *  Function Name : printPlatformVersion
    ******************************************************************************/
    /*!
    *  \brief      This API prints the Platform Version stored in the
    *              platform version structure
    *
    *  \param[in]  platform version structure recieved through dbus and vsCVT
    *
    ******************************************************************************/

    void printPlatformVersion(SDLM_service_platform_version *platform_ver);

/* variable to store the Platform Version from the Core Api */
    QString m_corePlatformVersion;

};

#endif
