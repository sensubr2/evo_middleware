/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : test
**
**  COMPOSANT    : auth_file.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: auth_file.c,v 1.6 2005/08/30 11:49:46 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 29 Aout 2005 (19:35) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/
/* Informations pour l'authentification */
/* ==================================== */
#include <port/types.h>
#include <port/internal.h>

#ifdef NO_AUTH_FILES

/* attention le "\n" à la fin de la chaine, pose un problème => boucle infinie */
/*
 * # Secrets for authentication using CHAP
 * # client        server  secret                  IP addresses
 */
char * ppp_chap_secrets = "\
# ppp chap secrets\n\
g2cnx * g2cnx\n\
* g2cnx g2cnx\n\
MHP * MHP\n\
* MHP MHP\n\
edttrainews * P123Rock\n\
* edttrainews P123Rock\n\
raitestdtt@rai * RAI0023u6\n\
* raitestdtt@rai RAI0023u6\
";

/*
 * # Secrets for authentication using PAP
 * # client   server   secret  IP addresses
 */
char * ppp_pap_secrets = "\
#pap secrets file\n\
g2cnx * g2cnx\
MHP * MHP\n\
* MHP MHP\n\
edttrainews * P123Rock\n\
* edttrainews P123Rock\
";


#endif /* NO_AUTH_FILES */

