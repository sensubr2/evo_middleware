/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include <stdio.h>
#include <string.h>
#ifdef CDI
#include <fcntl.h>
#include <unistd.h>
#endif
#include <stdint.h>
#include <stdbool.h>

#include "systemconfig.h"
#include "systemconfig_private.h"

/* Strings to compare boolean text */
static const char *f_SYSCFG_true_string = "TRUE";
static const char *f_SYSCFG_false_string = "FALSE";
static const char *f_SYSCFG_yes_string = "YES";
static const char *f_SYSCFG_no_string = "NO";
static char *f_SYSCFG_empty_string = "";
/* Escape codes */
static const char *f_SYSCFG_ecodes = "a\ab\bf\fn\nr\rt\tv\v'\'\"\"\\\\?\?";

/*===========================================================================*/
/**  @brief Detals for reading file chunks
  */
/*===========================================================================*/
#define SYSTEMCONFIG_FILE_CHUNK_SIZE         32U

typedef struct tagSYSTEMCONFIG_FILE_CHUNK
{
    char buf[ SYSTEMCONFIG_FILE_CHUNK_SIZE ];
    uint32_t idx;
    uint32_t size;
} SYSTEMCONFIG_FILE_CHUNK;


/*===========================================================================*/
/**  @brief useful macros for parsing strings
  */
/*===========================================================================*/
#define isUpperAtoF(C)          (((C) >= 'A') && ((C) <= 'F'))
#define isLowerAtoF(C)          (((C) >= 'a') && ((C) <= 'f'))
#define isAtoF(C)               (isUpperAtoF((C)) || isLowerAtoF((C)))
#define UpperCase(C)            (isLowerAtoZ((C)) ? (((C) - 'a') + 'A') : (C))
#define isCommentStart(C)       (('#' == (C)) || (';' == (C)))
#define isSectionStart(C)       ('[' == (C))
#define isSectionEnd(C)         (']' == (C))
#define isLineEnd(C)            (('\n' == (C)) || ('\r' == (C)))
#define isWhiteSpace(C)         ((' ' == (C)) || ('\t' == (C)))
#define isEqualsSign(C)         ('=' == (C))
#define isDoubleQuoteSign(C)    ('\"' == (C))
#define isEscape(C)             ('\\' == (C))
#define GetValue0to9(C)         ((C) - '0')
#define GetValueAtoF(C)         (0x0A + (UpperCase((C)) - 'A'))

/* This is a function for Lints sake - It seems to need the types enforcing like
   this. */
SYSCFG_PRIVATE char GetHexValue(char C)
{
    return (char) (is0to9(C) ? GetValue0to9(C) : GetValueAtoF(C));
}


/*===========================================================================*/
/**  @brief Parser element types
  */
/*===========================================================================*/
typedef enum {
    SYSTEMCONFIG_PARSE_ERROR,
    SYSTEMCONFIG_PARSE_WAITING_FOR_LINEEND,
    SYSTEMCONFIG_PARSE_WITHIN_FILE_BODY,
    SYSTEMCONFIG_PARSE_WITHIN_SECTION_NAME,
    SYSTEMCONFIG_PARSE_AFTER_SECTION_NAME,
    SYSTEMCONFIG_PARSE_WITHIN_SECTION_BODY,
    SYSTEMCONFIG_PARSE_WITHIN_KEYWORD_NAME,
    SYSTEMCONFIG_PARSE_AFTER_KEYWORD_NAME,
    SYSTEMCONFIG_PARSE_AFTER_EQUALS,
    SYSTEMCONFIG_PARSE_WITHIN_STRING,
    SYSTEMCONFIG_PARSE_WITHIN_ESCAPED_STRING,
    SYSTEMCONFIG_PARSE_WITHIN_BOOLEAN,
    SYSTEMCONFIG_PARSE_WITHIN_INTEGER,
    SYSTEMCONFIG_PARSE_VALUE_READ,
    SYSTEMCONFIG_PARSE_END
} SYSTEMCONFIG_PARSE_STATE;


/**
 * @addtogroup SYSTEMCONFIG_PRIVATE_Methods
 *
 * @{
 */

/*===========================================================================*/
/**  @brief Checks the supplied keyword or section name to see if it consists
  *  entirely of allowed characters.
  *
  *  @param[in] *name  Pointer to a string that is either a section name or a
  *                    keyword name.
  *
  *  @return    true if the name is valid.
  *  @return    false if the name is empty or contains invalid characters.
  */
/*===========================================================================*/
SYSCFG_PRIVATE bool SYSCFG_PRIV_NameIsValid(const char *name);

