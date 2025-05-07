#ifndef AMS_AMSDEBUG_H
#define AMS_AMSDEBUG_H

void AMS_Debug(const char *format, ...);

#ifndef AMS_DEBUG
#define AMS_Debug(x)
#else
#define AMS_Debug(x) AMS_Debug x
#endif

#endif 
