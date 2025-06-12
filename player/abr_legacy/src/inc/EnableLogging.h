/*
 * Copyright (c) 2014: Cisco Systems Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with Cisco Systems Limited. Use of this material without an express
 * licence from Cisco Systems Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

// EnableLogging.h
// Idempotent header that only defines values for logging

/**
 * This header defines ABR_DEBUG_BUILD and ABR_ENABLE_LOGGING if not set by build tool.
 * Only AbrCommon.h or .cpp files that depend entirely on one of these defines should include this header.
 * GCOV CI build fails if a .gcno file is generated for coverage but our tests don't generate a .gcda file during execution.
 * Using this include, .cpp files can then exclude everything from compilation based on these defines and generate no .gcno files.
 */

// Check different platform debug build flags
#if defined(_DEBUG) || (!defined(NDEBUG) && defined(__GNUC__))
#   define ABR_DEBUG_BUILD
#endif

// Always enable logging for debug builds.
#ifdef ABR_DEBUG_BUILD
#   ifndef ABR_ENABLE_LOGGING
#       define ABR_ENABLE_LOGGING
#   endif
#endif
