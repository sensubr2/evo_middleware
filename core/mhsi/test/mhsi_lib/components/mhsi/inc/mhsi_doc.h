
/* Description of files in the project */

/*!
 *  @defgroup MHSI_API MHSI Application Programming Interface
 *  @brief Classification of APIs and its related structures
 */

/*!
 *  @ingroup MHSI_API
 *  @defgroup mhsi_general_definitions MHSI General Defines, Macros & Structures
 *  @brief MHSI General Defines, Macros & Structures
 */

/*!
 *  @ingroup MHSI_API
 *  @defgroup mhsi_time_defs_n_macros MHSI Time Related Defines and Macros
 *  @brief MHSI Time related Defines and Macros
 */

/*!
 *  @ingroup MHSI_API
 *  @defgroup mhsi_status_codes MHSI API Status Codes
 *  @brief MHSI API Error status codes.
 */

/*!
 *  @ingroup MHSI_API
 *  @defgroup mhsi_generic_api_functionality MHSI Generic API functionality
 *  @brief MHSI Generic API functionality to retrieve event information.
 */

/*!
 *  @ingroup MHSI_API
 *  @defgroup mhsi_legacy_api_functionality  MHSI Legacy API functionality
 *  @brief MHSI Legacy API functionality to retrieve event information.
 */

/*!
 *  @ingroup MHSI_API
 *  @defgroup mhsi_retrieve_group_info_legacy MHSI Legacy Group API functionality
 *  @brief MHSI Legacy Group API functionality to retrieve event information.
 */

/*!
 *  @ingroup MHSI_API
 *  @defgroup mhsi_search_functionality MHSI Search Functionality
 *  @brief MHSI Search related functionality.
 */

/*!
 *  @ingroup MHSI_API
 *  @defgroup mhsi_schedule_info_listener MHSI Schedule Info Listener
 *  @brief MHSI schedule info listener.
 */

/*!
 *  @ingroup MHSI_API
 *  @defgroup mhsi_get_schedule_depth MHSI Get Schedule Depth
 *  @brief MHSI Schedule Depth related functionality.
 */

/*!
 *  @ingroup MHSI_API
 *  @defgroup mhsi_service_lineup_functionality MHSI Service Lineup Functionality
 *  @brief MHSI Service Lineup functionality.
 */

/*!
 *  @ingroup MHSI_API
 *  @defgroup mhsi_unused_defs_types MHSI Potentially Unused Definitions
 *  @brief MHSI Potentially unused defines and typedefs.
 */

/*!
 *  @ingroup MHSI_API
 *  @defgroup mhsi_control_functionality MHSI Control Functions
 *  @brief MHSI Control Functions.
 */

/******************************************************************************/
/******************Hight Level ComponentSequences******************************/
/******************************************************************************/

/**
    \defgroup comp_arch MHSI Component Interaction
    \image html ./Images/cc/mhsi_comp_arch.png Component Interaction
*/

/**
    \defgroup state_diagram MHSI State Diagram
    \image html ./Images/cc/mhsi_state_diagram.png MHSI State Diagram
*/


/******************************************************************************/
/******************Content Controller Sequences********************************/
/******************************************************************************/
/**
    \defgroup cc_sequences Content Controller Sequences

    This module list the sequence diagram of various scenarios
*/

/**
    \ingroup cc_sequences
    \defgroup mhsi_cc_runlevel_request MHSI RunLevel Request
    \image html ./Images/cc/mhsi_runlevel_request.png MHSI RunLevel Request
*/

/**
    \ingroup cc_sequences
    \defgroup api_init MHSI Init
    \image html ./Images/cc/mhsi_api_init.png MHSI Init
*/

/**
    \ingroup cc_sequences
    \defgroup mhsi_cc_start MHSI Start
    \image html ./Images/cc/mhsi_cc_start.png MHSI Start
*/

/**
    \ingroup cc_sequences
    \defgroup mhsi_cc_stop MHSI Stop
    \image html ./Images/cc/mhsi_cc_stop.png MHSI Stop
*/

/**
    \ingroup cc_sequences
    \defgroup mhsi_cc_suspend MHSI Suspend
    \image html ./Images/cc/mhsi_cc_suspend.png MHSI Suspend
*/

/**
    \ingroup cc_sequences
    \defgroup mhsi_cc_resume MHSI Resume
    \image html ./Images/cc/mhsi_cc_resume.png MHSI Resume
*/

/**
    \ingroup cc_sequences
    \defgroup si_lang_change MHSI Language change
    \image html ./Images/cc/mhsi_cc_si_lang_change.png MHSI Language change
*/

/**
    \ingroup cc_sequences
    \defgroup assign_connection MHSI Assign Connection
    \image html ./Images/cc/mhsi_cc_assign_connection.png MHSI Assign Connection
*/

