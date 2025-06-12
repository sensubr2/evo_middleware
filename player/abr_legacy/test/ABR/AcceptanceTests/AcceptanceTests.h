#include "ABR.h"
#include "AbrCommon.h"
#include "Sequence.h"

void log(const char *file, const int line, const int logLevel, const char *logEntry);
void logf(const char *file, const int line, const int logLevel, const char *logEntry, ...);

#define LOG(entry) log(__FILE__, __LINE__, 0, entry
#define LOGF(entry, ...) logf(__FILE__, __LINE__, 0, entry, __VA_ARGS__)
