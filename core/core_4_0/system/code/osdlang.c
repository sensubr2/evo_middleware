/**************************************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
***************************************************************************************************
*
*  Project Name        :  Core_4_0
*  Task/Module Name    :  system
*  File Name           :  osdlang.c
*  Author              :  devarajm
*  Originated          :  3/5/2012
*
*  Description         :
*
***************************************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
**************************************************************************************************/

/*************************************************************************************************/
/*                                          INCLUDES                                             */
/*************************************************************************************************/
/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"

/* HDI includes */
#include "hditype.h"
#include "hdinvram.h"

/* API includes */
#include "apitype.h"
#include "apigui.h"
#include "apigui32.h"
#include "apinvram.h"

/* Intermodule includes */
#include "nvmcore.h"

#ifdef EXTENDED_NVRAM_SUPPORTED
#include "core_env.h"
#else
#include "core_nv.h"
#endif /* EXTENDED_NVRAM_SUPPORTED */

/* Intramodule includes */

/*************************************************************************************************/
/*                                            DEFINES                                            */
/*************************************************************************************************/
#define NUM_LANG_TABLES 10

/*************************************************************************************************/
/*                                          STRUCTURES                                           */
/*************************************************************************************************/
struct lang_table_t
{
    const  UBYTE  ** text;   /* a pointer to the array of text pointers      */
           USHORT length;    /* the number of entries in this language table */

    ISO639 lang;             /* the language of this table                   */
};

/*************************************************************************************************/
/*                                      STATIC VARIABLES                                         */
/*************************************************************************************************/
/* Global Data only used in this module */
static unsigned char current_lang_table;
static struct lang_table_t lang_table[NUM_LANG_TABLES];

/*************************************************************************************************/
/*                                      FUNCTION PROTOTYPES                                      */
/*************************************************************************************************/
void   InitialiseOSDLanguage(void);
STATUS ExtractLangText(USHORT text_no, const UBYTE **string);
STATUS GetOSDLanguage(ISO639 *lang);
STATUS SetOSDLanguage(const ISO639 *lang);

static BOOLEAN SameLang(const ISO639 *l1, const ISO639 *l2);

/*************************************************************************************************/
/*                                       LOCAL FUNCTIONS                                         */
/*************************************************************************************************/

/**************************************************************************************************
 * Function: SameLang                                                                             *
 *                                                                                                *
 * Description:   Initialize OSD Language                                                         *
 **************************************************************************************************/
void InitialiseOSDLanguage(void)
{
    unsigned char i;
    ISO639 lang;

    /* Read OSD language stored in NVRAM */
    /* NOTE: storage size of ISO639 is 3 */
    (void) NVM_ReadDataFromCoreArea(NVM_OSD_LANG, 3, (UBYTE *) &lang);

    for(i = 0; i < NUM_LANG_TABLES; i++)
    {
        if(SameLang(&(lang_table[i].lang), &lang))
        {
            current_lang_table = i;
        }
    }
}

/**************************************************************************************************
 * Function: SameLang                                                                             *
 *                                                                                                *
 * Description:                                                                                   *
 *                                                                                                *
 * Parameters:                                                                                    *
 *  ISO639 *11    IN    reference to the languae structure                                        *
 *  ISO639 *12    IN    reference to the languae structure                                        *
 *                                                                                                *
 * Returns:                                                                                       *
 *      status      :   TRUE, FALSE                                                               *
 **************************************************************************************************/
static BOOLEAN SameLang(const ISO639 *l1, const ISO639 *l2)
{
    if(l1->lang[0] != l2->lang[0]) return(FALSE);
    if(l1->lang[1] != l2->lang[1]) return(FALSE);
    if(l1->lang[2] != l2->lang[2]) return(FALSE);
    return(TRUE);
}

/**************************************************************************************************
 *                                                                                                *
 * Function Name:   ExtractLangText                                                               *
 * Description:     Sets the string parameter to point to the table text, at position             *
 *                  'text_no'  for the current language table. If there is no text at this        *
 *                  point, or if 'text_no' is greater than the language table length , then       *
 *                  ERROR is returned.                                                            *
 *                                                                                                *
 *                                                                                                *
 * Parameters:                                                                                    *
 *      text_no     : index into language table to find required text string                      *
 *      string      : text string found at given position in language table                       *
 *                                                                                                *
 * Changes:                                                                                       *
 *      string                                                                                    *
 * Returns:                                                                                       *
 *      status      :   ERROR, OK                                                                 *
 *                                                                                                *
 **************************************************************************************************/
STATUS ExtractLangText(USHORT text_no, const UBYTE **string)
{
    if(text_no < lang_table[current_lang_table].length)
    {
        if(lang_table[current_lang_table].text)
        {
            *string = lang_table[current_lang_table].text[text_no];
            return(OK);
        }
        else /* text is set to NULL pointer */
        {
            return(ERROR);
        }
    }
    else /* text_no is out of range */
    {
        return(ERROR);
    }
}

