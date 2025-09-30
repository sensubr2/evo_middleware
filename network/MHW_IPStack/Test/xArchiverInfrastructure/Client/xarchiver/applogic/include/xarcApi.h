#pragma once

#ifdef __cplusplus
extern "C" {
#endif

XSTATUS DLM_BackupPlannerEntry(XCATHANDLE cat_handle, XPROGHANDLE prog_handle,XBOOL include_str_file);
XSTATUS DLM_RestorePlannerEntry(void *ptr);
XSTATUS DLM_RestorePercentage(int *per);

#ifdef __cplusplus
}
#endif