/**
    \ingroup cc_sequences
    \defgroup handle_collection MHSI Handle Collection
    \image html ./Images/cc/mhsi_cc_handle_collection.png MHSI Handle Collection
*/

/**
    \ingroup cc_sequences
    \defgroup handle_collection_timeout MHSI Handle Collection Time out
    \image html ./Images/cc/mhsi_cc_handle_collection_timedout.png MHSI Colletion Timed Out
*/

/**
    \ingroup cc_sequences
    \defgroup monitor_data MHSI Handle Updation
    \image html ./Images/cc/mhsi_cc_monitor_data.png MHSI Handle Updation
*/

/******************************************************************************/
/********************Query Controller Sequences********************************/
/******************************************************************************/
/**
    \defgroup query_controller Query Controller Sequences

    This group lists the sequence diagrams showing various types of event
    extraction
*/

/**
    \ingroup query_controller
    \defgroup event_extraction_sequences Event Extraction Sequences
    This page list the various sequence diagram showing different kinds
    of event extraction.
*/

/**
    \ingroup event_extraction_sequences
    \defgroup event_by_date_time Extract Event By Date & Time
    \image html ./Images/qc/event_by_date_time.png Extract Event By Date Time Sequence
*/

/**
    \ingroup event_extraction_sequences
    \defgroup event_by_id Extract Event Information for the given Event ID & Service Reference
    \image html ./Images/qc/event_by_identifier.png Extract Event By Event Identifier
*/

/**
    \ingroup event_extraction_sequences
    \defgroup event_content_id Extract Content Identifier for the given Event ID & Service Reference
    \image html ./Images/qc/content_identifier.png Extract Content Identifier
*/

/**
    \ingroup event_extraction_sequences
    \defgroup extract_price_info Extract Price Information for the given event.
    \image html ./Images/qc/extract_price_info.png Extract Price Information for the given event.
*/

/**
    \ingroup event_extraction_sequences
    \defgroup extract_rec_replay Extract Record Replay information for the given event.
    \image html ./Images/qc/extract_rec_replay.png Extract Record Replay information for the given event.
*/

/******************************************************************************/
/******************************Search Sequences********************************/
/******************************************************************************/
/**
    \ingroup query_controller
    \defgroup search_sequences Search Scenario Sequences
    This Module list the sequences of various Search Scenarios
*/

/**
    \ingroup search_sequences
    \defgroup start_search_on_text Sequence Diagram Showing Search based on Text.
    \image html ./Images/qc/start_search_on_text.png Sequence Diagram Showing Search based on Text.
*/

/**
    \ingroup search_sequences
    \defgroup start_search_on_ucr Sequence Diagram Showing Search based on UCR.
    \image html ./Images/qc/start_search_on_ucr.png Sequence Diagram Showing Search based on UCR.
*/

/**
    \ingroup search_sequences
    \defgroup stop_search Sequence Showing Search Stop
    \image html ./Images/qc/stop_search.png Sequence Diagram Showing Search Stop
*/

/**
    \ingroup search_sequences
    \defgroup get_search_results Sequence Showing Retreiving Search Results
    \image html ./Images/qc/search_get_results.png Sequence Diagram Showing Retreiving Search Results
*/

/******************************************************************************/
/*******************************Group Sequences********************************/
/******************************************************************************/
/**
    \ingroup query_controller
    \defgroup group_sequences GROUP Scenario Sequences
    This Module list the sequences of various Scenarios for Group info extraction.
*/

/**
    \ingroup group_sequences
    \defgroup extract_events_for_gid Sequence Showing Event extraction for given GroupID.
    \image html ./Images/qc/extract_events_for_gid.png Sequence Showing Event extraction for given GroupID.
*/

/**
    \ingroup group_sequences
    \defgroup extract_crid_info_for_event Sequence Showing CRID extraction for a given event.
    \image html ./Images/qc/extract_crid_info_for_event.png Sequence Showing CRID extraction for a given event.
*/

/**
    \ingroup group_sequences
    \defgroup extract_events_for_gid_upid Sequence Showing Event extraction for given GroupID & UPID.
    \image html ./Images/qc/extract_events_for_gid_upid.png Sequence Showing Event extraction for given GroupID & UPID.
*/

/**
    \ingroup group_sequences
    \defgroup extract_gid_for_grp_type Sequence Showing GID extraction for given group type.
    \image html ./Images/qc/extract_gid_for_grp_type.png Sequence Showing GID extraction for given group type.
*/

/**
    \ingroup group_sequences
    \defgroup extract_group_metadata Sequence Showing Group Metadata extraction for given event.
    \image html ./Images/qc/extract_group_metadata.png Showing Group Metadata extraction for given event.
*/


