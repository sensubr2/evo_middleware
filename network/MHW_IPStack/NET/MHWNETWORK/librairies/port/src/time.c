/*
 * time/time.c
 *
 * Copyright (C) SGS-THOMSON Microelectronics Ltd. 1997
 *
 * Time handling functions
 */
#include <port/types.h>
#include <port/internal.h>

#ifdef ST20TP4
#include <stdlib.h>
extern unsigned int net_time_now (void);
extern unsigned int /* UT_GetTimeUs */ get_utime (void);

unsigned int net_time_now (void) /* [multi 64] */
{
  /* time_now can be called from any context */
  __asm
    {
      ldtimer;
      ret;
    }
}

unsigned int /* UT_GetTimeUs */ get_utime (void) { /* u sec*/
  register unsigned int present_time_ui32;
  __asm {
      ldc 0;
      ldclock;
      st present_time_ui32;
  }
  return(present_time_ui32);
}

#endif /* ST20TP4 */
/**
 * années bissextiles : divisibles par 4
 *                      Exception : les années divisibles par 100 ne sont pas bissextiles
 *                      Exception à l'EXCEPTION: les années divisibles par 400 sont bissextiles
 */
#define NOMBRE_AN_BISEX_DEPUIS(y) ((y)/4 - (y)/100 + (y)/400)
#define ISBISSEXTILE(an) ((!(an % 4) && (an % 100)) || !(an % 400))

static const unsigned char jours_par_mois[] = { /* année non bissexile */
	31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
};
#define NOMBRE_JOURS_PAR_MOIS(mois,an) (jours_par_mois[mois] + (ISBISSEXTILE(an) && mois == 1))

/*
 * conversion du nombre de seconde depuis le 01-01-1970 00:00:00 à une date 
 * suivant le calendrier Gregorian.
 */
void display_date(char * msg, unsigned long time) {
  int jours, mois, an;
  int heure, min, sec;

  jours = (int) (time / 86400); /* le nombre de jours (86400 = 60 * 60 * 24 => seconde / jour) */
  time -= jours * 86400; /* le reste (l'heure courante)*/

  an = 1970 + jours / 365;
  jours -= (an - 1970) * 365 + NOMBRE_AN_BISEX_DEPUIS(an - 1) - NOMBRE_AN_BISEX_DEPUIS(1970 - 1);
  if (jours < 0) {
	an -= 1;
	jours += 365 + ISBISSEXTILE(an);
  }
  /* determiner le mois de l'année en couxrt */
  for (mois = 0; mois < 11; mois++) {
	int d;

	d = jours - NOMBRE_JOURS_PAR_MOIS(mois, an);
	if (d < 0)
	  break;
	jours = d; /* à la sortie de la boucle : le nombre de jour du mois en cours*/
  }

  jours++;

  heure  = time / 3600;
  time -= heure * 3600;
  min   = time / 60;
  sec   = time - min * 60;
  MhwTraces (0, "<%s> %02d/%02d/%04d : %02dh%02dmin%02dsec \n", msg, jours, mois + 1, an, heure + 2, min, sec);
}

