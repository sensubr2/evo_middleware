/*
    Copyright (c) NDS Limited 2005-2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef SYSTEMCONFIG_H_
#define SYSTEMCONFIG_H_

#include <stdbool.h>
#include "system_common_avds.h"
#include "systemconfig_common.h"
#include "xstd.h" 

#ifdef __cplusplus
extern "C" {
#endif

/**
@if STANDALONE_ICD
@mainpage SYSTEMCONFIG_API ICD Main Page
@par Darwin Platform Components
- @ref SYSTEMCONFIG_API
@endif
*/


/**
 * @defgroup SYSTEMCONFIG_API SYSTEMCONFIG_API : SYSTEMCONFIG API
 * @ingroup SystemLibraries
 */


/**
 * @cond PUBLIC_API
 */

/**
 * @addtogroup SYSTEMCONFIG_API
 * @{
 *
 * This Interface allows clients within the system to read the contents of
 * configuration files conforming to the following standards:
 *
 * <b>Character Set</b>
 * -
 * The entire configuration file, including section names, keywords and data
 * values is encoded using the UTF-8 character set (of which 7-bit ASCII is a
 *  subset).
 * -
 * ANSI C Escape sequences are used for the encoding of special characters in
 * strings.
 *
 * <b>File Names</b>
 * -
 * Configuration files are stored in the filesystem, below <tt>fs/NDS/config</tt>.
 * -
 * The maximum file name length is set by the value of MAX_CONFIG_PATHNAME_LENGTH
 * less the length of the root name "/NDS/config/" = 12 characters. Currently this
 * means the maximum file name length is 63 - 12 = 51 bytes. The actual stack usage
 * of the buffer is (MAX_CONFIG_PATHNAME_LENGTH + 1) to include the NUL termination
 *
 * Filenames may only contain "0" to "9", "a" to "z", "A" to "Z", "/", "_" and "."
 *
 * Filenames may not consist entirely of dots (".", "..", etc.)
 *
 * Filenames may not contain any occurrences of "./" including "../"
 *
 * <b>File Structure</b>
 * -
 * A configuration file is divided into named sections, each containing zero or
 * more keyword assignments. Configuration files can also contain comments.
 *
 * <b>Section Names</b>
 * -
 * Section names are prefixed by "[" (ASCII code 91) and terminated by "]"
 * (ASCII code 93)
 * -
 * Section names can consist of alphanumeric characters and the underscore,
 * ("_", ASCII code 95) only. They are case-sensitive. If the section name is
 * invalid, then all keywords contained in it are ignored.
 *
 * <b>Keyword assignments</b>
 * -
 * Keyword assignments consist of the keyword name, followed by optional spacing
 * characters, an equal sign ("=", ASCII code 61), more optional spacing
 * characters then the keyword value.
 * -
 * Keyword names can consist of alphanumeric characters and underscore.
 * They are case-sensitive.
 * -
 * Keyword values can be integers, booleans or strings (defined
 * further below).
 * -
 * If the keyword name is invalid, then any value assigned to it is
 * ignored.
 *
 * <b>Comments</b>
 * -
 * Comments are prefixed by "#" (ASCII 35) or ";" (ASCII 59) and terminate at
 * the end of a line. All text from the comment delimiter to the end of a line
 * is ignored.
 * -
 * Comments may appear anywhere in a configuration file, except anywhere between
 * a keyword name and the keyword value.
 *
 * <b>Spacing characters</b>
 * -
 * Both space (ASCII code 32) and Horizontal Tab (HT, ASCII code 9) are
 * valid spacing characters. Spacing characters at the beginning or
 * end of a line are ignored, as are empty lines, or lines containing only
 * spacing characters.
 *
 * <b>Line Terminators</b>
 * -
 * Lines are terminated by a CR (ASCII code 13) or LF (ASCII code 10) character.
 * If CR+LF or LF+CR appears consecutively, it is treated as a single line
 * terminator. But a sequence of CR+LF+CR+LF is regarded as two lines.
 *
 * <b>Integer Values</b>
 * -
 * Integer values can contain an optional minus sign, followed by any number of
 * digits from "0" to "9", including leading zeros, if required. If any other
 * character is found within the value, the value is in error, and is ignored.
 * No error is reported if the value is larger than  the maximum unsigned 32 bit
 * integer, but the calculation will overflow and only the lowest 32 bits will
 * be returned. Alternately, integers can be specified in hex notation, starting
 * with "0X" or "0x", followed by any valid hex digits (upper and lower case "A"
 * to "F" accepted). Hex values may NOT include a unary minus sign for negation
 *
 * <b>Boolean Values</b>
 * -
 * Boolean values are any of the following: TRUE, FALSE, YES, NO, and in any mix
 * of upper and lower case.
 *
 * <b>String Values</b>
 * -
 * String values can contain any valid UTF-8 characters and MUST be enclosed in
 * quote characters (""", ASCII code 34).
 * -
 * Within the string, quote characters (""", ASCII code 34), backslash
 * (characters "\", ASCII code 92), and non-printable characters (ASCII ranges
 * 0 to 31, and 127 to 159) must be encoded using the ANSI C escape sequences
 * described below.
 *
 * <b>Escape Sequences</b>
 * -
 * The following ANSI C escape sequences are supported within strings
 *   -
 *       "\a"                    Bell (alert)
 *   -
 *       "\b"                    Backspace
 *   -
 *       "\f"                    Form feed
 *   -
 *       "\n"                    New line
 *   -
 *       "\r"                    Carriage return
 *   -
 *       "\t"                    Horizontal tab
 *   -
 *       "\v"                    Vertical tab
 *   -
 *       "\'"                    Single quotation mark (usage optional)
 *   -
 *       "\""                    Double quotation mark
 *   -
 *       "\\"                    Backslash
 *   -
 *       "\?"                     Question mark (usage optional)
 * 
 *
 * <b>Continuation characters</b>
 * -
 * The ANSI C continuation character ("\", appearing outside of a string value)
 * is not supported. 
 *
 * <b>Duplicate entries</b>
 * -
 * If the same section and keyword pair occurs more than once in a file, the
 * first occurrence is used and any subsequent occurrence is ignored.
 *
 * <b>Example configuration file</b>
 *
 *      <tt>; Comment</tt>\n
 *      \n
 *      <tt>[SectionName]</tt>\n
 *      <tt>int_keyword=value</tt>\n
 *      <tt>; Another comment</tt>\n
 *      \n
 *      <tt>[AnotherSection] ; Comment about this section</tt>\n
 *      <tt>string_keyword = "abcd"</tt>\n
 *      <tt>integer_keyword =  123 ; Comment about this value</tt>\n
 *      <tt>bool_keyword = TRUE</tt>\n
 *      \n
 *
*/

