/*
 * Copyright Synamedia, All rights reserved
 */
/*
*
*  Project Name        :CMAF
*  Task/Module Name    :SDLM_Service
*  File Name           :PlatformVersionParser.cpp
*  Author              :Keerthana Rupanagudi
*  Originated          :4/04/2017
*
*  Description         :This file contains functions to parse and compare Platform
*                       Version
*
******************************************************************************/
#include "platformVersionParser.h"
#include <QStringList>
#include <QByteArray>
#include <QDebug>
#include <QDateTime>
#include <QString>

PlatformVersionParser::PlatformVersionParser(QString &version)
                      :m_corePlatformVersion(version)
{
}

bool PlatformVersionParser::platformVerParser( QString ver,SDLM_service_platform_version *curr_platform_ver_info )
{
    QStringList  platformVersion;
    bool status = false;

    qDebug()<< "platformVerParser function version is: "<<ver;

    if ( ver!=NULL && !ver.isEmpty() )
    {
        platformVersion = ver.split("@");
        if ( platformVersion.size() == SIZE_OF_PLATFORM_VERSION )
        {
            status = true;
            curr_platform_ver_info->comp_name = platformVersion.at(PLATFORM_COMPONENT_NAME_INDEX);
            qDebug() << "component name"<<curr_platform_ver_info->comp_name;

            curr_platform_ver_info->obj_ver = platformVersion.at(PLATFORM_OBJECT_VERSION_INDEX);
            qDebug() << "obj name"<<curr_platform_ver_info->obj_ver;

            curr_platform_ver_info->pltfrm_ver = platformVersion.at(PLATFORM_VERSION_INDEX);
            qDebug() << "platform version"<<curr_platform_ver_info->pltfrm_ver;
            if ( !curr_platform_ver_info->pltfrm_ver.isEmpty() )
            {
                 status = getPlatformVerFromString(platformVersion.at(PLATFORM_VERSION_INDEX),&(curr_platform_ver_info->platform_string));
            }
            curr_platform_ver_info->target_name = platformVersion.at(PLATFORM_TARGET_INDEX);
            qDebug() << "target_name"<<curr_platform_ver_info->target_name;

            curr_platform_ver_info->buildtype =  platformVersion.at(PLATFORM_BUILDTYPE_INDEX);
            qDebug() <<"buildtype"<<curr_platform_ver_info->buildtype;

            curr_platform_ver_info->date_string =  platformVersion.at(PLATFORM_DATE_TIME_INDEX);
            qDebug() <<"date_string"<<curr_platform_ver_info->date_string;
        }
        qDebug() << "Platform Version";
        printPlatformVersion(curr_platform_ver_info);
    }
    return status ;
}

bool PlatformVersionParser::getPlatformVerFromString( QString version_field,Platform_Version *curr_platform_ver_info )
{

    QStringList version;
    bool        status = false;
    qDebug() << "getPlatformVerFromString";

    version = version_field.split(".");

    do {
           if ( version.size() == SIZE_OF_VERSION_FIELD )
           {
               if ( !version[PLATFORM_VERSION_TAG_INDEX].isEmpty() )
               {
                   curr_platform_ver_info->tag = version[PLATFORM_VERSION_TAG_INDEX];
                   status = true ;
                   qDebug()<<"CI_TAG"<<curr_platform_ver_info->tag;
               }
               else
               {
                   qDebug()<<"CI_TAG is empty";
                   status = false;
                   break;
               }
               if ( !version[PLATFORM_VERSION_MAJOR_INDEX].isEmpty() )
               {
                   curr_platform_ver_info->major_ver = version[PLATFORM_VERSION_MAJOR_INDEX].toInt();
                   status = true;
                   qDebug()<<"major_version"<<curr_platform_ver_info->major_ver;
               }
               else
               {
                   qDebug()<<"major_version is empty";
                   status = false;
                   break;
               }
               if ( !version[PLATFORM_VERSION_MINOR_INDEX].isEmpty() )
               {
                   curr_platform_ver_info->minor_ver = version[PLATFORM_VERSION_MINOR_INDEX].toInt();
                   status = true;
                   qDebug()<<"minor_version"<<curr_platform_ver_info->minor_ver;
               }
               else
               {
                   qDebug()<<"minor_version is empty";
                   status = false;
                   break;
               }
               if ( !version[PLATFORM_VERSION_PATCH_INDEX].isEmpty() )
               {
                   curr_platform_ver_info->patch_num = version[PLATFORM_VERSION_PATCH_INDEX].toInt();
                   status = true;
                   qDebug()<<"patch number"<<curr_platform_ver_info->patch_num;
               }
               else
               {
                   qDebug()<<"patch number is empty";
                   status = false;
                   break;
               }
           }
    }while(0);
    return status;
}

bool PlatformVersionParser::validatePlatformDateTime( QString pait_date_time,QString curr_date_time )
{

    bool status;
    QDateTime curr_date;
    QDateTime pait_date;
    qDebug() << "validatePlatformDateTime";

    curr_date = QDateTime::fromString(curr_date_time, "MMM dd yyyy hh:mm:ss");
    pait_date = QDateTime::fromString(pait_date_time,"MMM dd yyyy hh:mm:ss");
    status = curr_date >= pait_date;

    return status;
}

