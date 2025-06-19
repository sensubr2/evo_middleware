/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Application Manager
*  Task/Module Name    :  Keyboard mapping
*  File Name           :  appkeybd.c
*  Author              :  James Wilson
*  Originated          :
*
*  Description         :  Implementation of APPMGR Keyboard mapping routines
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   kings  $$Date:   Mar 17 2003 11:32:10  $
*
******************************************************************************/

/**********
Notes on keyboard support -
AppMgr stores a pointer to an array of APPMGR_KEYBOARD structures. Each of these structures
contains 1 or more language mapping tables. Example, a broadcaster may have three keyboards:
keyboard 1 : name="English", languages="eng"
keyboard 2 : name="European", languages="fre", "ger"
keyboard 3 : name="Mid East", languages="ara", "heb"
***********/
#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apievent.h"
#include "appmgr.h"
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define APPMGR_DBG(params)  APPMGR_KEYBD_DBG(params)
#else
    #define APPMGR_DBG(params)
#endif


#define APPMGR_MAX_REGISTERED_KEYBOARDS (4)

static const APPMGR_KEYBOARD **f_Keyboards = NULL;
static UBYTE f_ubNumKeyboards = 0;

/* Index of the current keyboard within the f_Keyboards array */
static UBYTE f_ubCurrentKeyboard = 0;

/* Index of the current mapping table selected for each of the keyboards */
static UBYTE f_ubCurrentLanguage[APPMGR_MAX_REGISTERED_KEYBOARDS] = {0,0,0,0};

static BOOLEAN f_bCapsOn = FALSE;

static BOOLEAN f_KeyboardsRegistered = FALSE;

STATUS APPMGRRegisterKeyboards(const APPMGR_KEYBOARD *keyboards[], UBYTE numberKeyboards)
{
    STATUS status = ERROR;
	int i = 0;

    APPMGR_ENTRY_DBG((" APPMGRRegisterKeyboards "));

    if ((keyboards != NULL) &&
        (numberKeyboards != 0) &&
        (numberKeyboards < APPMGR_MAX_REGISTERED_KEYBOARDS))
    {
        APPMGR_DBG(("APPMGRRegisterKeyboards -> keyboards = 0x%x, numberKeyboards = %ld",
                keyboards, numberKeyboards));

        f_Keyboards = keyboards;
        f_ubNumKeyboards = numberKeyboards;
        f_KeyboardsRegistered = TRUE;
        status = OK;

		for (i=0; i < numberKeyboards; i++)
        {
			APPMGR_DBG(("APPMGRRegisterKeyboards -> keyboards = %s, lang [0]= %ld, lang [1]= %ld, lang [2]= %ld",
				keyboards[i]->keyboardName, keyboards[i]->mappings[0]->language.lang[0], keyboards[i]->mappings[0]->language.lang[1], keyboards[i]->mappings[0]->language.lang[2])); 		
		}
        
    }

    APPMGR_DBG(("APPMGRRegisterKeyboards -> status = %d", status));

    APPMGR_EXIT_DBG((" APPMGRRegisterKeyboards "));

    return status;
}

STATUS APPMGREnquireKeyboards(const APPMGR_KEYBOARD ***keyboards, UBYTE *numberKeyboards)
{
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG((" APPMGREnquireKeyboards"));

    if (f_KeyboardsRegistered)
    {
        if ((keyboards != NULL) && (numberKeyboards != NULL))
        {
            *keyboards = f_Keyboards;
            *numberKeyboards = f_ubNumKeyboards;
            status = OK;
        }
    }
    else
    {
        status = APPMGR_ERROR_KEYBOARD_MAPPING_UNITIALISED;
    }

    APPMGR_DBG(("APPMGREnquireKeyboards -> status = %d", status));

    APPMGR_EXIT_DBG((" APPMGREnquireKeyboards "));

    return status;
}

