/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <stdint.h>
#include "sysinit_common.h"
#include "system_common.h"

typedef         SYSTEM_STATUS (*fpGetComponentVersion) (char *pStaticVersionString);

typedef struct ComponentStruct_Tag
{
	uint8_t        *componentName;	/*!< @brief Name of the component to which the following initialisation function is related. This name must exist in the component start up config file. This field shall consist of a null terminated byte array. This text shall not exceed #MAX_COMPONENT_NAME_SIZE bytes. */
	fpGetComponentVersion versionStringFunctions;	/*!< @brief Function to retrieve component version. */
	SYSINIT_RequestRunLevelChange initFunctions;	/*!< @brief The initialisation function of the component described above. */
} ComponentStruct;
