/* DV3 Internal Functins of text drawing */

/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Phase One API
*  Task/Module Name    :    GUI
*  File Name           :
*  Author              :    Peter Rogers
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.5  $$Author:   janakiramr  $$Date:   Jun 12 2007 18:11:02  $
*
******************************************************************************/

#include <string.h> /* for strncpy */

#include "type.h" 
#include "apitype.h"
#include "apigui.h"
#include "apigui32.h"
#include "api_cmm.h"
#include "osdobj32.h"
#include "coregui.h"    

#include "bzfontif.h"  /* BORAZONE FONT */
#include "davinciapi.h"  /* hDavinciCanvas */
#include "legacygraphics.h"

STATUS drawTextFontSingleLineTrueColour(TAG area_tag, USHORT x, USHORT y, USHORT width, USHORT height, const UBYTE *string,
                       const FONT_FORMAT_TRUECOLOUR *format);

STATUS drawMultiTextFontTrueColour(TAG area, USHORT x, USHORT y, USHORT height, USHORT width, const FONT_FORMAT_TRUECOLOUR *f_format,
                                            USHORT lm, USHORT rm, USHORT tm, USHORT bm, const UBYTE *string);

/* Function Prototypes for local functions */
static STATUS WordFit(UBYTE **pt_in, UBYTE *t_out, USHORT len, USHORT width, const FONT_FORMAT_TRUECOLOUR *font_format, const UBYTE *c2f_lut, const UBYTE prefix_value);
static BOOLEAN IsNullString(const UBYTE *str, BOOLEAN unicode);

extern STATUS charFontWidthTruecolour(const USHORT char16,const UBYTE prefix, const FONT_FORMAT_TRUECOLOUR* format, USHORT *width, const UBYTE * c2f_lut);

/* Double-byte character set support: */
static STATUS WordFitDB(UBYTE **pt_in, UBYTE *t_out, USHORT len, USHORT width, const FONT_FORMAT_TRUECOLOUR *font_format, UBYTE prefix);


#define UNICODE_STR_LENGTH  1024
#define SIZE_OF_TEXTBUF (430) /* enough chars for one line */

extern const UBYTE dvbdef_lut[256] ;
extern const UBYTE dvb5_lut[256]; 
extern const UBYTE dvb9_lut[256]; 
extern const USHORT latin5_unicode[] ;
/* CSCux11477: Added new mapping table for LATIN5 to UNICODE conversion */
extern const USHORT latin5_ext_unicode[] ;

/* Word Fit (Single Byte Text)                                                                  */ 
/* Takes a string and will extract enough characters to word fill the width specified.          */
/*  Word gaps are determined by space, soft-hyphen and DVB CR.                                  */
/*  Destination will be NULL terminated within space allocated.                                 */
/*  Source string pointer will be left at next char to be output                                */
/* Prototype                                                                                    */
/* static STATUS WordFit(UBYTE **pt_in, UBYTE *t_out, USHORT len, USHORT width, 
    const FONT_FORMAT_TRUECOLOUR *font_format, const UBYTE *c2f_lut, const UBYTE prefix_value)  */
/* Parameters                                                                                   */
/* � t_in : the string to read from                                                             */
/* � t_out : the string to copy chars to.                                                       */
/* � len : the max. number of chars that can be copied                                          */
/* � width  : the width the string must fit into.                                               */
/* � font : the font to be used.                                                                */
/* Return                                                                                       */
/* � OK                                                                                         */
/* � NOT_OK                                                                             */
/* implementation so far does not cover */
/* soft hyphen */
/* DVB CR */

