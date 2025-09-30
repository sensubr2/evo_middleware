/*
 * Copyright (c) NDS Limited 2013
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

/**
 * @if STANDALONE_ICD
 * @mainpage UPnP Media Server (UMS)
 *
 * The purpose of the UMS component is to provide UPnP CDS and SRS services and
 * an implementation that is common to all NDS Middlewares e.g. Fusion and Evolution.
 * The UMS component is therefore a framework component in that it encapsulates
 * the generic, common functionality that is needed to provide CDS and SRS services,
 * but can be customised for a particular application by registering callbacks.
 * For example, the CDS service could be used to export EPG information, recorded
 * event information or information on the contents of a file system.
 *
 * UMS can be built to support CDS only, SRS only or CDS and SRS.
 *
 * @par Main Supported Interfaces
 *
 * - @ref UMS_API
 * - @ref UMS_CDS
 * - @ref UMS_SRS
 *
 * @if PRIVATE_API
 * Private interfaces
 * - @ref UMS_INTERNAL
 * @endif
 * @endif
 */

/** @defgroup UMS_API UMS Interface
 *
 * UMS provides the following facilities
 *
 * - A Content Directory Service (CDS) that allows a CDS client to browse
 * content on the server and to obtain detailed information about individual
 * content objects.
 *
 * - A Scheduled Recording Service (SRS) that allows a SRS client to schedule
 * the recording of content.
 *
 * @section Configuration
 *
 * The UMS component can be configured through the file @c ums.cfg (or via the
 * API UMS_Init()). It has the following sections:
 *
 * @li @c MEMORY_CONFIGURATION
 * @li @c SYSTEMUTIL_THREAD
 * @li @c UMS_COMMON
 * @li @c CDS_SERVER
 * @li @c SRS_SERVER
 *
 * Each section may contain multiple settings. Each setting may either
 * be a boolean, integer or string. An integer should be set to a
 * plain decimal, or hexadecimal number (0x prefixed). Strings must be
 * enclosed in double quotes.
 *
 * @subsection MEMORY_CONFIGURATION
 *
 * This section configures how much dynamic memory is reserved by
 * UMS. UMS nominally has two memory pools - the server and system memory pools.
 *
 * The server memory pool is the main pool used by the UMS server. All
 * dynamic memory directly requested by any of the UMS UPNP services
 * will be allocated from this pool.
 *
 * The system memory pool is used to allocate memory on behalf of
 * SYSTEMUTIL. This will typically be used for threads, semaphores,
 * doubly linked lists and the like. Note that the stacks for threads are
 * allocated out of this memory pool.
 *
 * @li @c POOL_NAME - identifier assigned to the UMS server dynamic
 * memory pool. [string]
 *
 * @li @c POOL_SIZE - number of bytes to reserve for the UMS server
 * dynamic memory pool. [integer]
 *
 * @li @c SYS_POOL_NAME - identifier assigned to the UMS system
 * dynamic memory pool (used by SYSTEMUTIL). [string]
 *
 * @li @c SYS_POOL_SIZE - number of bytes assigned to the UMS system
 * dynamic memory pool (used by SYSTEMUTIL). [integer]
 *
 * @subsection SYSTEMUTIL_THREAD
 *
 * There are two UMS threads:
 *
 * @li CDS server thread.
 *
 * @li @c CDS_PRIO - CDS thread priority [integer]
 * @li @c CDS_STACKSIZE - CDS thread stack size [integer]
 *
 * @li SRS server thread.
 *
 * @li @c SRS_PRIO - SRS thread priority [integer]
 * @li @c SRS_STACKSIZE - SRS thread stack size [integer]
 *
 * @subsection UMS_COMMON
 *
 * Contains common configuration options for UMS.
 *
 * @li @c PROPRIETARY_UPNP_NS - NDS proprietary name space. [string]
 *
 * @li @c PROPRIETARY_ICANN_DOMAIN - Name for NDS proprietary domain. [string]
 *
 * @li @c RESPONSE_XML_PARSE_BUFF_SIZE - Size of the XML response parse
 *                                       buffer in bytes [integer]
 *
 * @subsection CDS_SERVER
 *
 * Contains configuration options for the CDS server.
 *
 * @li @c SERVICE_NAME - CDS service name (e.g. ContentDirectory) [string]
 *
 * @li @c SERVICE_URI_DOMAIN - CDS service URI domain [string]
 *
 * @li @c ST_VAR_PERIOD_MS - CDS Server state variable update period.
 * [integer]
 *
 * @li @c MAX_CONC_ASYNC_ACTION_REQ - Maximum concurrent unserviced
 * asynchronous action requests. [integer]
 *
 * @li @c MAX_RETURNED_ITEMS - Maximum returned items in CDS response. [integer]
 *
 * @li @c MAX_OBJ_UPDATES_PER_REQ - Maximum number of updates to an object per request. [integer]
 *
 * @li @c MAX_ACTION_ATTEMPTS - Maximum number of attempts for a Browse or for a
 * Search, if update(s) occur when in progress.
 *
 * @li @c UPDATE_DATA_MAX_UPDATES - X_NDS_UpdateDataAvailable - Maximum number
 * of cached UpdateData results for the CDS server. [integer]
 *
 * @li @c UPDATE_DATA_MAX_UPDATE_SIZE - X_NDS_UpdateDataAvailable - CDS server
 * UpdateData size limit per update in bytes. [integer]
 *
 * @li @c ADD_SEARCHABLE_PROP - Whether to add \@searchable property to containers.
 *
 * @li @c ADD_CHILD_COUNT_PROP - Whether to add \@childCount property to containers.
 *
 * @subsection SRS_SERVER
 *
 * Contains configuration options for the SRS server.
 *
 * @li @c SERVICE_NAME - SRS service name (e.g. ScheduledRecording) [string]
 *
 * @li @c SERVICE_URI_DOMAIN - SRS service URI domain [string]
 *
 * @li @c MAX_RETURNED_ITEMS - The maximum number of items returned in a
 * SRS browse response. [integer]
 *
 * @li @c MAX_CONC_ASYNC_ACTION_REQ - Maximum concurrent unserviced
 * asynchronous action requests [integer]
 *
 * @li @c MAX_ACTION_ATTEMPTS - Maximum number of attempts for a Browse or for a
 * Get, if update(s) occur when in progress. [integer]
 *
 * @li @c ACTION_RETRY_INTERVAL - Time in mS between Browse/Get retries. [integer]
 *
 * @li @c ST_VAR_PERIOD_MS - SRS Server vendor state variable update period.
 * [integer]
 *
 * @section Usage
 *
 * Before any calls are made to any of UMS's interfaces, UMS must be initialised.
 * This will cause UMS to read UMS's configuration file and perform component
 * initialisation e.g. creation of memory pools.
 *
 * @code

 SYSTEM_STATUS status;

 ...

 status = UMS_Init();
 if (!SYSTEM_STATUS_IS_OK(status))
 {
     // Error
 }
 ...
 @endcode
 *
 *
 * The UMS interfaces that are to be used e.g. CDS can then be initialised.
 *
 * Similarly when shutting down UMS all other UMS interfaces must be terminated
 * first before terminating the component interface.
 *
 * @code

 SYSTEM_STATUS status;

 ...

 status = UMS_Term();
 if (!SYSTEM_STATUS_IS_OK(status))
 {
     // Error
 }
 ...
 @endcode
 */

