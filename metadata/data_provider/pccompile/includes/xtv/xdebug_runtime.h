/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Public Runtime API for XDebug

  \*****************************************************************************/

#ifndef _RUNTIME_H_
#define _RUNTIME_H_

/*****************************************************************************\
  \Include files
  \*****************************************************************************/
/* system include files */

/* project include files */
#include "xtvtypes.h"

#ifdef __cplusplus
extern          "C" {
#endif											 /* __cplusplus */

    /*****************************************************************************\
      \Definitions
      \*****************************************************************************/

    /* Various statues the RUNTIME module can return. Not all are relevant to each component */
    typedef enum _RUNTIME_CONFIG {
	E_RUNTIME_CONFIG_ON = 1, /* Requested feature is on */
	E_RUNTIME_CONFIG_OFF,												 /* Requested feature is off */
	E_RUNTIME_CONFIG_LAB,												 /* Lab Mode */
	E_RUNTIME_CONFIG_FLD,												 /* Field Mode */
	E_RUNTIME_CONFIG_NON,												 /* Non Debug Mode */
	E_RUNTIME_CONFIG_NA													 /* Unknown / Not Applicable */
    } RUNTIME_CONFIG;

    /* Known FIXED states (first OSD Menu) */
    typedef enum {
	DEFAULT_TRACE_E = 0,
	NO_COMP_TRACE_E = 1,
	SET_ONLY_PSC_TRACE_E = 2,
	POST_MORTEM_E = 3,
	SHORT_POST_MORTEM_E = 4,
	SMART_POST_MORTEM_E = 5,
	DIRECT_TO_UART_E = 6,
	ABORT_DISABLED_E = 7,
	DISABLE_ERRORS_E = 8,
	SHOW_LOST_MSGS_GAP_E = 9,
	ENABLE_RB_4MIN_E = 10,
	ENABLE_SERIAL_PRINTS_E = 11,
	STB_ABORT_HAPPEN_E = 31											 /* Internal use only */
    } _FIXED_TRACE;

    /* Callback to be called upon registration of a new component */

    typedef void    (*XDEBUG_NEW_REGISTRATION_CALLBACK) (const char *comp_name, XUCHAR comp_id);
    /*===========================================================================*/
    XSTATUS         XDEBUG_SetNewRegistrationCallback(XDEBUG_NEW_REGISTRATION_CALLBACK func, XBOOL set);
    /*!<
      \Description: Register for a callback upon component registration
      \Parameters:
      func - function to call
      set - XTRUE to set, XFALSE to unset
      \Returns: XSTATUS_OK
      \*===========================================================================*/

    /* Functions to identify components */

    /*===========================================================================*/
    XSTATUS         RUNTIME_GetNumComps(int *num);
    /*!<
      \Description: Get the status of known components. If, due to legacy support, some numbers are pre-allocated, this will indicate the highest number (components are numbered [0,num))
      \Parameters:
      num - number of components
      \Returns: XSTATUS_OK
      \*===========================================================================*/

    /*===========================================================================*/
    XSTATUS         RUNTIME_GetCompName(XUCHAR comp_id, char **c_name);
    /*!<
      \Description: Get the name given an ID
      \Parameters:
      comp_id - the index of the component
      c_name   - pointer to a string (**) that will be updated to point to a static string stored in XDebug (this will be no longer than 4 bytes + '\0' (5 bytes total))
      \Returns: XSTATUS_OK
      \*===========================================================================*/

    /*===========================================================================*/
    XSTATUS         RUNTIME_GetCompId(const char *comp_name, XUCHAR * comp_id);
    /*!<
      \Description: Get the ID given a name
      \Parameters:
      comp_name - the name of the component
      comp_id - pointer to the variable to store the ID
      \Returns: XSTATUS_OK if found, XSTATUS_ERROR if not found;
      \*===========================================================================*/

    /* Functions to customize debug output */

    /*===========================================================================*/
    XSTATUS         RUNTIME_ResetDefaults(XBOOL force, XUCHAR comp_id);
    /*!<
      \Description: Set all values to their defaults. Called on Cold Boot.
      \Parameters:
      force - Reset components that are already configured?
      comp_id - If force is XFALSE, which component should be reset? (force == XTRUE always resets everything)
      \Returns: XSTATUS_OK
      \*===========================================================================*/

    /*===========================================================================*/
    XSTATUS         RUNTIME_GetCompStatus(XUCHAR comp_id, RUNTIME_CONFIG * status);
    /*!<
      \Description: Get the status of the debug (enabled / disabled) from the specified component
      \Parameters:
      comp_id - the component to be checked
      status - the status (ON/OFF)
      \Returns: XSTATUS_OK
      \*===========================================================================*/

    /*===========================================================================*/
    XSTATUS         RUNTIME_SetCompStatus(XUCHAR comp_id, RUNTIME_CONFIG status);
    /*!<
      \Description: Set the status of the debug from the specified component
      \Parameters:
      comp_id - the component to be checked
      status - Either ON or OFF
      \Returns: XSTATUS_OK
      \*===========================================================================*/

    /*===========================================================================*/
    XSTATUS         RUNTIME_GetCompLevel(XUCHAR comp_id, XUCHAR level, RUNTIME_CONFIG * status);
    /*!<
      \Description: Get the state of a level for a component
      \Parameters:
      comp_id - Component
      level - Level
      status - Either ON or OFF
      \Returns: XSTATUS_OK
      \*===========================================================================*/

    /*===========================================================================*/
    XSTATUS         RUNTIME_SetCompLevel(XUCHAR comp_id, XUCHAR level, RUNTIME_CONFIG status);
    /*!<
      \Description: Get the state of a level for a component
      \Parameters:
      comp_id - Component
      level - Level
      status - Either ON or OFF
      \Returns: XSTATUS_OK
      \*===========================================================================*/

    /*===========================================================================*/
    XSTATUS         RUNTIME_GetCompLevels(XUCHAR comp_id, XULONG * bitmask, XBOOL * enabled);
    /*!<
      \Description: Get the state of all the levels for a component as a bitmask
      \Parameters: comp_id - Component
      bitmask - bitmask of all levels
      enabled - Is the component enabled?
      \Returns: XSTATUS_OK
      \*===========================================================================*/

    /*===========================================================================*/
	char * RUNTIME_GetCompLevelsStr(XUCHAR comp_id, char * str, int len);
    /*!<
      \Description: Get the state of all the levels for a component as a string
      \Parameters: comp_id - Component
      str - string
      len - length of the string. Should be 19 (FEWC... E) 16 for levels + plus space + E/D + \0
      \Returns: XSTATUS_OK
      \*===========================================================================*/

    /*===========================================================================*/
	char * RUNTIME_GetCompLevelsStr(XUCHAR comp_id, char * str, int len);
    /*!<
      \Description: Get the state of all the levels for a component as a string
      \Parameters: comp_id - Component
      str - string
      len - length of the string. Should be 19 (FEWC... E) 16 for levels + plus space + E/D + \0
      \Returns: XSTATUS_OK
      \*===========================================================================*/

    /*===========================================================================*/
	char * RUNTIME_GetCompLevelsStr(XUCHAR comp_id, char * str, int len);
    /*!<
      \Description: Get the state of all the levels for a component as a string
      \Parameters: comp_id - Component
      str - string
      len - length of the string. Should be 19 (FEWC... E) 16 for levels + plus space + E/D + \0
      \Returns: XSTATUS_OK
      \*===========================================================================*/

    /*===========================================================================*/
    XSTATUS         RUNTIME_SetCompLevels(XUCHAR comp_id, XULONG levels);
    /*!<
      \Description: Set the levels for a component by bitmask
      \Parameters:
      comp_id - Component
      bitmask - bitmask of all levels
      \Returns: XSTATUS_OK
      \*===========================================================================*/

    /*===========================================================================*/
    XSTATUS         RUNTIME_SetLowestCompLevel(XUCHAR comp_id, XULONG level);
    /*!<
      \Description: Set all levels above "level" (inclusive) to be ON for the specified component. All other levels will be set to OFF
      \Parameters:
      comp_id - the component to be checked
      level - desired level
      \Returns: XSTATUS_OK
      \*===========================================================================*/

    /*===========================================================================*/
    XSTATUS         RUNTIME_GetFixedStatus(XUCHAR flag, RUNTIME_CONFIG * status);
    /*!<
      \Description: Get the status of the specified Fixed flag
      \Parameters:
      level - the flag to be checked (element in _FIXED_TRACE)
      status - the status (ON/OFF)
      \Returns: XSTATUS_OK
      \*===========================================================================*/

    /*===========================================================================*/
    XSTATUS         RUNTIME_SetFixedStatus(XUCHAR flag, RUNTIME_CONFIG status);
    /*!<
      \Description: Set the status of the specified Fixed flag
      \Parameters:
      level - the flag to be checked (element in _FIXED_TRACE)
      status - the status (ON/OFF)
      \Returns: XSTATUS_OK
      \*===========================================================================*/

    /* This function is used by the OSD Menu, but is probably not meaningful for direct use */
    /*===========================================================================*/
    XSTATUS         RUNTIME_SetAllCompStatus(RUNTIME_CONFIG status);
    /*!<
      \Description: Set the status of all components
      \Parameters:
      status - the status (ON/OFF)
      \Returns: XSTATUS_OK
      \*===========================================================================*/

    /* This function is used by the OSD Menu, but is probably not meaningful for direct use */
    /*===========================================================================*/
    XSTATUS         RUNTIME_GetAllCompLevel(XUCHAR level, RUNTIME_CONFIG * status);
    /*!<
      \Description: Indicate whether all components are on or off for this level
      \Parameters:
      level - the flag to be checked
      status - the status (ON/OFF)
      \Returns: XSTATUS_OK
      \*===========================================================================*/

    /* This function is used by the OSD Menu, but is probably not meaningful for direct use */
    /*===========================================================================*/
    XSTATUS         RUNTIME_SetAllCompLevel(XUCHAR comp_id, RUNTIME_CONFIG status);
    /*!<
      \Description: Set the status of the specified Level flag
      \Parameters:
      level - the flag to be checked
      status - the status (ON/OFF)
      \Returns: XSTATUS_OK
      \*===========================================================================*/

    /* This function is used by the OSD Menu, but is probably not meaningful for direct use */
    /*===========================================================================*/
    XSTATUS         RUNTIME_GetCompCompiledLevel(XUCHAR comp_id, RUNTIME_CONFIG * status);
    /*!<
      \Description: Get the compiled level of the specified component
      \Parameters:
      comp_id - the component to be checked
      status - the status (LAB/FLD/NON/NA)
      \Returns: XSTATUS_OK
      \*===========================================================================*/

    /* This function is used by the OSD Menu, but is probably not meaningful for direct use */
    /*===========================================================================*/
    XSTATUS         RUNTIME_GetLowestCompLevel(XUCHAR comp_id, XUCHAR * level);
    /*!<
      \Description: Get the lowest level set for which all subsequent levels are set 
      \Parameters:
      comp_id - the component to be checked
      level - desired level
      \Returns: XSTATUS_OK
      \*===========================================================================*/


#ifdef XDEBUG_CONFIG_NETWORKING
    /*===========================================================================*/
    XSTATUS RUNTIME_SetIPTarget(char *target_ip, int udp_port, int tcp_port);
    /*!<
      \Description: Sets the IP targets for debug streaming / TFTP transfer
      \Parameters:
      target_ip - String for the target IP (NULL or "" to leave unchanged)
      udp_port  - Port for UDP debug (0 to leave unchanged)
      tcp_port  - Port for TCP debug (0 to leave unchanged)
      \Returns: XSTATUS_OK / XSTATUS_ERROR
      \*===========================================================================*/
#endif


    /*===========================================================================*/
    XSTATUS RUNTIME_TriggerSwitchD2D(void);
    XSTATUS RUNTIME_TriggerSwitchD2S(void);
    /*!<
      \Description: Requests a switch to the indicated mode. Note that the actual switch is done asyncronously.
      \Parameters:
      \Returns: XSTATUS_OK - switch triggered
      XSTATUS_IN_USE - the requested mode is already in use
      XSTATUS_NOT_AVAILABLE - the requested mode is not available in this build
      XSTATUS_ERROR  - other errors
      \*===========================================================================*/

    /* Deprecated functions: DO NOT USE */
    XSTATUS         RUNTIME_SetCompLevelsByName(const char *comp_name, XULONG levels);
    PUBFUNC XULONG  XDEBUG_Checksum(XBOOL set);
    PUBFUNC void RUNTIME_CheckIPMenu(void);
    /*Checksum for Run time configuration - used to identify corruption in the PM area after a reboot */
    /* Compute a checksum of the flags */
#define XDEBUG_SET_CKSUM		(void) XDEBUG_Checksum(XTRUE)

    /* Check the checksum */
#define XDEBUG_CKSUM_FAILED		(XDEBUG_Memory_Flags[XDEBUG_CKSUM_USER_POS] != XDEBUG_Checksum(XFALSE))

#ifdef __cplusplus
}
#endif											 /* __cplusplus */
#endif											 /* _RUNTIME_H_ */