static STATUS WordFit(UBYTE **pt_in, UBYTE *t_out, USHORT len, USHORT width, const FONT_FORMAT_TRUECOLOUR *font_format, const UBYTE *c2f_lut, const UBYTE prefix_value)
{
    UBYTE *t_in;
    UBYTE soft_hyphen_char;
    UBYTE hyphen = '-';
    USHORT hyphen_width;

    USHORT total_width;
    USHORT char_width;
    USHORT bytes_read;
    USHORT end_count;  /* used to store a reference point before searching for word breaks to enable the ability to return if no breaks found */

    bytes_read = 0;
    total_width = 0;
    width = width;

    t_in = *pt_in;
    
    while((bytes_read<len-1)&&(*t_in)&&(*t_in != DVB_NEW_LINE_SB)) /* copy characters until full width is used */
    {
        charFontWidthTruecolour((USHORT)*t_in, prefix_value, font_format, &char_width, c2f_lut);
        if(total_width + char_width > width)
        {
            break;
        }
        else
        {
            total_width += char_width;
        }
        *(t_out++) = *(t_in++);
        bytes_read++;
    }
    /*   there are four exit routes from this loop */
    /*   reached end of string *tin = NULL  - return OK */
    /*   run out of width for more characters - find best word break return error */
    /*   run out of character space in output string (this should never happen, but null terminate and return an error */
    /*   hit a DVB CR.  this is the line break so return error */
    if(!*t_in)
    {
        *t_out = (UBYTE)'\0';
        return(OK);
    }
    else if(bytes_read == len-1)
    {
        *t_out = (UBYTE)'\0';
        return(NOT_OK);
    }
    else if(*t_in == DVB_NEW_LINE_SB)
    {
        *pt_in += bytes_read+1;  /* point back to the next char after the CR */
        *t_out = (UBYTE)'\0';
        return(NOT_OK);
    }
    else  /* do the word wrap */
    {
        t_out--; /* point back to last char writen */
        end_count = bytes_read;

        if(c2f_lut == dvbdef_lut)  /* determine the representation of a soft hyphen */
        {
            soft_hyphen_char = 0xFF;
        }
        else if(c2f_lut == dvb5_lut)
        {
            soft_hyphen_char = 0xAD;
        }
        else
        {
            soft_hyphen_char = 0x00;
        }
        charFontWidthTruecolour((USHORT)hyphen, prefix_value, font_format, &hyphen_width, c2f_lut);

        while(TRUE)
        {
            /* work back to the previous word break */

            if(*t_out == (UBYTE)' ')
            {
                *t_out = (UBYTE)'\0';  /* NULL terminate on top of space */
                *pt_in += bytes_read;
                return(NOT_OK);  /* this is an error because not all chars were used up */
            }
            if(*t_out == (UBYTE)'-')
            {
                *(t_out+1) = (UBYTE)'\0';  /* NULL terminate after hyphen */
                *pt_in += bytes_read;
                return(NOT_OK);  /* this is an error because not all chars were used up */
            }
            if(*t_out == soft_hyphen_char)
            {
               if(total_width + hyphen_width <= width)  /* there is space for a real hyphen */
               {
                   *t_out = hyphen;       /* insert a real hyphen */
                   *(t_out+1) = (UBYTE)'\0';  /* NULL terminate after hyphen */
                    *pt_in += bytes_read;
                   return(NOT_OK);
               }
            }
            char_width = charFontWidthTruecolour((USHORT)*t_out, prefix_value, font_format, &char_width, c2f_lut);
            total_width -= char_width;
            t_out--;
            t_in--;
            if(bytes_read == 0)  /* null terminate at end point */
            {
                *(t_out + end_count+2) = '\0';
                *pt_in += end_count;
                return(NOT_OK);  /* no word breaks */
            }
            else
            {
                bytes_read--;
            }
        }
    }
}