/*===========================================================================*/
/**  @brief Attempts to read the specified item from an open config file given
  *  the file handle. Characters are read from the file one at a time and are
  *  used to drive a state machine which keeps track of what is being read at
  *  any time (comments, section name, keyword name, item value etc). At each
  *  stage, characters are compared with possible expected values, given the
  *  current state, and an error is returned if there is an inconsistency.
  *  When the desired value is found, its first character is used to determine
  *  its type.
  *
  *  @param[in]  handle         The handle to the config file.
  *  @param[in]  *section       The name of the section within the config file.
  *  @param[in]  *keyword       The name of the keyword within the given
  *                             section of the config file.
  *  @param[out] *value         The value which corresponds to the supplied
  *                             section/keyword pair.
  *  @param[out] *value_size    The size in bytes of the value.
  *  @param[out] *type          The type of the item that is read.
  *
  *  @pre       The file whose handle is supplied must currently be open.
  *
  *  @return    #SYSTEMCONFIG_STATUS_OK if request is successful.
  *  @return    #SYSTEMCONFIG_STATUS_LSEEK_FAILED if the lseek() call fails.
  *             Use errno to diagnose.
  *  @return    #SYSTEMCONFIG_STATUS_READ_FAILED if the read() call fails.
  *             Use errno to diagnose.
  *  @return    #SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND if the section requested
  *             does not exist.
  *  @return    #SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND if the keyword requested
  *             does not exist in the section.
  *  @return    #SYSTEMCONFIG_STATUS_KEY_VALUE_INVALID if the key is found in
  *             the section but its value does not contain valid syntax for any
  *             parameter type.
  *  @return    #SYSTEMCONFIG_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSCFG_PRIVATE SYSTEM_STATUS SYSCFG_PRIV_ReadItem(  SYSTEMCONFIG_HANDLE handle,
                                                    const char *section,
                                            const char *keyword,
                                            void *value,
                                            uint32_t *value_size,
                                            SYSTEMCONFIG_ITEM_TYPE *type);

/*===========================================================================*/
/**  @brief Fetches the next character from the file. Uses the details of the
  *  buffer provided to access the file in chunks.
  *
  *  @param[in] *name  Pointer to a string that is either a section name or a
  *                    keyword name.
  *
  *  @return    true if the name is valid.
  *  @return    false if the name is empty or contains invalid characters.
  */
/*===========================================================================*/
SYSCFG_PRIVATE int chunk_read(  SYSTEMCONFIG_HANDLE handle,
                                SYSTEMCONFIG_FILE_CHUNK *chunk,
                                char *ch);


/** @} */


/*===========================================================================*/
/**  @brief Gets the specified item from an open config file given its file
  *  handle. The function first checks that the supplied section name and
  *  keyword name contain only valid characters. It then reads and parses the
  *  file in order to find the given section/keyword and, if successful, the
  *  value of the item is extracted. From the nature of the characters in the
  *  value, the type of the value is determined and compared with the expected
  *  type. An error is returned if these do not match.
  *
  *  @param[in]  handle         The handle to the config file.
  *  @param[in]  *section       The name of the section within the config file.
  *  @param[in]  *keyword       The name of the keyword within the given
  *                             section of the config file.
  *  @param[out] *value         The value which corresponds to the supplied
  *                             section/keyword pair.
  *  @param[out] *value_size    The size in bytes of the value.
  *  @param[in]  type           The type of the item to be read.
  *
  *  @pre       The file whose handle is supplied must currently be open.
  *
  *  @return    #SYSTEMCONFIG_STATUS_OK if request is successful.
  *  @return    #SYSTEMCONFIG_STATUS_KEY_TYPE_INVALID if the value retreived is
  *             not of the type requested.
  *  @return    #SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION if section,
  *             keyword, value or value_size are NULL.
  *  @return    #SYSTEMCONFIG_STATUS_SECTION_INVALID if the section name given
  *             was invalid.
  *  @return    #SYSTEMCONFIG_STATUS_KEYWORD_INVALID if the keyword name given
  *             was invalid.
  *  @return    #SYSTEMCONFIG_STATUS_LSEEK_FAILED if the lseek() call fails.
  *             Use errno to diagnose.
  *  @return    #SYSTEMCONFIG_STATUS_READ_FAILED if the read() call fails.
  *             Use errno to diagnose.
  *  @return    #SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND if the section requested
  *             does not exist.
  *  @return    #SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND if the keyword requested
  *             does not exist in the section.
  *  @return    #SYSTEMCONFIG_STATUS_KEY_VALUE_INVALID if the key is found in
  *             the section but its value does not contain valid syntax for any
  *             parameter type.
  *  @return    #SYSTEMCONFIG_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS SYSCFG_PRIV_GetValue( SYSTEMCONFIG_HANDLE handle,
                                    const char *section,
                                    const char *keyword,
                                    void *value,
                                    uint32_t *value_size,
                                    SYSTEMCONFIG_ITEM_TYPE type)
{
    SYSTEM_STATUS retval = SYSTEMCONFIG_STATUS_NOT_OK;
    SYSTEM_STATUS status;
    SYSTEMCONFIG_ITEM_TYPE actual_type;

    if ((NULL == value) ||
        (NULL == section) ||
        (NULL == keyword) ||
        (NULL == value_size))
    {
        retval = SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION;
    }
    else
    {
        if (SYSCFG_PRIV_NameIsValid(section) == false)
        {
            retval = SYSTEMCONFIG_STATUS_SECTION_INVALID;
        }
        else
        {
            if (SYSCFG_PRIV_NameIsValid(keyword) == false)
            {
                retval = SYSTEMCONFIG_STATUS_KEYWORD_INVALID;
            }
            else
            {
                /* If the parameters are OK, then try and read the value */
                /* Is there an entry for this section/keyword combination? */
                status = SYSCFG_PRIV_ReadItem(  handle,
                                                section,
                                                keyword,
                                                value,
                                                value_size,
                                                &actual_type);

                if (status == SYSTEMCONFIG_STATUS_OK)
                {
                    /* Got  value, is it of correct type? */
                    if (type == actual_type)
                    {
                        retval = SYSTEMCONFIG_STATUS_OK;
                    }
                    else
                    {
                        retval = SYSTEMCONFIG_STATUS_KEY_TYPE_INVALID;
                    }
                }
                else
                {
                    retval = status;
                }
            }
        }
    }
    return retval;
}


