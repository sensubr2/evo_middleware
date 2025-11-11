#ifndef CCLMONITOR_H
#define CCLMONITOR_H

#include "session.h"

#define DESTROY_MUTEX(ptr)  {                                   \
    if ((ptr) != NULL && gPlatformIf->mutex_destroy != NULL) {  \
        gPlatformIf->mutex_destroy(ptr);                        \
        (ptr) = NULL;                                           \
    }                                                           \
}

#define LOCK_MUTEX(ptr) {                               \
    if ((ptr) && gPlatformIf->mutex_lock != NULL) {     \
        gPlatformIf->mutex_lock(ptr);                   \
    }                                                   \
}

#define UNLOCK_MUTEX(ptr){                              \
    if ((ptr) && gPlatformIf->mutex_unlock != NULL) {   \
        gPlatformIf->mutex_unlock(ptr);                 \
    }                                                   \
}

/**
 * Monitor structure which keeps track of the client activity.
 */
struct ccl_monitor {
    /** Session which owns this Monitor object */
    ccl_session_t      *session;
    /** Timer to run a monitoring function */
    void               *timer;
    /** Client's Multimedia object */
    const ccl_player_t *pif;
    /** Client player's data to be passed to the Multimedia functions */
    void               *data;
    /** Queue to store player's progression speed */
    ccl_queue_t        *speed_queue;
    /** A timestamp when the monitor is started */
    uint64_t            starttime;
    /** A timestamp when the last monitor is executed */
    uint64_t            poll_time;
    /** Ad started time */
    uint64_t            ad_starttime;
    /** True while monitoring */
    int                 is_monitoring;
    /** Size of speed queue */
    int                 speed_queue_size;
    /** Current player's head time */
    int                 current_time;
    /** True when the state has ever been changed to 'playing', false
        when the state has never been to 'playing' */
    int                 has_started;
    /** Total amount of playing framerate */
    double              total_framerate;
    /** Number of playing framerate accumulated */
    int                 count_framerate;
    /** Player's playback state */
    ccl_player_state_t  current_state;
    /** Player's pooled state */
    ccl_player_state_t  pooled_player_state;
    /** peak bitrate */
    int                 bitrate;
    /** average bitrate */
    int                 average_bitrate;
    /** CDN string */
    char               *cdn;
    /** Resource name */
    char               *resource;
    /** CDNServerIP string */
    char               *CDNServerIP;
    /** Total number of dropped video frames */
    int                dropped_frame_total;
    /** Number of dropped video frames since last reported */
    int                dropped_frame_count;
};

/**
 * Creates a monitor object for the session.
 * @param session a session object
 * @return a new monitor object
 */
extern ccl_notifier_context_t *ccl_monitor_create(ccl_session_t *session);

/**
 * Destroys the monitor object
 * @param monitor a monitor object
 */
extern void ccl_monitor_destroy(ccl_notifier_context_t *monitor);

/**
 * Suspends the monitor timer
 * @param monitor a monitor object
 */
extern void ccl_monitor_suspend(ccl_notifier_context_t *monitor);

/**
 * Resumes the monitor timer
 * @param monitor a monitor object
 */
extern void ccl_monitor_resume(ccl_notifier_context_t *monitor);

/**
 * Notifies that pre-roll, mid-roll, and post-roll has started to the monitor.
 * @param monitor a monitor object
 */
extern void ccl_monitor_start_ad(ccl_notifier_context_t *monitor);

/**
 * Notifies that pre-roll, mid-roll, and post-roll has ended to the monitor.
 * @param monitor a monitor object
 */
extern void ccl_monitor_end_ad(ccl_notifier_context_t *monitor);
#endif /* CCLMONITOR_H */
