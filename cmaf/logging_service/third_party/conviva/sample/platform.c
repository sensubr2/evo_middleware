#include <stdlib.h>
#include <string.h>
/* mutex */
#include <pthread.h>
/* platform metadata */
#include <sys/utsname.h>
/* http */
#include <curl/curl.h>
/* thread, timer */
#include <glib.h>

#include "platform.h"

int http_thread_done = 1;
/**
 * Loading & saving local data structure
 */
typedef struct {
    ccl_load_callback load_func;
    ccl_save_callback save_func;
    char *data;
} io_data_t;

/**
 * HTTP request data container
 */
typedef struct http_request {
    char *url;
    char *content_type;
    char *request;
    int request_length;
    unsigned int timeout;
    ccl_http_callback http_callback;
    void *http_data;
} http_request_t;

/**
 * HTTP response data storage for curl
 */
typedef struct memory_struct {
    char *memory;
    size_t size;
} memory_struct_t;

/**
 * Timer data structure
 */
typedef struct {
    ccl_timer_callback  func;
    void               *arg;
    guint               id;
    uint64_t            init;
    uint64_t            interval;
 } pf_timer_t;

/**
 * Returns the current epoch time in millisecond.
 */
static uint64_t epoch_time_ms(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t) (tv.tv_sec * 1000LL + tv.tv_usec / 1000);
}

/**
 * Prints a log message.
 */
static void console_log(const char *message)
{
    if (message) {
        fprintf(stderr, "%s\n", message);
    }
}

/**
 * Sets the platform data.
 */
static void get_platform_metadata (ccl_platform_metadata_t *metadata)
{
    struct utsname udata;
    if (!metadata) return;
    uname(&udata);
    metadata->device_type = CCL_DEVICE_TYPE_DESKTOP;
    strcpy(metadata->device_brand, "Precision");
    strcpy(metadata->device_manufacturer, "Dell");
    strcpy(metadata->device_model, udata.machine);
    strcpy(metadata->framework_name, "gstreamer");
    strcpy(metadata->framework_version, "1.0");
    strcpy(metadata->operating_system_name, udata.sysname);
    strcpy(metadata->operating_system_version, udata.version);
}

/**
 * Loads the data from the local storage.
 */
static void *load_data_thread(void *arg)
{
    io_data_t *io = (io_data_t *) arg;
    char buf[BUFSIZ];
    FILE *fp;

    /* will never happen */
    if (!io) return NULL;

    /* ~/.config/ccl.conf */
    sprintf(buf, "%s/.config/ccl.conf", getenv("HOME"));

    fp = fopen(buf, "r");
    if (fp) {
        long fsize;
        char *data = NULL;

        fseek(fp, 0, SEEK_END);
        fsize = ftell(fp);
        fseek(fp, 0, SEEK_SET);
        if ((data = (char *)malloc((unsigned long)(fsize + 1)))) {
            if (fread(data, 1, (size_t) fsize, fp) > 0) {
                data[fsize] = 0;
            }
        }
        fclose(fp);

        if (data && *data) {
          io->load_func(CCL_SUCCESS, data, (unsigned int) strlen(data));
        } else {
          sprintf(buf, "Local data not available");
          io->load_func(CCL_ERROR, buf, (unsigned int) strlen(buf));
        }

        free(data);
    } else {
        sprintf(buf, "Error: can't read '%s'", buf);
        io->load_func(CCL_ERROR, buf, (unsigned int) strlen(buf));
    }

    free(io);

    return NULL;
}

/**
 * Creates a new thread to load data from the local storage.
 */
static void load_data(ccl_load_callback func)
{
    io_data_t *io;

    io = (io_data_t *) malloc(sizeof(io_data_t));

    if (!io) {
        const char *error = "load_data: out of memory";
        func(CCL_ERROR, error, (unsigned int) strlen(error));
        return;
    }

    io->load_func = func;

    g_thread_unref(g_thread_new("load_data_g_thread", load_data_thread, (void *) io));
}

