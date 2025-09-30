#ifdef __stropts_h__
int simcdi_ioctl(int fildes, int request, ... );
#define ioctl simcdi_ioctl
#endif

#ifdef __unistd_h__
int simcdi_open(const char *path, int oflag, ... );
int simcdi_close(int fildes);
ssize_t simcdi_read(int fildes, void *buf, size_t nbyte);
ssize_t simcdi_write(int fildes, const void *buf, size_t nbyte);
off_t	simcdi_lseek(int fildes, off_t offset, int whence);
#define close simcdi_close
#define open simcdi_open
#define read simcdi_read
#define write simcdi_write
#define lseek simcdi_lseek
#endif

#define printf simcdi_printf
#define munmap simcdi_munmap
#define msync simcdi_msync
#define mmap simcdi_mmap
#define mkfifo simcdi_mkfifo

int simcdi_mkfifo (const char *path, mode_t mode);
int simcdi_printf ( char *format, ...);
void *simcdi_mmap(void *addr, size_t len, int prot, int flags, int fildes, off_t off);
int simcdi_munmap(void *addr, size_t len);
int simcdi_msync(void *addr, size_t len, int flags);

/*********************************************************/
#ifdef __time_h__
int simcdi_usleep						(useconds_t useconds);
int simcdi_clock_gettime				(clockid_t clock_id, struct timespec *tp);
#define usleep				 simcdi_usleep		
#define clock_gettime		 simcdi_clock_gettime
#endif
/*********************************************************/
#ifdef __poll_h__
int simcdi_poll							(struct pollfd fd[], nfds_t nfds, int timeout);
#define poll simcdi_poll
#endif

/*********************************************************/
#ifdef __PTHREAD_H__

#define pthread_detach				simcdi_pthread_detach	
#define pthread_create				simcdi_pthread_create	
#define pthread_self				simcdi_pthread_self	
#define pthread_attr_destroy		simcdi_pthread_attr_destroy	
#define pthread_attr_setschedparam	simcdi_pthread_attr_setschedparam	
#define pthread_attr_init			simcdi_pthread_attr_init	
#define pthread_attr_setstack		simcdi_pthread_attr_setstack
#define sched_get_priority_max		simcdi_sched_get_priority_max

int simcdi_pthread_detach					(pthread_t thread);
int	simcdi_pthread_create					(pthread_t *thread,const pthread_attr_t *attr,void *(*start_routine)(void *), void *arg);
pthread_t	simcdi_pthread_self				(void);
int simcdi_pthread_attr_destroy				(pthread_attr_t *attr);
int	simcdi_pthread_attr_setschedparam		(pthread_attr_t *attr,const struct sched_param *param);
int	simcdi_pthread_attr_init				(pthread_attr_t *attr);
int	simcdi_pthread_attr_setstack			(pthread_attr_t *attr, void *stackaddr, size_t stacksize);
int simcdi_sched_get_priority_max			(int policy);
#endif
/*********************************************************/
#ifdef __SEMAPHORE_H__
#define sem_getvalue		 simcdi_sem_getvalue	
#define sem_timedwait		 simcdi_sem_timedwait	
#define sem_destroy			 simcdi_sem_destroy	
#define sem_post			 simcdi_sem_post	
#define sem_wait			 simcdi_sem_wait	
#define sem_init			 simcdi_sem_init	

int simcdi_sem_getvalue					(sem_t *sem, int *sval);
int simcdi_sem_timedwait				(sem_t * sem, const struct timespec * abstime);
int simcdi_sem_destroy					(sem_t *sem);
int simcdi_sem_post						(sem_t *sem);
int simcdi_sem_wait						(sem_t *sem);
int simcdi_sem_init						(sem_t *sem, int pshared, unsigned int value);
#endif
