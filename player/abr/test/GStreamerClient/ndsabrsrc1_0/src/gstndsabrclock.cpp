#include "gstndsabrclock.h"
#include <glib.h>

G_DEFINE_TYPE(GstNdsAbrClock, gstndsabr_clock, GST_TYPE_SYSTEM_CLOCK);

static GstClockTime
gstndsabrclock_get_internal_time(GstClock* clock)
{
  GstNdsAbrClock *self = GSTNDSABR_CLOCK(clock);

  GstClockTime now = 1000 * g_get_monotonic_time();
  GST_DEBUG_OBJECT(self, "get_internal_time %" GST_TIME_FORMAT, GST_TIME_ARGS(now));
  return now;
}

static void
gstndsabr_clock_class_init (GstNdsAbrClockClass *klass)
{
  GstClockClass  *clock_class = GST_CLOCK_CLASS(klass);

  clock_class->get_internal_time = GST_DEBUG_FUNCPTR(gstndsabrclock_get_internal_time);
}

static void
gstndsabr_clock_init (GstNdsAbrClock *self)
{
  GST_INFO_OBJECT(self, "Init");
}

