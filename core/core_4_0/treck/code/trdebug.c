/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 3.5
*  Task/Module Name    : Debug output 
*  File Name           : trdebug.c
*  Author              : Jeremy Samways
*  Originated          : 29 August 2001
*
*  Description         : Debug message formatting
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  $Revision:   1.14  $$Author:   blands  $$Date:   Sep 15 2004 10:52:54  $
*
******************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apixdbg.h"

/* Intermodule includes*/
#include "coredbg.h"

/* Intramodule includes*/
#include "trsocket.h"
#include "trdebug.h"


#define SAY_RADIX 16            /* 16 = integers written in hex */
                                /* 10 = integers written in decimal   */



/* Not called itoa to avoid clashes with future compilers */
char *inttoascii(int value, char * string, int radix);
char *ultoascii(unsigned long value, char * string, int radix);
char *ltoascii(long value, char * string, int radix);
char *tc_ultoa(unsigned long num, PFCHAR dest, int base);
char hexchar (char data);
static void say_out(int out_type, PFCHAR string);
static void say_hex(int out_type, PFCCHAR comment, PFBYTE data, int size);
static void say_int(int out_type, PFCCHAR string, int val);
static void say_ip_addr(int out_type, PFCCHAR comment, dword addr);
static void say_ether_addr(int out_type, PFCCHAR comment, char *addr);
static void say_lint(int out_type, PFCCHAR comment, long val1);
static void say_lint2(int out_type, PFCCHAR comment, long val1, long val2);
static void say_dint(int out_type, PFCCHAR comment, dword val1);
static void say_dint2(int out_type, PFCCHAR comment, dword val1, dword val2);
static void say_ptr(int out_type, PFCCHAR comment, PFVOID val1);
static void say_ptr2(int out_type, PFCCHAR comment, PFVOID val1, PFVOID val2);
static void say_dint(int out_type, PFCCHAR comment, dword val1);
static void say_str2(int out_type, PFCCHAR comment, PFCHAR str1, PFCHAR str2);



#ifdef DEBUG_STRINGS_TO_RS232
extern void SendRs232Info(UBYTE *debug_str);
#endif

/* ********************************************************************   */
/* *****************************************************                  */
/* *****************************************************              */
/* NOTE: all say_xxx call this routine after formatting output string */
/* out_type could be: FILE_TYPE, SCREEN_TYPE                          */

/****************************************************************************
 *
 *  Function Name : say_out
 *  Description   : Output a string via JTAG port
 *
 *  Input Params  : out_type - SCREEN or FILE
 *                  string   - The string to output
 *
 *  Output Params : None
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
static void say_out(int out_type, PFCHAR string)
{
#ifdef DEBUG_STRINGS_TO_RS232
    SendRs232Info((UBYTE *)string); 
#else 
    TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "say_out", "%s", string));
#endif
}

/****************************************************************************
 *
 *  Function Name : say_hex
 *  Description   : Dump memory as hex
 *
 *  Input Params  : p - The start address
 *                  tot_len - Number of bytes to output
 *
 *  Output Params : None
 *  Changes       : Nothing
 *  Returns       : Nothing
 *    
 ******************************************************************************/
static void say_hex(int out_type, PFCCHAR comment, PFBYTE data, int size)    
{
    int linec, t1, i;
    char line[70];
    char byte;


    if (strlen(comment) > 0)
    {
        strcpy(line, comment);
        say_out(out_type, line);
    }


    t1 = 0;

    for (i = 0 ; i<66 ; i++)            /* clear buffer */
    {
        line[i] = ' ';
    }

    linec = 0;    
    while (size > 0) 
    {
        byte = data[t1++];                /* construct line */
        line[3*linec]   = hexchar(byte>>4);
        line[3*linec+1] = hexchar(byte);

        if (isprint(byte))
        {
            line[linec + 50] = byte;
        }
        else
        {
            line[linec + 50] = '.';
        }

        linec ++;
        size --;

        if (linec == 16)                /* line full, so print it */
        {
            line[66] = '\0';
            line[48] = ':';
            say_out(out_type, (PFCHAR)&line);
            linec = 0;
            for (i = 0 ; i<66 ; i++)            /* clear buffer */
            {
                line[i] = ' ';
            }            
        }
    }

    if (linec > 0)                        /* print final line */
    {
        line[66] = '\0';
        line[48] = ':';
        say_out(out_type, (PFCHAR)&line);
        /*printf ("%s\n", line);*/
    }

}


