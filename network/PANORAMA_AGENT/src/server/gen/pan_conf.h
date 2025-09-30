/*
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/*
Panorama run-time configuration handler API
*/

#ifndef _PAN_CONF_H_
#define _PAN_CONF_H_

/*****************************************************************************\
Include files
\*****************************************************************************/
#include "pan_common.h"
#include "set.h"
#include "pan_utils.h"

/*****************************************************************************\
Definitions
\*****************************************************************************/

extern set_t **PanConf; 
#define rg_conf PanConf 

/** @brief Called when attribute value is changed
	@param[in] attrCode: attribute code
	@param[in] pValue: reference to the new value
*/
typedef void (*PAN_CONF_ATTR_ChangeListener)(PANMW_ATTR_CODE_t attrCode, const PAN_ATTR_VAL *pValue);

typedef enum PAN_CONF_BOOT_TYPE_tag{
	PAN_CONF_BOOT_TYPE_UNDEF = 0,
	PAN_CONF_BOOT_TYPE_CLEAN = 1,
	PAN_CONF_BOOT_TYPE_FROM_RESET = 2,
	PAN_CONF_BOOT_TYPE_INTEGRITY_FAILED = 3,
	PAN_CONF_BOOT_TYPE_DIRTY = 4,
	PAN_CONF_BOOT_TYPE_LAST = 5,
} PAN_CONF_BOOT_TYPE_t;



/*****************************************************************************\
Functions prototypes
\*****************************************************************************/
SYSTEM_STATUS PAN_CONF_Init(const PAN_ATTRIB_T *attrib, uint32_t numAttrib);
void PAN_CONF_Term(void);
SYSTEM_STATUS PAN_CONF_SaveConf(void);

/** @brief Returns the current value of a given attribute
	@param[in] attrCode: attribute
	@retval value reference if defined or NULL otherwise
*/
const PAN_ATTR_VAL* PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_t att);

/** @brief Notify the value of specified attribute and notifies MW listener if registered
	@param[in] attrCode: attribute
	@param[in] pValue: reference to the value, PAN_CONF is responsible for cloning data if needed
	@retval PAN_STATUS_OK if successful
*/
SYSTEM_STATUS PAN_CONF_ATTR_Set(PANMW_ATTR_CODE_t attrCode, const PAN_ATTR_VAL *pValue);

/** @brief Register 'setter' that will be called upon PANMW_M2P_SetAttrValue
	@param[in] listener: callback function
	@retval PAN_STATUS_OK if successful
*/
SYSTEM_STATUS PAN_CONF_ATTR_RegisterChangeListener(PAN_CONF_ATTR_ChangeListener listener);

typedef PANMW_STAT (*panmwListener)(PANMW_ATTR_CODE_t attrCode, const PAN_ATTR_VAL *pValue);

SYSTEM_STATUS PAN_CONF_ATTR_RegisterPANMWChangeListener(panmwListener listener);

/** @brief Use attribute as a default value for PanConf's set.
	The value will be inserted to set if needed, exists value will not be changed.
	The default value is loaded from either init attributes or config file
	@param[in] attrCode: attribute
	@param[in] type: the type of the attribute
	@param[in] pathInSet: where the default value is needed, inside PanConf's tree.
	@retval PAN_STATUS_OK if successful
*/
SYSTEM_STATUS PAN_CONF_ATTR_LoadDefault(PANMW_ATTR_CODE_t att, char* pathInSet);

/** @brief Returns the attribute type 
	@param[in] attrCode: attribute
	@retval PAN_DATATYPE_null if attribute is unknown
*/
PAN_DATATYPE_t PAN_CONF_GetAttrType(PANMW_ATTR_CODE_t attrCode);

/** @brief Returns the attribute type 
	@param[in] attrCode: attribute
	@retval NULL if attribute is unknown
*/
const char* PAN_CONF_GetAttrName(PANMW_ATTR_CODE_t attrCode);

/** @brief Returns the boot type of the last boot (clean/dirty shutdown/etc).
	@retval see PAN_CONF_BOOT_TYPE_tag

*/
PAN_CONF_BOOT_TYPE_t PAN_CONF_GetBootType(void);

/** @brief Begins a PreInit session. PAN-CONF retins the given attrib-list reference
    for the entire PreInit session
    
    @param[in] attrib: attrib list as provided by initializer
    @param[in] numAttrib: number of attributes in attrib list
    @retval PAN_STATUS_OK if successful
*/
SYSTEM_STATUS PAN_CONF_PreInit_Begin(const PAN_ATTRIB_T *attrib, uint32_t numAttrib);

/** @brief Terminates a PreInit session
 */
void PAN_CONF_PreInit_End(void);

/** @brief Reads a single attribute in pre-init mode. This mode is typically before
    the memory pool has been initialized therefore memory should be provided by 
    the caller.
    
    @param[in] attrCode: attribute to provide value for
    @param[out] pVal: attribute value, either from config file or init-attribute according
    to pan-conf precedence rules. A string attribute should be read from this value and not
    directly from 'buf' because if the attribute is found in the 'init-list' a reference
    is returned.
    @param[out] buf: buffer for string/hexbinary attributes. May be NULL if irrelevant,
    always null-teminated - value is truncated
    @param[in] bufLen: maximal written buf len (including the terminator)
    @retval PAN_STATUS_OK if successful
*/
SYSTEM_STATUS PAN_CONF_PreInit_GetAttr(PANMW_ATTR_CODE_t attrCode, PAN_ATTR_VAL *pVal,
				       char* buf, uint32_t bufLen);

#endif /* _PAN_CONF_H_ */

