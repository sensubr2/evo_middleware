#ifndef HFL_CONFIGURE_H
#define HFL_CONFIGURE_H
/**
 * @file HFL_Configure.h
 * @brief Custom configurations for the Harmonizer Framework.
 * @par Copyright Notice:
 * Harmonizer Framework
 * (c) NDS 2006
 * 
 * 
 */

/*  --------------------------------------------------------------------------------------------------------------------
 *  Headers.
 * ---------------------------------------------------------------------------------------------------------------------
 */


/*  --------------------------------------------------------------------------------------------------------------------
 *  Published-scope manifest constants.
 * ---------------------------------------------------------------------------------------------------------------------
 */
/**
 * Global constants.
 */
#ifndef HFL_MAX_ACTION_GROUP_SIZE
	#define HFL_MAX_ACTION_GROUP_SIZE		          50
#endif


#ifndef HFL_MAX_TABLE_PATH_NAME_LENGTH
	#define HFL_MAX_TABLE_PATH_NAME_LENGTH            1000
#endif

/**
 * Definition of maximum actions that can register with the HFL.
 */
#ifndef HFL_MAX_ACTION_COUNT
	#define HFL_MAX_ACTION_COUNT                      2048
#endif

/**
 * Definition of buffer size used by debug manager to store debug before sending to observers.
 */
#ifndef HFL_DEBUGMGR_DEBUG_BUFFER_SIZE
	#define HFL_DEBUGMGR_DEBUG_BUFFER_SIZE            (1024*500)   /* 500Kb */
#endif

/**
 * Max number of modules supported by the DebugMgr.
 */
#ifndef HFL_DEBUG_MAX_MODULES
    #define HFL_DEBUG_MAX_MODULES                     150
#endif

/**
 * Definition of maximum number of threads that can simultaneous run during test executions.
 */
#ifndef  HFL_MAX_AUTOMATION_TEST_THREADS
    #define HFL_MAX_AUTOMATION_TEST_THREADS           6
#endif

/**
 * Definition of maximum number of test step functions that can register with the HFL.
 */
#ifndef HFL_MAX_REGISTERED_TEST_STEP_FUNCTIONS
	#define HFL_MAX_REGISTERED_TEST_STEP_FUNCTIONS    5000
#endif

/**
 * Definition of maximum number of test tables that can be loaded in the HFL.
 */
#ifndef HFL_MAX_LOADED_TEST_TABLES
	#define HFL_MAX_LOADED_TEST_TABLES          5000
#endif

/**
 * Definition of maximum number of constraints that are associated with all test tables in the HFL.
 */
#ifndef HFL_MAX_TEST_TABLES_CONSTRAINTS
	#define HFL_MAX_TEST_TABLES_CONSTRAINTS     10000
#endif


/* Definition of maximum number of existing databases- (DataMgr Flat & SQL Engines) */
#ifndef HFL_DATAMGR_MAX_GLOBAL_DB
    #define  HFL_DATAMGR_MAX_GLOBAL_DB          20
#endif

/* Definition of maximum number of connection to databases- (DataMgr Flat & SQL Engines) */
#ifndef  HFL_DATAMGR_MAX_OPENED_GLOBAL_DB
    #define  HFL_DATAMGR_MAX_OPENED_GLOBAL_DB   20
#endif

/**
 * Definition of maximum number of existing databases-(DataMgr Flat Engine).
 */
#ifndef  HFL_DATAMGR_MAX_EXISTING_DB
    #define  HFL_DATAMGR_MAX_EXISTING_DB        20
#endif

/**
 * Definition of maximum number of connection to databases-(DataMgr Flat Engine).
 */
#ifndef  HFL_DATAMGR_MAX_OPENED_DB
    #define  HFL_DATAMGR_MAX_OPENED_DB          20
#endif

/**
 * Definition of maximum number of table types per database-(DataMgr Flat Engine).
 */
#ifndef  HFL_DATAMGR_MAX_TABLE_TYPES
    #define  HFL_DATAMGR_MAX_TABLE_TYPES        50
#endif

/**
 * Definition of maximum number of existing table per database-(DataMgr Flat Engine).
 */
#ifndef  HFL_DATAMGR_MAX_TABLES
    #define  HFL_DATAMGR_MAX_TABLES             1000
#endif

/**
 * Definition of maximum number of connection to table per database-(DataMgr Flat Engine).
 */ 
#ifndef HFL_DATAMGR_MAX_OPENED_TABLES
    #define  HFL_DATAMGR_MAX_OPENED_TABLES      50
#endif

/**
 * Definition of maximum number of connection to databases-(DataMgr SQL Engine).
 */
#ifndef HFL_DATAMGR_MAX_SQL_OPENED_DB
    #define  HFL_DATAMGR_MAX_SQL_OPENED_DB       20
#endif

 /**
 * Definition of maximum number of connection to table per database-(DataMgr SQL Engine).
 */
#ifndef HFL_DATAMGR_MAX_SQL_OPENED_TABLES
    #define  HFL_DATAMGR_MAX_SQL_OPENED_TABLES   50
#endif

 /**
 * Definition of maximum number of table types-(DataMgr SQL Engine).
 */
#ifndef HFL_DATAMGR_MAX_SQL_TABLE_TYPE
    #define  HFL_DATAMGR_MAX_SQL_TABLE_TYPE      50
#endif

/**
 * Maximum wait timeout when flushing debug manager output queue.
 */
#ifndef HFL_MAX_DEBUGMGR_FLUSH_TIME_S
    #define HFL_MAX_DEBUGMGR_FLUSH_TIME_S 30
#endif

/*  --------------------------------------------------------------------------------------------------------------------
 *  Published-scoped type definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/* ---------------------------------------------------------------------------------------------------------------------
 *  Published-scope variable definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/*  --------------------------------------------------------------------------------------------------------------------
 *  Published-scope function prototypes.
 * ---------------------------------------------------------------------------------------------------------------------
 */

#endif /* #ifndef HFL_CONFIGURE_H. */

/*
 * EOF.
 */