static STATUS PrepareTextString(const UBYTE **string, const UBYTE **c2f_lut, const FONT_FORMAT_TRUECOLOUR *f_format)
{

    STATUS status = OK;

    static UBYTE ConvertBuf[ SIZE_OF_TEXTBUF + 1];
    

    switch(**string)
    {   /* determine which char-set to use and set global varibale */
    case DVB_CYRILLIC_PRE:
        {
            *c2f_lut = NULL;
            if (f_format->core_font->char_set != CHARSET_CYRILLIC)
            {
                status = API_ERR_CHARACTER_SET_MISMATCH;
            }
            else
            {
                ++(*string);
            }
            break;
        }
    case DVB_ARABIC_PRE:
        {
            *c2f_lut = NULL;
            if (f_format->core_font->char_set != CHARSET_ARABIC)
            {
                status = API_ERR_CHARACTER_SET_MISMATCH;
            }
            else
            {
                ++(*string);
            }
            break;
        }
    case DVB_GREEK_PRE:
    case DVB_HEBREW_PRE:
    case NDS_REVERSED_HEBREW:
        {
            *c2f_lut = NULL;
            if (f_format->core_font->char_set != CHARSET_HEBREW)
            {
                status = API_ERR_CHARACTER_SET_MISMATCH;
            }
            else
            {
                ++(*string);
            }
            break;
        }
    case DVB_LATIN5_PRE:
        {
            *c2f_lut = dvb5_lut;
            if (f_format->core_font->char_set != CHARSET_ANSI && f_format->core_font->char_set != CHARSET_LATIN5 && f_format->core_font->char_set != CHARSET_UNICODE )
            {
                status = API_ERR_CHARACTER_SET_MISMATCH;
            }
            else if (f_format->core_font->char_set == CHARSET_UNICODE)
            {
                UBYTE *ptr = NULL;
                UBYTE *strptr = NULL ;
              
                ptr = &ConvertBuf[0];
                ++(*string); /* Strip prefix */

                /* Convert the string form DVB 5 to Unicode */
                strptr = (UBYTE*)*string ;
                while (*strptr )
                {
                    *ptr++ = latin5_unicode[*strptr]>>8;
                    *ptr++ = latin5_unicode[*strptr]& 0x0FF;
                     strptr++ ;
                }     
                *ptr++ = 0 ;
                *ptr = 0;
                *string = &ConvertBuf[0]; /* This will be new (converted) string that will be used by the caller for rendering */
            }
            else
            {
                /* Case: Either CHARSET_ANSI or CHARSET_LATIN5 */
                ++(*string);
            }
            break;
        }
     /* See http://www.dvb.org/technology/standards/a038r3.tm1217r14.dEN300468.V1.8.1.pdf 
        Please refer to the page number 73,character code table specified in table A.4. */        
    case DVB_LATIN9_PRE:
        {
            *c2f_lut = dvb9_lut;
            if (f_format->core_font->char_set != CHARSET_ANSI && f_format->core_font->char_set != CHARSET_LATIN9)
            {
                status = API_ERR_CHARACTER_SET_MISMATCH;
            }
            else
            {
                 ++(*string);
            }
            break;
        }
    case DVB_8859_EXT_PRE:
        {
            *c2f_lut = dvb5_lut;
            if (f_format->core_font->char_set != CHARSET_ANSI && f_format->core_font->char_set != CHARSET_LATIN5)
            {
                status = API_ERR_CHARACTER_SET_MISMATCH;
            }
            else
            {
                (*string) += 3;
            }
            break;
        }
    case(DVB_UNICODE_PRE):
        {
            *c2f_lut = dvbdef_lut;
            if (f_format->core_font->char_set != CHARSET_UNICODE)
            {
                status = API_ERR_CHARACTER_SET_MISMATCH;
            }
            else
            {
                ++(*string);
            }
            break;
        }
/* CSCux11477:
 * This character set is introduced for text rendering using unicode font file for
 * European languages( Ex: Estonian Lithuanian Latvian) for subtitles for VIASAT project.
 * Input from CORE comes as LATIN5 character set (1 byte), most of the languages
 * are mapped/covered in LATIN 5 characters. For some of the languages which do not
 * have character code within LATIN 5, unused spaces of LATIN5 are used to represent these characters.
 * Hence in conversion table, these unused spaces character code are mapped
 * to respective unicode values of respective language.
 * Ex: 0x7F is unused in LATIN 5, this is mapped to unicode value of 0x0101 to represent character.
 */
    case NDS_DVB_LATIN5_EXTENDED_CHARSET:
        {
            *c2f_lut = NULL;
            if (f_format->core_font->char_set == CHARSET_UNICODE)
            {
                UBYTE *ptr = NULL;
                UBYTE *strptr = NULL ;

                ptr = &ConvertBuf[0];
                ++(*string); /* Strip prefix */

                /* Convert the string form DVB 5 to Unicode */
                strptr = (UBYTE*)*string ;
                while (*strptr )
                {
                    *ptr++ = latin5_ext_unicode[*strptr]>>8;
                    *ptr++ = latin5_ext_unicode[*strptr]& 0x0FF;
                    strptr++ ;
                }
                *ptr++ = 0 ;
                *ptr = 0;
                *string = &ConvertBuf[0]; /* This will be new (converted) string that will be used by the caller for rendering */
            }
            else
            {
                status = API_ERR_CHARACTER_SET_MISMATCH;
            }
            break;
        }
    default: /* ANSI so use the DVB default table */
        {
            *c2f_lut = dvbdef_lut;
            if (f_format->core_font->char_set == CHARSET_UNICODE)
            {
                memcpy(ConvertBuf, *string, SIZE_OF_TEXTBUF);
                ConvertBuf[SIZE_OF_TEXTBUF-1] = 0x00;
                ConvertBuf[SIZE_OF_TEXTBUF-2] = 0x00;
                ANSIToUnicode(ConvertBuf, SIZE_OF_TEXTBUF);
                *string = ConvertBuf;
            }
            break;
        }
    }
    return(status);
}