/** @addtogroup UMS_API
 * @{
 */

#ifndef UMS_H_
#define UMS_H_

#include <stdbool.h>

#include "system_common.h"
#include "ums_if_id.h"
#include "ums_common.h"



#ifdef __cplusplus
extern "C" {
#endif


/** @brief Maximum string length supported for UMS configuration */
#define UMS_CFG_MAX_STRING_LEN 64

/*******************************************************************************
 *
 * For details of the individual configuration parameters below please see the
 * description above for the UMS configuration file.
 *
 ******************************************************************************/

/** @brief Memory configuration */
struct UMS_MemConfig
{
    char pool_name[UMS_CFG_MAX_STRING_LEN];
    uint32_t pool_size;
};

/** @brief CDS server configuration options */
struct UMS_CdsOptionsConfig
{
    /** CDS service name (e.g. ContentDirectory) */
    uint8_t service_name[UMS_CFG_MAX_STRING_LEN];
    /** CDS service URI domain */
    uint8_t service_uri_domain[UMS_CFG_MAX_STRING_LEN];
    /** CDS Server state variable update period in milliseconds */
    uint32_t st_var_period_ms;
    /** Maximum concurrent unserviced asynchronous action requests */
    uint32_t max_conc_async_req;
    /** Maximum returned items in CDS response */
    uint32_t max_returned_items;
    /** Maximum number of updates to an object per request */
    uint32_t max_obj_updates;
    /** Maximum number of attempts for Browse/Search if updates occur when in progress */
    uint32_t max_action_attempts;
    /** X_NDS_UpdateDataAvailable - Maximum number of cached UpdateData results
        for the CDS server */
    uint32_t max_ud_doc_updates;
    /** X_NDS_UpdateDataAvailable - CDS server UpdateData size limit per update in bytes */
    uint32_t max_ud_doc_update_size;
    /** Whether to add \@searchable property to containers */
    bool add_searchable_prop;
    /** Whether to add \@childCount property to containers */
    bool add_child_count_prop;
};

/** @brief SRS server configuration options */
struct UMS_SrsOptionsConfig
{
    /** SRS service name (e.g. ScheduledRecording) */
    uint8_t service_name[UMS_CFG_MAX_STRING_LEN];
    /** SRS service URI domain */
    uint8_t service_uri_domain[UMS_CFG_MAX_STRING_LEN];
    /** Maximum concurrent unserviced asynchronous action requests */
    uint32_t max_conc_async_req;
    /** Maximum returned items in SRS browse response */
    uint32_t max_returned_items;
    /** Maximum action attempts */
    uint32_t max_action_attempts;
    /** Action retry interval */
    uint32_t action_retry_interval;
    /** vendor state variable update period */
    uint32_t st_var_period_ms;
    /** flag to state whether conflicts are enabled */
    bool enable_srs_confilcts;
};

/** @brief UMS common configuration parameters */
struct UMS_CommonConfig
{
    /** NDS proprietary name space */
    uint8_t proprietary_ns[UMS_CFG_MAX_STRING_LEN];
    /** Name for NDS proprietary domain */
    uint8_t proprietary_domain[UMS_CFG_MAX_STRING_LEN];
    /** Response XML parse buffer size */
    uint32_t resp_xml_parse_buffer_size;
    /** Whether to format locators in their Public URI form. */
    bool use_locator_type_uri;
};

/** UMS configuration parameters */
struct UMS_Configuration
{
    /** UMS memory configuration */
    struct UMS_MemConfig ums_mem;
    /** System memory configuration */
    struct UMS_MemConfig sys_mem;
    /** CDS Update Data memory configuration */
    struct UMS_MemConfig ud_mem;
    /** UMS common configuration */
    struct UMS_CommonConfig common_options;
    /** CDS configuration */
    struct UMS_CdsOptionsConfig cds_options;
    /** SRS configuration */
    struct UMS_SrsOptionsConfig srs_options;
};


/** @brief Initialises the UMS component.
 *  @param[in] ums_config - UMS configuration data.
 *  @retval #UMS_STATUS_OK
 *  @retval #UMS_STATUS_FAILED
 *
 *  By default, UMS reads its configuration from the UMS configuration file.
 *  However, for some projects where UMS is built as a library or as part of
 *  another component, that component may have a single config file and so the
 *  UMS configuration must be passed into UMS using this API.
 *
 *  If the configuration is to be read from the UMS config file then \p ums_config
 *  should be set to NULL.
 *  If the configuration is to be supplied by the caller then \p ums_config
 *  should be set to point to that config.
 *  @note UMS does not validate the configuration passed in.
 */
SYSTEM_STATUS UMS_Init(const struct UMS_Configuration *ums_config);

/** @brief Terminates the UMS component.
 *  @retval #UMS_STATUS_OK
 *  @retval #UMS_STATUS_FAILED
 */
SYSTEM_STATUS UMS_Term(void);

/** Returns the component version string.
 *
 * Retrieves the standard component's version string, whose length
 * cannot exceed COMPONENT_MAX_VERSION_STRING_LENGTH.
 *
 * @param[out] staticVersionString - NULL terminated version string.
 *
 * @retval #UMS_STATUS_OK in all cases.
 */
SYSTEM_STATUS UMS_GetVersionString(char *staticVersionString);


#ifdef __cplusplus
}
#endif

/** @} */

#endif /* UMS_H_ */
