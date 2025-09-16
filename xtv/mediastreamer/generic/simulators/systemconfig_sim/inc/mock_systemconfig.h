#ifndef MOCK_SYSTEMCONFIG_H_
#define MOCK_SYSTEMCONFIG_H_

#include "msm_common.h"

#include <stdbool.h>
#include <stdint.h>

typedef uint32_t  MOCK_SYSTEMCONFIG_HANDLE; 



/*===========================================================================*/
/**  
  *
  *  @param[in] filename   The name of the file to be opened, relative to the
  *                        default path {SIZENULL SIZECONST(UNDEFINED)}
  *  @param[out] handle    
  */
/*===========================================================================*/
SYSTEM_STATUS MOCK_SYSTEMCONFIG_OpenFile(const char *filename,
   
                                 MOCK_SYSTEMCONFIG_HANDLE *handle);

/*===========================================================================*/
/**  
  *  @param[in] handle   Handle to the config file to be closed
  *
  */
/*===========================================================================*/
SYSTEM_STATUS MOCK_SYSTEMCONFIG_CloseFile(MOCK_SYSTEMCONFIG_HANDLE handle);

/*===========================================================================*/
/** 
  *
  *  @param[in] handle    The handle to the config file
  *  @param[in] section   The name of the section of the config file
  *                       {SIZENULL SIZECONST(UNDEFINED)}
  *  @param[in] keyword   The name of the keyword within the given
  *                       section of the config file
  *                       {SIZENULL SIZECONST(UNDEFINED)}
  *  @param[out] value    The integer value which corresponds to the
  *                       supplied section/keyword pair
  *
  */
/*===========================================================================*/
SYSTEM_STATUS MOCK_SYSTEMCONFIG_GetIntegerValue( MOCK_SYSTEMCONFIG_HANDLE handle,
                                            const char *section,
                                            const char *keyword,
                                            uint32_t *value);
                                            

/*===========================================================================*/
/**  
  *
  *  @param[in] handle    The handle to the config file
  *  @param[in] section   The name of the section of the config file
  *                       {SIZENULL SIZECONST(UNDEFINED)}
  *  @param[in] keyword   The name of the keyword within the given
  *                       section of the config file
  *                       {SIZENULL SIZECONST(UNDEFINED)}
  *  @param[out] value    The boolean value which corresponds to the
  *                       supplied section/keyword pair
  *
  */
/*===========================================================================*/
SYSTEM_STATUS MOCK_SYSTEMCONFIG_GetBooleanValue( MOCK_SYSTEMCONFIG_HANDLE handle,
                                            const char *section,
                                            const char *keyword,
                                            bool *value);

/*===========================================================================*/
/**  
  *
  *  @param[in] handle    The handle to the config file
  *  @param[in] section   The name of the section of the config file
  *                       {SIZENULL SIZECONST(UNDEFINED)}
  *  @param[in] keyword   The name of the keyword within the given
  *                       section of the config file
  *                       {SIZENULL SIZECONST(UNDEFINED)}
  *  @param[in,out] buffer_len
  *                       On input, the length of the supplied buffer.
  *                       On return, contains the actual length of the
  *                       string returned. No null terminator is appended.
  *  @param[out] buffer   The buffer to contain the string which corresponds to
  *                       the supplied section/keyword pair.
  *                       {SIZEPARAM(buffer_len) SIZECONST(UNDEFINED)}
  *
  */
/*===========================================================================*/
SYSTEM_STATUS MOCK_SYSTEMCONFIG_GetStringValue( MOCK_SYSTEMCONFIG_HANDLE handle,
                                            const char *section,
                                            const char *keyword,
                                            uint32_t *buffer_len,
                                            char *buffer);


#endif  /* MOCK_SYSTEMCONFIG_H_ */

