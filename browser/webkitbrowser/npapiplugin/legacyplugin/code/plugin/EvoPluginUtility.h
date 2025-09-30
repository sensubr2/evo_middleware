/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  NPAPI plugin
*  File Name           :  EvoPluginUtility.h
*  Author              :
*
*  Description         :
*
******************************************************************************/

#ifndef _EVOPLUGINUTILITY_H_
#define _EVOPLUGINUTILITY_H_

#define EVO_NPAPI_ARRAY_SIZE(arrayName) (int)(sizeof(arrayName)/sizeof(arrayName[0]))


bool ConvertStringNToNPVariant(void *in_string, unsigned int length, NPVariant *variant);
void PrintNPVariant(const NPVariant *Variant);
void ConvertNPVariantToCString(const NPVariant* argv, NPPString* arg_buffer);
int CovertNPStringToInteger(const NPString& string);
std::string stringFromNPVariant(const NPVariant& variant);
bool evaluateJson(const char* buffer, NPVariant* result);
// returns the time and Day in MJD format used by middleware
void getCurrentNDSTime(NDS_TIME* ndsDataTime);
// returns the given NDS format time i.e MJD time(mutc) to ANSI time format
void convertNDSTimetoAnsiTime(const NDS_TIME *ndsTime, ULONG *ansiTime);

#endif // _EVOPLUGINUTILITY_H_

