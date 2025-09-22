#ifndef HFL_COMMON_H
#define HFL_COMMON_H
/**
 * @file HFL_Common.h
 * @brief Common definitions and types for the Harmonizer Framework.
 * @par Copyright Notice:
 * Harmonizer Framework
 * (c) NDS 2006
 */

/* ---------------------------------------------------------------------------------------------------------------------
 *  Headers.
 * ---------------------------------------------------------------------------------------------------------------------
 */
#if defined (DVB_PLATFORM) || (DSS_PLATFORM)
	#include "xstdint.h"
#else
	#include <stdint.h>
#endif

#include "HFL_Configure.h"
#include "xtvtypes.h"

/*  --------------------------------------------------------------------------------------------------------------------
 *  Published-scope manifest constants.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/**
 * Construct a return code from three atomic parts. The idModule should be the module ID as assigned by DebugMgr, the
 * eType is of type HFL_ResultTypeT and eCode is an error enumeration specific to the module. \b All HFL API functions
 * must use this macro to construct their return codes.
 */
#define HFL_MAKE_RETURN(idModule, eType, eCode) (((uint32_t)eType << 24) | ((uint32_t)idModule << 12) | \
    (uint32_t)(eCode))
 
/**
 * Extract the result type (of type HFL_ResultTypeT) from a HFL_ResultT. Intended to be used by HFL_ErrorCodeToString.
 */
#define HFL_RESULT_TYPE(res) ((res & 0xFF000000) >> 24)

/**
 * Extract the DebugMgr Module ID (of type uint32_t) from the HFL_ResultT result. Intended to be used by
 * HFL_ErrorCodeToString.
 */
#define HFL_RESULT_MODULE_ID(res) ((res & 0x00FFF000) >> 12)

/**
 * Extract the return code (of type uint32_t) from the HFL_ResultT result. Intended to be used by HFL_ErrorCodeToString.
 * The code can be used as input to a string table of enums, looking up the textual description of the result (the
 * error).
 */
#define HFL_RESULT_CODE(res) (res & 0x00000FFF)

/**
 * Determine whether an error code of type HFL_ResultT indicates success.
 */
#define HFL_IS_SUCCESS(res) (HFL_RESULT_TYPE(res) == eHFLRT_Success)

/**
 * Determine whether an error code of type HFL_ResultT indicates error.
 */
#define HFL_IS_ERROR(res) (HFL_RESULT_TYPE(res) != eHFLRT_Success)

/**
 * Determine whether two boolean values are equal to eachother (doing an bA == bB is not safe).
 */
#define HFL_BOOLS_EQUAL(a,b) ((a && b) || ((!a) && (!b)))

/**
 * Use when a parameter is not used by the function. This will get round compiler and lint warnings.
 *
 * @todo Put code to turn off lint in.
 */
#define HFL_PARAMETER_UNUSED(param) (void)param

/*  --------------------------------------------------------------------------------------------------------------------
 *  Published-scoped type definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */
/** @todo Remove this when all components have been updated to use the new return strategy. */
#define HFL_NO_MODULE_ID 0

/** @todo Remove these temporary macros when all components have been updated. */
#define eHFLR_Error          HFL_MAKE_RETURN(HFL_NO_MODULE_ID, eHFLRT_Error_Internal, 0)
#define eHFLR_Error_Exist    HFL_MAKE_RETURN(HFL_NO_MODULE_ID, eHFLRT_Error_Exists, 0)
#define eHFLR_Error_Resource HFL_MAKE_RETURN(HFL_NO_MODULE_ID, eHFLRT_Error_Resource, 0)
#define eHFLR_Error_Invalid  HFL_MAKE_RETURN(HFL_NO_MODULE_ID, eHFLRT_Error_Parameter, 0)
#define eHFLR_Illegal        HFL_MAKE_RETURN(HFL_NO_MODULE_ID, eHFLRT_Error_Internal, 0)
#define eHFLR_Success        HFL_MAKE_RETURN(HFL_NO_MODULE_ID, eHFLRT_Success, 0)

/** HFL return codes. */
typedef enum HFL_ResultType_tag
{
    eHFLRT_Success = 0,     /**< Success. */
    eHFLRT_Error_Internal,  /**< Internal (component) error. */
    eHFLRT_Error_Resource,  /**< Resource not allocated. */
    eHFLRT_Error_Operation, /**< Operation is illegal. */
    eHFLRT_Error_Parameter, /**< Parameter invalid. */
    eHFLRT_Error_Exists,    /**< Something doesn't exist or already exists. */
    eHFLRT_Error_Supported  /**< Operation is not supported. */
} HFL_ResultTypeT;

/** 
 * Return type for all HFL API functions. Contains three fields, the DebugMgr Module ID of the function returning, the
 * HFL_ResultTypeT return code and optionally a module specific return code.
 */

typedef XULONG /*uint32_t*/ HFL_ResultT;

/**
 * Determine whether the compilation exportes the remote API's to DLL
 */
#ifdef HFL_DLL
#define HFLAPI __declspec(dllexport)
#else
#define HFLAPI
#endif

/* ---------------------------------------------------------------------------------------------------------------------
 *  Published-scope variable definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/*  --------------------------------------------------------------------------------------------------------------------
 *  Published-scope function prototypes.
 * ---------------------------------------------------------------------------------------------------------------------
 */

#endif /* #ifndef HFL_COMMON_H. */

/*
 * EOF.
 */
