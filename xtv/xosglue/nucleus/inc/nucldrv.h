#ifndef NUCLDRV_INCLUDED
#define NUCLDRV_INCLUDED

#define OS_NO_ERR               (NU_SUCCESS)
#define OS_TIMEOUT              (NU_TIMEOUT)
#define OS_NO_TIMEOUT		(0)
#define OS_MBOX_FULL            (20)
#define OS_Q_FULL               (NU_QUEUE_FULL)
#define OS_PRIO_EXIST           (40)
#define OS_PRIO_ERR             (41)
#define OS_SEM_ERR              (50)
#define OS_SEM_OVF              (51)
#define OS_TASK_DEL_ERR         (60)
#define OS_TASK_DEL_IDLE        (61)
#define OS_NO_MORE_TCB          (70)
#define OS_NO_BUFFERS_AVAILABLE (80)
#define OS_LENGTH_INVALID       (81)

#define OS_COULD_NOT_POST       (82)

#define OS_MBOX_NOT_ALLOCATED   (128)

#define OS_FLAG_TYPE_INVALID    (129)

#define OS_POSTED               (0x00)
/*#define OS_FAILURE              (0xffff)*/

#define OS_MAX_PAYLOAD_SIZE     (0x40)


#define OS_FLAG_ANY 0
#define OS_FLAG_ALL 1


#endif /* #ifndef NUCLDRV_INCLUDED */
