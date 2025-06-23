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
*  File Name           :  gimutil.h                                           *
*  Author              :  Venkata G                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author:             $$Date:                           *
*                                                                             *
******************************************************************************/

#ifndef _GIM_UTIL_H_
#define _GIM_UTIL_H_

void GiMUtil_GetLongFromByteArray(_in_ UBYTE *src, _out_ UBYTE *dest);

void GiMUtil_GetShortFromByteArray(_in_ UBYTE *src, _out_ UBYTE *dest);

GiM_TAG GiMUtil_GenerateHandle(void);

GiM_STATUS GiMUtil_GetFilePath(_in_ UBYTE* file_name, _out_ UBYTE* file_path);

GiM_STATUS GiMUtil_CompareLanguage(_in_ GiM_ISO639 language1, _in_ GiM_ISO639 language2, _out_ BOOLEAN *same);

GiM_STATUS GiMUtil_GetFileNameFromUrl(_in_ UBYTE* file_url, _out_ UBYTE* file_name);

BOOLEAN GiMUtil_IsResolutionSupported(_in_ ULONG new_resolution);

GiM_STATUS GiMUtil_GetCompatiableGiMResolution(_in_ ULONG new_resolution,E_GiM_RESOLUTION* new_gim_resolution);

GiM_STATUS GiMUtil_GetSkinIDForSkinCategory(_in_ ULONG skin_category, _out_ ULONG* skin_id);

GiM_STATUS GiMUtil_GetLoaderForSkinCategory(_in_ ULONG skin_category, _out_ void** loader);

BOOLEAN GiMUtil_isSkinLoaded(ULONG cfg_version, E_GiM_SKIN_CATEGORY skin_category);

ULONG GiMUtil_GetRandomNumber(void);

BOOLEAN GiMUtil_isTunerRequiredForLocator(GIRGIT_LOCATOR *girgit_locator);

GiM_STATUS GiMUtil_GetServiceLocatorFormURI(UBYTE* uri,GIRGIT_SERVICE_REF *serv_ref);

BOOLEAN GiMUtil_IsFdrFile(UBYTE* file_name);

E_GiM_EMM_CATEGORY GiMUtil_GetEmmCategory(UBYTE girgit_action,UBYTE project_type);

E_GiM_SKIN_CATEGORY GiMUtil_GetSkinCategory(E_GiM_EMM_CATEGORY emm_category);

BOOLEAN GiMUtil_isSkinPersisted(GIRGIT_LOCATOR *girgit_locator);

#endif

