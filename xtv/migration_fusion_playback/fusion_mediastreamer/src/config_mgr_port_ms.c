/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Configuration Manager module
    Implements both configuration options:
    1. STB has disk -> variables data read from configuration file
    2. non-disk STB -> variables data read from memory
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/* NOTE: use XDEBUG_LEVEL_TRACE2 just to add a printout of the configuration */
/*       XDEBUG_LEVEL_TRACE3 will display parsing info */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL XDEBUG_LEVEL_TRACE3 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <string.h>
#include <ctype.h>  /* for 'isalnum' & 'isspace' functions */
#include <stdlib.h> /* for 'qsort' &  'bsearch' functions */
#include <errno.h>


/* project include files */
#include "ms_xdebug.h"
#include "ms_port.h"        /* for MS_PRINT */
#include "config_mgr.h"

/*
   NOTE: this files is a script generated file.
         To create it run the 'config2mem' script.
         the #ifndef here is mandatory, because this file might not exist.
*/
#ifndef CONFIG_FILE
#include "ms_config.c"  /* for loading configuration from memory */
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* Maximums in config manager */
#define MAX_CONFIGURATION_SIZE 10000 /* 10,000. should be enlarged if needed */
#define MAX_VARIABLES          300   /* max variables number */
#define MAX_VARIABLE_NAME      50    /* variable name max length */

/* special characters used in configuration */
#define ASSIGNMENT_SIGN '='
#define QUOTE_SIGN '\"'
#define NEGATIVE_SIGN '-'
#define UNDERSCORE_SIGN '_'
#define COMMENT_SIGN '#'
#define NEW_LINE_CHAR '\n'
#define ILLEGAL_CHARS_IN_STRING "'#\0\n\""

/* true and false in the configuration. case INSENSITIVE */
#define TRUE_VALUE  "true"
#define FALSE_VALUE "false"

/* variable data structure */
typedef struct _VARIABLE_DATA
{
    unsigned int 	name_len;	/* length of the variable name */
    const char* 	p_name; /* variable name */
    unsigned int 	value_len;	/* length of the variable's value */
    const char* 	p_value;   /* variable value (string format,
				      nul terminated) */
}VARIABLE_DATA;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_CONFIG_MGR_FILE_ID, "CONFIG_MGR");

/*****************************************************************************\
  \Variables
\*****************************************************************************/

#ifdef CONFIG_FILE  /* configuration read from disk */
/* buffer for reading configuration file */
static char ConfigBuffer[MAX_CONFIGURATION_SIZE+1];   /* +1 is for the '\0' */
static XLONG BytesRead;                   /* number of bytes read from disk */
#else               /* configuration read from memory. */
extern char* Config[];  /* pointer to Configuration. Defined in ms_config.c */
static unsigned int CurrentLine = 0;    /* Currently parsed line */
#endif

/* fixed size array holding variables values */
static VARIABLE_DATA VarDataArray[MAX_VARIABLES];
/* current variables' number in VarDataArray */
static int VarCount = 0;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/* Return the value of a variable from configuration */
PRVFUNC MS_STATUS GetValue(_in_  const char  	 *p_variable_name,
			   _out_ const char 	**pp_variable_value,
			   _out_ unsigned int    *p_value_length);

/* based on end of current line, returns pointers to next line's start and end */
PRVFUNC void      GetNextLine(_out_    char **pp_line_beg,
			      _in_out_ char **pp_line_end);
/* Parses all the configuration as read from memory or from disk */
PRVFUNC MS_STATUS ParseConfiguration(void);
/* parses a single line, as denoted by start and end pointers */
PRVFUNC MS_STATUS ParseLine(_in_ char *p_line_beg,
			    _in_ char *p_line_end);
/* returns a pointer to first char which isn't part of the variable's name */
PRVFUNC char *ParseVarName(_in_ char       *begin,
			   _in_ const char *boundary);
/* returns a pointer to first char which isn't valid as a variables' value */
PRVFUNC char *ParseVarValue(_in_ char       *begin,
			    _in_ const char *boundary);
