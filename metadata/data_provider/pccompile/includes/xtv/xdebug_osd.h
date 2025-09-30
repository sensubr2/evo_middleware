#include "xtvtypes.h"

/* API for Legacy OTV Projects */
XSTATUS         XDEBUG_Set_Levels_Osd(XUSHORT cmd, char *osd_msgs /* \XRPC OUT SIZENULL SIZECONST(1024) */ );

/* Generic (& internal) API for newer projects */
XSTATUS         XDEBUG_GetOSD(XUSHORT cur_key, XUCHAR num_lines, XULONG osd_len, char * osd /* \XRPC OUT SIZENULL SIZEPARAM(osd_len) */);

/* Keys to be passed */
#define XDEBUG_KEY_INVALID 0u
#define XDEBUG_KEY_BLUE 1u
#define XDEBUG_KEY_YELLOW  2u
#define XDEBUG_KEY_RED 3u
#define XDEBUG_KEY_GREEN 4u
#define XDEBUG_KEY_ZERO 10u
#define XDEBUG_KEY_ONE 11u
#define XDEBUG_KEY_TWO 12u
#define XDEBUG_KEY_THREE 13u
#define XDEBUG_KEY_FOUR 14u
#define XDEBUG_KEY_FIVE 15u
#define XDEBUG_KEY_SIX 16u
#define XDEBUG_KEY_SEVEN 17u
#define XDEBUG_KEY_EIGHT 18u
#define XDEBUG_KEY_NINE 19u
#define XDEBUG_KEY_SELECT 20u
#define XDEBUG_KEY_STEP_RIGHT 21u
#define XDEBUG_KEY_STEP_LEFT 22u
#define XDEBUG_KEY_STEP_DOWN 23u
#define XDEBUG_KEY_STEP_UP 24u
#define XDEBUG_KEY_INFO 30u
#define XDEBUG_KEY_REWIND 40u
#define XDEBUG_KEY_FAST_FORWARD 41u
#define XDEBUG_KEY_PAUSE 42u
#define XDEBUG_KEY_CHANNEL_DOWN 50u
#define XDEBUG_KEY_CHANNEL_UP 51u