/**
 * Saves the data to the local storage.
 */
static void *save_data_thread(void *arg)
{
    io_data_t *io = (io_data_t *) arg;
    FILE *fp;
    char buf[BUFSIZ];

    if (!io) return NULL;

    /* ~/.config/ccl.conf */
    snprintf(buf, BUFSIZ, "%s/.config/ccl.conf", getenv("HOME"));

    fp = fopen(buf, "w+");

    if (fp) {
        fprintf(fp, "%s", io->data);
        fclose(fp);
        io->save_func(CCL_SUCCESS, NULL, 0);
    } else {
        sprintf(buf, "%s not writable", buf);
        io->save_func(CCL_ERROR, buf, (unsigned int) strlen(buf));
    }

    free(io->data);
    free(io);

    return NULL;
}

/**
 * Creates a new thread to save data to the local storage.
 */
static void save_data(const char *data, unsigned int length, ccl_save_callback func)
{
    io_data_t *io;
    char *tmp;

    if (length > BUFSIZ) {
        const char *error = "save_data: data length is too large to save";
        func(CCL_ERROR, error, (unsigned int) strlen(error));
        return;
    }

    if (!data || !length) {
        const char *error = "save_data: null data or zero data length";
        func(CCL_ERROR, error, (unsigned int) strlen(error));
        return;
    }

    io = (io_data_t *) malloc(sizeof(io_data_t));

    if (!io) {
        const char *error = "save_data: out of memory";
        func(CCL_ERROR, error, (unsigned int) strlen(error));
        return;
    }

    io->save_func = func;

    tmp = (char *) malloc(length + 1);

    if (!tmp) {
        const char *error = "save_data: out of memory";
        func(CCL_ERROR, error, (unsigned int) strlen(error));
        free(io);
        return;
    }

    sprintf(tmp, "%s", data);

    io->data = tmp;

    g_thread_unref(g_thread_new("save_data_g_thread", save_data_thread, (void *) io));
}

/**
 * Callback for curl to save a http response message into the buffer.
 */
static size_t mem_write_cb(void *contents, size_t size, size_t nmemb, void *userp)
{
    size_t realsize = size * nmemb;
    memory_struct_t *mem = (memory_struct_t *) userp;
    mem->memory = (char *)realloc(mem->memory, mem->size + realsize + 1);
    if (mem->memory == NULL) {
        fprintf(stderr, "mem_write_cb: not enough memory (realloc returned NULL)\n");
        return 0;
    }
    memcpy(&(mem->memory[mem->size]), contents, realsize);
    mem->size += realsize;
    mem->memory[mem->size] = 0;
    return realsize;
}

/**
 * Performs a http request using curl.
 */
