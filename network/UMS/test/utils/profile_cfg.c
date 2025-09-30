/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 * File :        profile_cfg.c
 */

#include <stdlib.h>
#include <stdio.h>
#include <sys/stat.h>

#ifdef UMS_MEMWATCH
#include "memwatch.h"
#endif

#include "ums_test.h"
#include "profile_cfg.h"

#define CFG_PATH(x) "/NDS/config/" x

static enum ums_profile_cfg f_current_profile = UNDEF_CFG;

/** Copies the contents of the given input configuration file
 *  to the given output configuration file
 *
 * @param[in] in_filename - input configuration file.
 * @param[in] out_filename - output configuration file.
 *
 * @return 0 if successful, 1 for failure.
 */
static int set_config(const char *in_filename, const char *out_filename)
{
    int err = 1;
    char *buf;
    FILE *ifp;
    FILE *ofp;
    struct stat file_st;
    size_t size;

    ifp = fopen(in_filename, "rb");

    if (ifp == NULL)
    {
        DBG(("file \"%s\" not found\n", in_filename));
    }
    else
    {
        if (stat(in_filename, &file_st) != 0)
        {
            DBG(("file \"%s\" stat error\n", in_filename));
        }
        else
        {
            buf = malloc((size_t)file_st.st_size);
            if (buf == NULL)
            {
                DBG(("can't allocate memory for configuration file\n"));
            }
            else
            {
                size = fread(buf, 1u, (size_t)file_st.st_size, ifp);
                if (size != (size_t)file_st.st_size)
                {
                    DBG(("file \"%s\" fread error\n", in_filename));
                }
                else
                {
                    ofp = fopen(out_filename, "wb");
                    if (ofp == NULL)
                    {
                        DBG(("file \"%s\" fopen error\n", out_filename));
                    }
                    else
                    {
                        size = fwrite(buf, 1u, (size_t)file_st.st_size, ofp);
                        if (size != (size_t)file_st.st_size)
                        {
                            DBG(("file \"%s\" fwrite error\n", out_filename));
                        }
                        else
                        {
                            err = 0;
                        }

                        fclose(ofp);
                    }
                }

                free(buf);
            }
        }

        fclose(ifp);
    }

    return err;
}

int set_profile(enum ums_profile_cfg cfg)
{
    int err = 1;

    if (cfg == f_current_profile)
    {
        err = 0;
    }
    else
    {
        switch (cfg)
        {
            case DEFAULT_CFG:
                err = set_config(CFG_PATH("ums_default.cfg"),
                                 CFG_PATH("ums.cfg"));
                break;

            case UD_SHORT_LIST_CFG:
                err = set_config(CFG_PATH("ums_ud_short_list.cfg"),
                                 CFG_PATH("ums.cfg"));
                break;

            case UD_LOW_MEM_CFG:
                err = set_config(CFG_PATH("ums_ud_low_mem.cfg"),
                                 CFG_PATH("ums.cfg"));
                break;

            default:
                break;
        }

        if (err == 0)
        {
            f_current_profile = cfg;
        }
    }

    return err;
}