STATUS APPMGREnquireCurrentKeyboard (const APPMGR_KEYBOARD **keyboard, ISO639 *language)
{
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG((" APPMGREnquireCurrentKeyboard "));

    if (f_KeyboardsRegistered)
    {
        if ((keyboard != NULL) && (language != NULL))
        {
            *keyboard = f_Keyboards[f_ubCurrentKeyboard];
            language->lang[0] = f_Keyboards[f_ubCurrentKeyboard]->mappings[f_ubCurrentLanguage[f_ubCurrentKeyboard]]->language.lang[0];
            language->lang[1] = f_Keyboards[f_ubCurrentKeyboard]->mappings[f_ubCurrentLanguage[f_ubCurrentKeyboard]]->language.lang[1];
            language->lang[2] = f_Keyboards[f_ubCurrentKeyboard]->mappings[f_ubCurrentLanguage[f_ubCurrentKeyboard]]->language.lang[2];

            APPMGR_DBG(("APPMGREnquireCurrentKeyboard -> lang[0] = %d, lang[1] = %d, lang[2] = %d",
                    language->lang[0], language->lang[1], language->lang[2]));

            status = OK;
        }
    }
    else
    {
        status = APPMGR_ERROR_KEYBOARD_MAPPING_UNITIALISED;
    }

    APPMGR_DBG(("APPMGREnquireCurrentKeyboard -> status = %d", status));

    APPMGR_EXIT_DBG((" APPMGREnquireCurrentKeyboard "));

    return status;
}

#define ASCII_SHIFT ('A' - 'a')

/* Perform a caseless compare of the two characters. Return TRUE if
   the two characters are lexicographically equivalent */
static BOOLEAN charsEqual(UBYTE c1, UBYTE c2)
{
    BOOLEAN ret = FALSE;

    APPMGR_ENTRY_DBG((" charsEqual "));

    if (c1 == c2)
    {
        /* Chars are same (could be '1' == '1') */
        ret = TRUE;
    }
    else if ((c1 >= 'a') && (c1 <= 'z'))
    {
        /* Got lower case c1, c2 must be upper case if they are the same char */
        ret = (BOOLEAN)((c2-ASCII_SHIFT) == c1);
    }
    else if ((c1 >= 'A') && (c1 <= 'Z'))
    {
        /* Got upper case c1, c2 must be lower case if they are the same char */
        ret = (BOOLEAN)((c2+ASCII_SHIFT) == c1);
    }

    APPMGR_EXIT_DBG((" charsEqual "));

    return ret;
}
/* Compare the two given ISO639 codes and return TRUE if they are equal, regardless of case */
static BOOLEAN compareISO(ISO639 lang1, ISO639 lang2)
{
    BOOLEAN ret = FALSE;

    APPMGR_ENTRY_DBG((" compareISO "));

    APPMGR_DBG(("compareISO -> lang1.lang[0] = %d, lang1.lang[1] = %d, lang1.lang[2] = %d, lang2.lang[0] = %d, lang2.lang[1] = %d, lang3.lang[2] = %d",
            lang1.lang[0], lang1.lang[1], lang1.lang[2],
            lang2.lang[0], lang2.lang[1], lang2.lang[2]));

    if (charsEqual(lang1.lang[0], lang2.lang[0]) &&
        charsEqual(lang1.lang[1], lang2.lang[1]) &&
        charsEqual(lang1.lang[2], lang2.lang[2]))
    {
        ret = TRUE;
    }

    APPMGR_DBG(("compareISO -> ret = %d", ret));

    APPMGR_EXIT_DBG((" compareISO "));

    return ret;
}

STATUS APPMGRSelectKeyboardLanguage (ISO639 language)
{
    UBYTE i;
    STATUS status = APPMGR_ERROR_KEYBOARD_MAPPING_NO_MAP_FOUND;

    APPMGR_ENTRY_DBG((" APPMGRSelectKeyboardLanguage "));

    if (f_KeyboardsRegistered)
    {
        /* Loop for every language available for this keyboard */
        for (i=0; i < f_Keyboards[f_ubCurrentKeyboard]->numLanguages; i++)
        {
            if (compareISO(f_Keyboards[f_ubCurrentKeyboard]->mappings[i]->language, language))
            {
                f_ubCurrentLanguage[f_ubCurrentKeyboard] = i;
                status = OK;
                break;
            }
        }
    }
    else
    {
        status = APPMGR_ERROR_KEYBOARD_MAPPING_UNITIALISED;
    }

    APPMGR_DBG(("APPMGRSelectKeyboardLanguage -> status = %d", status));

    APPMGR_EXIT_DBG((" APPMGRSelectKeyboardLanguage "));

    return status;
}

