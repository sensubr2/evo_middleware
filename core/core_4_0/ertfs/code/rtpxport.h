#ifdef FAT_SUPPORT

#ifndef __RTPXPORT__
#define __RTPXPORT__ 1

#include <rtpx.h>

#if (defined(MC68K))
#if (SDS)
#define SaveCPUContext() \
    asm( "   MoveM.L  A0-A6/D0-D7,-(A7)" )

#define RestoreCPUContext() \
    asm( "   MoveM.L  (A7)+,A0-A6/D0-D7" )

#define GetSp() \
{\
    long stackPtr;\
    asm( "   Move.L   A7,{stackPtr}");\
    currentTask->stackp = stackPtr;\
}

#define SetSp() \
{\
    long newStack;\
    newStack = currentTask->stackp;\
    asm( "   Move.L   {newStack},A7" );\
}
#elif (MRI)
#define SaveCPUContext() \
    asm( "   MoveM.L  A0-A6/D0-D7,-(A7)" )

#define RestoreCPUContext() \
    asm( "   MoveM.L  (A7)+,A0-A6/D0-D7" )

#define GetSp() \
{\
    long stackPtr;\
    asm( "   Move.L   A7,`stackPtr`");\
    currentTask->stackp = stackPtr;\
    asm( "   Move.L   A6,`stackPtr`");\
    currentTask->framep = stackPtr;\
}

#define SetSp() \
{\
    long newStack;\
    newStack = currentTask->stackp;\
    asm( "   Move.L   `newStack`,A7" );\
    newStack = currentTask->framep;\
    asm( "   Move.L   `newStack`,A6" );\
}
#else
#error: implement the above code for your compiler
#endif

#elif (defined(_MSC_VER))
/*
#if (IS_MS_PM)
#define SaveCPUContext() __asm {\
        pushfd;\
        pushad;\
        push ds;\
        push es;\
        push fs;\
        push gs;\
    }

#define RestoreCPUContext() __asm {\
        pop gs;\
        pop fs;\
        pop es;\
        pop ds;\
        popad;\
        popfd;\
    }

#define GetSp() __asm {\
        mov eax, dword ptr currentTask;\
        mov dword ptr [eax+20], ebp;\
        mov dword ptr [eax+16], esp;\
    }

#define SetSp() __asm {\
        mov eax, dword ptr currentTask;\
        mov ebp, dword ptr [eax+20];\
        mov esp, dword ptr [eax+16];\
    }

#else
#define SaveCPUContext() __asm {\
        pushf;\
        pusha;\
        push ds;\
        push es;\
    }

#define RestoreCPUContext() __asm {\
        pop es;\
        pop ds;\
        popa;\
        popf;\
    }

#define GetSp() __asm {\
        les si, dword ptr ds:currentTask;\
        mov word ptr es:16[si], ss;\
        mov word ptr es:18[si], sp;\
        mov word ptr es:20[si], bp;\
    }

#define SetSp() __asm {\
        les si, dword ptr ds:currentTask;\
        mov bp, word ptr es:20[si];\
        mov ax, word ptr es:16[si];\
        mov ss, ax;\
        mov sp, word ptr es:18[si];\
    }
#endif 
*/

#elif (__BORLANDC__)
/*
#if (IS_BCC_PM)
#define SaveCPUContext() __asm {\
        pushfd;\
        pushad;\
        push ds;\
        push es;\
        push fs;\
        push gs;\
    }

#define RestoreCPUContext() __asm {\
        pop gs;\
        pop fs;\
        pop es;\
        pop ds;\
        popad;\
        popfd;\
    }

#define GetSp() __asm {\
        mov eax, dword ptr currentTask;\
        mov dword ptr [eax+20], ebp;\
        mov dword ptr [eax+16], esp;\
    }

#define SetSp() __asm {\
        mov eax, dword ptr currentTask;\
        mov ebp, dword ptr [eax+20];\
        mov esp, dword ptr [eax+16];\
    }

#else
#define SaveCPUContext() __asm {\
        pushf;\
        pusha;\
        push ds;\
        push es;\
    }

#define RestoreCPUContext() __asm {\
        pop es;\
        pop ds;\
        popa;\
        popf;\
    }

#define GetSp() __asm {\
        les si, dword ptr ds:currentTask;\
        mov word ptr es:16[si], ss;\
        mov word ptr es:18[si], sp;\
        mov word ptr es:20[si], bp;\
    }

#define SetSp() __asm {\
        les si, dword ptr ds:currentTask;\
        mov bp, word ptr es:20[si];\
        mov ax, word ptr es:16[si];\
        mov ss, ax;\
        mov sp, word ptr es:18[si];\
    }
#endif 
*/

#elif (__WATCOMC__)
#if (IS_WC_PM)
    extern void SaveCPUContext(void);
    #pragma aux SaveCPUContext = "\ 
        pushfd;\
        pushad;\
        push ds;\
        push es;\
        push fs;\
        push gs;"

    extern void RestoreCPUContext(void);
    #pragma aux RestoreCPUContext = "\ 
        push gs;\
        push fs;\
        push es;\
        push ds;\
        pushad;\
        pushfd;"

    extern void GetSp(void);
    #pragma aux GetSp = "\ 
        mov eax, dword ptr currentTask;\
        mov dword ptr [eax+20], ebp;\
        mov dword ptr [eax+16], esp;"

    extern void SetSp(void);
    #pragma aux SetSp = "\ 
        mov eax, dword ptr currentTask;\
        mov ebp, dword ptr [eax+20];\
        mov esp, dword ptr [eax+16];"

#else
    extern void SaveCPUContext(void);
    #pragma aux SaveCPUContext = "\ 
        pushf;\
        pusha;\
        push ds;\
        push es;"

    extern void RestoreCPUContext(void);
    #pragma aux RestoreCPUContext = "\ 
        push es;\
        push ds;\
        pusha;\
        pushf;"

    extern void GetSp(void);
    #pragma aux GetSp = "\ 
        les si, dword ptr ds:currentTask ;\
        mov word ptr es:16[si], ss;\
        mov word ptr es:18[si], sp;\
        mov word ptr es:20[si], bp;"

    extern void SetSp(void);
    #pragma aux SetSp = "\ 
        les si, dword ptr ds:currentTask;\
        mov bp, word ptr es:20[si];\
        mov ax, word ptr es:16[si];\
        mov ss, ax;\
        mov sp, word ptr es:18[si];"
#endif
#elif (__HIGHC__)

#else
#error: implement the above code for your compiler
#endif

int  os_timer_init(void);
void os_exit(void);

#endif /*__RTPXPORT__*/

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/	

