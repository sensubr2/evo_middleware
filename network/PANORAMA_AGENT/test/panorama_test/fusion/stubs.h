#ifndef _STUBS_H_
#define _STUBS_H_

/* returns the number of shutdowns performed by the stub (since the last call to this function) and 
a string describing the last shutdown type */
void STUBS_GetShutdownType(int *numShutdowns, const char **lastType);
void STUBS_SetShutdownRet(int shutDownRet);

char* STUBS_Get_PREFS_Last_FactoryRestore( void );
void STUBS_Clear_PREFS_Last_FactoryRestore( void );

void STUBS_HoldPortMapping(void);
void STUBS_ResumePortMapping(void);

#endif