/* only valid for 0x0-0xf */
char hexchar (char data)
{
    data = data & 0x0f;
    
    if (data < 0xa)
    {    
        data += '0';
    }
    else
    {
        data += 'A' - 0xa;
    }

    return (data);
}



/****************************************************************************
 *
 *  Function Name : say_int
 *  Description   : Print a comment and the value of an integer.
 *
 *  Input Params  : out_type - SCREEN or FILE
 *                  string   - comment to print
 *                  val      - Integer to print
 *
 *  Output Params : Nothing
 *  Changes       : Nothing
 *  Returns       : void
 *    
 ******************************************************************************/
static void say_int(int out_type, PFCCHAR string, int val)
{
char s2[120];
int len;

    for (len=0; len<100; len++)
    {
        s2[len] = string[len];
        if (string[len] == '\0')
            break;
    }

    s2[len] = ' ';
    inttoascii(val, s2+len+1, SAY_RADIX);

    say_out(out_type, s2);
}


/****************************************************************************
 *
 *  Function Name : say_ip_addr
 *  Description   : Append an Ip address to a comment and print the resulting
 *                  string.
 *
 *  Input Params  : out_type - SCREEN or FILE
 *                  comment  - The string to print
 *                  addr     - The IP address stored in a 32bit type eg:
 *
 *                             |127|.|  0|.|  0|.|  0|
 *
 *                                   =       7f000000
 *
 *
 *  Output Params : Nothing
 *  Changes       : Nothing
 *  Returns       : void
 *    
 ******************************************************************************/
static void say_ip_addr(int out_type, PFCCHAR comment, dword addr)
{
  char  say_string[120];
  dword len;

  say_string[sizeof(say_string) - 16] = '\0';  /* 'cos when strncpy truncates it omits NULL-terminator */
  len = strlen(strncpy(say_string, comment, sizeof(say_string) - 16)); /* reserve space for IP addr */
  /*
   * CQ 4729. Cast arg to (int).
   */

#ifdef TM_LITTLE_ENDIAN
  len += strlen(inttoascii((int)(addr & 0xff), say_string + len, 10));
  say_string[len++] = '.';     /* (temporarily no NULL-termination) */

  len += strlen(inttoascii((int)((addr >> 8) & 0xff), say_string + len, 10));
  say_string[len++] = '.';     /* (temporarily no NULL-termination) */
  
  len += strlen(inttoascii((int)((addr >> 16) & 0xff), say_string + len, 10));
  say_string[len++] = '.';     /* (temporarily no NULL-termination) */

  inttoascii((int)((addr >> 24) & 0xff), say_string + len, 10);
#else
  len += strlen(inttoascii((int)((addr >> 24) & 0xff), say_string + len, 10));
  say_string[len++] = '.';     /* (temporarily no NULL-termination) */

  len += strlen(inttoascii((int)((addr >> 16) & 0xff), say_string + len, 10));
  say_string[len++] = '.';     /* (temporarily no NULL-termination) */
  
  len += strlen(inttoascii((int)((addr >> 8 ) & 0xff), say_string + len, 10));
  say_string[len++] = '.';     /* (temporarily no NULL-termination) */

  inttoascii((int)((addr) & 0xff), say_string + len, 10);
#endif  

  say_out(out_type, (PFCHAR)say_string);
}