/*This meathod validates the backward compatabilty of Version Fields in Platfrom Version recieved through vsCVT and core API*/
bool PlatformVersionParser::validatePlatformVersionField( Platform_Version *pait_platform_ver,Platform_Version *curr_platform_ver )
{

    bool        ver_status = false;
    qDebug() << "validatePlatformVersionField";

    do{
          if ( pait_platform_ver->tag == curr_platform_ver->tag )
          {
              if ( pait_platform_ver->major_ver < curr_platform_ver->major_ver )
              {
                  ver_status = true;
                  break;
              }
              else if ( pait_platform_ver->major_ver > curr_platform_ver->major_ver )
              {
                  qDebug()<<"major version is mismatching";
                  ver_status = false;
                  break;
              }
              if ( pait_platform_ver->minor_ver < curr_platform_ver->minor_ver )
              {
                  ver_status = true;
                  break;
              }
              else if ( pait_platform_ver->minor_ver > curr_platform_ver->minor_ver )
              {
                  qDebug()<<"minor version is mismatching";
                  ver_status = false;
                  break;
              }
              if ( pait_platform_ver->patch_num < curr_platform_ver->patch_num )
              {
                  ver_status = true;
                  break;
              }
              else if ( pait_platform_ver->patch_num > curr_platform_ver->patch_num )
              {
                  qDebug()<<"patch number is mismatching";
                  ver_status = false;
                  break;
              }
              else
              {
                  qDebug()<<"The version field is same";
                  ver_status = true;
                  break;
              }
          }
          else
          {
              ver_status = false;
          }
    }while (0);
    return ver_status;
}

/* @@MH Core@ObjectVer@CI.28.29.03@REF_BCM7346_LNUX_02@release@Jul 16 2015 14:17:13@ *
   This meathod validates  backward compatabilty of applications platfrom Version 
   with the platform version of the Core */

bool PlatformVersionParser::comparePlatformVersion( SDLM_service_platform_version *core_platform_ver,
                                                 SDLM_service_platform_version *pait_platform_ver )
{
    bool  pltfrm_status = false ;
    qDebug() << "isPlatformVersionSame";

    do
    {
        if ( !core_platform_ver->comp_name.isEmpty() && !pait_platform_ver->comp_name.isEmpty())
        {
             if( pait_platform_ver->comp_name != core_platform_ver->comp_name )
             {
                 qDebug()<<"component field  is mismatching";
                 break;
             }
        }
        if ( !core_platform_ver->obj_ver.isEmpty() && !pait_platform_ver->obj_ver.isEmpty())
        {
            if( pait_platform_ver->obj_ver != core_platform_ver->obj_ver )
            {
                 qDebug()<<"object version field is mismatching";
                 break;
            }
        }
        if ( !core_platform_ver->pltfrm_ver.isEmpty() && !pait_platform_ver->pltfrm_ver.isEmpty() )
        {
            if ( !validatePlatformVersionField(&(pait_platform_ver->platform_string),
                                               &(core_platform_ver->platform_string)) )
            {
                 qDebug()<<"validatePlatformVersionField returned false";
                 break;
            }
        }
        if ( !core_platform_ver->target_name.isEmpty() && !pait_platform_ver->target_name.isEmpty())
        {
             if( pait_platform_ver->target_name != core_platform_ver->target_name )
             {
                 qDebug()<<"target field is mismatching";
                 break;
             }
         }
         if ( !core_platform_ver->buildtype.isEmpty() && !pait_platform_ver->buildtype.isEmpty() )
         {
             if( pait_platform_ver->buildtype != core_platform_ver->buildtype )
             {
                 qDebug() << "build type field is mismatching";
                 break;
             }
         }
         if ( !core_platform_ver->date_string.isEmpty() && !pait_platform_ver->date_string.isEmpty() )
         {
             if (!validatePlatformDateTime (pait_platform_ver->date_string,core_platform_ver->date_string))
             {
                 qDebug()<<"validatePlatformDateTime returned false";
                 break;
             }
        }
        pltfrm_status = true;
    } while(false);

    qDebug() << "PlatformVerison: "<<pltfrm_status;

    return pltfrm_status;
}

bool PlatformVersionParser::isPlatformVersionSame(const QString& ver_str)
{
    bool ret = false;
    SDLM_service_platform_version corePlatformVer = { QString(), QString(), QString(), { QString(), 0 , 0 , 0}, QString(), QString(), QString()};
    SDLM_service_platform_version paitPlatformVer = { QString(), QString(), QString(), { QString(), 0, 0, 0}, QString(), QString(), QString()};

    do {
        if ( !platformVerParser(this->m_corePlatformVersion, &corePlatformVer))
        {
            qDebug() << "Parsing the Core Platform Version Failed";
            break;
        }
        if ( !platformVerParser(ver_str, &paitPlatformVer) )
        {
            qDebug() << "Parsing the Platform Version from vsCVT Failed";
            break;
        }

        ret = comparePlatformVersion(&corePlatformVer, &paitPlatformVer);
    } while (false);

    qDebug() << "isPlatformVersionSame : " << ret;

    return ret;
}

void PlatformVersionParser::printPlatformVersion(SDLM_service_platform_version *platform_ver)
{
    QString str;

    str = QString("comp_name") + platform_ver->comp_name + "\n" +
          QString("obj_ver") + platform_ver->obj_ver + "\n" +
          QString("pltfrm_ver") + platform_ver->pltfrm_ver + "\n" +
          QString("target_name") + platform_ver->target_name + "\n" +
          QString("buildtype") + platform_ver->buildtype + "\n" +
          QString("date_string") + platform_ver->date_string + "\n";
    qDebug() << "================= Platfrom version struct ==================\n" << str;
}

