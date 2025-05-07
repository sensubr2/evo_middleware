/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    XTV Core
*  Task/Module Name    :    SYSTEM: String utility functions
*  File Name           :    strlib.c
*  Author              :    Vijay R.
*  Originated          :    22/07/2008
*
*  Description         : All the utilites functions exposed
*                        by system to core are defined in this file.
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:   1.39  $$Author:   Arjun Kumar B. $$Date:   July 22 2008 12:12:12  $
*
******************************************************************************/

#include <string.h>
#include <ctype.h>
#include "strlib.h"
#include "type.h"

void strlwc (const char *src_str, char *dest_str)
{
    int i, n;
    do
    {
        if (!src_str)
            break;

        n = strlen(src_str);

        for (i = 0; i < n; i++)
            dest_str [i] = (char) tolower ((int) src_str[i]);

        dest_str [i] = '\0';
    } while (FALSE);
}

void strupc (const char *src_str, char *dest_str)
{
    int i, n;
    do
    {
        if (!src_str)
           break;

        n = strlen (src_str);
        for (i = 0; i < n; i++)
            dest_str [i] = (char) toupper ((int) src_str[i]);

        dest_str [i] = '\0';
    } while (FALSE);
}

char* strskp (const char *src_str)
{
    char *parce_str = NULL;
    do
    {
        if (!src_str)
            break;

        parce_str = (char *) src_str;

        while (isspace((int)*parce_str) && *parce_str)
            parce_str++;

    } while (FALSE);

    return parce_str;
}

void strcrop (const char *src_str, char *dest_str)
{
    char *str_end;

    do
    {
        if (!src_str)
            break;

        strcpy (dest_str, src_str);
        str_end = dest_str+ strlen (dest_str);

        while (str_end > dest_str)
        {
            if (!isspace ((int) *(str_end-1)))
                break;
            str_end--;
        }
        *str_end = '\0';

    } while (FALSE);
}

void strstrip (const char *src_str, char *dest_str)
{
    char *start_str, *end_str;

    do
    {
        if (!src_str)
            break;

       start_str = (char *) src_str;

        while (isspace((int)*start_str) && *start_str)
            start_str++;
        strcpy (dest_str, start_str);
        end_str = dest_str+ strlen (dest_str);

        while (end_str > dest_str)
        {

            if (!isspace ((int) *(end_str-1)))
                break;

            end_str--;
        }

        *end_str = '\0';

    } while (FALSE);
}


char* strstrci (const char *src_str, const char *search_str)
{
    int i, j, len_str, len_sub;
    char* occurence_inst = NULL;

    do
    {
        if (NULL == src_str)
            break;

        if (strlen (search_str) > strlen (src_str))
            break;

        if (NULL == search_str)
         {

            occurence_inst = (char *)src_str;
            break;
         }

        len_str = strlen (src_str);
        len_sub = strlen (search_str);

        for (i = 0; i < (len_str - len_sub); i++)
        {

            for (j = 0; j < len_sub; j++)
            {

                if (tolower ((int) src_str[i + j]) != tolower ((int) search_str[j]))
                    break;
            }

            if (len_sub == j)
            {
                occurence_inst = (char *)src_str + i;
                break;
            }
        }

    } while (FALSE);

    return occurence_inst ;
}

void strgetline(char *src_str, char *buff_str, char *termination_str)
{
    char *str_end_position;
    int lineLength;

    do {
        str_end_position = strstrci(src_str,termination_str);

        if (!str_end_position)
            break;

        lineLength = str_end_position - src_str;
        memcpy (buff_str, src_str, lineLength);
        buff_str[lineLength] = '\0';

    } while (FALSE);

    return;
}

void stritoa(unsigned int number, unsigned char *buf, unsigned char base)
{
    ULONG NewNum = number;
    UBYTE CharCount = 1;

    while (NewNum >= base)
    {
        NewNum = NewNum/base;
        ++CharCount;
    }

    NewNum = number;

    buf[CharCount] = 0x00;
    while (CharCount != 0)
    {
        if ((base > 10) && ((NewNum%base) > 9))
        {
            buf[--CharCount] = (UBYTE)(NewNum%base) - 10 + 'A';
        }
        else
        {
            buf[--CharCount] = (UBYTE)(NewNum%base) + '0';
        }
        NewNum = NewNum / base;
    }
}
