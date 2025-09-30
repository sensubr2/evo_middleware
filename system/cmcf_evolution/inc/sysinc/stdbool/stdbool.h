#ifndef _STDBOOL_H
#define _STDBOOL_H

#ifndef __cplusplus

#define bool    unsigned char
#define true    1U
#define false   0U

#else /* __cplusplus */

/* Supporting <stdbool.h> in C++ is a GCC extension.  */
#define _Bool   bool
#define bool    bool
#define false   false
#define true    true

#endif /* __cplusplus */

/* Signal that all the definitions are present.  */
#define __bool_true_false_are_defined   1

#endif  /* stdbool.h */