/* Draw Multi Text Font                                                                              */
/* Is responsible for breaking down multi-line text                                             */
/* into separate strings for single line drawing. Word fitting will be used (if defined in format)  */
/* Uses x, y, justification and margins to determine co-ordinates to locate at.                 */
/* Prototype                                                                                    */
/* STATUS drawMultiTextFontTrueColour(TAG area, USHORT x, USHORT y, 
    USHORT height, USHORT width, const FONT_FORMAT_TRUECOLOUR *f_format,
    USHORT lm, USHORT rm, USHORT tm, USHORT bm, const UBYTE *string)                            */
/* Parameters                                                                                   */
/* � area : the area to be drawn on.                                                            */
/* � x, y : start co-ordinates.                                                                 */
/* � height, width : x, y constraints for text                                                  */
/* � format : used here for margins and line spacing.                                           */
/* � string : the string to be drawn.                                                           */
/* Return         
*/

STATUS drawMultiTextFontTrueColour(hDavinciCanvas hcanvas, USHORT x, USHORT y, USHORT height, USHORT width, const FONT_FORMAT_TRUECOLOUR *f_format,
                                    USHORT lm, USHORT rm, USHORT tm, USHORT bm, const UBYTE *string)
{
    USHORT h_space, v_space;
    USHORT x_pos = 0;
    USHORT y_pos;
    STATUS fit_status=OK;
    UBYTE text_buf[SIZE_OF_TEXTBUF + 1];
    UBYTE *ptr = NULL;
    const UBYTE *c2f_lut;
    STATUS status = OK;
    UBYTE  prefix_value = (UBYTE) *string;
    UBYTE *origStrPtr = (UBYTE *) string;
    BOOLEAN restorePrefix = FALSE;


    status = PrepareTextString(&string, &c2f_lut, f_format); /*Strips the prefix & proper c2f_lut is selected */

    /* The text buffer returned after the word fit processing will not have the charset prefix,
       as the PrepareTextString strips it off.  So we need to ensure that there is room for reassigning the prefix 
       in the text buffer used by the word fit processing.  And hence the buffer pointer is remembered here.
    */
    ptr = text_buf;

    if (origStrPtr != string)
        restorePrefix = TRUE;	/* String pointer has changed; need to restore prefix later. */

    if (status != OK)
    {
        return(status); /* Characterset mismatch */
    }
    
    /* range check object coordinates against area */
    /* this does not check the illegal combinations of the margins, offsets and width */
    if(width > (lm + rm))
    {
        h_space = (USHORT)(width - lm - rm);
    }
    else
    {
        h_space = 0;
    }
    
    if(height > (tm + bm))
    {
        v_space = (USHORT)(height - tm - bm);
    }
    else
    {
        v_space = 0;
    }
    y_pos = (USHORT)(tm + y); /* add actual object position */
    
    /* Don't try word wrap if line_spacing is zero, but must loop at least once */
    if ((f_format->line_spacing==0)
        || (f_format->line_spacing && (v_space >= f_format->line_spacing)))

    {
        fit_status = NOT_OK; /* start loop off */
    }

    while((v_space >= f_format->line_spacing) && (fit_status!=OK))
    {
        if (f_format->line_spacing)
        {
            
            switch(f_format->core_font->char_set)
            {   
                case CHARSET_ANSI:
                    /* Reserving the space for reassigning the charset prefix after text processing.
                       Note that the same is done for the default case. */
                    if (restorePrefix == TRUE)
                    {
                        if(prefix_value == DVB_8859_EXT_PRE)
                        {
                            ptr += 3;
                        }
                        else
                        {   
                            ptr++;
                        }
                    }

                    fit_status = WordFit((UBYTE **)&string, ptr, sizeof(text_buf), h_space, f_format, c2f_lut,prefix_value);
                    /* will return OK when all chars have been copied out */

                    /* Inserting the charset prefix in to the first index of the text buffer as 
                       the drawTextFontSingleLineTrueColour call expects it */
                    if (restorePrefix == TRUE)
                    {
                        if(prefix_value == DVB_8859_EXT_PRE)
                        {
                            ptr -= 3;
                            memcpy(ptr,origStrPtr,3);
                        }
                        else 
                        {
                            --ptr;
                            *ptr = prefix_value;
                        }                    
                        
                    }
                    break;
                case CHARSET_UNICODE:
                    /* Make sure that the first byte of the string is flipped */
                    /* If the font-characterset is UNICODE, PrepareTextString() would have already converted the string to Unicode 
                       TODO: This is a special treatment for Unicode fonts (KBW is the first customer). This area needs to be refactored 
                    */ 
                    prefix_value = CHARSET_UNICODE ;
                    fit_status = WordFitDB((UBYTE **)&string, ptr, sizeof(text_buf), h_space, f_format, prefix_value);
                    /* will return OK when all chars have been copied out */
                    break;
                default:
                    if (restorePrefix == TRUE)
                        ptr++;

                    fit_status = WordFit((UBYTE **)&string, ptr, sizeof(text_buf), h_space, f_format, c2f_lut,prefix_value);
                    /* will return OK when all chars have been copied out */

                    if (restorePrefix == TRUE)
                    {
                        --ptr;
                        *ptr = prefix_value;
                    }
					break;
            }
        }
        else
        {
            memcpy((void *)text_buf, (void *)string, SIZE_OF_TEXTBUF);
            text_buf[SIZE_OF_TEXTBUF] = '\0';
        }

        /* Have added test here improve clarity and reduce code size */
        status = NOT_OK;
        if( /*(f_format->line_spacing <= SCREEN_HEIGHT) &&      validate number of lines */
            !IsNullString(text_buf, f_format->core_font->char_set == CHARSET_UNICODE) )     /* and not a null string */  
        { /* Draw one line of text */
            status = drawTextFontSingleLineTrueColour(hcanvas, (USHORT)(x+x_pos), y_pos, width, height, text_buf, f_format);
        }
        if(f_format->line_spacing == 0)
        {
            fit_status=OK; /* this will terminate the loop */
        }
        else if(v_space >= f_format->line_spacing)
        {
            v_space -= f_format->line_spacing;
        }
        else
        {
            v_space = 0;
        }
        
        if(v_space >= f_format->line_spacing)
        {
            y_pos += f_format->line_spacing;
        }
        else
        {
            v_space = 0;  /* this will terminate the loop */
        }
    }
    
    return(status);
}

