/*****************************************************************************
*  Copyright (c) 2014       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :Evolution Metadata (EMD)
*  Task/Module Name    :Configuration
*  File Name           :bookmark_cfg.h
*  Author              :ShishiraH
*  Originated          :21-Sep-2014
*
*  Description         :Configurations for PPVR Component.
*
******************************************************************************/
#ifndef BOOKMARK_CFG_H_
#define BOOKMARK_CFG_H_

#include "pvr_cfg.h"

#define DBB_FILE_NAME_LENGTH               (32)
#define BOOKMARK_CONFIG_FILE               PVR_CONFIG_FILE
#define BOOKMARK_DB_GENERAL                "BOOKMARK_GENERAL"

#define BOOKMARK_DB_SCHEMA_VERSION         "SCHEMA_VERSION"
#define BOOKMARK_DB_FILE_NAME              "BOOKMARK_DB_FILE_NAME"

#define BOOKMARK_DB_SETTINGS               "BOOKMARK_DB_SETTINGS"
#define BOOKMARK_DB_STORAGE_FORMAT         "BOOKMARK_DB_STORAGE_FORMAT"
#define BOOKMARK_DB_PARTITION_SIZE         "BOOKMARK_DB_PARTITION_SIZE"

#endif /* BOOKMARK_CFG_H_ */

