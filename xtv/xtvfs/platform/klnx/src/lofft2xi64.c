#include <linux/kernel.h> 
#include <asm/string.h> 
#include "xtvtypes.h"
#include "xi64ll.h"

void loff_t2XI64(XI64* ptarget, loff_t* porigin)
{
  memcpy(ptarget, porigin, sizeof(*ptarget));
}

void XI642loff_t(loff_t* ptarget, XI64* porigin)
{
  memcpy(ptarget, porigin, sizeof(*ptarget));
}