static gpointer http_thread(gpointer data)
{
    http_request_t *hreq = (http_request_t *) data;
    CURL *curl = NULL;
    struct curl_slist *headers = NULL;
    memory_struct_t chunk;
    CURLcode curl_code;
    long http_code;
    char buf[BUFSIZ];

    chunk.memory = (char *)malloc(1);  /* will be grown as needed by realloc above */
    chunk.size = 0;    /* no data at this point */

    if (!chunk.memory) {
        hreq->http_callback(CCL_ERROR, hreq->http_data,
                            "Not enough memory (realloc returned NULL)",
                            strlen("Not enough memory (realloc returned NULL)"));
        goto done;
    }

    curl = curl_easy_init();

    if (!curl) {
        hreq->http_callback(CCL_ERROR, hreq->http_data,
                            "Failed to initialize curl - curl_easy_init()",
                            strlen("Failed to initialize curl - curl_easy_init()"));
        goto done;
    }

    /* header for json */
    sprintf(buf, "Accept: %s", hreq->content_type);
    headers = curl_slist_append(headers, buf);

    sprintf(buf, "Content-Type: %s", hreq->content_type);
    headers = curl_slist_append(headers, buf);

    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

    curl_easy_setopt(curl, CURLOPT_URL, hreq->url);

    /* https protocol */
    if (strncasecmp("https://", hreq->url, 8) == 0) {
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);
    }

    /* send all data to this function  */
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, mem_write_cb);

    /* we pass our 'chunk' struct to the callback function */
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *) &chunk);

    /* some servers don't like requests that are made without a user-agent
       field, so we provide one */
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "ccl-agent/1.0");

    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, hreq->request);

    /* if we don't provide POSTFIELDSIZE, libcurl will strlen() by
       itself */
    curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, (long) hreq->request_length);

    curl_easy_setopt(curl, CURLOPT_TIMEOUT, (long) (hreq->timeout / 1000));

    /* ask libcurl to show us the verbose output */
    // curl_easy_setopt(curl, CURLOPT_VERBOSE, 1L);

    /* Perform the request, curl_code will get the return code */
    curl_code = curl_easy_perform(curl);

    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);

    /* returns 200 on success */
    if (curl_code == CURLE_OK && http_code == 200) {
        hreq->http_callback(CCL_SUCCESS, hreq->http_data, chunk.memory, chunk.size);
    }
    /* otherwise, return the http error code with the reponse error message */
    else {
        sprintf(buf, "http status code=%ld, error message=\"%s\"",
                http_code, curl_easy_strerror(curl_code));
        hreq->http_callback(CCL_ERROR, hreq->http_data, buf, strlen(buf));
    }

 done:
    if (chunk.memory) free(chunk.memory);
    if (headers) curl_slist_free_all(headers);
    if (curl) curl_easy_cleanup(curl);

    if (hreq->url) free(hreq->url);
    if (hreq->content_type) free(hreq->content_type);
    if (hreq->request) free(hreq->request);
    if (hreq) free(hreq);
    http_thread_done = 1;

    return NULL;
}

/**
 * Creates a new thread to send a http request.
 */
static void http_post_request(const char *url, const char *content_type,
                              const char *request, unsigned int request_length,
                              unsigned int timeout,
                              ccl_http_callback func, void *http_data)
{
    http_request_t *hreq;

    if (!url || !content_type|| !request || !request_length) {
        const char *error = "http_post_request: invalid argument";
        func(CCL_ERROR, http_data, error, (unsigned int) strlen(error));
        return;
    }

    hreq = (http_request_t *) malloc(sizeof(http_request_t));
    if (!hreq) goto error;

    hreq->url = strdup(url);
    if (!hreq->url) goto error;

    hreq->request = strdup(request);
    if (!hreq->request) goto error;

    hreq->content_type = content_type ? strdup(content_type) : NULL;
    hreq->request_length = request_length;
    hreq->timeout = timeout;
    hreq->http_callback = func;
    hreq->http_data = http_data;

    /* Set the flag to mark http request thread in progress */
    http_thread_done = 0;
    g_thread_unref(g_thread_new("http_request_g_thread", http_thread, (void *) hreq));

    return;

 error:
    if (hreq->url) free(hreq->url);
    if (hreq->content_type) free(hreq->content_type);
    if (hreq->request) free(hreq->request);
    if (hreq) free(hreq);

    /* send the error message back to the library */
    {
        const char *error = "http_post_request: out of memory";
        func(CCL_ERROR, http_data, error, (unsigned int) strlen(error));
    }
}

/**
 * Timer callback.
 */
static gboolean timer_thread(gpointer data)
{
    pf_timer_t *timer = (pf_timer_t *) data;

    if (timer->func) timer->func(timer->arg);

    if (timer->interval == 0) {
        timer->id = 0;
        return FALSE; /* cancel the current timer */
    } else if (timer->interval != timer->init) {
        timer->init = timer->interval;
        timer->id = g_timeout_add(timer->interval, timer_thread, timer);
        return FALSE; /* cancel the current timer */
    }

    return TRUE;
}

/**
 * Creates a new timer, starts it after the initial time from the
 * current time, and periodically runs it every specified interval.
 */
