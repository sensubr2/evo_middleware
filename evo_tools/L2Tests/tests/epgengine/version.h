/*
 * Copyright (c) Synamedia Limited 2026
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Hardcopy stub for version.h used in epgengine L2 testing.
 *
 * version.h is a build-generated header that provides epgengine version
 * constants consumed by epgengver.c.  It is not present in the repository
 * source tree and is generated at build time by the production build system.
 *
 * This stub supplies minimal constants so that epgengver.c compiles and
 * its GetMHCoreEPGEngVersion() / GetMHCoreEPGEngineRcsId() functions can
 * be exercised in the L2 test environment.
 */

#ifndef VERSION_H
#define VERSION_H

#define EPGENGINE_VERSION_STRING "1.0.0"
#define EPGENGINE_VERSION_DATE   "01-01-2026"
#define EPGENGINE_VERSION_TIME   "00:00:00"
#define EPGENGINE_BUILD_TARGET   "L2_TEST"
#define EPGENGINE_BUILD_TYPE     "debug"

#endif /* VERSION_H */
