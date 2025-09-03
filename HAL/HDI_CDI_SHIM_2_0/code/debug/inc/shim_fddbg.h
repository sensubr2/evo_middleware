/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  fddbg.h
*  Author              :  Babu Shanmugam
*  Originated          :  16/02/2009
*
*  Description         :  Debug module for open, close & ioctls
*
******************************************************************************/

#define MAX_DEV_LENGTH 128

typedef struct _fd_info {
    int  fd;
    char path[MAX_DEV_LENGTH];
    struct _fd_info *next, *prev;
}FD_INFO;

static FD_INFO *gfds = NULL;

#define FIND_LAST_MEM(res)                      \
{                                               \
    FD_INFO *ft = gfds;                         \
    while(ft && ft->next != NULL)ft = ft->next; \
    res = ft;                                   \
}

#define FIND_FD_MEM(_fd, res){              \
    FD_INFO *t = gfds;                      \
    while(t && (t->fd != _fd))              \
        t = t->next;                        \
    res = t;                                \
}

#define NEW_FD(_fd, pth)                            \
{                                                   \
    FD_INFO *t, *tmp;                               \
    FIND_LAST_MEM(t)                                \
    *(&tmp) = (!t)?&gfds:&(t->next);                \
    *((FD_INFO **)tmp) = malloc(sizeof(FD_INFO));   \
    memset(*((FD_INFO **)tmp), 0, sizeof(FD_INFO)); \
    (*((FD_INFO **)tmp))->fd = _fd;                 \
    strcpy((*((FD_INFO **)tmp))->path, pth);        \
    (*((FD_INFO **)tmp))->prev = t;                 \
}

#define DEL_FD(_fd)                                     \
{                                                       \
    FD_INFO *tmp = gfds, *prev, *mem;                   \
    FIND_FD_MEM(_fd, tmp);                              \
    if(tmp){                                            \
    mem = tmp;prev = tmp->prev;                         \
    if(prev)prev->next = tmp->next;                     \
    tmp = (tmp != gfds)?tmp->next:(gfds = tmp->next);   \
    free(mem);                                          \
    if(tmp)tmp->prev = prev;}                           \
}


char *gioctl_type[] = {
    "CDI_LNB",
    "CDI_FE",
    "CDI_DEMUX",
    "CDI_SECSCRAM",
    "CDI_DECODERS",
    "CDI_AUDPOPRO",
    "CDI_CLOCK",
    "CDI_SCREADER",
    "CDI_GRAPHICS",
    "CDI_ANAOUTS",
    "CDI_MEMORY",
    "CDI_USRINP",
    "CDI_USROUTP",
    "CDI_ENVCNTRL",
    "CDI_COMMS",
    "CDI_DIGIOUTS",
    "CDI_COMINT",
    "CDI_ATA",
    "CDI_AVCHIP",
};