/*===========================================================================*/
/**  @brief Attempts to read the specified item from an open config file given
  *  the file handle. Characters are read from the file one at a time and are
  *  used to drive a state machine which keeps track of what is being read at
  *  any time (comments, section name, keyword name, item value etc). At each
  *  stage, characters are compared with possible expected values, given the
  *  current state, and an error is returned if there is an inconsistency.
  *  When the desired value is found, its first character is used to determine
  *  its type.
  *
  *  @param[in]  handle         The handle to the config file.
  *  @param[in]  *section       The name of the section within the config file.
  *  @param[in]  *keyword       The name of the keyword within the given
  *                             section of the config file.
  *  @param[out] *value         The value which corresponds to the supplied
  *                             section/keyword pair.
  *  @param[out] *value_size    The size in bytes of the value.
  *  @param[out] *type          The type of the item that is read.
  *
  *  @pre       The file whose handle is supplied must currently be open.
  *
  *  @return    #SYSTEMCONFIG_STATUS_OK if request is successful.
  *  @return    #SYSTEMCONFIG_STATUS_LSEEK_FAILED if the lseek() call fails.
  *             Use errno to diagnose.
  *  @return    #SYSTEMCONFIG_STATUS_READ_FAILED if the read() call fails.
  *             Use errno to diagnose.
  *  @return    #SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND if the section requested
  *             does not exist.
  *  @return    #SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND if the keyword requested
  *             does not exist in the section.
  *  @return    #SYSTEMCONFIG_STATUS_KEY_VALUE_INVALID if the key is found in
  *             the section but its value does not contain valid syntax for any
  *             parameter type.
  *  @return    #SYSTEMCONFIG_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSCFG_PRIVATE SYSTEM_STATUS SYSCFG_PRIV_ReadItem(  SYSTEMCONFIG_HANDLE handle,
                                                    const char *section,
                                                    const char *keyword,
                                                    void *value,
                                                    uint32_t *value_size,
                                                    SYSTEMCONFIG_ITEM_TYPE *type)
{
    SYSTEMCONFIG_PARSE_STATE parse_state = SYSTEMCONFIG_PARSE_WITHIN_FILE_BODY;
    SYSTEMCONFIG_PARSE_STATE parse_state_after_lineend = SYSTEMCONFIG_PARSE_ERROR;
    SYSTEMCONFIG_PARSE_STATE parse_state_after_error = SYSTEMCONFIG_PARSE_ERROR;
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_NOT_OK;
#ifndef CDI
    SYSTEMCONFIG_HANDLE_HDI *hdi_handle;
#else
    off_t offset;
#endif
    int result;
    char ch;
    const char *cptr = f_SYSCFG_empty_string;
    char *string = f_SYSCFG_empty_string;
    uint32_t str_len = 0U;
    bool eof_found = false;
    bool section_match = false;
    bool keyword_match = false;
    bool section_ever_matched = false;
    bool integer_is_negative = false;
    bool integer_could_be_hexadecimal = false;
    bool integer_is_hexadecimal = false;
    /* Local variables added to prevent overwriting data by casting
    "value" to a particular type when writing to it */
    bool local_bool = false;
    uint64_t local_uint64 = 0;
    int64_t local_int64 = 0;
    /* A buffer to handle results of read() calls */
    SYSTEMCONFIG_FILE_CHUNK chunk;

    /* Initialise chunk */
    chunk.size = 0U;
    chunk.idx = 0U;

