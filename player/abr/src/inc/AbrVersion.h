#ifndef ABRVERSION_H
#define ABRVERSION_H

// Helper macros to convert values to strings
#define ABR_VERSION__STR2(x) #x
#define ABR_VERSION__STR1(x) ABR_VERSION__STR2(x)

// Define ABR_VERSION_BRANCH to pass branch information to the version string
#ifdef ABR_VERSION_BRANCH
#define ABR_VERSION_BRANCH_STR ABR_VERSION__STR1(ABR_VERSION_BRANCH)
#endif
// Define ABR_VERSION_HASH to pass commit information to the version string
#ifdef ABR_VERSION_HASH
#define ABR_VERSION_HASH_STR ABR_VERSION__STR1(ABR_VERSION_HASH)
#endif

// These "$Format" values get replaced during git archive processing
// If replaced, these are preferred over any preprocessor defines

// %d -> ref names, like the --decorate option of git log
#define ABR_VERSION_EXPORT_BRANCH ABR_VERSION__STR1($Format:%d$)
// %H -> commit hash
#define ABR_VERSION_EXPORT_HASH ABR_VERSION__STR1($Format:%H$)

#endif
