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
#include <fcntl.h>
#include <unistd.h>
#include <stdint.h>
#include <stdbool.h>
#include "xstd.h"

#include "systemconfig.h"
#include "systemconfig_private.h"


/*===========================================================================*/
/**  @brief Changes a 2 byte string to its equivalent u32
  *
  *  @param[in] char* optr  string
  *
  *  @return             u16 integer
  *
  */
/*===========================================================================*/

static uint16_t get_int16_for_byte_array(const uint8_t * optr);

/*===========================================================================*/
/**  @brief Changes a 4 byte string to its equivalent u32
  *
  *  @param[in] char* optr  string
  *
  *  @return             u32 integer
  *
  */
/*===========================================================================*/

static uint32_t get_int32_for_byte_array(const uint8_t* optr);
/*===========================================================================*/
/**  @brief Changes a 8 byte string to its equivalent u64
  *
  *  @param[in] char* optr  string
  *
  *  @return             u64 integer
  *
  */
/*===========================================================================*/

static xuint64_t get_int64_for_byte_array(const uint8_t* optr);

/*===========================================================================*/
/**  @brief useful macros for parsing strings
  */
/*===========================================================================*/

#define MASK_SECTION                    0x80U           /* (10000000)binary */
#define MASK_LAST_SECTION               0x90U           /* (10010000)binary */
#define MASK_KEY_TYPE_INT               0x08U           /* (00001000)binary */
#define MASK_KEY_TYPE_INT_32BIT         0x09U           /* (00001001)binary */
#define MASK_KEY_TYPE_INT_64BIT         0x0AU           /* (00001010)binary */
#define MASK_KEY_TYPE_INT_HEX_32BIT     0x0BU           /* (00001011)binary */
#define MASK_KEY_TYPE_INT_HEX_64BIT     0x0CU           /* (00001100)binary */
#define MASK_KEY_TYPE_INT32_NEGATIVE    0x0DU           /* (00001101)binary */
#define MASK_KEY_TYPE_INT64_NEGATIVE    0x0EU           /* (00001110)binary */
#define MASK_KEY_TYPE_INT_NEGATIVE      0x0FU           /* (00001111)binary */

#define MASK_KEY_TYPE_BOOL              0x04U           /* (00000100)binary */
#define MASK_KEY_TYPE_STRING            0x02U           /* (00000010)binary */
#define MASK_TYPE_ZERO                  0x00U           /* (00000000)binary */

#define FALSE_LENGTH                    5U
#define TRUE_LENGTH                     4U

