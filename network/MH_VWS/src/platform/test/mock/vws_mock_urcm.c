#include "type.h"
#include "urcm.h"

URCM_STATUS URCM_GetConflictItems(URCM_CONFLICT_INITIATOR *initiator,
                                                                         ULONG conflict_mask,
                                                                         URCM_CONFLICT_ITEMS_CALLBACK callback,
                                                                         URCM_USER_TAG user_tag)
{
    return URCM_STATUS_OK;
}

// New API to resolveConflict
URCM_STATUS URCM_ResolveConflict(URCM_CONFLICT_INITIATOR           *initiator,
                                          ULONG                             conflict_mask,
                                            URCM_CONFLICTED_SET             *sel_conflict_set,
                                            BOOLEAN                         is_commit,
                                            URCM_RESOLVE_CONFLICT_CALLBACK  callback,
                                            URCM_USER_TAG                   user_tag)
{
    return URCM_STATUS_OK;
}

