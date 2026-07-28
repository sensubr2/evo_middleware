/*
 * Copyright (c) Synamedia Limited 2026
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Hardcopy stub for nat.h used in epgengine L2 testing.
 *
 * nat.h is a platform/build-generated header not present in the repository.
 * This stub provides the minimum NAT macro definitions required to compile
 * epgengine JNI bridge files (nathdmicec.c) in the L2 test environment.
 *
 * NatEnv is mapped to void via -DNatEnv=void in defines.mk, so JNI
 * environment parameters become void pointers — the bridge functions
 * pass them through without dereferencing, enabling compilation without
 * a real JVM runtime.
 */

#ifndef _NAT_H_
#define _NAT_H_

/* NATEXPORT and NATCALL are overridden by defines.mk:
 *   -DNATEXPORT=extern
 *   -DNATCALL=
 * Provide defaults here in case the stub is included before defines take effect. */
#ifndef NATEXPORT
#define NATEXPORT extern
#endif

#ifndef NATCALL
#define NATCALL
#endif

/* Parameter direction annotations */
#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/* JNI return value constants */
#ifndef JNI_OK
#define JNI_OK    (0)
#endif

#ifndef JNI_ERROR
#define JNI_ERROR (-1)
#endif

/* Do not depend on jboolean here: nat.h is included before jni.h in epgengine sources */
#ifndef JNI_TRUE
#define JNI_TRUE  (1)
#endif

#ifndef JNI_FALSE
#define JNI_FALSE (0)
#endif

#endif /* _NAT_H_ */