#define ZERO                            0
#define LARGEST_SIGNED_INT_32           2147483647
#define SMALLEST_SIGNED_INT_32          -2147483648
#define LARGEST_UNSIGNED_INT_32         4294967295U
#define SMALLEST_UNSIGNED_INT_32        0U
#define UNMATCHED                       0U
#define MATCHED                         1U
#define MAX_CHAR                        256U
#define ALWAYS_TRUE                     1U
#define ONE                             1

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
/**  @brief Attempts to read the specified item from an open binary config file
  *  given the file handle.
  *
  *  @param[in]  handle         The handle to the binary config file.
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
SYSCFG_PRIVATE SYSTEM_STATUS SYSCFG_PRIV_ReadItemBinary(  SYSTEMCONFIG_HANDLE handle,
                                                          const char *section,
                                                          const char *keyword,
                                                          void *value,
                                                          uint32_t *value_size,
                                                          SYSTEMCONFIG_ITEM_TYPE *type);


/*===========================================================================*/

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
    SYSTEMCONFIG_ITEM_TYPE actual_type = ITEM_TYPE_INTEGER;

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

                status = SYSCFG_PRIV_ReadItemBinary(  handle,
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

/**  @brief Attempts to read the specified item from an open config file given
  *  the file handle.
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
SYSCFG_PRIVATE SYSTEM_STATUS SYSCFG_PRIV_ReadItemBinary(    SYSTEMCONFIG_HANDLE handle,
                                                            const char *section,
                                                            const char *keyword,
                                                            void *value,
                                                            uint32_t *value_size,
                                                            SYSTEMCONFIG_ITEM_TYPE *type)
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_OK;
    bool        file_once_rotated=false;
    uint8_t     section_type;
    uint8_t     five_byte_buffer[5];
    uint8_t     name_buffer[256];
    uint8_t     section_name_length;
    uint32_t    section_size;
    int32_t     result=ZERO;

    uint8_t     key_name_buffer[256];
    uint8_t     key_name_length=0U;
    uint16_t    key_value_length=0U;
    uint8_t     key_type=MASK_KEY_TYPE_INT;
    xint64_t    key_value_64=ZERO;
    int32_t     key_value_32=ZERO;
    uint16_t    keyword_length=(uint16_t)strlen(keyword);
    uint16_t    section_keyword_length=(uint16_t)strlen(section);
    int32_t     section_start;
    int32_t     file_start;
    int32_t     section_end;
    int32_t     current_position=0;
    bool        found=false;
    uint8_t     optr[8]={0U,0U,0U,0U,0U,0U,0U,0U};
    if(NULL == handle)
    {
        status = SYSTEMCONFIG_STATUS_READ_FAILED;
    }
    else
    {
        file_start=TELL(handle);
        current_position=file_start;
        /*Read first byte to match the type if it s a section or not*/
        while( (SYSTEMCONFIG_STATUS_OK==status) && (!found))
        {
            section_start = TELL(handle);
            current_position = section_start;
            result = READ((void*)&section_type,sizeof(section_type), (size_t)ONE ,handle);
            if(result <= ZERO)
            {
                status = SYSTEMCONFIG_STATUS_READ_FAILED;
            }
            else
            {
                current_position+=(int32_t)sizeof(section_type);
                if(!(MASK_SECTION & section_type))
                {
                    status = SYSTEMCONFIG_STATUS_SECTION_INVALID;
                }
                else
                {
                    result=READ((void*)five_byte_buffer, sizeof(five_byte_buffer), (size_t)ONE , handle);
                    if(result <=  ZERO)
                    {
                        status = SYSTEMCONFIG_STATUS_READ_FAILED;
                    }
                    else
                    {
                        current_position+=(int32_t)sizeof(five_byte_buffer);
                        memset((void *)optr, 0,(size_t)8);
                        section_name_length=five_byte_buffer[4];
                        memcpy(optr, five_byte_buffer, sizeof(uint32_t));
                        section_size = get_int32_for_byte_array(optr);
                        section_end=((int32_t) current_position)+((int32_t)section_size+ (int32_t)section_name_length);

                        result=READ((void *)name_buffer, (size_t)section_name_length, (size_t)ONE, handle);
                        if( (result != (int32_t)section_name_length) && (result <= ZERO) )
                        {
                            status = SYSTEMCONFIG_STATUS_READ_FAILED;
                        }
                        else
                        {
                            bool section_match=false;
                            current_position+=(int32_t)section_name_length;
                            if(section_keyword_length == section_name_length )
                            {
                               if(0 == strncmp((char*)name_buffer, section,(size_t)section_name_length))
                               {
                                   section_match=true;
                               }
                            }
                            if( false==section_match )
                            {
                                /*Section name not matched jump to the next section.*/
                                (void)LSEEK(handle, (int32_t)section_size, SEEK_CUR);
                                current_position+=(int32_t)section_size;
                                if((file_once_rotated) && (current_position >= file_start))
                                {
                                    (void)LSEEK(handle, section_start, SEEK_SET);
                                    status = SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND;
                                }
                                else if(MASK_LAST_SECTION == section_type)
                                {
                                    /* Set the pointer to the start of the file by reading next position to
                                     * obtain the beginning of file*/
                                    uint32_t filestart_offset=0U;
                                    memset((void *)optr, 0,(size_t)8);
                                    result=READ((void*)optr, sizeof(filestart_offset), (size_t)ONE, handle);/*Reading filestart_offset*/
                                    if(result <= ZERO)
                                    {
                                        status = SYSTEMCONFIG_STATUS_READ_FAILED;
                                    }
                                    else
                                    {
                                        current_position+=(int32_t)sizeof(filestart_offset);
                                        filestart_offset=get_int32_for_byte_array(optr);
                                        (void)LSEEK(handle,(int32_t)filestart_offset, SEEK_SET);
                                        file_once_rotated=true;
                                    }
                                }
                                else
                                {
                                    /* Nothing To Do */
                                }
                            }
                            else
                            {
                                while((SYSTEMCONFIG_STATUS_OK==status) && (!found))
                                {
                                    /*Section name matched.*/
                                    current_position= TELL(handle);

                                    if((current_position < section_start )||(current_position >= section_end))
                                    {
                                        /*Outside Section Boundaries.*/
                                        /* Put the file pointer back to the start of the section */
                                        (void)LSEEK(handle, section_start, SEEK_SET);
                                        status = SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND;
                                    }
                                    else
                                    {
                                        result = READ((char*)&key_type,sizeof(key_type), (size_t)ONE,handle);
                                        if(result <= ZERO)
                                        {
                                            status = SYSTEMCONFIG_STATUS_READ_FAILED;
                                        }
                                        else
                                        {
                                            /* Get into the value part*/
                                            switch(key_type)
                                            {
                                                case MASK_SECTION:
                                                case MASK_LAST_SECTION:
                                                    /*Encountered a next section, Hence value not found. This case ideally must not hit*/
                                                    /* Put the file pointer back to teh start of the section */
                                                    status = SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND;
                                                    (void)LSEEK(handle, section_start, SEEK_SET);
                                                    break;
                                                case MASK_KEY_TYPE_BOOL:
                                                    if(*value_size < sizeof(bool))
                                                    {
                                                       (void) LSEEK(handle, section_start, SEEK_SET);
                                                        status=SYSTEMCONFIG_STATUS_KEY_TYPE_INVALID;
                                                    }
                                                    else
                                                    {
                                                        result = READ((void*)&key_name_length,sizeof(key_name_length), (size_t)ONE,handle);
                                                        if(result <= ZERO)
                                                        {
                                                            (void)LSEEK(handle, section_start, SEEK_SET);
                                                            status = SYSTEMCONFIG_STATUS_READ_FAILED;
                                                        }
                                                        else
                                                        {
                                                            if(keyword_length != key_name_length) /*Quick check*/
                                                            {
                                                                /*Goto next parameter.*/
                                                                /*In case of boolean, at this point, File pointer pointing at the end of name length */
                                                                (void)LSEEK(handle,(int32_t) ((int32_t)key_name_length + (int32_t)sizeof(uint8_t)), SEEK_CUR);
                                                            }
                                                            else
                                                            {
                                                                /* read name and value in one go*/
                                                                result = READ((void*)key_name_buffer,key_name_length + sizeof(uint8_t), (size_t)ONE,handle);
                                                                if(result <= ZERO)
                                                                {
                                                                    (void)LSEEK(handle, section_start, SEEK_SET);
                                                                    status = SYSTEMCONFIG_STATUS_READ_FAILED;
                                                                }
                                                                else
                                                                {
                                                                    if(ZERO == strncmp((const char*)key_name_buffer,(const char *) keyword,(size_t)key_name_length))
                                                                    {
                                                                        /*Keyname matched*/
                                                                        *((bool*)value) = (bool)key_name_buffer[key_name_length];
                                                                        *type=ITEM_TYPE_BOOLEAN;
                                                                        *value_size=sizeof(bool);
                                                                       (void) LSEEK(handle, section_start, SEEK_SET);
                                                                        found= true;
                                                                        status = SYSTEMCONFIG_STATUS_OK;
                                                                        /*Set the File pointer to the beginning of the section for the next search*/
                                                                    }
                                                                    else
                                                                    {
                                                                        /*Goto next parameter.*/
                                                                        /*In case of boolean, already pointing to next parameter */
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                    break;
                                                case MASK_KEY_TYPE_STRING:
                                                    /*Reading key name length: 1Byte and key value lenght 2 byte in one go.*/
                                                    result = READ((void*)five_byte_buffer,(sizeof(key_name_length)+sizeof(key_value_length)), (size_t)ONE,handle);

                                                    if(result <= ZERO)
                                                    {
                                                        (void)LSEEK(handle, section_start, SEEK_SET);
                                                        status = SYSTEMCONFIG_STATUS_READ_FAILED;
                                                    }
                                                    else
                                                    {
                                                        memset((void *)optr, 0,(size_t)8);
                                                        key_name_length= *((uint8_t*)five_byte_buffer);
                                                        memcpy(optr, five_byte_buffer+1U, sizeof(uint16_t));
                                                        key_value_length=get_int16_for_byte_array(optr);
                                                        if(keyword_length != key_name_length) /*Quick check*/
                                                        {
                                                            /*Key name not matched, Goto next key*/
                                                            /*Currently file pointer pointing at the end of the value length*/
                                                            (void)LSEEK(handle,((int32_t)key_name_length + (int32_t)key_value_length), SEEK_CUR);
                                                        }
                                                        else
                                                        {
                                                            /*Read key name*/
                                                            result = READ((void*)key_name_buffer,(size_t)key_name_length , (size_t)ONE,handle);
                                                            if(result <= ZERO)
                                                            {
                                                                (void) LSEEK(handle, section_start, SEEK_SET);
                                                                status = SYSTEMCONFIG_STATUS_READ_FAILED;
                                                            }
                                                            else
                                                            {
                                                                if(ZERO==strncmp((const char*)key_name_buffer, keyword,(size_t)key_name_length))
                                                                {
                                                                    uint16_t min;
                                                                    /* Key Name Matched. Now get key value*/
                                                                    if(*value_size < (uint32_t)key_value_length)
                                                                    {
                                                                        min=(uint16_t)(*value_size);
                                                                    }
                                                                    else
                                                                    {
                                                                        min=key_value_length;
                                                                    }
                                                                    result = READ(value,(size_t)min, (size_t)ONE,handle);

                                                                    if((result > ZERO) || ((int32_t)key_value_length == result) )
                                                                    {
                                                                        if(*value_size > (uint32_t)key_value_length)
                                                                        {
                                                                            *(((char*)value)+ min)='\0';
                                                                        }
                                                                        *type=ITEM_TYPE_STRING;
                                                                        *value_size=min;
                                                                        (void)LSEEK(handle, section_start, SEEK_SET);
                                                                        found = true;
                                                                        status = SYSTEMCONFIG_STATUS_OK;
                                                                    }
                                                                    else
                                                                    {
                                                                        if(*value_size > 0U)
                                                                        {
                                                                            *((char*)value)='\0';
                                                                        }
                                                                        *value_size=0U;
                                                                        (void) LSEEK(handle, section_start, SEEK_SET);
                                                                        status=SYSTEMCONFIG_STATUS_READ_FAILED;
                                                                    }
                                                                }
                                                                else
                                                                {
                                                                    /*Key name not matched, Goto next key*/
                                                                    /*Currently file pointer pointing at the end of the name value*/
                                                                    (void) LSEEK(handle, (int32_t)key_value_length, SEEK_CUR);
                                                                }
                                                            }
                                                        }
                                                    }
                                                    break;
                                                case MASK_KEY_TYPE_INT_32BIT:
                                                case MASK_KEY_TYPE_INT_HEX_32BIT:
                                                case MASK_KEY_TYPE_INT32_NEGATIVE:

                                                    /*Reading key name length: 1Byte */
                                                    result = READ((void*)&key_name_length,sizeof(key_name_length),(size_t)ONE,handle);
                                                    if(result <= ZERO)
                                                    {
                                                        (void)LSEEK(handle, section_start, SEEK_SET);
                                                        status = SYSTEMCONFIG_STATUS_READ_FAILED;
                                                    }
                                                    else
                                                    {
                                                        if(keyword_length != key_name_length) /*Quick check*/
                                                        {
                                                            /*Key name not matched, Goto next key*/
                                                            /*Currently file pointer pointing at the end of the value length*/
                                                           (void) LSEEK(handle, ((int32_t)key_name_length +(int32_t) sizeof(uint32_t)), SEEK_CUR);
                                                        }
                                                        else
                                                        {
                                                            /*Read key name*/
                                                            result = READ((void*)key_name_buffer,(size_t)key_name_length , (size_t)ONE,handle);
                                                            if(result <= ZERO)
                                                            {
                                                                (void)LSEEK(handle, section_start, SEEK_SET);
                                                                status = SYSTEMCONFIG_STATUS_READ_FAILED;
                                                            }
                                                            else
                                                            {
                                                                if(ZERO!=strncmp((const char*)key_name_buffer, keyword, (size_t)key_name_length))
                                                                {
                                                                    /*Key name not matched, Goto next key*/
                                                                    /*Currently file pointer pointing at the end of the name value*/
                                                                    (void) LSEEK(handle, (int32_t)sizeof(uint32_t), SEEK_CUR);
                                                                }
                                                                else
                                                                {
                                                                    /* Key Name Matched. Now get key value*/
                                                                    if(*value_size < sizeof(xint64_t))
                                                                    {
                                                                        (void) LSEEK(handle, section_start, SEEK_SET);
                                                                        status=SYSTEMCONFIG_STATUS_KEY_TYPE_INVALID;
                                                                    }
                                                                    else
                                                                    {
                                                                        memset((void *)optr, 0,(size_t)8);
                                                                        result = READ((void*)optr,sizeof(key_value_32), (size_t)ONE,handle);/*Reading key_value_32*/
                                                                        if(result > ZERO)
                                                                        {
                                                                            key_value_32=(int32_t)get_int32_for_byte_array(optr);
                                                                            *((xint64_t*)value)=(xint64_t)key_value_32;
                                                                            *type=ITEM_TYPE_INTEGER;
                                                                            *value_size=sizeof(xint64_t);
                                                                            (void) LSEEK(handle, section_start, SEEK_SET);
                                                                            found = true;
                                                                            status = SYSTEMCONFIG_STATUS_OK;
                                                                        }
                                                                        else
                                                                        {
                                                                            (void) LSEEK(handle, section_start, SEEK_SET);
                                                                            status = SYSTEMCONFIG_STATUS_READ_FAILED;
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                    break;
                                                case MASK_KEY_TYPE_INT_64BIT:
                                                case MASK_KEY_TYPE_INT_HEX_64BIT:
                                                case MASK_KEY_TYPE_INT64_NEGATIVE:

                                                        /*Reading key name length: 1Byte */
                                                        result = READ((void*)&key_name_length,sizeof(key_name_length), (size_t)ONE,handle);
                                                        if(result <= ZERO)
                                                        {
                                                            (void) LSEEK(handle, section_start, SEEK_SET);
                                                            status = SYSTEMCONFIG_STATUS_READ_FAILED;
                                                        }
                                                        else
                                                        {
                                                            if(keyword_length != key_name_length) /*Quick check*/
                                                            {
                                                                /*Key name not matched, Goto next key*/
                                                                /*Currently file pointer pointing at the end of the value length*/
                                                               (void) LSEEK(handle, ((int32_t)key_name_length +(int32_t)(sizeof(xint64_t))), SEEK_CUR);
                                                            }
                                                            else
                                                            {
                                                                /*Read key name*/
                                                                result = READ((char *)key_name_buffer,(size_t)key_name_length , (size_t)ONE,handle);
                                                                if(result <= ZERO)
                                                                {
                                                                    (void) LSEEK(handle, section_start, SEEK_SET);
                                                                    status = SYSTEMCONFIG_STATUS_READ_FAILED;
                                                                }
                                                                else
                                                                {
                                                                    if(ZERO!=strncmp((const char*)key_name_buffer, keyword, (size_t)key_name_length))
                                                                    {
                                                                        /*Key name not matched, Goto next key*/
                                                                        /*Currently file pointer pointing at the end of the name value*/
                                                                        (void) LSEEK(handle, (int32_t)(sizeof(xuint64_t)), SEEK_CUR);
                                                                    }
                                                                    else
                                                                    {
                                                                        /* Key Name Matched. Now get key value*/
                                                                        if(*value_size < sizeof(xint64_t))
                                                                        {
                                                                            (void) LSEEK(handle, section_start, SEEK_SET);
                                                                            status=SYSTEMCONFIG_STATUS_KEY_TYPE_INVALID;
                                                                        }
                                                                        else
                                                                        {
                                                                            memset((void *)optr, 0,(size_t)8);
                                                                            result = READ((void*)optr,sizeof(key_value_64), (size_t)ONE,handle);
                                                                            key_value_64 =(xint64_t)get_int64_for_byte_array(optr);
                                                                            if(result > ZERO)
                                                                            {
                                                                                *((xuint64_t*)value)=(xuint64_t)key_value_64;
                                                                                *type=ITEM_TYPE_INTEGER;
                                                                                *value_size=sizeof(xuint64_t);
                                                                                (void)LSEEK(handle, section_start, SEEK_SET);
                                                                                found = true;
                                                                                status = SYSTEMCONFIG_STATUS_OK;
                                                                            }
                                                                            else
                                                                            {
                                                                                (void)LSEEK(handle, section_start, SEEK_SET);
                                                                                status = SYSTEMCONFIG_STATUS_READ_FAILED;
                                                                            }
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                        break;
                                                default:
                                                    status = SYSTEMCONFIG_STATUS_KEY_TYPE_INVALID;
                                                    break;
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return status;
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

static uint16_t get_int16_for_byte_array(const uint8_t* optr)
{
    return (uint16_t)( ((uint32_t)(*optr) << 8) + ((uint32_t)*(optr+1)) );
}
static uint32_t get_int32_for_byte_array(const uint8_t* optr)
{
    return (uint32_t)(((uint32_t)(*(optr))<<24) + ((uint32_t)(*(optr+1))<<16)+ ((uint32_t)(*(optr+2))<<8)+ ((uint32_t)(*(optr+3))));
}
static xuint64_t get_int64_for_byte_array(const uint8_t* optr)
{
    return (xuint64_t)(((xuint64_t)(*(optr))<<56) + ((xuint64_t)(*(optr+1))<<48)+ ((xuint64_t)(*(optr+2))<<40)+ ((xuint64_t)(*(optr+3))<<32) + ((xuint64_t)(*(optr+4))<<24) + ((xuint64_t)(*(optr+5))<<16) + ((xuint64_t)(*(optr+6))<<8) + ((xuint64_t)(*(optr+7))));
}

