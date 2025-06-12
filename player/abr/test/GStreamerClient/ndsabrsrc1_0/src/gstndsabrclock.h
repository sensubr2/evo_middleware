#ifndef NDSABRCLOCK_H
#define NDSABRCLOCK_H

#include <gst/gst.h>
#include <gst/gstsystemclock.h>

/*
 * Type macros.
 */
#define GSTNDSABR_TYPE_CLOCK                  (gstndsabr_clock_get_type ())
#define GSTNDSABR_CLOCK(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), GSTNDSABR_TYPE_CLOCK, GstNdsAbrClock))
#define GSTNDSABR_IS_CLOCK(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), GSTNDSABR_TYPE_CLOCK))
#define GSTNDSABR_CLOCK_CLASS(klass)          (G_TYPE_CHECK_CLASS_CAST ((klass), GSTNDSABR_TYPE_CLOCK, GstNdsAbrClockClass))
#define GSTNDSABR_IS_CLOCK_CLASS(klass)       (G_TYPE_CHECK_CLASS_TYPE ((klass), GSTNDSABR_TYPE_CLOCK))
#define GSTNDSABR_CLOCK_GET_CLASS(obj)        (G_TYPE_INSTANCE_GET_CLASS ((obj), GSTNDSABR_TYPE_CLOCK, GstNdsAbrClockClass))

typedef struct _GstNdsAbrClock        GstNdsAbrClock;
typedef struct _GstNdsAbrClockClass   GstNdsAbrClockClass;

struct _GstNdsAbrClock
{
  /* Parent instance structure */
  GstSystemClock parent_instance;

  /* instance members */
};

struct _GstNdsAbrClockClass
{
  /* Parent class structure */
  GstSystemClockClass parent_class;

  /* class members */
};

/* used by GSTNDSABR_TYPE_CLOCK */
GType gstndsabr_clock_get_type (void);

#endif // NDSABRCLOCK_H