static STATUS WordFitDB(UBYTE **pt_in, UBYTE *t_out, USHORT len, USHORT width, const FONT_FORMAT_TRUECOLOUR *font_format, UBYTE prefix)
{
    UBYTE *t_in;
    USHORT total_width;
    USHORT char_width;
    USHORT char16_in = 0;
    USHORT bytes_read;
    bytes_read = 0;
    total_width = 0;

    t_in = *pt_in;
    *t_out =  prefix; /* the first character will be the actual prefix */
    t_out++;
    
    while(bytes_read<(len - 2))
    {
        /* end of string */
        if((*t_in == 0) && (*(t_in + 1) == 0))
        {
            break;
        }

        /* DVB cr */
        char16_in = (*t_in << 8) & 0xFF00;
        char16_in += *(t_in +1);
        if(char16_in == DVB_NEW_LINE_DB)
        {
            bytes_read += 2;
            break;
        }
        
        /*find the character width */
        charFontWidthTruecolour(char16_in, prefix, font_format, &char_width, NULL);
        if(total_width + char_width  > width)
        {
            break;
        }
        else
        {
            total_width += char_width;
        }
        *(t_out++) = *(t_in++);
        bytes_read++;
        *(t_out++) = *(t_in++);
        bytes_read++;
    }

    if((*t_in == 0) && (*(t_in + 1) == 0)) /* String is END */
    {
        *t_out++ = (UBYTE)'\0';
        *t_out = (UBYTE)'\0';
        return(OK);
    }
    else if(bytes_read == len) /* Don't write more than the specified number of characters */
    {
        *pt_in += bytes_read;
        *t_out++ = (UBYTE)'\0';
        *t_out = (UBYTE)'\0';
        return(NOT_OK);
    }
    else /* if (char16_in == DVB_NEW_LINE_DB) */ /* New Line character encountered */
    {
        *pt_in += bytes_read;
        *t_out++ = (UBYTE)'\0';
        *t_out = (UBYTE)'\0';
        return(NOT_OK);
    }
}

