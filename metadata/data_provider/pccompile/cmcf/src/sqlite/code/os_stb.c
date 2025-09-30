/*
** 2004 May 22
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**    May you do good and not evil.
**    May you find forgiveness for yourself and forgive others.
**    May you share freely, never taking more than you give.
**
******************************************************************************
**
** This file contains code that is specific to NDS STB's.
**
*/
#include "sqliteInt.h"

#if SQLITE_OS_STB               /* This file is used for NDS STB's only */

/*
** Initialize and deinitialize the operating system interface.
*/
int sqlite3_os_init(void){

  /* BFS function call intialization */
  //sqlite3_os_bfs_init();
  sqlite3_os_ofs_init();

  return SQLITE_OK;
}
int sqlite3_os_end(void){

  /* BFS end call */
  //sqlite3_os_bfs_end();
  sqlite3_os_ofs_end();

  return SQLITE_OK;
}

#endif /* SQLITE_OS_STB */

