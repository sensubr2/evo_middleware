#include "bstd.h"
#include "bkni.h"

#define STACKSIZE 8192

#ifdef __MON_STACK_USAGE__
unsigned char *task_stack_tbl[256];
#endif

void
TaskStackReport(void)
{
#ifdef __MON_STACK_USAGE__
    unsigned int x;
    BKNI_Printf("\nStack Usage\n");
    for (x = 0; x < 256; x++) {
        unsigned int i;
        if (task_stack_tbl[x] == 0) continue;
        for (i = 0; i < STACKSIZE; i++) {
            if (task_stack_tbl[x][i] != 0x55) {
                break;
            }
        }
        BKNI_Printf("  %3d: %d\n", x, STACKSIZE - i);
    }
#endif
}

