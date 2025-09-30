#ifndef CMDC_H_
#define CMDC_H_

#include "system_common.h"


/** @addtogroup CMDC_API
  *  @{
  */

/*!
 * @brief
 *  Returns the component's version string whose length cannot 
 *  exceed COMPONENT_MAX_VERSION_STRING_LENGTH
 * @param[out]
 *  pStaticVersionString Null terminated version string
 * @retval
 *  CMDC_VERSION_STATUS_OK     CMDC_GetVersionString successful
 */
SYSTEM_STATUS CMDC_GetVersionString(char *pStaticVersionString);

/** @} 
    * End of group belonging (CMDC_API)
    */

#endif                          /* CMDC_H_ */

/* ICD RULE - must have final whitespace at end of header (and source files) */