STATUS APPMGRSelectKeyboard (UBYTE *name)
{
    UBYTE   i;
    STATUS  status = APPMGR_ERROR_KEYBOARD_NOT_FOUND;
    BOOLEAN same = FALSE;

    APPMGR_ENTRY_DBG((" APPMGRSelectKeyboard "));

    APPMGR_DBG(("APPMGRSelectKeyboard -> name = %S", name));

    if (f_KeyboardsRegistered)
    {
        if (name != NULL)
        {
            for (i=0; i < f_ubNumKeyboards; i++)
            {
                APIStrCmp(f_Keyboards[i]->keyboardName, name, &same);
                if (same)
                {
                    f_ubCurrentKeyboard = i;
                    status = OK;
                    break;
                }
            }
        }
        else
        {
            status = ERROR;
        }
    }
    else
    {
        status = APPMGR_ERROR_KEYBOARD_MAPPING_UNITIALISED;
    }

    APPMGR_DBG(("APPMGRSelectKeyboard -> status = %d", status));

    APPMGR_EXIT_DBG((" APPMGRSelectKeyboard "));

    return status;
}

STATUS APPMGRTranslateKeyboardKey(ULONG keyboardEvent, ULONG *translation)
{
    STATUS status;

    APPMGR_ENTRY_DBG((" APPMGRTranslateKeyboardKey "));

    if (translation != NULL)
    {
        if (f_KeyboardsRegistered)
        {
            if ((keyboardEvent >= EV_IR_KEYBOARD_KEY_001) && (keyboardEvent <= EV_IR_KEYBOARD_KEY_193))
            {
                /* Translate the keyboard event to a UNICODE character */
                if (f_bCapsOn)
                {
                    *translation = f_Keyboards[f_ubCurrentKeyboard]->mappings[f_ubCurrentLanguage[f_ubCurrentKeyboard]]->capsOnTable[keyboardEvent-EV_IR_KEYBOARD_KEY_001];
                }
                else
                {
                    *translation = f_Keyboards[f_ubCurrentKeyboard]->mappings[f_ubCurrentLanguage[f_ubCurrentKeyboard]]->capsOffTable[keyboardEvent-EV_IR_KEYBOARD_KEY_001];
                }
            }
            else if (keyboardEvent == EV_IR_KEYBOARD_KEY_SPACE)
            {
                /* Special case handling for space key. Space key is defined in the fixed key events, rather than
                   the redefinable block where it should be. */
                *translation = f_Keyboards[f_ubCurrentKeyboard]->mappings[f_ubCurrentLanguage[f_ubCurrentKeyboard]]->spaceChar;
            }
            else
            {
                *translation = 0;
            }
            status = OK;
        }
        else
        {
            status = APPMGR_ERROR_KEYBOARD_MAPPING_UNITIALISED;
        }
    }
    else
    {
        /* NULL ptr param */
        status = ERROR;
    }

    APPMGR_DBG(("APPMGRTranslateKeyboardKey -> *translation = %ld status = %d",
        *translation, status));

    APPMGR_EXIT_DBG((" APPMGRTranslateKeyboardKey "));

    return status;
}

STATUS APPMGRCapsLockPressed()
{
    APPMGR_ENTRY_DBG((" APPMGRCapsLockPressed "));

    /* Toggle the caps lock status */
    f_bCapsOn = (BOOLEAN)!f_bCapsOn;

    APPMGR_EXIT_DBG((" APPMGRCapsLockPressed "));
    return OK;
}