/** @} End SYSTEMCONFIG_API */

/*
 * NOTE: The rather odd formatting above is to ensure Doxygen produces
 *       reasonably readable documentation output.
 *
 *  Example comfiguration file (formatted in non-Doyygen layout, for
 *  readability)
 *
 *      ; Comment
 *
 *      [SectionName]
 *      int_keyword=value
 *      ; Another comment
 *
 *      [AnotherSection] ; Comment about this section
 *      string_keyword = "abcd"
 *      integer_keyword =  123 ; Comment about this value
 *      bool_keyword = TRUE
 *
 */

/******************************************************************************/


/******************************************************************************/

/**
 * @addtogroup SYSTEMCONFIG_API
 * @{
 */

/*===========================================================================*/
/**  @brief Allows clients within the system to open a config file for
  *  future access.
  *
  *  Note that the SYSTEMCONFIG interface is not designed to be thread-safe,
  *  and only one thread should attempt to use a handle at any one time.
  *
  *  @param[in] filename   The name of the file to be opened, relative to the
  *                        default path
  *  @param[out] handle    Returned handle to the opened config file
  *
  *  @retval               #SYSTEMCONFIG_STATUS_OK if request is successful,
  *  @retval               #SYSTEMCONFIG_STATUS_FILENAME_TOO_LONG if the
  *                        supplied filename is too long
  *  @retval               #SYSTEMCONFIG_STATUS_FILENAME_INVALID if the
  *                        supplied filename contains illegal characters
  *  @retval               #SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION if the
  *                        pointer to the handle or the filename is NULL.
  *  @retval               #SYSTEMCONFIG_STATUS_OPEN_FAILED if it was 
  *                        not possible to open the file.
  *  @retval               #SYSTEMCONFIG_STATUS_NOT_OK on any other error.
  *
  *  @post If successful the specified config file will be open
  *
  *  @sa SYSTEMCONFIG_CloseFile
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMCONFIG_OpenFile(const char *filename,
                                    SYSTEMCONFIG_HANDLE *handle);

/*===========================================================================*/
/**  @brief Allows clients within the system to close a config file.
  *
  *  @param[in] handle   Handle to the config file to be closed
  *
  *  @retval             #SYSTEMCONFIG_STATUS_OK if request is successful,
  *  @retval             #SYSTEMCONFIG_STATUS_CLOSE_FAILED otherwise.
  *
  *  @pre  The specified file must currently be open.
  *  @post If successful the config file has been closed.
  *
  *  @sa SYSTEMCONFIG_OpenFile
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMCONFIG_CloseFile(SYSTEMCONFIG_HANDLE handle);

/*===========================================================================*/
/**  @brief Allows clients within the system to read a key value from a config
  *   file as an integer. This file must have previously been opened
  *   with #SYSTEMCONFIG_OpenFile. 
  *
  *   Note that the SYSTEMCONFIG interface is not designed to be thread-safe,
  *   and only one thread should attempt to use a handle at any one time.
  *
  *  @param[in] handle    The handle to the config file
  *  @param[in] section   The name of the section of the config file
  *  @param[in] keyword   The name of the keyword within the given
  *                       section of the config file
  *  @param[out] value    The integer value which corresponds to the
  *                       supplied section/keyword pair
  *
  *  @retval              #SYSTEMCONFIG_STATUS_OK if request is successful,
  *  @retval              #SYSTEMCONFIG_STATUS_KEY_TYPE_INVALID if the
  *                       parameter requested is not an integer
  *  @retval              #SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION if
  *                       value, section or keyword are NULL.
  *  @retval              #SYSTEMCONFIG_STATUS_SECTION_INVALID if the section
  *                       given was invalid.
  *  @retval              #SYSTEMCONFIG_STATUS_KEYWORD_INVALID if the keyword
  *                       given was invalid.
  *  @retval              #SYSTEMCONFIG_STATUS_LSEEK_FAILED if the seek failed.
  *  @retval              #SYSTEMCONFIG_STATUS_READ_FAILED if the file could 
  *                       be read.
  *  @retval              #SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND if the
  *                       section requested does not exist
  *  @retval              #SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND if the
  *                       keyword requested does not exist in the section.
  *  @retval              #SYSTEMCONFIG_STATUS_KEY_VALUE_INVALID is the
  *                       key is found in the section but its value does not
  *                       contain valid syntax for any parameter type.
  *  @retval              #SYSTEMCONFIG_STATUS_NOT_OK on any other error.
  *
  *  @pre  The specified file must currently be open.
  *
  *  @sa SYSTEMCONFIG_OpenFile
  *  @sa SYSTEMCONFIG_CloseFile
  *  @sa SYSTEMCONFIG_GetStringValue
  *  @sa SYSTEMCONFIG_GetBooleanValue
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMCONFIG_GetIntegerValue( SYSTEMCONFIG_HANDLE handle,
                                            const char *section,
                                            const char *keyword,
                                            uint32_t *value);
                                            
/*===========================================================================*/
/**  @brief Allows clients within the system to read a key value from a config
  *   file as a 64 bit integer. This file must have previously been opened
  *   with #SYSTEMCONFIG_OpenFile. 
  *
  *   Note that the SYSTEMCONFIG interface is not designed to be thread-safe,
  *   and only one thread should attempt to use a handle at any one time.
  *
  *  @param[in] handle    The handle to the config file
  *  @param[in] section   The name of the section of the config file
  *  @param[in] keyword   The name of the keyword within the given
  *                       section of the config file
  *  @param[out] value    The integer value which corresponds to the
  *                       supplied section/keyword pair
  *
  *  @retval              #SYSTEMCONFIG_STATUS_OK if request is successful,
  *  @retval              #SYSTEMCONFIG_STATUS_KEY_TYPE_INVALID if the
  *                       parameter requested is not an integer
  *  @retval              #SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION if
  *                       value, section or keyword are NULL.
  *  @retval              #SYSTEMCONFIG_STATUS_SECTION_INVALID if the section
  *                       given was invalid.
  *  @retval              #SYSTEMCONFIG_STATUS_KEYWORD_INVALID if the keyword
  *                       given was invalid.
  *  @retval              #SYSTEMCONFIG_STATUS_LSEEK_FAILED if the seek failed.
  *  @retval              #SYSTEMCONFIG_STATUS_READ_FAILED if the file could 
  *                       be read.
  *  @retval              #SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND if the
  *                       section requested does not exist
  *  @retval              #SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND if the
  *                       keyword requested does not exist in the section.
  *  @retval              #SYSTEMCONFIG_STATUS_KEY_VALUE_INVALID is the
  *                       key is found in the section but its value does not
  *                       contain valid syntax for any parameter type.
  *  @retval              #SYSTEMCONFIG_STATUS_NOT_OK on any other error.
  *
  *  @pre  The specified file must currently be open.
  *
  *  @sa SYSTEMCONFIG_OpenFile
  *  @sa SYSTEMCONFIG_CloseFile
  *  @sa SYSTEMCONFIG_GetStringValue
  *  @sa SYSTEMCONFIG_GetBooleanValue
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMCONFIG_GetInt64Value( SYSTEMCONFIG_HANDLE handle,
                                          const char *section,
                                          const char *keyword,
                                          xuint64_t *value);

/*===========================================================================*/
/**  @brief Allows clients within the system to read a key value from a config
  *   file as a boolean. This file must have previously been opened
  *   with #SYSTEMCONFIG_OpenFile. 
  *
  *  Note that the SYSTEMCONFIG interface is not designed to be thread-safe,
  *  and only one thread should attempt to use a handle at any one time.
  *
  *  @param[in] handle    The handle to the config file
  *  @param[in] section   The name of the section of the config file
  *  @param[in] keyword   The name of the keyword within the given
  *                       section of the config file
  *  @param[out] value    The boolean value which corresponds to the
  *                       supplied section/keyword pair
  *
  *  @retval              #SYSTEMCONFIG_STATUS_OK if request is successful,
  *  @retval              #SYSTEMCONFIG_STATUS_KEY_TYPE_INVALID if the
  *                       parameter requested is not a boolean
  *  @retval              #SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION if
  *                       value, section or keyword are NULL.
  *  @retval              #SYSTEMCONFIG_STATUS_SECTION_INVALID if the section
  *                       given was invalid.
  *  @retval              #SYSTEMCONFIG_STATUS_KEYWORD_INVALID if the keyword
  *                       given was invalid.
  *  @retval              #SYSTEMCONFIG_STATUS_LSEEK_FAILED if the seek failed.
  *  @retval              #SYSTEMCONFIG_STATUS_READ_FAILED if the file could
  *                       not be read.
  *  @retval              #SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND if the
  *                       section requested does not exist
  *  @retval              #SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND if the
  *                       keyword requested does not exist in the section.
  *  @retval              #SYSTEMCONFIG_STATUS_KEY_VALUE_INVALID is the
  *                       key is found in the section but its value does not
  *                       contain valid syntax for any parameter type.
  *  @retval              #SYSTEMCONFIG_STATUS_NOT_OK on any other error.
  *
  *  @pre  The specified file must currently be open.
  *
  *  @sa SYSTEMCONFIG_OpenFile
  *  @sa SYSTEMCONFIG_CloseFile
  *  @sa SYSTEMCONFIG_GetStringValue
  *  @sa SYSTEMCONFIG_GetIntegerValue
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMCONFIG_GetBooleanValue( SYSTEMCONFIG_HANDLE handle,
                                            const char *section,
                                            const char *keyword,
                                            bool *value);

/*===========================================================================*/
/**  @brief Allows clients within the system to read key values from a config
  *   file as a string. This file must have previously been opened
  *   with #SYSTEMCONFIG_OpenFile.
  *
  *  If the buffer supplied is not long enough for the full string that has 
  *  been requested, the string will be truncated to the length of the buffer.
  *  Note that this will not be null terminated.
  *
  *  Note that the SYSTEMCONFIG interface is not designed to be thread-safe,
  *  and only one thread should attempt to use a handle at any one time.
  *
  *  @param[in] handle    The handle to the config file
  *  @param[in] section   The name of the section of the config file
  *  @param[in] keyword   The name of the keyword within the given
  *                       section of the config file
  *  @param[in,out] buffer_len
  *                       On input, the length of the supplied buffer.
  *                       On return, contains the actual length of the
  *                       string returned. No null terminator is appended.
  *  @param[out] buffer   The buffer to contain the string which corresponds to
  *                       the supplied section/keyword pair.
  *
  *  @retval              #SYSTEMCONFIG_STATUS_OK if request is successful,
  *  @retval              #SYSTEMCONFIG_STATUS_KEY_TYPE_INVALID if the
  *                       parameter requested is not a string.
  *  @retval              #SYSTEMCONFIG_STATUS_NULL_PASSED_TO_FUNCTION if
  *                       value, section or keyword are NULL.
  *  @retval              #SYSTEMCONFIG_STATUS_SECTION_INVALID if the section
  *                       given was invalid.
  *  @retval              #SYSTEMCONFIG_STATUS_KEYWORD_INVALID if the keyword
  *                       given was invalid.
  *  @retval              #SYSTEMCONFIG_STATUS_LSEEK_FAILED if the seek failed.
  *  @retval              #SYSTEMCONFIG_STATUS_READ_FAILED if the file could
  *                       not be read. 
  *  @retval              #SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND if the
  *                       section requested does not exist
  *  @retval              #SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND if the
  *                       keyword requested does not exist in the section.
  *  @retval              #SYSTEMCONFIG_STATUS_KEY_VALUE_INVALID is the
  *                       key is found in the section but its value does not
  *                       contain valid syntax for any parameter type.
  *  @retval              #SYSTEMCONFIG_STATUS_NOT_OK on any other error.
  *
  *  @pre  The specified file must currently be open.
  *
  *  @sa SYSTEMCONFIG_OpenFile
  *  @sa SYSTEMCONFIG_CloseFile
  *  @sa SYSTEMCONFIG_GetIntegerValue
  *  @sa SYSTEMCONFIG_GetBooleanValue
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMCONFIG_GetStringValue(  SYSTEMCONFIG_HANDLE handle,
                                            const char *section,
                                            const char *keyword,
                                            uint32_t *buffer_len,
                                            char *buffer);

/*===========================================================================*/
/**  @brief Allows clients within the system to access a pointer that
  *         contains a string representation of a particular #SYSTEM_STATUS
  *         returned from the SYSTEMCONFIG calls
  *
  *  @param[in] status    The SYSTEM_STATUS returned from a SYSTEMCONFIG call
  *
  *  @retval              A pointer to a character string containing the
  *                       text representation of the given #SYSTEM_STATUS
  *
  *  @sa SYSTEMCONFIG_OpenFile
  *  @sa SYSTEMCONFIG_CloseFile
  *  @sa SYSTEMCONFIG_GetIntegerValue
  *  @sa SYSTEMCONFIG_GetBooleanValue
  *  @sa SYSTEMCONFIG_GetStringValue
  */
/*===========================================================================*/
const char* SYSTEMCONFIG_GetStatusString(SYSTEM_STATUS status);

/** @} SYSTEMCONFIG_API */

/** @endcond */

#ifdef __cplusplus
}
#endif


#endif  /* SYSTEMCONFIG_H_ */