#ifndef CDI
    hdi_handle = (SYSTEMCONFIG_HANDLE_HDI *)handle;
    hdi_handle->arr_idx = 0U;
#else

    /* Rewind the file handle */
    offset = LSEEK((int)handle, 0, SEEK_SET);
    if (offset == POSIX_ERROR)
    {
        status = SYSTEMCONFIG_STATUS_LSEEK_FAILED;
    }
    else
#endif
    {

        while ( (parse_state != SYSTEMCONFIG_PARSE_ERROR) &&
                (parse_state != SYSTEMCONFIG_PARSE_END))
        {
            result = chunk_read(handle, &chunk, &ch);
            if (result == POSIX_ERROR)
            {
                status = SYSTEMCONFIG_STATUS_READ_FAILED;
                parse_state = SYSTEMCONFIG_PARSE_ERROR;
            }
            else
            {
                if (result != 1)
                {
                   /*
                    * Must be the end of the file
                    * Treat as a line end for one more loop.
                    * Exit afterwards
                    */
                    ch ='\n';
                    eof_found = true;
                }

                switch( parse_state )
                {
                case SYSTEMCONFIG_PARSE_WAITING_FOR_LINEEND:
                    if (isLineEnd( ch ))
                    {
                        parse_state = parse_state_after_lineend;
                    }
                    break;
                case SYSTEMCONFIG_PARSE_WITHIN_FILE_BODY:
                    if (isCommentStart( ch ))
                    {
                        /* A comment so come back to this state after a line end */
                        parse_state_after_lineend = parse_state;
                        parse_state = SYSTEMCONFIG_PARSE_WAITING_FOR_LINEEND;
                    }
                    else if (isSectionStart( ch ))
                    {
                        parse_state = SYSTEMCONFIG_PARSE_WITHIN_SECTION_NAME;
                        section_match = true; /* Assume until we know otherwise */
                        cptr = section;
                    }
                    else if ((isWhiteSpace( ch )) || (isLineEnd( ch )))
                    {
                        /* Whitespace or line end so do nothing */
                        parse_state = SYSTEMCONFIG_PARSE_WITHIN_FILE_BODY;
                    }
                    else
                    {
                        /* An error - suggest a recovery state */
                        parse_state = SYSTEMCONFIG_PARSE_ERROR;
                        parse_state_after_error = SYSTEMCONFIG_PARSE_WAITING_FOR_LINEEND;
                        parse_state_after_lineend = SYSTEMCONFIG_PARSE_WITHIN_FILE_BODY;
                    }
                    break;
                case SYSTEMCONFIG_PARSE_WITHIN_SECTION_NAME:
                    if (isSectionEnd( ch ))
                    {
                        if (*cptr == 0)
                        {
                            if (section_match == true)
                            {
                                section_ever_matched = true;
                            }
                        }
                        else
                        {
                            section_match = false;
                        }
                        parse_state = SYSTEMCONFIG_PARSE_AFTER_SECTION_NAME;
                    }
                    else if (isValidNameCharacter( ch ))
                    {
                        if (ch != *cptr)
                        {
                            section_match = false;
                        }
                        else
                        {
                            cptr++;
                        }
                    }
                    else
                    {
                        /* An error so go back to the WITHIN_FILE_BODY to recover */
                        parse_state = SYSTEMCONFIG_PARSE_ERROR;
                        parse_state_after_error = SYSTEMCONFIG_PARSE_WAITING_FOR_LINEEND;
                        parse_state_after_lineend = SYSTEMCONFIG_PARSE_WITHIN_FILE_BODY;

                        section_match = false;
                    }
                    break;
                case SYSTEMCONFIG_PARSE_AFTER_SECTION_NAME:
                    if (isLineEnd( ch ))
                    {
                        parse_state = SYSTEMCONFIG_PARSE_WITHIN_SECTION_BODY;
                    }
                    else if (isCommentStart( ch ))
                    {
                        /* A comment. After this finishes we will be in the section body */
                        parse_state_after_lineend = SYSTEMCONFIG_PARSE_WITHIN_SECTION_BODY;
                        parse_state = SYSTEMCONFIG_PARSE_WAITING_FOR_LINEEND;
                    }
                    else if (isWhiteSpace( ch ))
                    {
                        /* Whitespace so do nothing */
                        parse_state = SYSTEMCONFIG_PARSE_AFTER_SECTION_NAME;
                    }
                    else
                    {
                        /* An error so go back to the WITHIN_SECTION_BODY to recover */
                        parse_state = SYSTEMCONFIG_PARSE_ERROR;
                        parse_state_after_error = SYSTEMCONFIG_PARSE_WAITING_FOR_LINEEND;
                        parse_state_after_lineend = SYSTEMCONFIG_PARSE_WITHIN_SECTION_BODY;
                    }
                    break;
                case SYSTEMCONFIG_PARSE_WITHIN_SECTION_BODY:
                    if (isCommentStart( ch ))
                    {
                        /* A comment so come back to this state after a line end */
                        parse_state_after_lineend = parse_state;
                        parse_state = SYSTEMCONFIG_PARSE_WAITING_FOR_LINEEND;
                    }
                    else if (isSectionStart( ch ))
                    {
                        parse_state = SYSTEMCONFIG_PARSE_WITHIN_SECTION_NAME;
                        section_match = true; /* Assume until we know otherwise */
                        cptr = section;
                    }
                    else if (isValidNameCharacter( ch ))
                    {
                        parse_state = SYSTEMCONFIG_PARSE_WITHIN_KEYWORD_NAME;
                        cptr = keyword;
                        if (*cptr == ch)
                        {
                            keyword_match = true;
                            cptr++;
                        }
                        else
                        {
                            keyword_match = false;
                        }
                    }
                    else if ((isWhiteSpace( ch )) || (isLineEnd( ch )))
                    {
                        /* Whitespace or line end so do nothing */
                        parse_state = SYSTEMCONFIG_PARSE_WITHIN_SECTION_BODY;
                    }
                    else
                    {
                        /* An error so go back to the WITHIN_SECTION_BODY to recover */
                        parse_state = SYSTEMCONFIG_PARSE_ERROR;
                        parse_state_after_error = SYSTEMCONFIG_PARSE_WAITING_FOR_LINEEND;
                        parse_state_after_lineend = SYSTEMCONFIG_PARSE_WITHIN_SECTION_BODY;
                    }
                    break;
                case SYSTEMCONFIG_PARSE_WITHIN_KEYWORD_NAME:
                    if (isWhiteSpace( ch ))
                    {
                        if (*cptr != 0)
                        {
                            keyword_match = false;
                        }
                        parse_state = SYSTEMCONFIG_PARSE_AFTER_KEYWORD_NAME;
                    }
                    else if (isEqualsSign( ch ))
                    {
                        if (*cptr != 0)
                        {
                            keyword_match = false;
                        }
                        parse_state = SYSTEMCONFIG_PARSE_AFTER_EQUALS;
                    }
                    else if (isValidNameCharacter( ch ))
                    {
                        if (ch != *cptr)
                        {
                            keyword_match = false;
                        }
                        else
                        {
                            cptr++;
                        }
                    }
                    else
                    {
                        /* An error so go back to the WITHIN_SECTION_BODY to recover */
                        parse_state = SYSTEMCONFIG_PARSE_ERROR;
                        parse_state_after_error = SYSTEMCONFIG_PARSE_WAITING_FOR_LINEEND;
                        parse_state_after_lineend = SYSTEMCONFIG_PARSE_WITHIN_SECTION_BODY;

                        keyword_match = false;
                    }
                    break;
                case SYSTEMCONFIG_PARSE_AFTER_KEYWORD_NAME:
                    if (isEqualsSign( ch ))
                    {
                        parse_state = SYSTEMCONFIG_PARSE_AFTER_EQUALS;
                    }
                    else if (isWhiteSpace( ch ))
                    {
                        /* Whitespace so do nothing */
                        parse_state = SYSTEMCONFIG_PARSE_AFTER_KEYWORD_NAME;
                    }
                    else
                    {
                        /* An error so go back to the WITHIN_SECTION_BODY to recover */
                        parse_state = SYSTEMCONFIG_PARSE_ERROR;
                        parse_state_after_error = SYSTEMCONFIG_PARSE_WAITING_FOR_LINEEND;
                        parse_state_after_lineend = SYSTEMCONFIG_PARSE_WITHIN_SECTION_BODY;
                    }
                    break;
                case SYSTEMCONFIG_PARSE_AFTER_EQUALS:
                    if (isDoubleQuoteSign( ch ))
                    {
                        *type = ITEM_TYPE_STRING;
                        str_len = 0U;
                        string = (char*)value;
                        parse_state = SYSTEMCONFIG_PARSE_WITHIN_STRING;
                    }
                    else if ('T' == UpperCase(ch))
                    {
                        *type = ITEM_TYPE_BOOLEAN;
                        cptr = f_SYSCFG_true_string + 1;
                        local_bool = true;
                        parse_state = SYSTEMCONFIG_PARSE_WITHIN_BOOLEAN;
                    }
                    else if ('F' == UpperCase(ch))
                    {
                        *type = ITEM_TYPE_BOOLEAN;
                        cptr = f_SYSCFG_false_string + 1;
                        local_bool = false;
                        parse_state = SYSTEMCONFIG_PARSE_WITHIN_BOOLEAN;
                    }
                    else if ('Y' == UpperCase(ch))
                    {
                        *type = ITEM_TYPE_BOOLEAN;
                        cptr = f_SYSCFG_yes_string + 1;
                        local_bool = true;
                        parse_state = SYSTEMCONFIG_PARSE_WITHIN_BOOLEAN;
                    }
                    else if ('N' == UpperCase(ch))
                    {
                        *type = ITEM_TYPE_BOOLEAN;
                        cptr = f_SYSCFG_no_string + 1;
                        local_bool = false;
                        parse_state = SYSTEMCONFIG_PARSE_WITHIN_BOOLEAN;
                    }
                    else if (is0to9( ch ) || ('-' == ch))
                    {
                        *type = ITEM_TYPE_INTEGER;
                        parse_state = SYSTEMCONFIG_PARSE_WITHIN_INTEGER;
                        integer_is_negative = false;
                        integer_could_be_hexadecimal = false;
                        integer_is_hexadecimal = false;
                        local_int64 = 0;
                        local_uint64 = 0;

                        if (ch == '0')
                        {
                            integer_could_be_hexadecimal = true;
                        }
                        else if (ch == '-')
                        {
                            integer_is_negative = true;
                        }
                        else
                        {
                            /* This is a bit odd thanks to lint - it seems to need the
                               types enforcing in this way... Just casting won't do it */
                            unsigned char val = ((unsigned char)ch - (unsigned char)'0');
                            local_uint64 = val;
                        }
                    }
                    else if (isWhiteSpace( ch ))
                    {
                        /* Whitespace so do nothing */
                        parse_state = SYSTEMCONFIG_PARSE_AFTER_EQUALS;
                    }
                    else
                    {
                        /* An error so go back to the WITHIN_SECTION_BODY to recover */
                        parse_state = SYSTEMCONFIG_PARSE_ERROR;
                        parse_state_after_error = SYSTEMCONFIG_PARSE_WAITING_FOR_LINEEND;
                        parse_state_after_lineend = SYSTEMCONFIG_PARSE_WITHIN_SECTION_BODY;
                    }
                    break;
                case SYSTEMCONFIG_PARSE_WITHIN_STRING:
                    if (isDoubleQuoteSign( ch ))
                    {
                        /* Terminate if there is space */
                        if (str_len < *value_size)
                        {
                            *string = 0;
                        }
                        parse_state = SYSTEMCONFIG_PARSE_VALUE_READ;
                    }
                    else if (isEscape( ch ))
                    {
                        parse_state = SYSTEMCONFIG_PARSE_WITHIN_ESCAPED_STRING;
                    }
                    else if (isLineEnd( ch ))
                    {
                        /* An error so go back to the WITHIN_SECTION_BODY to recover */
                        parse_state = SYSTEMCONFIG_PARSE_ERROR;
                        parse_state_after_error = SYSTEMCONFIG_PARSE_WITHIN_SECTION_BODY;
                    }
                    else if (str_len < *value_size)
                    {
                        *string = ch;
                        string++;
                        str_len++;
                    }
                    else
                    {
                        /* We've run out of space so we'll have top stop here */
                        parse_state = SYSTEMCONFIG_PARSE_VALUE_READ;
                    }
                    break;
                case SYSTEMCONFIG_PARSE_WITHIN_ESCAPED_STRING:
                    if (str_len < *value_size)
                    {
                        cptr = f_SYSCFG_ecodes;
                        while(*cptr != 0)
                        {
                            if (*cptr == ch)
                            {
                                *string = *(cptr + 1);
                                string++;
                                str_len++;
                                break;
                            }
                            /*
                            * Increment twice, but do it carefully
                            */
                            cptr++;
                            if (*cptr != 0)
                            {
                                cptr++;
                            }
                        }
                        if (*cptr != 0)
                        {
                            parse_state = SYSTEMCONFIG_PARSE_WITHIN_STRING;
                        }
                        else
                        {
                            /* An error so go back to the WITHIN_SECTION_BODY to recover */
                            parse_state = SYSTEMCONFIG_PARSE_ERROR;
                            parse_state_after_error = SYSTEMCONFIG_PARSE_WAITING_FOR_LINEEND;
                            parse_state_after_lineend = SYSTEMCONFIG_PARSE_WITHIN_SECTION_BODY;
                        }
                    }
                    else
                    {
                        /* We've run out of space so we'll have top stop here */
                        parse_state = SYSTEMCONFIG_PARSE_VALUE_READ;
                    }

                    break;
                case SYSTEMCONFIG_PARSE_WITHIN_BOOLEAN:
                    if (*cptr == 0)
                    {
                        if ((isCommentStart( ch )) || (isWhiteSpace( ch )))
                        {
                            /* A comment. We will be in SYSTEMCONFIG_PARSE_VALUE_READ after */
                            parse_state_after_lineend = SYSTEMCONFIG_PARSE_VALUE_READ;
                            parse_state = SYSTEMCONFIG_PARSE_WAITING_FOR_LINEEND;
                        }
                        else if (isLineEnd( ch ))
                        {
                            parse_state = SYSTEMCONFIG_PARSE_VALUE_READ;
                        }
                        else
                        {
                            /* An error so go back to the WITHIN_SECTION_BODY to recover */
                            parse_state = SYSTEMCONFIG_PARSE_ERROR;
                            parse_state_after_error = SYSTEMCONFIG_PARSE_WAITING_FOR_LINEEND;
                            parse_state_after_lineend = SYSTEMCONFIG_PARSE_WITHIN_SECTION_BODY;
                        }
                    }
                    else if (*cptr == UpperCase(ch))
                    {
                        cptr++;
                    }
                    else
                    {
                        /* An error so go back to the WITHIN_SECTION_BODY to recover */
                        parse_state = SYSTEMCONFIG_PARSE_ERROR;
                        parse_state_after_error = SYSTEMCONFIG_PARSE_WAITING_FOR_LINEEND;
                        parse_state_after_lineend = SYSTEMCONFIG_PARSE_WITHIN_SECTION_BODY;
                    }
                    break;
                case SYSTEMCONFIG_PARSE_WITHIN_INTEGER:
                    if ((integer_could_be_hexadecimal == true) &&
                        ((ch == 'x') || (ch == 'X')))
                    {
                        integer_is_hexadecimal = true;
                    }
                    else if (   (is0to9( ch )) ||
                                ((integer_is_hexadecimal == true) && isAtoF( ch )))
                    {
                        if (integer_is_negative == true)
                        {
                            local_int64 *= 10;
                            local_int64 -= GetHexValue(ch);
                        }
                        else if (integer_is_hexadecimal == true)
                        {
                            local_uint64 *= 16U;
                            local_uint64 += (unsigned char) GetHexValue(ch);
                        }
                        else
                        {
                            local_uint64 *= 10U;
                            local_uint64 += (unsigned char) GetHexValue(ch);
                        }
                    }
                    else if (isCommentStart( ch ))
                    {
                        /* A comment. We will be in SYSTEMCONFIG_PARSE_VALUE_READ after */
                        parse_state_after_lineend = SYSTEMCONFIG_PARSE_VALUE_READ;
                        parse_state = SYSTEMCONFIG_PARSE_WAITING_FOR_LINEEND;
                    }
                    else if ((isWhiteSpace( ch )) || (isLineEnd( ch )))
                    {
                        parse_state = SYSTEMCONFIG_PARSE_VALUE_READ;
                    }
                    else
                    {
                        /* An error so go back to the WITHIN_SECTION_BODY to recover */
                        parse_state = SYSTEMCONFIG_PARSE_ERROR;
                        parse_state_after_error = SYSTEMCONFIG_PARSE_WAITING_FOR_LINEEND;
                        parse_state_after_lineend = SYSTEMCONFIG_PARSE_WITHIN_SECTION_BODY;
                    }
                    integer_could_be_hexadecimal = false;
                    break;
                case SYSTEMCONFIG_PARSE_ERROR:
                case SYSTEMCONFIG_PARSE_END:
                default:
                    /* This should never happen */
                    parse_state = SYSTEMCONFIG_PARSE_ERROR;
                }

                if (parse_state == SYSTEMCONFIG_PARSE_VALUE_READ)
                {
                    if ((section_match == true) &&
                        (keyword_match == true))
                    {
                        if (ITEM_TYPE_STRING == *type)
                        {
                            *value_size = str_len;
                        }
                        parse_state = SYSTEMCONFIG_PARSE_END;
                    }
                    else
                    {
                        parse_state = SYSTEMCONFIG_PARSE_WITHIN_SECTION_BODY;
                    }
                }
               /*
                * Try and resolve error. This is possible as long
                * as the error does not affect a section / keyword
                * match scenario
                */
                if ((parse_state == SYSTEMCONFIG_PARSE_ERROR) &&
                    ((section_match != true) || (keyword_match != true)))
                {
                    parse_state = parse_state_after_error;
                }
            }
            if ((eof_found == true) &&
                (parse_state != SYSTEMCONFIG_PARSE_ERROR))
            {
                parse_state = SYSTEMCONFIG_PARSE_END;
            }
        }
        if (parse_state == SYSTEMCONFIG_PARSE_END)
        {
            status = SYSTEMCONFIG_STATUS_OK;
            if ((section_match == true) &&
                (keyword_match == true))
            {
                if (ITEM_TYPE_BOOLEAN == *type)
                {
                    *((bool*)value) = local_bool;
                }
                else if (ITEM_TYPE_INTEGER == *type)
                {
                    if (integer_is_negative == true)
                    {

                        if((*value_size == sizeof(int64_t)))
                        {
                            *((int64_t*)value) = (int64_t)local_int64;
                        }
                        else
                        {
                            *((int32_t*)value) = (int32_t)local_int64;
                        }
                    }
                    else
                    {
                        if((*value_size == sizeof(uint64_t)))
                        {
                            *((uint64_t*)value) =(uint64_t)local_uint64;
                        }
                        else
                        {
                            *((uint32_t*)value) = (uint32_t)local_uint64;
                        }
                    }
                }
                else
                {
                    /* Empty else for MISRA compliance */
                }
            }
            else
            {
                if (section_ever_matched == true)
                {
                    status = SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND;
                }
                else
                {
                    status = SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND;
                }
            }
        }
        else
        {
            if (status != SYSTEMCONFIG_STATUS_READ_FAILED)
            {
                status = SYSTEMCONFIG_STATUS_KEY_VALUE_INVALID;
            }
        }
    }
    return (status);
}