/* returns a pointer to first char which isn't part of the string value */
PRVFUNC char *ParseVarStringValue(_in_ char       *begin,
				  _in_ const char *boundary);
/* returns a pointer to first char which isn't a white space */
PRVFUNC char *SkipWhitespace(_in_ char *begin,
			     _in_ const char *boundary);
/* returns a pointer to the new "effective" end of line, without the comments */
PRVFUNC void RemoveComments(_in_ const char  *p_line_beg,
			    _in_out_ char **pp_line_end);
/* checks if first N chars of 2 strings are identical, case insensitively */
PRVFUNC XBOOL IsCaseInsensitiveIdentical(const char  *str1,
					 const char  *str2,
					 unsigned int length);

#ifdef CONFIG_FILE /* these funcs are needed only if reading from disk */
/* initialization from configuration file in the STB disk */
PRVFUNC MS_STATUS ReadFromDisk(_in_ const char *filename);
#endif

/* Debug function for printing the entire content of the configuration */
/* PRVFUNC void PrintConfiguration(); */

/* Debug function for printing a non nul terminated string */
/* PRVFUNC void PrintString(_in_ const char *begin, _in_ int  len); */

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC MS_STATUS CONFIG_MGR_Init()
{
    XDEBUG_DEFINE_FUNC_INFO("CONFIG_MGR_Init");
    MS_STATUS ms_status = MS_STATUS_OK;
    int       i;            /* iteration variable */
    int       j;
    char      MsCfgFileVersion[CONFIG_MGR_VERSION_LENGTH];
    XULONG    unused_var_length = 0 ; 


    /* if reading config from disk (otherwise, read from memory: ms_config.c) */
#ifdef CONFIG_FILE
    ms_status = ReadFromDisk(CONFIG_FILE); /* read variable data from config file */
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif

    /* Parse the Configuration */
    /* ----------------------- */
    ms_status = ParseConfiguration();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* check that there were variables in configuration */
    if(VarCount == 0)
    {
	XDEBUG_ERR2_0("MS config: No configuration variables defined");
    }

    XDEBUG_TRACE3_1("Total number of variables in config: %d", VarCount);

    /* Print content of configuration as read */
    /* PrintConfiguration(); */

    /* search for duplications in VarDataArray */
    for(i=0 ; i<VarCount ; ++i)
    {
	for (j=0 ; j< (VarCount-1) ; ++j)
	{
	    if ((strcmp(VarDataArray[i].p_name, VarDataArray[j].p_name)==0)&& (i!=j))
	    {
		XDEBUG_ERR1_0("MS config: Two different instances of same variable");
		MS_ASSERT_ZERO("MS config: Same variable was defined twice.");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    }
	}
    }

    /* print MS.CFG file version */
    ms_status = CONFIG_MGR_GetValueStr("MsCfgFileVersion",
				       CONFIG_MGR_VERSION_LENGTH,
				       MsCfgFileVersion,
				       &unused_var_length);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    MS_PRINT(("MS.CFG file version=%s\n",  MsCfgFileVersion));

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
PUBFUNC void CONFIG_MGR_Term(void)
{
    int i = 0;  /* iteration variable */

    /* check that there were variables in configuration */
    if(VarCount != 0)
    {
	/* nullify VarDataArray and VarCount */
	for(i = 0; i < VarCount; i++)
	{
	    VarDataArray[i].p_name = XNULL;
	    VarDataArray[i].name_len = 0u;
	    VarDataArray[i].p_value = XNULL;
	    VarDataArray[i].value_len = 0u;
	}
	VarCount = 0;
    }
    return;
}

/*===========================================================================*/
PUBFUNC MS_STATUS CONFIG_MGR_GetValueBool(
    _in_  const char *p_variable_name,
    _out_ XBOOL *p_variable_value )
{
    XDEBUG_DEFINE_FUNC_INFO("CONFIG_MGR_GetValueBool");
    const char *str;
    MS_STATUS ms_status;
    unsigned int string_len = 0u;

    ms_status = GetValue(p_variable_name, &str, &string_len);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    if(IsCaseInsensitiveIdentical(str, TRUE_VALUE, string_len))
    {
	*p_variable_value = XTRUE;
    }
    else if(IsCaseInsensitiveIdentical(str, FALSE_VALUE, string_len))
    {
	*p_variable_value = XFALSE;
    }
    else
    {
	XDEBUG_ERR2_1("illegal boolean value for value \"%s\".", p_variable_name);
	MS_ASSERT_ZERO("illegal boolean value");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
PUBFUNC MS_STATUS CONFIG_MGR_GetValueSignedInt32(
    _in_ const char *p_variable_name,
    _out_ XLONG     *p_variable_value )
{
    XDEBUG_DEFINE_FUNC_INFO("CONFIG_MGR_GetValueSignedInt32");
    const char *str;
    char *p_result;
    MS_STATUS ms_status;
    unsigned int int_len = 0u;

    ms_status = GetValue(p_variable_name, &str, &int_len);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    *p_variable_value = strtol(str, &p_result, 10 /* base */);
    /* making sure all the int was converted */
    if ((unsigned)(p_result - str) != int_len)
    {
	ms_status = MS_STATUS_ERROR;
    }
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
PUBFUNC MS_STATUS CONFIG_MGR_GetValueUnsignedInt32(
    _in_ const char *p_variable_name,
    _out_ XULONG *p_variable_value )
{
    XDEBUG_DEFINE_FUNC_INFO("CONFIG_MGR_GetValueUnsignedInt32");
    const char *str;
    char *p_result;
    MS_STATUS ms_status;
    unsigned int int_len = 0u;

    ms_status = GetValue(p_variable_name, &str, &int_len);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    *p_variable_value = strtoul(str, &p_result, 10 /* base */);
    /* making sure all the int was converted */
    if ((unsigned)(p_result - str) != int_len)
    {
	ms_status = MS_STATUS_ERROR;
    }
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
PUBFUNC MS_STATUS CONFIG_MGR_GetValueStr(
    _in_  const char *p_variable_name,
    _in_  XULONG      buffer_str_len,
    _out_ char       *p_variable_value,
    _out_ XULONG     *p_actual_length)
{
    XDEBUG_DEFINE_FUNC_INFO("CONFIG_MGR_GetValueStr");
    MS_STATUS ms_status = MS_STATUS_OK;
    const char* p_value;
    unsigned int string_len = 0u;

    ms_status = GetValue(p_variable_name, &p_value, &string_len);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    if ((string_len + 1) > buffer_str_len)
    {
	XDEBUG_ERR1_2("String value len %lu is too long! "
		      "Given buffer len is only %lu.",
		      string_len,
		      buffer_str_len);
	MS_ASSERT_ZERO("String value is too long");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    *p_actual_length = string_len ;
    /* copying the string */
    strncpy(p_variable_value, p_value, string_len);
    p_variable_value[string_len]='\0';

XDEBUG_EXIT_POINT:
    return ms_status;

}

/*******************  Private Functions **************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS GetValue(_in_  const char  	 *p_variable_name,
			   _out_ const char 	**pp_variable_value,
			   _out_ unsigned int    *p_value_length)
/*!<
  \Description: retrieves a variables value and the value's length from
  the configuration
  \Parameters:
      \- p_variable_name: the name of the variable
      \- pp_variable_value: (out) the returned value of the variable.
      \- p_value_length: (out) the returned value's length
  \Returns: MS_STATUS_OK upon success, MS_STATUS_ERROR if doesn't exist
\*---------------------------------------------------------------------------*/


{
    XDEBUG_DEFINE_FUNC_INFO("GetValue");

    unsigned int var_name_len = strlen(p_variable_name);
    MS_STATUS ms_status = MS_STATUS_OK;
    int i;

    /* making sure variable's length smaller than max.
       in case of error - will compare only up to max characters */
    if(var_name_len > (unsigned int)MAX_VARIABLE_NAME)
    {
        XDEBUG_ERR2_2("MS config: variable's name \"%s\" is longer than allowed"
		      "(%d characters)",
		      p_variable_name, MAX_VARIABLE_NAME);
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    for (i=0 ; i<VarCount; ++i)
    {
	if ((strncmp(VarDataArray[i].p_name, p_variable_name, var_name_len) == 0) &&
	   (var_name_len == VarDataArray[i].name_len))
	{
	    break;
        }
    }

    if(i == VarCount)
    {
        /* variable not found - assert + returning error */
        XDEBUG_ERR1_1("\"%s\" not found", p_variable_name);
        MS_ASSERT_ZERO("MS config: Variable wasn't found.");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    else
    {
	/* variable found returning value and its length */
        *pp_variable_value = VarDataArray[i].p_value;
	*p_value_length = VarDataArray[i].value_len;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL IsCaseInsensitiveIdentical(const char  *str1,
					 const char  *str2,
					 unsigned int length)
/*!<
  \Description: returns true if str1 and str2 are Case-Insensitive identical
  up to length characters
  \Parameters:
      \- str1 : the first string to be compared
      \- str2 : the second string to be compared
      \- length: how many characters to compare
  \Returns: XTRUE - if equal (case insensitive), XFALSE if not.
\*---------------------------------------------------------------------------*/
{
    unsigned int i= 0u;
    for(; i < length; i++)
    {
	if(tolower((int)str1[i]) != tolower((int)str2[i]))
	{
	    return XFALSE;
	}
    }
    return XTRUE;
}

#ifdef CONFIG_FILE
/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS ReadFromDisk(_in_ const char *filename)
/*!<
  \Description: read variables data from "ms.cfg" file

    CONFIGURATION FILE FORMAT:

   1. Remarks begin with a hash sign ('#').

   2. A remark line can consist ONLY one line.

   3. Configuration file can contain blank lines.

   4. An input variable line format is one of the following:

      variable_name = int_value
      variable_name = 'my string value'
      variable_name = True | False

   5. Each line in the configuration file can contain ONLY one input variable
      (using the above line formats!)

   6. Variable names must start with a letter. They can consist of letters,
      numbers and underscores ('_'). Variable names can't contain white spaces.

   7. String values are to be surrounded by a single quote signs (').
      single quotes and hash signs aren't allowed inside the string.

   8. Integer values are denoted in base 10 and should fit in to a signed 32
      bit variable. Negative numbers are allowed.

   9. Boolean are denoted with case insensitive 'True' and 'False' (w/o the ').

   10. Float values are not allowed.

  \Parameters:
        \- filename : string containing configuration filename and location
  \Temporal Properties: Synchronous, Long
  \Returns:MS_STATUS_OK if ok, other if error (e.g. if file doesn't exist)
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadFromDisk");

    MS_STATUS ms_status = MS_STATUS_OK;
    int file_handle;      /* handle to config file */
    int read_bytes = 0;
    char* p_line_beg = ConfigBuffer; /* pointer to where the current line */
    char* p_buf = ConfigBuffer; /* write pointer to the buffer */
    XBOOL is_eof = XFALSE;

    /* opening configuration file */
    file_handle = open(filename, 0);

    if (file_handle < 0)
    {
        XDEBUG_ERR1_2("Error in opening configuration file \"%s\" (errno value = %s)",
		      filename, MS_PORT_ErrnumToString(errno));
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* reading configuration file -
       read character character. when "\n" is encountered, check if line has data, or is
       just whitespaces/comments. if it is empty, next line will overwrite it, otherwise
       advance write pointer, and continue to next line. */
    while ((is_eof == XFALSE) && ((p_buf - ConfigBuffer) < MAX_CONFIGURATION_SIZE))
    {
	/* very sad: reading 1 byte at a time as fgets() isn't in posix subset */
	read_bytes = read(file_handle, p_buf, 1);
	if((read_bytes < 0) && (errno==EINTR))
	{
	    continue; /* interrupted system call, just try again */
	}

	/* break at EOF or end of line */
	if(read_bytes == 0)
	{
	    is_eof = XTRUE;
	}

	if((*p_buf == NEW_LINE_CHAR) || (is_eof == XTRUE))
	{
	    /* we have just read a entire line */
	    p_line_beg = SkipWhitespace(p_line_beg, p_buf);

	    RemoveComments(p_line_beg, &p_buf);
	    /* increment write counter, only if line contained
	       data other than whitespace and comments */
	    if(p_line_beg != p_buf)
	    {
		*p_buf='\0';
		p_line_beg = p_buf + 1;
	    }
	    /* advance write pointer to next line, or don't move
	       in order to overwrite last line */
	    p_buf = p_line_beg;
	}
	else
	{
	    p_buf++;
	}
    }

    /* checking configuration read not bigger than max */
    if(is_eof == XFALSE)
    {
	/* max was read but file still not at eof -
	   it means the file is too long */
        XDEBUG_ERR1_1("configuration file too long. "
		      "It shouldn't be longer than %d characters",
		      MAX_CONFIGURATION_SIZE);
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    /* calc number or bytes read */
    BytesRead = p_buf - ConfigBuffer;

    /* making sure configuration Buffer ends with a '\0' */
    ConfigBuffer[BytesRead] = '\0';

    /* closing configuration file */
    /* -------------------------- */
    if(close(file_handle) != 0)
    {
        XDEBUG_ERR1_1("Error in closing configuration file (errno value = %s)\n",
		      MS_PORT_ErrnumToString(errno));
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    XDEBUG_TRACE1_1("Reading Configuration File \"%s\" Done.", filename);
XDEBUG_EXIT_POINT:
    return ms_status;
}
#endif /* end of #ifdef CONFIG_FILE */


#ifdef CONFIG_FILE /* reading from disk */
/*---------------------------------------------------------------------------*/
PRVFUNC void GetNextLine(_out_    char **pp_line_beg,
			 _in_out_ char **pp_line_end)
/*!<
  \Description: based on end of current line, returns pointers to next line's
  start and end.
  \Parameters:
      \pp_line_beg: will hold pointer to the next line's start.
      or *pp_line_beg = XNULL if end of configuration crossed.
      \pp_line_end:
      input-  *pp_line_end points to end of current line
              or XNULL to get pointer to the first line
      output - will hold pointer to the next line's end.
      or *pp_line_end = XNULL if end of configuration crossed.
  \Returns: void
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetNextLine");

    /* updating beginning of next line */
    if (*pp_line_end == XNULL)  /* first line */
    {
	*pp_line_beg = ConfigBuffer;
    }
    else                        /* proceed to next line */
    {
	*pp_line_beg = *pp_line_end + 1;
    }

    /* check if end of config reached */
    if (*pp_line_beg >= (ConfigBuffer + BytesRead))
    {
	*pp_line_beg = XNULL;
	*pp_line_end = XNULL;
    }
    else
    {
	/* look for '\n' or \0' chars (possible delimiters
	   of the lines) */
	*pp_line_end = strchr(*pp_line_beg, NEW_LINE_CHAR);
	if (*pp_line_end == XNULL)
	{
	    *pp_line_end = strchr(*pp_line_beg, '\0');
	    /* shouldn't happen: we added a '\0' at end of file */
	    MS_ASSERT(*pp_line_end != XNULL);
	}
    }
    return;
}

#else /* reading from memory */
/*---------------------------------------------------------------------------*/
PRVFUNC void GetNextLine(_out_    char **pp_line_beg,
			 _in_out_ char **pp_line_end)
/*!<
  \Description: based on end of current line, returns pointers to next line's
  start and end.
  \Parameters:
      \pp_line_beg: will hold pointer to the next line's start.
      or *pp_line_beg = XNULL if end of configuration crossed.
      \pp_line_end:
      input-  *pp_line_end points to end of current line
              or XNULL to get pointer to the first line
      output - will hold pointer to the next line's end.
      or *pp_line_end = XNULL if end of configuration crossed.
  \Returns: void
\*---------------------------------------------------------------------------*/
{
    /* updating beginning of next line */

    if (*pp_line_end == XNULL) /* first line */
    {
	*pp_line_beg = Config[0];
	CurrentLine = 0;
    }
    else /* proceed to next line */
    {
	CurrentLine++;
	if(CurrentLine < sizeof(Config)/sizeof(Config[0]))
	{
	    *pp_line_beg = Config[CurrentLine];
	}
	else /* if end of config reached */
	{
	    *pp_line_beg = XNULL;
	    *pp_line_end = XNULL;
	}
    }

    /* unless end of lines reached - look for line end - '\n' char */
    if (*pp_line_beg != XNULL)
    {
	*pp_line_end = *pp_line_beg + strlen(*pp_line_beg);
    }
    return;
}
#endif /* end of #ifdef CONFIG_FILE */


/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS ParseConfiguration(void)
/*!<
  \Description: Parses all the configuration as read from memory or from disk.
  The result of this function is that the array VarDataArray will contain
  all the variables and values.
  \Returns: MS_STATUS_OK or MS_STATUS_ERROR if configuration format
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ParseConfiguration");
    MS_STATUS ms_status = MS_STATUS_OK;

    char* p_line_beg = XNULL; /* pointer to start of current line in buffer */
    char* p_line_end = XNULL; /* pointer to end of current line in buffer */

    /* get first line */
    GetNextLine(&p_line_beg, &p_line_end);

    while(p_line_beg != XNULL)
    {
	if(p_line_beg != p_line_end)
	{
	    /* PrintString(p_line_beg, p_line_end - p_line_beg); */

	    /* parse current line */
	    ms_status = ParseLine(p_line_beg, p_line_end);
	    XERR_GO(ms_status == MS_STATUS_OK);
	}
	/* get next line */
	GetNextLine(&p_line_beg, &p_line_end);
    }

    XDEBUG_TRACE3_0("done parsing configuration");

XDEBUG_EXIT_POINT:
    return ms_status;
}



/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS ParseLine(_in_ char *p_line_beg,
			    _in_ char *p_line_end)
/*!<
  \Description: Parse a single line of configuration as delimited by start and
  end pointers: p_line_beg and p_line_end, respectively.
  Upon success, will add a new entry to the VarDataArray, with the parsed
  variable name and value
  \Parameters:
  \-p_line_beg: pointer to the beginning of the line
  \-p_line_end: pointer to the end of the line (can be equal to p_line_beg in
  case of empty line
  \Returns: MS_STATUS_OK or MS_STATUS_ERROR in case of illegal line format
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ParseLine");
    MS_STATUS ms_status = MS_STATUS_OK;
    char *p_var_name = XNULL; /* pointer to the name of the variable */
    char *p_var_val = XNULL;  /* pointer to the string value of the variable */
    int  var_len = -1;   /* length of variable name */
    int  value_len = -1; /* length of variable's value */
    char *p_cur; /* pointer to current place in configuration string */

    /* skip heading white spaces */
    p_line_beg = SkipWhitespace(p_line_beg, p_line_end);

    /* remove the comments, i.e. everything after the '#' sign */
    RemoveComments(p_line_beg, &p_line_end);

    /* PrintString(p_line_beg, p_line_end - p_line_beg); */

    /* Parse line content */
    p_cur = p_line_beg;
    if(p_line_beg != p_line_end) /* if only comments - do nothing */
    {
	/* get start and length of variable name */
	p_var_name = p_cur;
	p_cur = ParseVarName(p_cur, p_line_end);
	var_len = p_cur - p_var_name;
	/* PrintString(p_var_name, var_len);  */
	if((var_len <= 0) || (var_len > MAX_VARIABLE_NAME))
	{
	    XDEBUG_ERR1_0("MS config: variable name invalid, missing or too long");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	/* get to assignment operator */
	p_cur = SkipWhitespace(p_cur, p_line_end);
	if (*p_cur != ASSIGNMENT_SIGN)
	{
	    XDEBUG_ERR1_1("MS config: missing assignment sign `%c'", ASSIGNMENT_SIGN);

	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	 /* get to value (skipping assignment char) */
	p_cur = SkipWhitespace(p_cur+1, p_line_end);
	if (*p_cur == QUOTE_SIGN)
	{
	    /* value is a string */
	    p_cur++;        /* skip open quote char */
	    /* get start and length of variable string value */
	    p_var_val = p_cur;
	    p_cur = ParseVarStringValue(p_cur, p_line_end);
	    if(*p_cur != QUOTE_SIGN)
	    {
		XDEBUG_ERR1_1("MS config: missing quote end char '%c'.",
			      QUOTE_SIGN);
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    }
	    value_len = p_cur - p_var_val; /* subtracting the quote char */
	    p_cur++;  /* skip end quote char */
	}
	else
	{
	    /* get start and length of variable value which is not surrounded
	     by quotes (i.e. - int or Bool) */
	    p_var_val = p_cur;

	    /* not a string, parse until non alphanumeric character */
	    if(*p_cur == NEGATIVE_SIGN)
	    {
		p_cur++; /* advance pointer if it's a negative number */
	    }
	    p_cur = ParseVarValue(p_cur, p_line_end);
	    value_len = p_cur - p_var_val;
	}

	/* checking if value is valid */
	if(value_len < 0)
	{
	    XDEBUG_ERR1_0("MS config: variable value invalid.");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	/* PrintString(p_var_val, value_len); */

	/* get to end of line */
	p_cur = SkipWhitespace(p_cur, p_line_end);

	/* check that indeed no more non-blank chars are found in this line */
	if(p_cur != p_line_end)
	{
	    XDEBUG_ERR1_0("MS config: too much values after assignment.");

	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	/* check if variable count exceeds max limit */
	if (VarCount == MAX_VARIABLES)
	{
	    XDEBUG_ERR1_1("MS config: Max variables number limit exceeded."
			  "max variables allowed is %d.", MAX_VARIABLES);
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}

	/* add variable name, name_length, and value to array */
	VarDataArray[VarCount].p_name      = p_var_name;
	VarDataArray[VarCount].name_len    = (unsigned int)var_len;
	VarDataArray[VarCount].p_value     = p_var_val;
	VarDataArray[VarCount].value_len   = (unsigned int)value_len;
	VarCount++;

	XDEBUG_TRACE3_4("variable added. name=%p (len=%d).value is %p (len=%d)",
			p_var_name, var_len, p_var_val, value_len);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("MS config: error while parsing configuration.");
    }
    return ms_status;
} /* end of ParseLine */


/*---------------------------------------------------------------------------*/
PRVFUNC char *SkipWhitespace(_in_ char       *begin,
			     _in_ const char *boundary)
/*!<
  \Description: Skips whitespace (as defined in isspace()) in the given
  string's range as defined by begin and boundary pointers.
  and returns a pointer to the first non-whitespace character in this range
  if exists, or pointer to end.
  \Parameters:
  \- begin: begin point in string
  \- boundary: end point in string
  \Returns: first non-whitespace character if found, or null terminator.
  \*---------------------------------------------------------------------------*/
{
    while ((*begin != '\0') &&
	   isspace((int)*begin) &&
	   (begin != boundary))
    {
	begin++;
    }

    return begin;
}

/*---------------------------------------------------------------------------*/
PRVFUNC char *ParseVarName(_in_ char       *begin,
			   _in_ const char *boundary)
/*!<
  \Description: returns a pointer to the first character which is not a valid
  char in variable name, or pointer to boundary, if all characters are valid
  in the range between begin and boundary pointers.
  valid variable name starts with an alphabetic char or a '_', followed by
  alphanumeric characters and '_'
  \Parameters:
  \- begin : begin point in string
  \- boundary: end point in string
  \Returns: first non var-name valid character if found, or boundary if not.
  \*---------------------------------------------------------------------------*/
{
    XBOOL is_first=XTRUE;

    while ((*begin != '\0') &&
	   (begin != boundary) &&
	   (isalpha((int)*begin) ||
	   (isdigit((int)*begin) && !is_first) ||
	    (*begin == UNDERSCORE_SIGN)))
    {
	is_first = XFALSE;
	begin++;
    }
    return begin;
}


/*---------------------------------------------------------------------------*/
PRVFUNC char *ParseVarValue(_in_ char       *begin,
			    _in_ const char *boundary)
/*!<
  \Description: returns a pointer to the first character which is not a valid
  char in variable value (alphanumerical character), or pointer to boundary,
  if all characters are valid in the range between begin and boundary pointers.
  parses int values as well as "True" or "False".
  \Parameters:
  \- begin : begin point in string
  \- boundary: end point in string
  \Returns: first non digit character if found, or boundary if not.
  \*---------------------------------------------------------------------------*/
{
    while ((*begin != '\0') &&
	   (begin != boundary) &&
	   (isalnum((int)*begin)))
    {
	begin++;
    }
    return begin;
}


/*---------------------------------------------------------------------------*/
PRVFUNC char *ParseVarStringValue(_in_ char *begin,
				  _in_ const char *boundary)
/*!<
  \Description: returns a pointer to the first character which is not a valid
  char in a string value (single quote, \0, \n #), or pointer to boundary,
  if all characters are valid in the range between begin and boundary pointers.
  \Parameters:
  \- begin : begin point in string
  \- boundary: end point in string
  \Returns: first character that is not part of string if found,
  or boundary if not found.
  \*---------------------------------------------------------------------------*/
{
    while ((*begin != '\0') &&
	   (*begin != COMMENT_SIGN) &&
	   (*begin != NEW_LINE_CHAR) &&
	   (*begin != QUOTE_SIGN) &&
	   (begin != boundary))
    {
	begin++;
    }
    return begin;

/*     int string_len; */
/*     string_len = strcspn(begin, ILLEGAL_CHARS_IN_STRING); */
/*     if (begin + string_len > boundary) */
/*     { */
/* 	return boundary; */
/*     } */
/*     return begin+string_len; */
}

/*---------------------------------------------------------------------------*/
PRVFUNC void RemoveComments(_in_ const char  *p_line_beg,
			    _in_out_ char    **pp_line_end)
/*!<
  \Description: given s pointer to begining of line, returns a pointer to
  the new "effective" end of line, without the comments.
  \Parameters:
  \- p_line_begin: beginning of line
  \- pp_line_end:
  (input) pointer to current line's end
  (output) will hold a pointer to the new "effective" end of line (w/o comments)
  \Returns: first non digit character if found, or null terminator.
  \*---------------------------------------------------------------------------*/
{
    /* search if there is a '#' char in this line. if there is, trim the line */
    char* p_comment = (char*)strchr(p_line_beg,COMMENT_SIGN);

    if((p_comment != XNULL) && (p_comment < *pp_line_end))
    {
	*pp_line_end = p_comment;
    }
    return;
}

/* /\*---------------------------------------------------------------------------*\/ */
/* PRVFUNC void PrintConfiguration() */
/* /\*!< */
/*   \Description: Prints the content of the configuration */
/* \*---------------------------------------------------------------------------*\/ */
/* { */
/*     XDEBUG_DEFINE_FUNC_INFO("PrintConfiguration"); */
/*     int i; */

/*     XDEBUG_TRACE2_0("Configuration Print:"); */
/*     /\* loop over VarDataArray *\/ */
/*     for(i = 0; i < VarCount; i++) */
/*     { */
/*         MS_PRINT("<"); */
/* 	PrintString(VarDataArray[i].p_name, VarDataArray[i].name_len); */
/*         MS_PRINT("> = <"); */
/* 	PrintString(VarDataArray[i].p_value, VarDataArray[i].value_len); */
/*         MS_PRINT(">\n"); */
/*     } */

/*     XDEBUG_TRACE2_0("End of Configuration Print"); */
/* } */


/* /\*---------------------------------------------------------------------------*\/ */
/* PRVFUNC void PrintString(_in_ const char* begin, _in_ int len) */
/* /\*!< */
/*   \Description: Debug function for printing a non null terminated string. */
/*   prints len characters (up to a maximum of 500 characters) */
/*   \Parameters:  */
/*   \- begin: beginning of string to print */
/*   \- len: number of character to print */
/*   \Returns: void */
/*   \*---------------------------------------------------------------------------*\/ */
/* {     */
/*     char DebugBuffer[CONFIG_MGR_MAX_STRING_LENGTH]; /\* used only for debug *\/ */

/*     if(len != 0) */
/*     { */
/* 	strncpy(DebugBuffer, begin, len); */
/*     } */
/*     DebugBuffer[len] = '\0'; */
/*     MS_PRINT("%s", DebugBuffer); */
/*     return; */
/* } */

