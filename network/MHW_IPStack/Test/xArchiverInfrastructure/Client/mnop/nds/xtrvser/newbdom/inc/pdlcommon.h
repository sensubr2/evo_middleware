#ifndef PDLCOMMON_INCLUDED
#define PDLCOMMON_INCLUDED

/*	just to make life easier for me	*/
#ifdef OPENTV
#ifndef NATIVE
#ifndef OCODE
#define OCODE
#define OCODE
#endif
#endif
#endif

#ifndef PDL_TYPEDEFS
#define PDL_TYPEDEFS
typedef unsigned short USHORT;
typedef unsigned long ULONG;
typedef unsigned char UBYTE;
#endif

#ifdef OPENTV
#ifdef NATIVE

#ifndef WIN32
#define strtok o_strtok
#define sprintf o_sprintf
#define strcpy o_strcpy
#define strlen o_strlen
#define strcmp o_strcmp
#define strncmp o_strncmp
#endif

#elif defined OCODE

#define malloc O_malloc
#define calloc O_calloc
#define strtok O_strtok
#define sprintf O_sprintf
#define strcpy O_strcpy
#define strlen O_strlen
#define strcmp O_strcmp
#define free(x) O_free(x)
#define strncmp O_strncmp

#else 

#error One of the following must be defined : OCODE or NATIVE

#endif
#endif 

#endif