static void say_ether_addr(int out_type, PFCCHAR comment, char *addr)
{
  char  say_string[120];
  dword len;

  say_string[sizeof(say_string) - 18] = '\0';  /* 'cos when strncpy truncates it omits NULL-terminator */
  len = strlen(strncpy(say_string, comment, sizeof(say_string) - 18)); /* reserve space for Ether addr */

  len += strlen(inttoascii(addr[0], say_string + len, 16));
  say_string[len++] = ':';     /* (temporarily no NULL-termination) */

  len += strlen(inttoascii(addr[1], say_string + len, 16));
  say_string[len++] = ':';     /* (temporarily no NULL-termination) */
  
  len += strlen(inttoascii(addr[2], say_string + len, 16));
  say_string[len++] = ':';     /* (temporarily no NULL-termination) */
  
  len += strlen(inttoascii(addr[3], say_string + len, 16));
  say_string[len++] = ':';     /* (temporarily no NULL-termination) */
  
  len += strlen(inttoascii(addr[4], say_string + len, 16));
  say_string[len++] = ':';     /* (temporarily no NULL-termination) */
  
  len += strlen(inttoascii(addr[5], say_string + len, 16));

  say_out(out_type, (PFCHAR)say_string);
}

/****************************************************************************
 *
 *  Function Name : say_int2
 *  Description   : Append the two integers to a string and print the result
 *
 *  Input Params  : out_type - SCREEN or FILE
 *                  comment  - String to print
 *                  val1     - The first integer
 *                  val2     - The second integer
 *
 *  Output Params : None
 *  Changes       : Nothing
 *  Returns       : void
 *    
 ******************************************************************************/

static void say_int2(int out_type, PFCCHAR comment, int val1, int val2)
{
char s2[120];
dword len;

    for (len=0; len<100; len++)
    {
        s2[len] = comment[len];
        if (comment[len] == '\0')
            break;
    }

    s2[len] = ' ';
    inttoascii(val1, s2+len+1, SAY_RADIX);

    len = strlen(s2);
    s2[len] = ' ';
    inttoascii(val2, s2+len+1, SAY_RADIX);

    say_out(out_type, s2);

}

/****************************************************************************
 *
 *  Function Name : say_lint
 *  Description   : Append a long to a string and print the output
 *
 *  Input Params  : out_type - SCREEN or FILE
 *                  comment  - String to print
 *                  val1     - Long to print
 *
 *  Output Params : None
 *  Changes       : Nothing
 *  Returns       : void
 *    
 ******************************************************************************/
static void say_lint(int out_type, PFCCHAR comment, long val1)
{
char s2[120];
dword len;

    for (len=0; len<100; len++)
    {
        s2[len] = comment[len];
        if (comment[len] == '\0')
            break;
    }

    s2[len] = ' ';
    ltoascii(val1, s2+len+1, SAY_RADIX);

    say_out(out_type, s2);

}

/****************************************************************************
 *
 *  Function Name : say_lint2
 *  Description   : Append two longs to a string and print the output
 *
 *  Input Params  : out_type - SCREEN or FILE
 *                  comment  - The string to be printed
 *                  val1, val2 - The long integers to be appended
 *
 *  Output Params : None
 *  Changes       : Nothing
 *  Returns       : void
 *    
 ******************************************************************************/
static void say_lint2(int out_type, PFCCHAR comment, long val1, long val2)
{
char s2[120];
dword len;

    for (len=0; len<100; len++)
    {
        s2[len] = comment[len];
        if (comment[len] == '\0')
            break;
    }

    s2[len] = ' ';
    ltoascii(val1, s2+len+1, SAY_RADIX);

    len = strlen(s2);
    s2[len] = ' ';
    ltoascii(val2, s2+len+1, SAY_RADIX);

    say_out(out_type, s2);

}

/****************************************************************************
 *
 *  Function Name : say_dint
 *  Description   : Append an unsigned integer to a string and print the 
 *                  result.
 *
 *  Input Params  : out_type - SCREEN or FILE
 *                  comment  - String to be printed
 *                  val1     - The unsigned int to be printed
 *
 *  Output Params : None
 *  Changes       : Nothing
 *  Returns       : void
 *    
 ******************************************************************************/
static void say_dint(int out_type, PFCCHAR comment, dword val1)
{
char s2[120];
dword len;

    for (len=0; len<100; len++)
    {
        s2[len] = comment[len];
        if (comment[len] == '\0')
            break;      
    }

    s2[len] = ' ';
    ultoascii(val1, s2+len+1, SAY_RADIX);

    say_out(out_type, s2);

}

