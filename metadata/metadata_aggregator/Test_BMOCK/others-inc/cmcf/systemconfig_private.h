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

#ifndef __SYSTEMCONFIG_PRIVATE_
#define __SYSTEMCONFIG_PRIVATE_

#include "system_common.h"
#include "systemconfig.h"

#ifdef SYSTEMCONFIG_TEST
int     SC_open     (const char *pathname, int flags);
int     SC_close    (int fd);
off_t   SC_lseek    (int fildes, off_t offset, int whence);
ssize_t SC_read     (int fd, void *buf, size_t count);

#define OPEN        SC_open
#define CLOSE       SC_close
#define LSEEK       SC_lseek
#define READ        SC_read

#else

#define OPEN        open
#define CLOSE       close
#define LSEEK       lseek
#define READ        read

#endif

#ifndef CDI
    typedef struct _SYSTEMCONFIG_HANDLE_HDI
    {
        unsigned int arr_idx;
        char*        arr_handle;
    }SYSTEMCONFIG_HANDLE_HDI;
#endif
/**
 * @defgroup SYSTEMCONFIG_PRIVATE_Types SYSTEMCONFIG local definitions, macros
 * and types.
 */

/**
 * @addtogroup SYSTEMCONFIG_PRIVATE_Types
 * @{
 */
#define SYSCFG_PRIVATE          static

#define POSIX_ERROR             (-1)

/*===========================================================================*/
/**  @brief useful macros for parsing strings
  */
/*===========================================================================*/
#define is0to9(C)               (((C) >= '0') && ((C) <= '9'))
#define isUpperAtoZ(C)          (((C) >= 'A') && ((C) <= 'Z'))
#define isLowerAtoZ(C)          (((C) >= 'a') && ((C) <= 'z'))
#define isAtoZ(C)               (isUpperAtoZ((C)) || isLowerAtoZ((C)))
#define isAlphaNum(C)           (isAtoZ((C)) || is0to9((C)))
#define isValidNameCharacter(C) (isAlphaNum((C)) || ((C) == '_'))


/*===========================================================================*/
/**  @brief Type for returned parameter value
  */
/*===========================================================================*/
typedef enum
{
    ITEM_TYPE_BOOLEAN,
    ITEM_TYPE_INTEGER,
    ITEM_TYPE_STRING
} SYSTEMCONFIG_ITEM_TYPE;

/** @} */

/**
 * @defgroup SYSTEMCONFIG_PRIVATE_Methods SYSTEMCONFIG private methods
 * @addtogroup SYSTEMCONFIG_PRIVATE_Methods
 * @{
 */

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
                                    SYSTEMCONFIG_ITEM_TYPE type);


/** @} */

#endif
