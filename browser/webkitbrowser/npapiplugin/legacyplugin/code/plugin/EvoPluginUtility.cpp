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
*  File Name           :  EvoPluginUtility.cpp
*  Author              :
*
*  Description         :
*
******************************************************************************/
#include <iostream>
#include <string>

extern "C" {
#include "type.h"
#include "xtvtypes.h"
#include "hditype.h"
#include "apitype.h"
#include "wkdebug.h"
#include "system_common.h"
#include "systemtime.h"
}

#include "EvoPluginInstance.h"
#include "EvoLegacyPluginInstance.h"
#include "EvoWkVideo.h"
#include "EvoVideoWindowInstance.h"
#include "EvoLegacyPluginScript.h"
#include "EvoPluginUtility.h"

#define WK_DBG(x) WK_PLUGIN_BASE_DBG(x)
#define MJD_01JAN1970     (40587)  /* Modified Julian Date representation */
#define SECONDS_IN_MINUTE (60)
#define MINUTES_IN_HOUR   (60)
#define SECONDS_PER_DAY   (60 * 60 * 24)

static void convertYMDToMjd(USHORT *MJDValue, USHORT year, UBYTE month, UBYTE day);

using namespace std;

bool ConvertStringNToNPVariant(void *in_string, unsigned int length, NPVariant *variant)
{
    bool retVal = false;
    char *outStr = NULL;

    WK_ENTRY_DBG(("ConvertStringNToNPVariant"));
    variant->type = NPVariantType_String;

    outStr = (char*)NPN_MemAlloc(length + 1);
    if (outStr != NULL)
    {
        memcpy(outStr, in_string, length);
        outStr[length] = '\0';

        // TODO: Whether it should be a variable byets? How the encoding is handled?
        variant->value.stringValue.UTF8Characters = (NPUTF8*)outStr;
        variant->value.stringValue.UTF8Length = length;
        retVal = true;
    }
    WK_EXIT_DBG(("ConvertStringNToNPVariant ret : [%d]", retValue));
    return retVal;
}

void ConvertNPVariantToCString(const NPVariant* argv, NPPString* arg_buffer)
{
    WK_ENTRY_DBG(("ConvertNPVariantToCString"));

    arg_buffer->UTF8Length = (argv->value.stringValue.UTF8Length) + 1;
    arg_buffer->UTF8Characters = (NPUTF8 *)NPN_MemAlloc(arg_buffer->UTF8Length * sizeof(NPUTF8));
    memset(arg_buffer->UTF8Characters, 0,(arg_buffer->UTF8Length * sizeof(NPUTF8)));
    memcpy((NPUTF8 *)arg_buffer->UTF8Characters,(NPUTF8 *)(argv->value.stringValue.UTF8Characters),
                                        (argv->value.stringValue.UTF8Length));
    arg_buffer->UTF8Characters[arg_buffer->UTF8Length - 1] = '\0';

    WK_EXIT_DBG(("ConvertNPVariantToCString"));
}

void PrintNPVariant(const NPVariant *Variant)
{
    int NPVariant_type = -1;
    NPVariant_type = (*Variant).type;

    WK_ENTRY_DBG(("PrintNPVariant"));

    WK_DBG(("NPVariant_type : %d ",NPVariant_type));

    switch(NPVariant_type)
    {
        case NPVariantType_Void:
            WK_DBG(("Value: Void"));
            break;

        case NPVariantType_Null:
            WK_DBG(("Value: NULL"));
            break;

        case NPVariantType_Bool:
            WK_DBG(("Value: %d",(*Variant).value.boolValue));
            break;

        case NPVariantType_Int32:
            WK_DBG(("Value: %d",(*Variant).value.intValue));
            break;

        case NPVariantType_Double:
            WK_DBG(("Value: %f",(*Variant).value.doubleValue));
            break;

        case NPVariantType_String:
            WK_DBG(("Value Length: %d",(*Variant).value.stringValue.UTF8Length));
            WK_DBG(("Value String: %s",(*Variant).value.stringValue.UTF8Characters));
            break;

        case NPVariantType_Object:
            WK_DBG(("Value: Is a Class Cannot Print Class/Object Value"));
            break;

       default:
            WK_DBG(("Value: Is a Class Cannot Print Class/Object Value"));
            break;
    }
}

int CovertNPStringToInteger(const NPString& string)
{
    int value = 0;
    for (uint32_t charIndex = 0; charIndex < string.UTF8Length && isdigit(string.UTF8Characters[charIndex]); charIndex ++) {
        value *= 10;
        value += string.UTF8Characters[charIndex] - '0';
    }

    return value;
}

string stringFromNPVariant(const NPVariant& variant)
{
  const NPString& npString = NPVARIANT_TO_STRING(variant);
  return string(npString.UTF8Characters, npString.UTF8Length);
}

bool evaluateJson(const char* buffer, NPVariant* result)
{
    bool retValue = false;
    NPObject* windowObject = NULL;
    NPString string;

    NPError err = NPN_GetValue(EvoLegacyPluginInstance::s_npp, NPNVWindowNPObject, &windowObject);

    if (err == NPERR_NO_ERROR) {
        int boundObjectLength = strlen(buffer);
        string.UTF8Characters = reinterpret_cast<const NPUTF8*>(buffer);
        string.UTF8Length = boundObjectLength;
        retValue = NPN_Evaluate(EvoLegacyPluginInstance::s_npp, windowObject, &string, result);
        NPN_ReleaseLegacyObject(windowObject);
    } else {
        WK_ERROR_DBG(("unable to get NPNVWindowNPObject"));
    }

    return retValue;
}

void getCurrentNDSTime(NDS_TIME* ndsDataTime)
{
    SYSTEMTIME_TIMEDATE  systemTime = 0;
    SYSTEMTIME_CLOCK_CALENDAR clockCalendar;
    SYSTEM_STATUS cmcfStatus = SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE;

    cmcfStatus = SYSTEMTIME_GetTime(&systemTime);

    if (cmcfStatus == SYSTEMTIME_STATUS_OK) {
        cmcfStatus = SYSTEMTIME_ConvertTimeDateToClockCalendar(systemTime, &clockCalendar);
        if (SYSTEMTIME_STATUS_OK == cmcfStatus) {
            convertYMDToMjd(&(ndsDataTime->mjd),(USHORT)clockCalendar.year,
                (UBYTE)clockCalendar.month, (UBYTE)clockCalendar.day);
            ndsDataTime->mutc = (ULONG)(clockCalendar.hour * (MINUTES_IN_HOUR*SECONDS_IN_MINUTE) +
                clockCalendar.minute * SECONDS_IN_MINUTE + clockCalendar.second);
        }
    }
}

void convertNDSTimetoAnsiTime(const NDS_TIME *ndsTime, ULONG *ansiTime)
{
    *ansiTime = ndsTime->mutc + (ndsTime->mjd - MJD_01JAN1970) * SECONDS_PER_DAY;
}

//conversion from YMD to MJD
static void convertYMDToMjd(USHORT *MJDValue, USHORT year, UBYTE month, UBYTE day)
{

    *MJDValue = 367 * year
                - 7 * (year + (month + 9) / 12) / 4
                - 3 * ((year + (month - 9) / 7) / 100 + 1) / 4
                + 275 * month / 9
                + day
                + 1721028
                - 2400000;
}

