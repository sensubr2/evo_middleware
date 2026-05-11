/*
 * Copyright (c) Synamedia Limited 2025
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * natdiagnostics_macros_fixup.h
 *
 * Force-included AFTER natdiagnostics_stub.h to redefine the
 * NAT_SET_LONG_LO / NAT_SET_LONG_HI macros as variadic (accepting
 * any number of arguments).
 *
 * Background
 * ----------
 * The stub defines these macros with exactly 4 parameters
 * (env, ref, field, value) to match the general NAT setter pattern.
 * However, natdiagnostics.c also calls them with only 2 arguments
 * (lvar, value) in the modem-diagnostics code path, which is the
 * 2-parameter form originating from natdata_std.h / natdata_mchai.h.
 * Because natdata.h is blocked by the stub, the 2-arg definitions are
 * never pulled in, and the 4-arg stub macros cause a "requires 4
 * arguments" compile error.
 *
 * This fixup header replaces both definitions with variadic no-ops so
 * both calling conventions compile cleanly.
 */

#ifndef NATDIAGNOSTICS_MACROS_FIXUP_H
#define NATDIAGNOSTICS_MACROS_FIXUP_H

#undef  NAT_SET_LONG_LO
#undef  NAT_SET_LONG_HI

/* Accept any number of arguments; always evaluate to void. */
#define NAT_SET_LONG_LO(...) ((void)0)
#define NAT_SET_LONG_HI(...) ((void)0)

#endif /* NATDIAGNOSTICS_MACROS_FIXUP_H */