void ANSIToUnicode(UBYTE *str, int max_size)
{
    static UBYTE Buf[UNICODE_STR_LENGTH] = { 0 };
    unsigned int i = 0;

    if (max_size > UNICODE_STR_LENGTH)
    {
        max_size = UNICODE_STR_LENGTH;
    }
    memcpy (Buf, str, max_size);

    Buf[UNICODE_STR_LENGTH - 1] = 0; /* Null termination  in case max_size >= UNICODE_STR_LENGTH */
    
    for (i=0; (i < strlen((char *)Buf)) && (i*2 < (unsigned int)(max_size - 3)); ++i) /* '3' will make sure that, we don't overflow the buffer when 'max_size' is an odd number */
    {
        if (Buf[i] == DVB_NEW_LINE_SB)
        {
            str[(2*i)] = (UBYTE)((DVB_NEW_LINE_DB & 0xFF00) >> 8);
            str[(2*i)+1] = (UBYTE)((DVB_NEW_LINE_DB & 0x00FF));
        } else if (Buf[i] == DVB_EMPHASIS_ON_SB) {
            str[(2*i)] = (UBYTE)((DVB_EMPHASIS_ON_DB & 0xFF00) >> 8);
            str[(2*i)+1] = (UBYTE)((DVB_EMPHASIS_ON_DB & 0x00FF));
        } else if (Buf[i] == DVB_EMPHASIS_OFF_SB) {
            str[(2*i)] = (UBYTE)((DVB_EMPHASIS_OFF_DB & 0xFF00) >> 8);
            str[(2*i)+1] = (UBYTE)((DVB_EMPHASIS_OFF_DB & 0x00FF));
        } else {
            str[(2*i)] = 0x00;
            str[(2*i)+1] = Buf[i];
        }
    }

    str[2*i] = 0x00;
    str[(2*i)+1] = 0x00;
}

static BOOLEAN IsNullString(const UBYTE *str, BOOLEAN Unicode)
{
    BOOLEAN IsNull = FALSE;

    if(Unicode)
    {
        if ( (str[0]==0x00) && (str[1]==0x00) )
        {
            IsNull = TRUE;
        }
    } else {
        if (str[0] == 0x00)
        {
            IsNull = TRUE;
        }
    }

    return IsNull;
}