/*===========================================================================*/
/**  @brief Checks the supplied keyword or section name to see if it consists
  *  entirely of allowed characters.
  *
  *  @param[in] *name  Pointer to a string that is either a section name or a
  *                    keyword name.
  *
  *  @return    true if the name is valid.
  *  @return    false if the name is empty or contains invalid characters.
  */
/*===========================================================================*/
SYSCFG_PRIVATE bool SYSCFG_PRIV_NameIsValid(const char *name)
{
    const char *cp = name;
    bool name_is_valid;
   /*
    * Name must not be empty
    */
    if (*name == 0)
    {
        name_is_valid = false;
    }
    else
    {
        name_is_valid = true;
    }
   /*
    * Name must only contain valid characters
    */
    while(  (name_is_valid == true) &&
            (*cp != 0))
    {
        if (!isValidNameCharacter( *cp ))
        {
            name_is_valid = false;
        }
        cp++;
    }
    return (name_is_valid);
}

/*===========================================================================*/
/**  @brief Fetches the next character from the file. Uses the details of the
  *  buffer provided to access the file in chunks.
  *
  *  @param[in] handle file handle
  *
  *  @return    0 if EOF ,else 1 .
  */
/*===========================================================================*/
SYSCFG_PRIVATE int chunk_read(  SYSTEMCONFIG_HANDLE handle,
                                SYSTEMCONFIG_FILE_CHUNK *chunk,
                                char *ch)
{
    int result = POSIX_ERROR;
#ifndef CDI
    SYSTEMCONFIG_HANDLE_HDI *hdi_handle = (SYSTEMCONFIG_HANDLE_HDI *)handle;
    unsigned int arr_idx = hdi_handle->arr_idx;
    char*        arr_handle = hdi_handle->arr_handle;
    unsigned int arr_len = strlen(arr_handle);
#endif

    if (chunk->size > 0U)
    {
        *ch = chunk->buf[ chunk->idx ];
        result = 1;
        chunk->idx++;
        chunk->size--;
    }
    else
    {
#ifdef CDI
        result = READ((int)handle, chunk->buf, SYSTEMCONFIG_FILE_CHUNK_SIZE);
#else

        if((arr_idx + SYSTEMCONFIG_FILE_CHUNK_SIZE) <= arr_len)
        {
           result = SYSTEMCONFIG_FILE_CHUNK_SIZE;
           memcpy(chunk->buf, (arr_handle + arr_idx), result);
           arr_idx += result;
        }
        else if(arr_idx < arr_len)
        {
            result =(arr_len % SYSTEMCONFIG_FILE_CHUNK_SIZE);
            memcpy(chunk->buf, (arr_handle + arr_idx), result);
            arr_idx += result;
        }
        else
        {
            result = 0;
            arr_idx = 0U;
        }
        hdi_handle->arr_idx = arr_idx;
#endif
        if (result > 0)
        {
            chunk->size = (uint32_t)result - 1U;
            chunk->idx = 1U;
            result = 1;
            *ch = *chunk->buf;
        }
    }
    return result;
}

