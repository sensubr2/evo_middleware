/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 3.0
*  Task/Module Name    : RTIP style sockets interface functions
*  File Name           : trtrip.c
*  Author              : Jeremy Samways
*  Originated          : 31 July 2001
*
*  Description         : RTIP Style Sockets Interface. This file contains wrapper
*						 functions for the sockets calls that differ between RTIP
*						 and the Treck stack. Both are supposed to be BSD compatible, 
*						 however there are still a few differences
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  $Revision:   1.4  $$Author:   SAMWAYJ  $$Date:   Sep 19 2002 16:03:40  $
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

/* HDI includes */
#include "hdievent.h"
#include "hditype.h"

/* API includes */
#include "apitype.h"
#include "apitype.h"
#include "apimodem.h"
#include "apiofs.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "in_modem.h"
#include "ip_util.h"
#include "coredbg.h"

/* Intramodule includes */
#include "trsocket.h"
#include "trdebug.h"


#define SAY_RADIX 16            /* 16 = integers written in hex */
                                /* 10 = integers written in decimal   */

static char  hex_string[140];    /* must be at least 123 */
static char  hmap[17];

/* Not called itoa to avoid clashes with future compilers */
char *inttoascii(int value, char * string, int radix);
char *ultoascii(unsigned long value, char * string, int radix);
char *ltoascii(long value, char * string, int radix);
char *tc_ultoa(unsigned long num, PFCHAR dest, int base);

/****************************************************************************
 *
 *  Function Name : ioctlsocket
 *  Description   : Set blocking options/
 *					Get number of bytes available for read
 *					Determine space available in buffer for non blocking write
 *
 *  Input Params  : socket	-	The socket number returned by socket()
 *					command	-	Command to be performed
 *					argp	-	Turns blocking on and off for FIONBIO
 *								Returns number of bytes for FIONREAD/FIONWRITE
 *
 *  Output Params : nil
 *  Changes       : 
 *  Returns       : 0 - success, -1 error
 *    
 ******************************************************************************/
int ioctlsocket(int socket, long command, unsigned long *argp)
{
	/* Allthough third args high bits will be lost on anything bigger than 32bit
	   processors this is not a problem as all arguments are always less than
	   32bits for tfIoctl()  */
	
	/* Call the real function */
	return(tfIoctl(socket, command, (int*)argp));
	/* Return codes are the same 0, -1 but error codes are different. */
}
/****************************************************************************
 *
 *  Function Name : send
 *  Description   : Send data. RTIP function has the buffer arg as const. 
 *					Treck potentially alters the pointer for non blocking
 *					TCP sends, where there is not enough space in the 
 *					send buffer. 
 *					<TODO> for now we just ignore that the pointer has
 *					changed. 
 *
 *  Input Params  : socket	-	Socket returned by socket()
 *					buffer	-	Data to be sent
 *					buflen	-	Number of bytes to be sent
 *					flags	-	Control flags.
 *
 *  Output Params : nil
 *  Changes       : 
 *  Returns       : Number of bytes sent or -1 on error 
 *    
 ******************************************************************************/
