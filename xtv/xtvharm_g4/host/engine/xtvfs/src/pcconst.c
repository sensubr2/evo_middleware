/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright EBS inc, 1996
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*/
/* Constant declarations
*
*
*/

#define BUILDING_CONST 1


#include "pcdisk.h"
#include "pcconf.h"


//DM: 3/14/99: added space char to list. Made it first, since probably
//    most likely special character people will use.
KS_CONSTANT char KS_FAR _bad_alias_chars[17]=" ,;=+[]*?<>|\":/\\";
KS_CONSTANT char KS_FAR _bad_lfn_chars[10]="\\/:*?\"<>|";
KS_CONSTANT char KS_FAR * _reserved_names[13] =
{
    "CON","PRN","NUL","AUX",
    "LPT1","LPT2","LPT3","LPT4",
    "COM1","COM2","COM3","COM4", 0 };



/* String constants */
KS_CONSTANT char string_star[2] = "*";
KS_CONSTANT char string_padded_dot_dot[9] = "..      ";
KS_CONSTANT char string_3_spaces[4] = "   ";
KS_CONSTANT char string_dot[2] = ".";
KS_CONSTANT char string_dot_dot[3] = "..";

KS_CONSTANT char string_null[1] = "";
/* Changing to '/' and "//" should give unix style path separators. This
    is not tested but it should work */
KS_CONSTANT char string_backslash[3] = "\\";
KS_CONSTANT char char_backslash = '\\';