/****************************************************************************
 *
 *  Function Name : say_dint2
 *  Description   : Append two unsigned integers to a string and print it 
 *
 *  Input Params  : out_type - SCREEN or FILE
 *                  comment  - String to be printed
 *                  val1     - The 1st unsigned int to be printed
 *                  val2     - The 2nd unsigned int to be printed
 *
 *  Output Params : None
 *  Changes       : Nothing
 *  Returns       : void
 *    
 ******************************************************************************/
static void say_dint2(int out_type, PFCCHAR comment, dword val1, dword val2)
{
char s2[120];
dword len;

    for (len=0; len<100; len++)
    {
        s2[len] = comment[len];
        if (comment[len] == '\0')
            break;
    }

    s2[len] = ' ';
    ultoascii(val1, s2+len+1, SAY_RADIX);

    len = strlen(s2);
    s2[len] = ' ';
    ultoascii(val2, s2+len+1, SAY_RADIX);

    say_out(out_type, s2);

}

/****************************************************************************
 *
 *  Function Name : say_ptr
 *  Description   : Print a string and an address
 *
 *  Input Params  : out_type - SCREEN or FILE
 *                  comment  - String to be printed
 *                  val1     - The pointer
 *
 *  Output Params : None
 *  Changes       : Nothing
 *  Returns       : void
 *    
 ******************************************************************************/
static void say_ptr(int out_type, PFCCHAR comment, PFVOID val1)
{
char s2[120];
dword len;

    for (len=0; len<100; len++)
    {
        s2[len] = comment[len];
        if (comment[len] == '\0')
            break;      
    }

    s2[len] = ' ';

    sprintf(s2+len+1, "%p", val1);

    say_out(out_type, s2);

}

/****************************************************************************
 *
 *  Function Name : say_ptr2
 *  Description   : The same as say_ptr, but prints two pointers for 
 *                  comparison.
 *
 *  Input Params  : out_type   - SCREEN or FILE
 *                  comment    - A string to be printed
 *                  val1, val2 - The two pointers.
 *
 *  Output Params : None
 *  Changes       : Nothing
 *  Returns       : void
 *    
 ******************************************************************************/
static void say_ptr2(int out_type, PFCCHAR comment, PFVOID val1, PFVOID val2)
{
char s2[120];
dword len;

    for (len=0; len<100; len++)
    {
        s2[len] = comment[len];
        if (comment[len] == '\0')
            break;      
    }

    s2[len] = ' ';

    sprintf(s2+len+1, "%p %p", val1, val2);

    say_out(out_type, s2);

}

/****************************************************************************
 *
 *  Function Name : say_str
 *  Description   : Print a comment and append a string, basically this is a  
 *                  replacement for :
 *                  printf("%s %s\n", comment, str1);
 *
 *  Input Params  : out_type - SCREEN or FILE
 *                  comment  - a string
 *                  str1     - another string.
 *
 *  Output Params : None
 *  Changes       : Str1 - If it was a null pointer
 *  Returns       : void
 *    
 ******************************************************************************/
static void say_str(int out_type, PFCCHAR comment, PFCHAR str1)
{
  char s2[120];
  int len;
  int rem;

  s2[sizeof(s2) - 1] = '\0'; /* 'cos when strncpy truncates, there's no NULL-terminator */
  
  rem = strlen(comment);
  len = strlen(strncpy(s2, comment, sizeof(s2) - 1));

  while ((rem -=len) != 0)
  {
    say_out(out_type, s2);
    len = strlen(strncpy(s2, comment + len, sizeof(s2) - 1));
  }    

  /* (Last part of) comment is now in s2 buffer */
  if (!str1)
  {
    str1 = "(NULL)";
  }

  rem = strlen(str1);
  s2[sizeof(s2) - 1 - len] = '\0'; /* 'cos when strncpy truncates, there's no NULL-terminator */
  len = strlen(strncpy(s2 + len, str1, sizeof(s2) - 1 - len)); /* append what we can */

  while ((rem -=len) != 0)
  {
    say_out(out_type, s2);
    len = strlen(strncpy(s2, str1 + len, sizeof(s2) - 1));
  }    

  /* (Last part of) str1 (and perhaps comment as well) is now in s2 buffer */
  say_out(out_type, s2);
}

