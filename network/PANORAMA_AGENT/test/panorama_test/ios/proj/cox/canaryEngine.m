#import <pthread.h>
#import <unistd.h>
#import <stdlib.h>
#import <assert.h>
#import <semaphore.h>


#import "canaryEngine.h"

static int s_bDone = 0;
static NSMutableDictionary *s_statDic = NULL;
static pthread_mutex_t s_mutex;
static sem_t *s_pSemStart;
static int s_bInitDone = 0;

static int s_mutexCount = 0;



static void *statCollector(void *args)
{
	int i;
	NSString * key;
	NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];

	NSLog(@"statCollector has started....");


	while (!s_bDone) {
		if (s_bDone) {
			break;
		}

		if (!s_bInitDone) {
			sem_post(s_pSemStart);
			sem_close(s_pSemStart);
			sem_unlink("start_sem");
			s_bInitDone = 1;
		}
		pthread_mutex_lock(&s_mutex);
		for (key in  s_statDic ) {
				/* if no entry in the dic, then put 10 values in it */
				/*NSLog(@"Current key is %@", key);*/
				if (0 == [[s_statDic objectForKey:key] count]) {
					for (i = 0; i < 10; i++) {
						if (key == ERROR_STATS) {
							[[s_statDic objectForKey:key] setObject:[NSString  stringWithFormat:@"Error %d", rand()]  forKey:[NSDate dateWithTimeIntervalSinceNow:(NSTimeInterval)i ]];
						}

						else {
							[[s_statDic objectForKey:key] setObject:[NSNumber numberWithInt:rand()] forKey:[NSDate dateWithTimeIntervalSinceNow:(NSTimeInterval)i ]];
						}
					}
				}
				else {
					NSString *k;
					/* Update the dic: remove the 5 first and replace them by newer entries */
					i = 0;
					while ((k = [[[s_statDic objectForKey:key] keyEnumerator] nextObject])) {
						if ( i < 5) {
							[[s_statDic objectForKey:key] removeObjectForKey:k];
						}
						else {
							break;
						}
						i++;
					}
					for (i = 0; i < 5; i++) {
						if (key == ERROR_STATS) {
							[[s_statDic objectForKey:key] setObject:[NSString  stringWithFormat:@"Error %d", rand()]  forKey:[NSDate date]];
						}
						else {
							[[s_statDic objectForKey:key] setObject:[NSNumber numberWithInt:rand()] forKey:[NSDate date ]];
						}
					}
				}
		}
		pthread_mutex_unlock(&s_mutex);
		NSLog(@"statCollector Going to sleep...");
		sleep(10);
	}
	[pool drain];
	return NULL;
}

@implementation CanaryEngine
- (id)init 
{
	return [super init];
}

-(void)lock
{
	printf("CanaryEngine taking the lock, count is %d\n", ++s_mutexCount);
	assert(0 == pthread_mutex_lock(&s_mutex));

}

-(void)unlock
{
	assert(0 == pthread_mutex_unlock(&s_mutex));
	printf("CanaryEngine released the lock, count is %d\n", --s_mutexCount);
}


-(NSDictionary*)getAllStatistics
{
	return (NSDictionary *)s_statDic;
}

+(id)alloc
{
	pthread_t tid;
	pthread_mutexattr_t attr;
	
	if (NULL == s_statDic) {
		s_pSemStart = sem_open("start_sem",  O_EXCL | O_CREAT, (S_IRWXU | S_IRWXG | S_IRWXO) , 0);
		assert(s_pSemStart != SEM_FAILED);

		s_statDic = [[NSMutableDictionary alloc] init];
		[s_statDic setObject: [[NSMutableDictionary alloc] init] forKey:APP_CRASHES];
		[s_statDic setObject: [[NSMutableDictionary alloc] init] forKey:CATALOG_RETRIEVAL_DURAITON];
		[s_statDic setObject: [[NSMutableDictionary alloc] init] forKey:CDN_ERRORS];
		[s_statDic setObject: [[NSMutableDictionary alloc] init] forKey:CHANNEL_CHANGE_DURATION];
		[s_statDic setObject: [[NSMutableDictionary alloc] init] forKey:CONCURRENCY_ERRORS];
		[s_statDic setObject: [[NSMutableDictionary alloc] init] forKey:D3MODEM_CHECK_ERRORS];
		[s_statDic setObject: [[NSMutableDictionary alloc] init] forKey:IN_HOME_ERRORS];
		[s_statDic setObject: [[NSMutableDictionary alloc] init] forKey:LAUNCH_DURATION];
		[s_statDic setObject: [[NSMutableDictionary alloc] init] forKey:LOGIN_DURATION];
		[s_statDic setObject: [[NSMutableDictionary alloc] init] forKey:BIT_RATE];
		[s_statDic setObject: [[NSMutableDictionary alloc] init] forKey:MB_TRANSFERED];
		[s_statDic setObject: [[NSMutableDictionary alloc] init] forKey:SEGMENTS_DOWNLOADED];
		[s_statDic setObject: [[NSMutableDictionary alloc] init] forKey:DROPPED_FRAMES];
		[s_statDic setObject: [[NSMutableDictionary alloc] init] forKey:STALLS];
		[s_statDic setObject: [[NSMutableDictionary alloc] init] forKey:ERROR_STATS];

		assert(0 == pthread_mutexattr_init(&attr));
		assert(0 == pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE));
		assert(0 == pthread_mutex_init(&s_mutex, &attr));
		pthread_mutexattr_destroy(&attr);

		assert(0 == pthread_create(&tid, NULL, statCollector, NULL));
		sem_wait(s_pSemStart);
	}
   
   	return [super alloc];
}

@end