int send(int		socket,
		 PFCCHAR	buffer,
		 int		buflen,
		 int		flags)
{
	PFCHAR tmp_ptr;

	/* pointing at start of buffer */
	tmp_ptr = (PFCHAR)buffer;

	/* Call renamed Treck send function */
	return(tr_send(socket, tmp_ptr, buflen, flags));
}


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
void say_out(int out_type, PFCHAR string)
{
    TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "say_out", "%s", string));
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
void say_hex(int out_type, PFCCHAR comment, PFBYTE p, int tot_len)    
{
  dword len;
  int s;
  int nWords;
  int rem_len;
  USHORT curr_len;
  char s2[120];

  if (strlen(comment) > 0)
  {
    strcpy(s2, comment);
    say_out(out_type, s2);
  }

  if (!tot_len)
  {
    strcpy(s2, "(No Data)");
    say_out(out_type, s2);
  }
  else
  {
    for (rem_len = tot_len; rem_len;  )
    {
      len = 0;
      s = 0;
      curr_len = (USHORT)(tot_len - rem_len);
      hex_string[len++]= hmap[(curr_len >> 12) & 0x0f];
      hex_string[len++]= hmap[(curr_len >> 8) & 0x0f];
      hex_string[len++]= hmap[(curr_len >> 4) & 0x0f];
      hex_string[len++]= hmap[curr_len & 0x0f];
      hex_string[len++]= '/';

      s2[s++] = ' ';  /* separates ascii dump from hex */
      
      /* write one line's worth of data */
      for (nWords = 16; rem_len && nWords; --nWords)
      {
        /* add to hex dump */
        hex_string[len++] = hmap[(*p) >> 4];
        hex_string[len++] = hmap[(*p) & 0x0f];
        hex_string[len++] = (nWords == 9) ? '-' : ' ';

        /* add to ascii dump */
        if (isprint(*p))
        {
          s2[s++] = (char)(*p);
        }
        else
        {
          s2[s++] = '.';
        }

        ++p;
        --rem_len;
      }

      /* pad all hex dumps to same length (only affects final line) */
      while (nWords)
      {
        hex_string[len++] = ' ';
        hex_string[len++] = ' ';
        hex_string[len++] = ' ';
        --nWords;
      }
      
      s2[s] = '\0';                    /* terminate the ascii dump */
      strcpy(&hex_string[len], s2); /* add on the ascii dump to the unterminated hex dump */
      say_out(out_type, hex_string);   /* output the whole line */
    }
  }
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
void say_int(int out_type, PFCCHAR string, int val)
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
void say_ip_addr(int out_type, PFCCHAR comment, dword addr)
{
  char  say_string[120];
  dword len;

  say_string[sizeof(say_string) - 16] = '\0';  /* 'cos when strncpy truncates it omits NULL-terminator */
  len = strlen(strncpy(say_string, comment, sizeof(say_string) - 16)); /* reserve space for IP addr */
  /*
   * CQ 4729. Cast arg to (int).
   */
  len += strlen(inttoascii((int)(addr & 0xff), say_string + len, 10));
  say_string[len++] = '.';     /* (temporarily no NULL-termination) */

  len += strlen(inttoascii((int)((addr >> 8) & 0xff), say_string + len, 10));
  say_string[len++] = '.';     /* (temporarily no NULL-termination) */
  
  len += strlen(inttoascii((int)((addr >> 16) & 0xff), say_string + len, 10));
  say_string[len++] = '.';     /* (temporarily no NULL-termination) */
  
  inttoascii((int)((addr >> 24) & 0xff), say_string + len, 10);
  
  say_out(out_type, (PFCHAR)say_string);
}

void say_ether_addr(int out_type, PFCCHAR comment, char *addr)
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

void say_int2(int out_type, PFCCHAR comment, int val1, int val2)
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
void say_lint(int out_type, PFCCHAR comment, long val1)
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
void say_lint2(int out_type, PFCCHAR comment, long val1, long val2)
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
void say_dint(int out_type, PFCCHAR comment, dword val1)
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
void say_dint2(int out_type, PFCCHAR comment, dword val1, dword val2)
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
void say_ptr(int out_type, PFCCHAR comment, PFVOID val1)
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
void say_ptr2(int out_type, PFCCHAR comment, PFVOID val1, PFVOID val2)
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
void say_str(int out_type, PFCCHAR comment, PFCHAR str1)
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
void say_str2(int out_type, PFCCHAR comment, PFCHAR str1, PFCHAR str2)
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
 *  Input Params  : string	-	String to be printed.
 *					type	-	Type value for val1, val2
 *					val1	-	First value to be printed
 *					val2	-   Second value to be printed
 *
 *  Output Params : nil
 *  Changes       : Potentially val1, val2
 *  Returns       : 0 - success, -1 error
 *    
 ******************************************************************************/
void debug_error(char *string, int type, long val1, long val2)
{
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

/****************************************************************************
 *
 *  STUBS for unfinished bodge stuff below :
 *    
 ******************************************************************************/

/*
 * <TODO> This needs to be removed and everything that calls it should use 
 * the Treck function prototype tfGetSocketError(int socket) instead. That
 * way we can ignore the socket number for RTIP and just call IpGetLastError
 */
int IpGetLastError()
{ 
	return 0; 
}


/* 
 * <TODO> UART Stubs - These added to get it to compile. These need to be removed
 * when I port the UART code.
 *
 */

BOOLEAN uartIsOpen(int minor_number)
{
	return FALSE;
}

HDI_STATUS uartRequestRxDataBuffer(USHORT length,
                                   PACKET_TRANSFER_PARAMS *buffer_params_p)
{
  STATUS ret = NOT_OK;

  return ret;
}

HDI_STATUS uartRxDataTransferred(USHORT num_bytes_transferred)
{
  STATUS ret = NOT_OK;

  return ret;
}