/****************************************************************************
 *
 *  Function Name : say_str2
 *  Description   : Same as say_str, but with two strings, eg :
 *                   printf("%s %s %s\n", comment, str1, str2);
 *
 *  Input Params  : out_type - SCREEN or FILE
 *
 *  Output Params : None
 *  Changes       : str1, str2 - if they were null pointers.
 *  Returns       : void
 *    
 ******************************************************************************/
static void say_str2(int out_type, PFCCHAR comment, PFCHAR str1, PFCHAR str2)
{
  char s2[120];
  int len;
  int rem;

  s2[sizeof(s2) - 1] = '\0'; /* 'cos when strncpy truncates, there's no NULL-terminator */
  
  rem = strlen(comment);
  len = strlen(strncpy(s2, comment, sizeof(s2) - 1));

  while ((rem -=len) != 0)
  {
    say_out(out_type, s2);
    len = strlen(strncpy(s2, comment + len, sizeof(s2) - 1));
  }    

  /* (Last part of) comment is now in s2 buffer */
  if (!str1)
  {
    str1 = "(NULL)";
  }

  rem = strlen(str1);
  s2[sizeof(s2) - 1 - len] = '\0'; /* 'cos when strncpy truncates, there's no NULL-terminator */
  len = strlen(strncpy(s2 + len, str1, sizeof(s2) - 1 - len)); /* append what we can */

  while ((rem -=len) != 0)
  {
    say_out(out_type, s2);
    len = strlen(strncpy(s2, str1 + len, sizeof(s2) - 1));
  }    

  /* (Last part of) str1 (and perhaps comment as well) is now in s2 buffer */
  if (!str2)
  {
    str2 = "(NULL)";
  }

  rem = strlen(str2);
  s2[sizeof(s2) - 1 - len] = '\0'; /* 'cos when strncpy truncates, there's no NULL-terminator */
  len = strlen(strncpy(s2 + len, str2, sizeof(s2) - 1 - len)); /* append what we can */

  while ((rem -=len) != 0)
  {
    say_out(out_type, s2);
    len = strlen(strncpy(s2, str2 + len, sizeof(s2) - 1));
  }    

  /* (Last part of) str2 (and perhaps str1 & comment as well) is now in s2 buffer */
  say_out(out_type, s2);
}

/****************************************************************************
 *
 *  Function Name : debug_error
 *  Description   : Mimics the RTIP sockets interface. Formatted debug printout.
 *
 *  Input Params  : string    -    String to be printed.
 *                    type    -    Type value for val1, val2
 *                    val1    -    First value to be printed
 *                    val2    -   Second value to be printed
 *
 *  Output Params : nil
 *  Changes       : Potentially val1, val2
 *  Returns       : 0 - success, -1 error
 *    
 ******************************************************************************/
void debug_error(char *string, int type, long val1, long val2)
{
/* RDB 14/01/03 CQ15473 Prevent debug functions being called on production builds, causes Humax STB to crash */
#ifdef DEBUG
    int io_type = 0;

    switch (type)
    {
    case NOVAR :
        say_out(io_type, string);
        break;
    case EBS_INT1  :
        say_int(io_type, string, (int)val1);
        break;
    case EBS_INT2  :
        say_int2(io_type, string, (int)val1, (int)val2);
        break;
    case LINT1 :
        say_lint(io_type, string, (long)val1);
        break;
    case LINT2 :
        say_lint2(io_type, string, (long)val1, (long)val2);
        break;
    case DINT1 :
        say_dint(io_type, string, (dword)val1);
        break;
    case DINT2 :
        say_dint2(io_type, string, (dword)val1, (dword)val2);
        break;
    case PTR1 :
        say_ptr(io_type, string, (PFVOID)val1);
        break;
    case PTR2 :
        say_ptr2(io_type, string, (PFVOID)val1, (PFVOID)val2);
        break;
    case STR1 :
        say_str(io_type, string, (PFCHAR)val1);
        break;
    case STR2 :
        say_str2(io_type, string, (PFCHAR)val1, (PFCHAR)val2);
        break;
    case IPADDR:
        say_ip_addr(io_type, string, val1);
        break;
    case ETHERADDR:
        say_ether_addr(io_type, string, (char *)val1);
        break;
    case PKT:
        say_hex(io_type, string, (PFBYTE)val1, (int)val2);
        break;
    default:
        say_out(io_type, "ERROR: debug_error() - invalid type for :");
        say_out(io_type, string);
        break;
    }
#endif
}

