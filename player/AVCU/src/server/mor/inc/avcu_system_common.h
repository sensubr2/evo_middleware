#ifndef AVCU_SYSTEM_COMMON_H_
#define AVCU_SYSTEM_COMMON_H_

#include <stdint.h>

typedef uint32_t SYSTEM_STATUS;

#define AVCU_COMP_ID     ((uint32_t)(100))

#define SEVERITY_NONE    ((uint32_t)(0x0))   /*!< @brief No severity return status - for use with #SYSTEM_MAKE_COMPONENT_STATUS and #SYSTEM_STATUS_GET_SEVERITY */
#define SEVERITY_WARNING ((uint32_t)(0x1))   /*!< @brief Warning return status - for use with #SYSTEM_MAKE_COMPONENT_STATUS and #SYSTEM_STATUS_GET_SEVERITY */
#define SEVERITY_SEVERE  ((uint32_t)(0x2))   /*!< @brief Severe return status - for use with #SYSTEM_MAKE_COMPONENT_STATUS and #SYSTEM_STATUS_GET_SEVERITY */
#define SEVERITY_FATAL   ((uint32_t)(0x3))   /*!< @brief Fatal return status - for use with #SYSTEM_MAKE_COMPONENT_STATUS and #SYSTEM_STATUS_GET_SEVERITY */


/* 32-bit status code -> component_ID:10 ; reserved:4 ; severity:2 ; if:4 ; status:12 */
#define SYSTEM_MAKE_COMPONENT_STATUS(COMP_COMP_ID, COMP_IF_ID, SEVERITY, STATUS) \
            ((uint32_t)(((COMP_COMP_ID & (uint32_t)0x3FF) << 22) | ((SEVERITY & (uint32_t)0x3) << 16) \
            | (((uint32_t)COMP_IF_ID & (uint32_t)0xF) << 12) | (((uint32_t)STATUS & (uint32_t)0xFFF))))
            /*!< @brief Builds a status code, given the component ID, interface ID, severity level and status ID. */
			
#define SYSTEM_STATUS_IS_OK(status) \
            ((((uint32_t)(status)) & 0x30000U) == 0U)
            /*!< @brief Returns true if and only if severity == SEVERITY_NONE */

#define CREATE_VERSION_STRING(name, date, ver, p_buffer)	sprintf(p_buffer, "%s, %s, %s", name, date, ver)


#endif /* AVCU_SYSTEM_COMMON_H_ */