/**************************************************************************************************
 * Function: GetOSDLanguage                                                                       *
 *                                                                                                *
 * Description: Retrieve the OSD Language definition                                              *
 *                                                                                                *
 * Parameters:                                                                                    *
 *  ISO639 *lang    IN    reference to the languae structure                                      *
 **************************************************************************************************/
STATUS GetOSDLanguage(ISO639 *lang)
{
    STATUS status = ERROR;

    if (lang != NULL)
    {
        *lang = lang_table[current_lang_table].lang;

        status = OK;
    }

    return status;
}

/**************************************************************************************************
 * Function: SetOSDLanguage                                                                       *
 *                                                                                                *
 * Description: Searches table of langauges and                                                   *
 *              sets static data as reference                                                     *
 *                                                                                                *
 * Returns:                                                                                       *
 *   OK                 on successful completion                                                  *
 *   ERROR              otherwise.                                                                *
 *                                                                                                *
 * Parameters:                                                                                    *
 *  ISO639 *lang    IN    reference to the languae structure                                      *
 **************************************************************************************************/
STATUS SetOSDLanguage(const ISO639 *lang)
{
    unsigned char i;

    for(i = 0; i < NUM_LANG_TABLES; i++)
    {
        if(SameLang(&(lang_table[i].lang), lang))
        {
            current_lang_table = i;
            (void)NVM_WriteDataToCoreArea(NVM_OSD_LANG, 3, (UBYTE *) lang);

            return(OK);
        }
    }

    return(ERROR); /* language not set */
}

/*************************************************************************************************/
/*                                APIs exposed outside MHcore                                    */
/*************************************************************************************************/

/**************************************************************************************************
 * Function: APIExtractLanguageText                                                               *
 *                                                                                                *
 * Description: Sets the string parameter to point to the table text at position 'text_no' for    *
 *              the current language table.  If there is no text at this point, or if 'text_no'   *
 *              is greater than the language table length , then ERROR is returned.               *
 *                                                                                                *
 * Returns:                                                                                       *
 *   OK                 on successful completion                                                  *
 *   ERROR              otherwise.                                                                *
 *                                                                                                *
 * Parameters:                                                                                    *
 *  text_no : index into language table to find required text string                              *
 *  string  : text string found at given position in language table                               *
 **************************************************************************************************/
STATUS APIExtractLanguageText(USHORT text_no, const UBYTE **string)
{
    return(ExtractLangText(text_no, string));
}

/**************************************************************************************************
 * Function: APIGetOSDLanguage                                                                    *
 *                                                                                                *
 * Description: Retrieve the OSD Language definition                                              *
 *                                                                                                *
 * Parameters:                                                                                    *
 *  ISO639 *lang    IN    reference to the languae structure                                      *
 **************************************************************************************************/

STATUS APIGetOSDLanguage(ISO639 *lang)
{
    return (GetOSDLanguage (lang));
}

/**************************************************************************************************
 * Function: APISetLanguageTable                                                                  *
 *                                                                                                *
 * Description: Makes an entry in languages look up table                                         *
 *              If the language supplied is already in table,                                     *
 *              data will be replaced and if len is 0                                             *
 *              then table entry will be cleared                                                  *
 * Returns:                                                                                       *
 *   OK                 on successful completion                                                  *
 *   ERROR              otherwise.                                                                *
 *                                                                                                *
 * Parameters:                                                                                    *
 *  ISO639 *lang    IN    reference to the languae structure                                      *
 **************************************************************************************************/
STATUS APISetLanguageTable(const UBYTE *const table[], const ISO639 *lang, USHORT len)
{
    USHORT i;

    for(i=0; i<NUM_LANG_TABLES; i++)
    {
        if(SameLang(&(lang_table[i].lang), lang)) /* entry already in table */
        {
            lang_table[i].length = len;
            lang_table[i].text = (const UBYTE **) table;
            
            return(OK);
        }
    }
    /* not found language so make new entry if space */
    for(i=0; i<NUM_LANG_TABLES; i++)
    {
        if(lang_table[i].length == 0)  /* spare entry */
        {
            lang_table[i].lang = *lang;
            lang_table[i].length = len;
            lang_table[i].text = (const UBYTE **) table;

            return(OK);
        }
    }

    return(ERROR);  /* no space in table */
}

/**************************************************************************************************
 * Function: APISetOSDLanguage                                                                    *
 *                                                                                                *
 * Description: Searches table of langauges and                                                   *
 *              sets static data as reference                                                     *
 *                                                                                                *
 * Returns:                                                                                       *
 *   OK                 on successful completion                                                  *
 *   ERROR              otherwise.                                                                *
 *                                                                                                *
 * Parameters:                                                                                    *
 *  ISO639 *lang    IN    reference to the languae structure                                      *
 **************************************************************************************************/
STATUS APISetOSDLanguage(const ISO639 *lang)
{
    return (SetOSDLanguage(lang));
}
