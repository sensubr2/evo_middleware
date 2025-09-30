/*
 * ---------------------------------------------------------------------------
 *             Copyright (c) 2000, NDS-TI ltd.
 * ---------------------------------------------------------------------------
 *
 *
 * ----------------------------------------------------------------------------
 * Date: 21-07-02 12:01PM
 * Revision: 1.0
 * File: glueproj.h for BSkyB OpenTV application iVG glue
 * ---------------------------------------------------------------------------
 */

/* Glue debug option */
/*#define IVG_DEBUG*/

/*-----------------16-06-02 12:38PM-----------------
 *                  O_ivg.c file area
 * "ENABLE_309" allows generic support for 309.
 * It MUST  always be set if ENABLE_IND or CA_FOR_ITV
 * or IVG_BMAIL will be used.
 * --------------------------------------------------*/
/*#define ENABLE_309 */                      /* Enables N3-T309 generic support */
/*#define ENABLE_IND */                      /* Enables N3-T309 Individualization (309) support */
/*#define ENABLE_CA_FOR_ITV */               /* Enables N3-T309 CA for ITV support */
/*#define ENABLE_IVG_BMAIL */            /* Enables N3-T309 iVG BMAIL support */
#define ENABLE_SSF                       /* Enables Store and Forward support */
#define ENABLE_3rd_PARTY                 /* randomEnables Third Party security functions */
#define ENABLE_BROADCAST_NOTIFICATIONS














