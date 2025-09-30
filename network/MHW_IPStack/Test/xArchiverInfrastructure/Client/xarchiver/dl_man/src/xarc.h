
#ifndef _XARC_H
#define _XARC_H 1

XSTATUS DLM_RestorePlannerEntryActual(void *ptr);
XSTATUS DLM_BackupPlannerEntryActual(void);


XBOOL Xarc_BackupWork2Do(void);
XBOOL Xarc_RestoreWork2Do(void);

#endif
