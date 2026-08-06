/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Hardcopy stub header for L2 testing of HDI_CDI_SHIM_2_0.
 *
 * apiofs.h (included via core_4_0CommonMock.h) defines ERR_NO_CARRIER as a
 * numeric macro (11).  hdimodem.h uses ERR_NO_CARRIER as an enumerator name
 * inside the CONNECTION_ERRORS typedef enum.  When the macro is visible the
 * enum declaration becomes invalid ("11 = 0").
 *
 * This wrapper temporarily undefines the clashing macro so that hdimodem.h
 * can declare the CONNECTION_ERRORS enum correctly, then restores the macro
 * so that callers that rely on the apiofs.h numeric value continue to work.
 */

#ifndef L2TEST_HDIMODEM_WRAPPER_H
#define L2TEST_HDIMODEM_WRAPPER_H

/* Save the macro defined by apiofs.h and suppress it for the enum. */
#ifdef ERR_NO_CARRIER
#pragma push_macro("ERR_NO_CARRIER")
#undef ERR_NO_CARRIER
#define L2TEST_RESTORE_ERR_NO_CARRIER
#endif

#include_next "hdimodem.h"

/* Restore the apiofs.h numeric macro so downstream code still works. */
#ifdef L2TEST_RESTORE_ERR_NO_CARRIER
#pragma pop_macro("ERR_NO_CARRIER")
#undef L2TEST_RESTORE_ERR_NO_CARRIER
#endif

#endif /* L2TEST_HDIMODEM_WRAPPER_H */