/****************************************************************************
 *
 *  Function Name : inttoascii
 *  Description   : Converts the digits of the given value argument to a 
 *                  null-terminated character string and stores the result 
 *                  in string. This is a replacement for the itoa() function
 *                  missing from certain C libraries, as it is not part of 
 *                  the ANSI standard.
 *
 *  Input Params  : value  - The integer 
 *                  string - A pointer to the pre allocated buffer
 *                  radix  - radix to use to display the number
 *
 *  Output Params : A formatted string
 *  Changes       : string
 *  Returns       : A formatted string
 *    
 ******************************************************************************/
char *inttoascii(int value, char * string, int radix)
{
    return(tc_ultoa((unsigned long)value, string, radix));
}
/****************************************************************************
 *
 *  Function Name : ultoascii
 *  Description   : Converts the digits of the given value argument to a 
 *                  null-terminated character string and stores the result 
 *                  in string. This is a replacement for the ultoa() function
 *                  missing from certain C libraries, as it is not part of 
 *                  the ANSI standard.
 *
 *  Input Params  : value  - The unsigned long integer 
 *                  string - A pointer to the pre allocated buffer
 *                  radix  - radix to use to display the number
 *
 *  Output Params : A formatted string
 *  Changes       : string
 *  Returns       : A formatted string
 *    
 ******************************************************************************/
char *ultoascii(unsigned long value, char * string, int radix)
{
    return(tc_ultoa(value, string, radix));
}

/****************************************************************************
 *
 *  Function Name : ltoascii
 *  Description   : Converts the digits of the given value argument to a 
 *                  null-terminated character string and stores the result 
 *                  in string. This is a replacement for the ltoa() function
 *                  missing from certain C libraries, as it is not part of 
 *                  the ANSI standard.
 *
 *  Input Params  : value  - The long integer 
 *                  string - A pointer to the pre allocated buffer
 *                  radix  - radix to use to display the number
 *
 *  Output Params : A formatted string
 *  Changes       : string
 *  Returns       : A formatted string
 *    
 ******************************************************************************/
char *ltoascii(long value, char * string, int radix)
{
    return(tc_ultoa((long)value, string, radix));
}

/****************************************************************************
 *
 *  Function Name : tc_ultoa
 *  Description   : The function that does all the hard work for :
 *                  ultoascii()
 *                  ltoascii()
 *                  itoascii()
 *
 *  Input Params  : value  - The unsigned long integer 
 *                  string - A pointer to the pre allocated buffer
 *                  radix  - radix to use to display the number
 *
 *  Output Params : A formatted string
 *  Changes       : string
 *  Returns       : A formatted string
 *    
 ******************************************************************************/
char *tc_ultoa(unsigned long num, char *dest, int base)      /*__fn__*/
{
char buffer[33]; /* MAXINT can have 32 digits max, base 2 */
register int digit;
PFCHAR olddest = dest;
PFCHAR p;

    p = &(buffer[32]);  

    *p = '\0';

    /* Convert num to a string going from dest[31] backwards    */
    /* Nasty little ItoA algorithm                              */
    do
    {
        digit = (int) (num % (word)base);

#if (1)
        *(--p) =
          (char)(digit<10 ? (char)(digit + '0') : (char)((digit-10) + 'a'));
#else
        *(--p) =
          (char)(digit<10 ? (char)(digit + '0') : (char)((digit-10) + 'A'));
#endif
        num /= (word)base;
    }
    while (num);

    /* Now put the converted string at the beginning of the buffer   */
    while((*dest++=*p++)!='\0')
    {
        /* do nothing */
    }

    return (olddest);
}