static void * create_timer(ccl_timer_callback func, void *arg,
                           unsigned int init, unsigned int interval)
{
    pf_timer_t *timer = (pf_timer_t *) malloc(sizeof(pf_timer_t));

    if (!timer) return NULL;

    timer->func = func;
    timer->arg = arg;
    timer->init = init;
    timer->interval = interval;

    /* note that interval should be greater than 0 otherwise the
     * callback is invoked before the timer pointer is returned to the
     * caller. */
    timer->id = g_timeout_add((init == 0) ? 10 : init, timer_thread, timer);

    return (void *) timer;
}

/**
 * Destroys the timer.
 */
static void destroy_timer(void *ptimer)
{
    pf_timer_t *timer = (pf_timer_t *) ptimer;

    if (!timer) return;

    if (timer->id) {
        g_source_remove(timer->id);
    }

    free(timer);
}

/**
 * Generates a random integer.  The random seed must be initialized.
 */
static int generate_rand()
{
    return rand();
}

static void * mutex_init ()
{
    pthread_mutex_t *lock = (pthread_mutex_t *) malloc(sizeof(pthread_mutex_t));
    if (lock) pthread_mutex_init(lock, NULL);
    return (void *) lock;
}

static void mutex_lock (void * lock)
{
    if (lock) pthread_mutex_lock((pthread_mutex_t *)lock);
}

static void mutex_unlock (void *lock)
{
    if (lock) pthread_mutex_unlock((pthread_mutex_t *)lock);
}

static void mutex_destroy (void *lock)
{
    if (lock) pthread_mutex_destroy((pthread_mutex_t *)lock);
    free(lock);
}

static void * rwlock_init ()
{
    pthread_rwlock_t *rwlock = (pthread_rwlock_t *) malloc(sizeof(pthread_rwlock_t));
    if (rwlock) pthread_rwlock_init(rwlock, NULL);
    return rwlock;
}

static void rwlock_rdlock (void *rwlock)
{
    if (rwlock) pthread_rwlock_rdlock((pthread_rwlock_t *)rwlock);
}

static void rwlock_wrlock (void *rwlock)
{
    if (rwlock) pthread_rwlock_wrlock((pthread_rwlock_t *)rwlock);
}

static void rwlock_unlock (void *rwlock)
{
    if (rwlock) pthread_rwlock_unlock((pthread_rwlock_t *)rwlock);
}

static void rwlock_destroy (void *rwlock)
{
    if (rwlock) pthread_rwlock_destroy((pthread_rwlock_t *)rwlock);
    free(rwlock);
}

/* Allocates memory */
void* mem_alloc (size_t mem_size)
{
    if(mem_size > 0)
	     return malloc(mem_size);

    return NULL;
}

/* Frees memory */
void mem_free (void *memory)
{
    if(NULL != memory)
	     free(memory);
}

/**
 * Platform interface structure.
 */
static ccl_platform_t pif = {
    save_data,
    load_data,
    http_post_request,
    console_log,
    epoch_time_ms,
    get_platform_metadata,
    create_timer,
    destroy_timer,
    generate_rand,
    mutex_init,
    mutex_lock,
    mutex_unlock,
    mutex_destroy,
    rwlock_init,
    rwlock_rdlock,
    rwlock_wrlock,
    rwlock_unlock,
    rwlock_destroy,
    mem_alloc,
    mem_free
};

const ccl_platform_t *cplatform = &pif;

/**
 * A flag for the global initialization and cleanup of curl.
 */
static int curl_initialized = 0;

/**
 * Cleans up the platform.
 */
void cleanup_platform(void)
{
    if (curl_initialized) {
        /* If http thread is not yet completed then wait in loop */
	while(0 == http_thread_done)
	    g_usleep(100000);
        curl_initialized = 0;
        curl_global_cleanup();
    }
}

/**
 * Initializes the platform.
 */
const ccl_platform_t * init_platform(void)
{
    if (!curl_initialized) {
        curl_initialized = 1;
        curl_global_init(CURL_GLOBAL_ALL);
    }

    srand((unsigned int) epoch_time_ms());

    return &pif;
}
