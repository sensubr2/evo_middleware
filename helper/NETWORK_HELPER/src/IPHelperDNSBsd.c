/**
 * @file       IPHelperDNSBsd.c
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2005, 2009
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 * @project             $project $
 * @component           $component $
 * @interface           $filename$
 * @identifier          $id   $
 * @creation            $date $
 * @author              $author $
 * @version             $revision $
 * @modification        $author:$$date:$$modtime:$
 *
 * @brief       IPHELPER LIB DNS functions
 */

#include <crtip.h>
#include <errno.h>
#include <ctype.h>
#include <unistd.h>
#include <fcntl.h>
#include <arpa/inet.h>
#include <sys/stat.h>
#include <pthread.h>

#include <nds/xnet.h>
#include <IPHelperInt.h>
#include <DNSCache.h>

#define _IPHLP_WITH_DOMAIN

#ifdef _IPHLP_BUFFER_MODE
#include <crtip_fcts.h>
#endif


/****************************************/
/**************** DEFINE ****************/
/****************************************/
/* Buffer size for open in file mode */
#ifndef _IPHLP_BUFFER_MODE
#define _NETDB_FILE_BUFFER_SIZE         (1000)
#endif



/***************************************/
/**************** TYPES ****************/
/***************************************/

/* Nameserver information */
typedef struct
{
    int fd;
    char *buffer;
    pthread_mutex_t lock;
    char *curr_pos;
    int bytes_left_read;
}
NetDBFile;

#define NETDB_FILE_LOCK(pfile)    pthread_mutex_lock(&pfile->lock);
#define NETDB_FILE_UNLOCK(pfile)  pthread_mutex_unlock(&pfile->lock);


/****************************************/
/**************** STATIC ****************/
/****************************************/
/* Is the library initialized ? */
static int32_t s_IPHelperDNSInitialized = 0;

#if 0 /* SMA REMOVE */
/* Store informations about nameservers */
static struct sockaddr_storage s_NSList[XNET_DNS_MAX_NAMESERVERS];

/* Number of active DNS servers */
/* Up to XNET_DNS_MAX_NAMESERVERS */
/*static unsigned char s_NbNSServ = 0;*/

#ifdef _IPHLP_WITH_DOMAIN
/* Domain name */
/* Not used normally because the hostname */
/* passed by the client is FQN            */
static char *s_DNSDomain = "fr.nds.com";
#endif /* _IPHLP_WITH_DOMAIN */
#endif /* SMA REMOVE */

#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
void PrintResolvConf(void);
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
int setdomainname(const char *name, size_t len);
int sethostname(const char *name, size_t len);


/**************************************************/
/* Emulate the opening of a file on a file system */
/* But, in fact, it access to a buffer char*      */
/**************************************************/
static FILE *IPHlpfopen(const char *path, const char *mode)
{
#ifdef _IPHLP_BUFFER_MODE
    IPLIB_ENTER(TRACE, ("IPHlpfopen"));

    IPLIB_RETURN(TRACE, NetDBfopen(path, mode));
#else                           /* File System mode */
    NetDBFile *file;
    int flags = 0;
    int fd;

    IPLIB_ENTER(TRACE, ("IPHlpfopen"));

    if ((strchr(mode, 'r') != NULL) && (strchr(mode, '+') == NULL) && (strchr(mode, 'w') == NULL))
    {
        flags |= O_RDONLY;
    }

    if ((strchr(mode, 'w') != NULL) && (strchr(mode, '+') == NULL) && (strchr(mode, 'r') == NULL))
    {
        flags |= O_TRUNC | O_CREAT | O_WRONLY;
    }

    if ((strchr(mode, 'w') != NULL) && (strchr(mode, '+') != NULL))
    {
        flags |= O_TRUNC | O_CREAT | O_RDWR;
    }

    if ((strchr(mode, 'r') != NULL) && (strchr(mode, '+') != NULL))
    {
        flags |= O_RDWR;
    }

    /* Open the file */
    if ((fd = open(path, flags)) < 0)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
        char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
        memset(errBuf, 0, sizeof(errBuf));
        (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
        IPLIB_TRACE(("ERROR: open(%s, %s) failed : %s(%u).\n",
                    path, mode, errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
        goto error;
    }

    /* Allocate the FILE structure */
    file = (NetDBFile *) IPLIB_MALLOC(sizeof(NetDBFile));
    if (!file)
    {
        IPLIB_ERROR(("malloc(%li) failed !\n", sizeof(NetDBFile)));
        goto error;
    }

    /* Empty the structure */
    memset(file, 0, sizeof(NetDBFile));

    /* Allocate the buffer to get the file content */
    file->buffer = (char *)IPLIB_MALLOC(_NETDB_FILE_BUFFER_SIZE);
    if (!file->buffer)
    {
        IPLIB_FREE(file);
        goto error;
    }

    /* Set the file descriptor */
    file->fd = fd;
    /* Initialize the lock */
    pthread_mutex_init(&file->lock, NULL);
    /* Fill the buffer */
    if ((file->bytes_left_read = read(fd, file->buffer, _NETDB_FILE_BUFFER_SIZE)) < 0)
    {
        IPLIB_ERROR(("read() failed !\n"));
        IPLIB_FREE(file->buffer);
        IPLIB_FREE(file);
        goto error;
    }
    /* Set the current position */
    file->curr_pos = file->buffer;

    IPLIB_RETURN(TRACE, (FILE *) file);

error:
    IPLIB_RETURN(TRACE, NULL);
#endif
}


/**************************************************/
/* Emulate the closure of a file on a file system */
/* But, in fact, it frees the ressource used      */
/**************************************************/
static int IPHlpfclose(FILE * stream)
{
#ifdef _IPHLP_BUFFER_MODE
    IPLIB_ENTER(TRACE, ("IPHlpfclose"));
    IPLIB_RETURN(TRACE, NetDBfclose(stream));
#else                           /* File System mode */
    NetDBFile *file = (NetDBFile *) stream;
    int ret = 0;

    IPLIB_ENTER(TRACE, ("IPHlpfclose"));

    if (!stream)
    {
        IPLIB_ERROR(("Invalid parameter.\n"));
        ret = -1;
        goto end;
    }

    /* Destroy the mutex only if we is not more used of it */
    if (pthread_mutex_destroy(&file->lock) == EBUSY)
    {
        ret = -1;
        IPLIB_ERROR(("pthread_mutex still used: Can't destroy it.\n"));
    }
    /* Close the file */
    if (file->fd >= 0)
    {
        if (ret == 0)
            ret = close(file->fd);
        else
            close(file->fd);
    }
    file->fd = -1;
    /* Free the read buffer */
    IPLIB_FREE(file->buffer);
    /* Free the info file structure */
    IPLIB_FREE(file);

end:
    IPLIB_RETURN(TRACE, ret);
#endif
}


/*******************************************************/
/* Emulate a read access to a file                     */
/* But, in fact, it reads data from a buffer in memory */
/*******************************************************/
static char *IPHlpfgets(char *buf, int size, FILE * stream)
{
#ifdef _IPHLP_BUFFER_MODE
    IPLIB_ENTER(TRACE, ("IPHlpfgets"));
    IPLIB_RETURN(TRACE, NetDBfgets(buf, size, stream));
#else                           /* File System mode */
    int len;
    char *s;
    unsigned char *p, *t;
    NetDBFile *file = (NetDBFile *) stream;

    IPLIB_ENTER(TRACE, ("IPHlpfgets"));

    if ((size <= 0) || (!buf) || (!stream))
    {
        IPLIB_ERROR(("Invalid parameter.\n"));
        IPLIB_RETURN(TRACE, NULL);
    }

    NETDB_FILE_LOCK(file);

    s = buf;
    size--;                     /* leave space for NUL */
    while (size != 0)
    {
        /*
         * If the buffer is empty, refill it.
         */
        if ((len = file->bytes_left_read) <= 0)
        {

            file->bytes_left_read = read(file->fd, file->buffer, _NETDB_FILE_BUFFER_SIZE);
            file->curr_pos = file->buffer;
            /* EOF */
            if (file->bytes_left_read == 0)
            {
                if (s == buf)
                {
                    NETDB_FILE_UNLOCK(file);
                    IPLIB_RETURN(TRACE, NULL);
                }
                break;
            }
            len = file->bytes_left_read;
        }

        p = (unsigned char *)file->curr_pos;

        /*
         * Scan through at most n bytes of the current buffer,
         * looking for '\n'.  If found, copy up to and including
         * newline, and stop.  Otherwise, copy entire chunk
         * and loop.
         */
        if (len > size)
            len = size;
        {
            char c = p[len];
            p[len] = '\0';
            t = (void *)strchr((const char *)p, '\n');
            p[len] = c;
        }
        if (t != NULL)
        {
            len = ++t - p;
            file->bytes_left_read -= len;
            file->curr_pos = (char *)t;
            (void)memcpy((void *)s, (void *)p, len);
            s[len] = 0;
            NETDB_FILE_UNLOCK(file);
            IPLIB_RETURN(TRACE, buf);
        }
        file->bytes_left_read -= len;
        file->curr_pos += len;
        (void)memcpy((void *)s, (void *)p, len);
        s += len;
        size -= len;
    }
    *s = 0;
    NETDB_FILE_UNLOCK(file);
    IPLIB_RETURN(TRACE, buf);
#endif
}


/*********************************************************/
/* Emulate the physical erase of a file on a file system */
/* But, in fact, it frees the memory                     */
/*********************************************************/
static int IPHlpfwrite(char *buf, size_t len, FILE * stream)
{
#ifdef _IPHLP_BUFFER_MODE
    IPLIB_ENTER(TRACE, ("IPHlpfwrite"));
    IPLIB_RETURN(TRACE, NetDBfwrite(buf, len, stream));
#else                           /* File System mode */
    NetDBFile *file = (NetDBFile *) stream;
    int ret;

    IPLIB_ENTER(TRACE, ("IPHlpfwrite"));

    if (!stream || !buf || (len == 0))
    {
        IPLIB_ERROR(("Invalid parameter.\n"));
        IPLIB_RETURN(TRACE, -1);
    }

    file = (NetDBFile *) stream;

    NETDB_FILE_LOCK(file);

    if ((ret = write(file->fd, buf, len)) < 0)
    {
        IPLIB_ERROR(("write() failed !\n"));
        IPLIB_RETURN(TRACE, -1);
    }

    NETDB_FILE_UNLOCK(file);

    IPLIB_RETURN(TRACE, ret);
#endif
}


#if 0 /* NO MORE NEEDED */
static int IPHlpunlink(const char *path)
{
#ifdef _IPHLP_BUFFER_MODE
    IPLIB_ENTER(TRACE, ("IPHlpunlink"));

    if (!path)
    {
        IPLIB_ERROR(("Invalid parameter.\n"));
        IPLIB_RETURN(TRACE, -1);
    }

    IPLIB_RETURN(TRACE, NetDBunlink(path));
#else
    IPLIB_ENTER(TRACE, ("IPHlpunlink"));
    IPLIB_RETURN(TRACE, 0);
#endif
}
#endif /* 0 NO MORE NEEDED */

#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
void PrintResolvConf(void)
{
    FILE *fp;
    char buf[XNET_BUFSIZ];

    IPLIB_ENTER(TRACE, ("PrintResolvConf"));

    IPLIB_MESSAGE(("File : %s\n", _PATH_RESCONF));
    IPLIB_MESSAGE(("-------------------------\n"));

    /* Open resolv.conf */
    if ((fp = IPHlpfopen(_PATH_RESCONF, "r")) != NULL)
    {
        /* Read the config file */
        while (IPHlpfgets(buf, sizeof(buf), fp) != NULL)
            IPLIB_MESSAGE(("%s", buf));
        if (buf[strlen(buf)] != '\n')
            printf("\n");

        /* Close resolv.conf */
        (void)IPHlpfclose(fp);
    }

    IPLIB_MESSAGE(("---------- EOF ----------\n"));

    IPLIB_VOID_RETURN(TRACE);
}
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */

int sethostname(const char *name, size_t len)
{
    IPLIB_ENTER(MESSAGE, ("sethostname"));
    IPLIB_MESSAGE(("Operation not yet supported!\n"));
    IPLIB_RETURN(MESSAGE, 0);
}
int setdomainname(const char *name, size_t len)
{
    IPLIB_ENTER(MESSAGE, ("setdomainname"));
    IPLIB_MESSAGE(("Operation not yet supported!\n"));
    IPLIB_RETURN(MESSAGE, 0);
}


/* Read information from the resolv.conf  */
/* And populate the nslist structure      */
/* Return the number of nameservers found */
/* or a value lower than 0 on error       */
static int GetNSInfos(
    struct sockaddr_storage   * const nslist,
    const uint8_t                     maxns,
    char                      * const domainname,
    const size_t                      maxdomainnamesize,
    char                      * const searchlist,
    const size_t                      maxsearchlistsize,
    char                      * const sortlist,
    const size_t                      maxsortlistsize,
    char                      * const optionslist,
    const size_t                      maxoptionslistsize)
{
    FILE *l_fp = NULL;
    char *l_cp = NULL;
    char *l_buf = NULL;
    int l_nserv = 0;      /* number of nameserver records read from file */

    IPLIB_ENTER(MESSAGE, ("GetNSInfos"));

#ifdef _NETWORK_HELPER_DEBUG
    if ((nslist == NULL) || (maxns > XNET_DNS_MAX_NAMESERVERS))
    {
        IPLIB_ERROR(("Invalid parameter.\n"));
        l_nserv = -1;
        goto error;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    l_buf = (char *)IPLIB_MALLOC(XNET_BUFSIZ+1);
    if (l_buf == NULL)
    {
        IPLIB_ERROR(("Can't allocate the buffer.\n"));
        l_nserv = -1;
        goto error;
    }

    /* Open resolv.conf */
    if ((l_fp = IPHlpfopen(_PATH_RESCONF, "r")) != NULL)
    {

#define MATCH(line, name) \
        (!strncmp(line, name, strlen(name)) && \
        (line[strlen(name)] == ' ' || \
         line[strlen(name)] == '\t'))

        /* Read the config file */
        while (IPHlpfgets(l_buf, XNET_BUFSIZ, l_fp) != NULL)
        {
            /* Skip comments */
            if (*l_buf == ';' || *l_buf == '#')
                continue;
            /* Skip comments */
            if (*l_buf == EOF)
                break;
            /* Read nameservers to query */
            if (nslist!=NULL &&
                l_nserv < maxns &&
                0 < maxns && maxns <= XNET_DNS_MAX_NAMESERVERS &&
                MATCH(l_buf, "nameserver"))
            {
                char *l_q;

                l_cp = l_buf + strlen("nameserver");
                while (*l_cp == ' ' || *l_cp == '\t')
                    l_cp++;
                if ((*l_cp == '\0') || (*l_cp == '\n'))
                    continue;
                if (*l_cp == EOF)
                    break;
                for (l_q = l_cp; *l_q; l_q++)
                {
                    if (*l_q == EOF)
                        break;
                    if (!isdigit(*l_q) && *l_q != '.' && *l_q != ':')
                    {
                        *l_q = '\0';
                        break;
                    }
                }
                /* Check the nameserver IP address */
                if (inet_pton(AF_INET, l_cp,
                    (void *)&(((struct sockaddr_in *)(&nslist[l_nserv]))->sin_addr)) > 0)
                {
                    nslist[l_nserv].ss_family = AF_INET;
                    nslist[l_nserv].ss_len = sizeof(struct sockaddr_in);
                    l_nserv++;
                }
                else if (inet_pton(AF_INET6, l_cp,
                        (void *)&(((struct sockaddr_in6 *)(&nslist[l_nserv]))->sin6_addr)) > 0)
                {
                    nslist[l_nserv].ss_family = AF_INET6;
                    nslist[l_nserv].ss_len = sizeof(struct sockaddr_in6);
                    l_nserv++;
                }
#ifdef _NETWORK_HELPER_DEBUG
                else
                {
                    IPLIB_ERROR(("The resolv.conf file contains error ?!\n"));
                    l_nserv = -1;
                    goto error;
                }
#endif /* _NETWORK_HELPER_DEBUG */
            }
            else if (domainname != NULL &&
                     maxdomainnamesize != 0 &&
                     MATCH(l_buf, "domain"))
            {
                char *l_q;

                l_cp = l_buf + strlen("domain");
                while (*l_cp == ' ' || *l_cp == '\t')
                    l_cp++;
                if ((*l_cp == '\0') || (*l_cp == '\n'))
                    continue;
                if (*l_cp == EOF)
                    break;
                for (l_q = l_cp; *l_q; l_q++)
                {
                    if (*l_q == '\n' || *l_q == '\r' || *l_q == '\0')
                    {
                        *l_q = '\0';
                        break;
                    }
                    if (*l_q == EOF)
                        break;
                }
#ifdef _NETWORK_HELPER_DEBUG
                if ((strlen(l_cp)+1) > maxdomainnamesize)
                {
                    IPLIB_ERROR(("The domain in resolv.conf file is too big to be copied in domainname!\n"));
                    l_nserv = -1;
                    goto error;
                }
#endif /* _NETWORK_HELPER_DEBUG */
                strncpy(domainname, l_cp, maxdomainnamesize);
                *(domainname + strlen(l_cp)) = '\0';
            }
            else if (searchlist != NULL &&
                     maxsearchlistsize != 0 &&
                     MATCH(l_buf, "search"))
            {
                char *l_q;

                l_cp = l_buf + strlen("search");
                while (*l_cp == ' ' || *l_cp == '\t')
                    l_cp++;
                if ((*l_cp == '\0') || (*l_cp == '\n'))
                    continue;
                if (*l_cp == EOF)
                    break;
                for (l_q = l_cp; *l_q; l_q++)
                {
                    if (*l_q == '\n' || *l_q == '\r' || *l_q == '\0')
                    {
                        *l_q = '\0';
                        break;
                    }
                    if (*l_q == EOF)
                        break;
                }
#ifdef _NETWORK_HELPER_DEBUG
                if ((strlen(l_cp)+1) > maxsearchlistsize)
                {
                    IPLIB_ERROR(("The search list in resolv.conf file is too big to be copied in searchlist!\n"));
                    l_nserv = -1;
                    goto error;
                }
#endif /* _NETWORK_HELPER_DEBUG */
                strncpy(searchlist, l_cp, maxsearchlistsize);
                *(searchlist + strlen(l_cp)) = '\0';
            }
            else if (sortlist != NULL &&
                     maxsortlistsize != 0 &&
                     MATCH(l_buf, "sortlist"))
            {
                char *l_q;

                l_cp = l_buf + strlen("sortlist");
                while (*l_cp == ' ' || *l_cp == '\t')
                    l_cp++;
                if ((*l_cp == '\0') || (*l_cp == '\n'))
                    continue;
                if (*l_cp == EOF)
                    break;
                for (l_q = l_cp; *l_q; l_q++)
                {
                    if (*l_q == '\n' || *l_q == '\r' || *l_q == '\0')
                    {
                        *l_q = '\0';
                        break;
                    }
                    if (*l_q == EOF)
                        break;
                }
#ifdef _NETWORK_HELPER_DEBUG
                if ((strlen(l_cp)+1) > maxsortlistsize)
                {
                    IPLIB_ERROR(("The sort list in resolv.conf file is too big to be copied in sortlist!\n"));
                    l_nserv = -1;
                    goto error;
                }
#endif /* _NETWORK_HELPER_DEBUG */
                strncpy(sortlist, l_cp, maxsortlistsize);
                *(sortlist + strlen(l_cp)) = '\0';
            }
            else if (optionslist != NULL &&
                     maxoptionslistsize != 0 && 
                     MATCH(l_buf, "options"))
            {
                char *l_q;

                l_cp = l_buf + strlen("options");
                while (*l_cp == ' ' || *l_cp == '\t')
                    l_cp++;
                if ((*l_cp == '\0') || (*l_cp == '\n'))
                    continue;
                if (*l_cp == EOF)
                    break;
                for (l_q = l_cp; *l_q; l_q++)
                {
                    if (*l_q == '\n' || *l_q == '\r' || *l_q == '\0')
                    {
                        *l_q = '\0';
                        break;
                    }
                    if (*l_q == EOF)
                        break;
                }
#ifdef _NETWORK_HELPER_DEBUG
                if ((strlen(l_cp)+1) > maxoptionslistsize)
                {
                    IPLIB_ERROR(("The option list in resolv.conf file is too big to be copied in optionslist!\n"));
                    l_nserv = -1;
                    goto error;
                }
#endif /* _NETWORK_HELPER_DEBUG */
                strncpy(optionslist, l_cp, maxoptionslistsize);
                *(optionslist + strlen(l_cp)) = '\0';
            }
        }
    }
error:
#undef MATCH
    /* Free the allocated buffer */
    if (l_buf != NULL)
        IPLIB_FREE(l_buf);
    /* Close resolv.conf */
    if (l_fp != NULL)
        (void)IPHlpfclose(l_fp);

    IPLIB_RETURN(MESSAGE, l_nserv);
}


/* Write information of nameservers to resolv.conf  */
/* Return 0 on success or a negative value on error */
static int32_t WriteResolvConf(
    const struct sockaddr_storage   * const nslist,
    const uint8_t                           nsNum,
    const char                      * const domainname,
    const char                      * const searchlist,
    const char                      * const sortlist,
    const char                      * const optionslist)
{
    int l_allocLen = 0, l_i;
    char *l_tmp = NULL, *l_buf = NULL;
    FILE *l_fp;
    int32_t l_ret = 0;

    IPLIB_ENTER(MESSAGE, ("WriteResolvConf"));

#ifdef _NETWORK_HELPER_DEBUG
    /* Check the input parameter */
    if (!nslist && nsNum != 0)
    {
        IPLIB_ERROR(("Invalid parameter.\n"));
        errno = EINVAL;
        IPLIB_RETURN(MESSAGE, -1);
    }
    if (nsNum > XNET_DNS_MAX_NAMESERVERS)
    {
        IPLIB_ERROR(("Invalid parameter.\n"));
        errno = EINVAL;
        IPLIB_RETURN(MESSAGE, -1);
    }
#endif /* _NETWORK_HELPER_DEBUG */

    /* Computing the required size of the file */
    /* Line with 'domain' */
    if ((domainname != NULL) &&
        (strlen(domainname) > 0))
        l_allocLen += strlen("domain ") + strlen(domainname) + 2; /* 2 = '\n' + '\r' */
    /* Line with 'search' */
    if ((searchlist != NULL) &&
        (strlen(searchlist) > 0))
        l_allocLen += strlen("search ") + strlen(searchlist) + 2;
    /* Lines with 'nameserver' */
    l_allocLen += nsNum*(sizeof("nameserver ") + INET6_ADDRSTRLEN + 1);
    /* Line with 'sortlist' */
    if ((sortlist != NULL) &&
        (strlen(sortlist) > 0))
        l_allocLen += strlen("sortlist ") + strlen(sortlist) + 2;
    /* Line with 'options' */
    if ((optionslist != NULL) &&
        (strlen(optionslist) > 0))
        l_allocLen += strlen("options ") + strlen(optionslist) + 2;

    if (l_allocLen != 0)
    {
        /* Allocating the buffer to write the file */
        l_tmp = l_buf = (char *)IPLIB_MALLOC(l_allocLen);
        if (!l_buf)
        {
            IPLIB_ERROR(("Not enough memory !\n"));
            errno = ENOMEM;
            l_ret = -1;
            goto end;
        }

        memset(l_buf, 0, l_allocLen);

#define WRITE_VALUE_AND_MOVE( pointer , keyword , value ) \
        do { \
            if ((value != NULL) && \
                    (strlen(value) > 0)) \
            { \
                sprintf( pointer , keyword " %s\n", value ); \
                IPLIB_MESSAGE((keyword " %s\n", value)); \
                pointer = pointer + strlen( keyword ) + strlen( value ) + 2; \
            } \
        } while (0)

#define WRITE_STRING_AND_MOVE( pointer , string ) \
        do { \
            sprintf( pointer , string ); \
            pointer = pointer + strlen( string ); \
        } while (0)

        /* Writing into the buffer */
        /* Add line for domain */
        WRITE_VALUE_AND_MOVE(l_tmp, "domain", domainname);
        /* Add line for domain */
        WRITE_VALUE_AND_MOVE(l_tmp, "search", searchlist);

        for (l_i = 0; l_i < nsNum; l_i++)
        {
#if 0 /* SMA REMOVE */
            if (nslist[i].Family == AF_INET)
            {
                char *straddr = inet_ntoa(nslist[i].u.Sin);
                printf(" inet_ntoa(%x.%x.%x.%x)= %s \n",
                        (unsigned char) *( (char *)&nslist[i].u.Sin ),
                        (unsigned char) *( (char *)(&nslist[i].u.Sin) +1),
                        (unsigned char) *( (char *)(&nslist[i].u.Sin) +2),
                        (unsigned char) *( (char *)(&nslist[i].u.Sin) +3),
                        straddr );


                strcat(l_tmp, "nameserver ");
                strcat(l_tmp, straddr);
                strcat(l_tmp, "\n");
            }
#endif
            WRITE_STRING_AND_MOVE(l_tmp, "nameserver ");
            switch(nslist[l_i].ss_family)
            {
                case AF_INET:
                {
                    struct sockaddr_in *sin =
                            (struct sockaddr_in *)&(nslist[l_i]);
                    const char *error = 
                            inet_ntop(nslist[l_i].ss_family,
                                    (const void *)&(sin->sin_addr),
                                    l_tmp, INET_ADDRSTRLEN);
                    if ( error == NULL )
                        IPLIB_INFO(("Can't parse address !\n"));
                    else
                    {
                        IPLIB_MESSAGE(("%u nameserver: %s.\n", l_i+1, error));
                        l_tmp += strlen(error);
                    }
                    break;
                }
                case AF_INET6:
                {
                    struct sockaddr_in6 *sin6 =
                            (struct sockaddr_in6 *)&(nslist[l_i]);
                    const char *error = 
                            inet_ntop(nslist[l_i].ss_family,
                                    (const void *)&(sin6->sin6_addr),
                                    l_tmp, INET6_ADDRSTRLEN);
                    if ( error == NULL )
                        IPLIB_ERROR(("Can't parse address !\n"));
                    else
                    {
                        IPLIB_MESSAGE(("%u nameserver: %s.\n", l_i, error));
                        l_tmp += strlen(error);
                    }
                    break;
                }
            }
            WRITE_STRING_AND_MOVE(l_tmp, "\n");
        }
        /* Add line for domain */
        WRITE_VALUE_AND_MOVE(l_tmp, "sortlist", sortlist);
        /* Add line for domain */
        WRITE_VALUE_AND_MOVE(l_tmp, "options", optionslist);

#undef WRITE_VALUE_AND_MOVE
#undef WRITE_STRING_AND_MOVE
    }

    /* Try to create the /etc directory if need to create resolv.conf */
    mkdir("/etc", 0755);
    /* Ignore erreur */
    errno = 0;

    /* Writing the buffer in the file */
    if ((l_fp = IPHlpfopen(_PATH_RESCONF, "rw+")) != NULL)
    {
        if (l_allocLen != 0)
        {
            IPLIB_TRACE(("write '%s'  ... in resolv.conf.\n", l_buf));
            if (IPHlpfwrite(l_buf, strlen(l_buf) + 1, l_fp) < 0)
            {
                IPLIB_ERROR(("IPHlpfwrite failed !\n"));
                l_ret = -1;
                goto end;
            }
        }
        else
        {
            IPLIB_TRACE(("Erase resolv.conf.\n"));
        }
        (void)IPHlpfclose(l_fp);
    }
    else
    {
        IPLIB_ERROR(("IPHlpfopen failed: Can't open or write "
                     "into the file %s.\n",
                    _PATH_RESCONF));
        l_ret = -1;
        goto end;
    }
    IPLIB_MESSAGE(("Resolv.conf has been successfully written.\n"));


    /* Update the resolv.conf */
    /* WriteResolvConf(l_buf); *//* In file mode */
    /* files_resolv_conf = l_buf;  *//* In buffer mode */
end:
    if (l_buf)
        IPLIB_FREE(l_buf);
    IPLIB_RETURN(MESSAGE, l_ret);
}


#if 0 /* SMA REMOVE */
#define NB_DOTS_IN_FQN      (1)

/* Check if the hostname is in FQN format */
/* Count the number of dots in the string */
static int IsFQN(const char *hostname)
{
    int i, found = 0;

    IPLIB_ENTER(TRACE, ("IsFQN"));

    if (!hostname)
    {
        IPLIB_RETURN(TRACE, 0);
    }

    for (i = 0; hostname[i]; i++)
    {
        if (hostname[i] == '.')
            found++;
    }

    IPLIB_RETURN(TRACE, (found >= NB_DOTS_IN_FQN) ? 1 : 0);
}


static int32_t xnet_dns_fill_entries(
    XNetHostEntry   *entry,
    struct hostent  *hostEntry )
{
    int                                l_i;
    XNetHostName        *l_host_name;
        XNetHostAddress *l_host_addr;

    IPLIB_ENTER(INFO, ("xnet_dns_fill_entries"));
/*
printf("xnet_dns_fill_entries entry->numNames=%d.\n",entry->numNames);
printf("xnet_dns_fill_entries entry->numAddresses=%d.\n",entry->numAddresses);
*/
    entry->numNamesReturned = 0;
    entry->numAddressesReturned = 0;
    
    l_host_name = entry->names;
    snprintf(   (char *)&(l_host_name[0]),
                XNET_HOSTNAME_MAX,
                hostEntry->h_name );
    entry->numNamesReturned++;
    l_i = 0;
    IPLIB_MESSAGE(("xnet_dns_fill_entries entry->names[0]=%s.\n",
            l_host_name));

    while ( ( entry->numNamesReturned < entry->numNames ) &&
            (hostEntry->h_aliases[l_i]) )
    {
                l_host_name++;
        snprintf(   (char *)l_host_name,
                    XNET_HOSTNAME_MAX,
                    hostEntry->h_aliases[l_i] );
        l_i++;
        entry->numNamesReturned++;
        IPLIB_MESSAGE(("xnet_dns_fill_entries found %s.\n",
            &(entry->names[l_i+1])));
    }
    
    l_i = 0;
    l_host_addr = entry->addresses;

    while( ( entry->numAddressesReturned < entry->numAddresses ) &&
            (hostEntry->h_addr_list[l_i] ) )
    {
        if ( hostEntry->h_addrtype == AF_INET )
        {
            l_host_addr->addressType = AF_INET;
            memcpy( &(l_host_addr->address),
                    hostEntry->h_addr_list[l_i],
                    4 );
        }
        else
        {
            IPLIB_ERROR(("xnet_dns_fill_entries bad h_addrtype.\n"));
        }
        l_i++;
        l_host_addr++;
        entry->numAddressesReturned++;
    }
/*printf("xnet_dns_fill_entries entry->numNamesReturned=%d.\n",entry->numNamesReturned);
printf("xnet_dns_fill_entries entry->numAddressesReturned=%d.\n",entry->numAddressesReturned);
*/
    IPLIB_RETURN(INFO, 0);
}
#endif


/*****************************************************************/
/*           I P    H E L P E R    I N T E R F A C E             */
/*****************************************************************/

int32_t IPHelperDNSInit(void)
{
    int32_t l_ret = 0;
    IPLIB_ENTER(MESSAGE, ("IPHelperDNSInit"));

    if (s_IPHelperDNSInitialized > 0)
    {
        IPLIB_MESSAGE(("IP Helper DNS Library already initialized(%li).\n",
                    s_IPHelperDNSInitialized));
        goto end;
    }

#if 0 /* SMA REMOVE */
    /* Nameservers list */
    memset(&s_NSList, 0, sizeof(s_NSList));

    /* Initialize memory managment functions */
    if (MhwDNSCacheInit() < 0)
    {
        IPLIB_ERROR(("DNS Cache initialization failed !\n"));
        l_ret = -1;
        goto end;
    }

#ifdef _IPHLP_BUFFER_MODE
    /* Initialize NetDB lib */
    if (NetDBInit() < 0)
    {
        IPLIB_ERROR(("Initialization of NetDB failed !\n"));
        l_ret = -1;
        goto end;
    }
#endif
#endif

    IPLIB_MESSAGE(("IP Helper DNS Library initialized(%li).\n",
                s_IPHelperDNSInitialized));

end:
    s_IPHelperDNSInitialized++;

    IPLIB_RETURN(MESSAGE, l_ret);
}

int32_t IPHelperDNSTerm(void)
{
    IPLIB_ENTER(MESSAGE, ("IPHelperDNSTerm"));

    if (s_IPHelperDNSInitialized > 0)
    {
        s_IPHelperDNSInitialized--;
        IPLIB_MESSAGE(("IP Helper DNS Library terminated(%li).\n",
                    s_IPHelperDNSInitialized));
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        IPLIB_MESSAGE(("IP Helper DNS Library not yet initialized(%li).\n",
                    s_IPHelperDNSInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */

    IPLIB_RETURN(MESSAGE, 0);
}

/*****************/
/* DNS functions */
/*****************/
int32_t xnet_dns_set_hostname(const XNetHostName hostname)
{
    int32_t                      l_ret = 0;
    int8_t                       l_nbServResolv = 0;
    struct sockaddr_storage     *l_nsResolvConf = NULL;
    char                        *l_domainname = NULL, *l_searchlist = NULL, *l_sortlist = NULL, *l_optionslist = NULL, *l_cp = NULL;

    IPLIB_ENTER(INFO, ("xnet_dns_set_hostname"));

#ifdef _NETWORK_HELPER_DEBUG
#if 0 /* SMA REMOVE FROM ICD Issue2 */
    /* Checking if we can do privileged operations */
    if (!IsSuperUser())
    {
        IPLIB_ERROR(("Insufficient privileges.\n"));
        errno = EPERM;
        l_ret = (-1);
        goto end;
    }
#endif /* SMA REMOVE FROM ICD Issue2 */
    /* Checking the parameter */
    if (strlen(hostname) > HOST_NAME_MAX)
    {
        IPLIB_ERROR(("Invalid argument: strlen(hostname) > HOST_NAME_MAX.\n"));
        errno = EINVAL;
        l_ret = (-1);
        goto end;
    }

#endif /* _NETWORK_HELPER_DEBUG */
    IPLIB_TRACE(("Setting the hostname: "));
#ifdef _NETWORK_HELPER_DEBUG
    l_ret = (int32_t)
#endif
    sethostname((const char *)hostname, strlen(hostname));
#ifdef _NETWORK_HELPER_DEBUG
    if (l_ret < 0)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
        memset(errBuf, 0, sizeof(errBuf));
        (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
        IPLIB_ERROR(("error sethostname: %s.\n", errBuf));
#endif  /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
        printf("KO\n");
#endif  /* IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL */
        l_ret = -1;
    }
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
    else
        printf("OK\n");
#endif  /* IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL */
#endif  /* _NETWORK_HELPER_DEBUG */

#ifdef _IPHLP_WITH_DOMAIN
#define ALLOC_AND_CHECK( pointer , size ) \
    do { \
        pointer = IPLIB_MALLOC( size ); \
        if (! pointer ) \
        { \
            IPLIB_ERROR(("Insufficient memory.\n")); \
            errno = ENOMEM; \
            l_ret = (-1); \
            goto end; \
        } \
        memset( pointer, 0,  size ); \
    } while(0)

    /*
     * Allocating all required structures to collect
     * all information from the file resolv.conf...
     */
    ALLOC_AND_CHECK(l_nsResolvConf,
    XNET_DNS_MAX_NAMESERVERS * sizeof(struct sockaddr_storage));
    ALLOC_AND_CHECK(l_domainname, HOST_NAME_MAX);
    ALLOC_AND_CHECK(l_searchlist, XNET_BUFSIZ);
    ALLOC_AND_CHECK(l_sortlist, XNET_BUFSIZ);
    ALLOC_AND_CHECK(l_optionslist, XNET_BUFSIZ);

#undef ALLOC_AND_CHECK

#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    PrintResolvConf();
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
    /* Get all information already in the resolv.conf file */
    l_nbServResolv = GetNSInfos(l_nsResolvConf, XNET_DNS_MAX_NAMESERVERS,
                                l_domainname, HOST_NAME_MAX,
                                l_searchlist, XNET_BUFSIZ,
                                l_sortlist, XNET_BUFSIZ,
                                l_optionslist, XNET_BUFSIZ);
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    if (l_nbServResolv < 0)
    {
        IPLIB_MESSAGE(("Can't parse resolv.conf file.\n"));
        IPLIB_MESSAGE(("The file may be empty or not present.\n"));
    }
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
    
    if (l_nbServResolv >= 0)
    {
        char *l_p_search = NULL;
        /* Extracting the domain name from the hostname */
        l_cp = (char *)hostname;
        while((*l_cp != '\0') &&
              (*l_cp != '.') &&
              (*l_cp != EOF))
            l_cp++;
        if (*l_cp == '.')
        {
            uint16_t ll_domain_name_len = 0;
            l_cp++;
            /* Adding the domain name to searchlist */
            ll_domain_name_len = strlen(l_cp);
            if ((ll_domain_name_len < HOST_NAME_MAX) ||
                (ll_domain_name_len > 0))
            {
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
                l_ret = (int32_t)
#endif
                    setdomainname(l_cp, ll_domain_name_len);
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
                if (l_ret != 0)
                    IPLIB_MESSAGE(("Can't set the domain name.\n"));
#endif
                /* First of all, avoid redundancy */
                l_p_search = strstr(l_searchlist, l_cp);
                if (l_p_search != NULL)
                {
                    l_p_search += ll_domain_name_len;
                    /* Secondly delete redundancy */
                    while ((l_p_search = strstr(l_p_search, l_cp)) != NULL)
                        memmove(l_p_search,
                                l_p_search + ll_domain_name_len,
                                ll_domain_name_len);
                }
                else
                {
                    if (l_searchlist[0] != '\0')
                        strcat(l_searchlist, " ");
                    if (strlen(l_cp) <= (XNET_BUFSIZ-strlen(l_searchlist)-strlen(l_domainname)))
                        strcat(l_searchlist, l_cp);
                }
                /*
                 * Despite, the domain name will be override by serach line,
                 * we keep the domain name by stocking it in the line.
                 * By this way, we can remove the old one when it changes.
                 */
                if (strncmp(l_cp, l_domainname, ll_domain_name_len) != 0)
                {
                    /* The domain name has change so remove the old one */
                    uint8_t ll_old_domain_name_len = strlen(l_domainname);
                    if (ll_old_domain_name_len != 0)
                    {
                        /* Avoid to look for an empty domain name BUG in strstr */
                        l_p_search = l_searchlist;
                        while ((l_p_search = strstr(l_p_search, l_domainname)) != NULL)
                        {
                            /*
                             * Move only if the domain match a whole word.
                             * Move one more character to copy the end of line or
                             * the space just after.
                             */
                            if (((l_p_search[ll_old_domain_name_len] == ' ') ||
                                 (l_p_search[ll_old_domain_name_len] == '\0')) &&
                                (l_p_search[-1] == ' '))
                            {
                                /* It's a whole word, so remove it */
                                memmove(l_p_search,
                                        l_p_search + ll_old_domain_name_len + 1,
                                        strlen(l_p_search + ll_old_domain_name_len + 1) + 1);
                            }
                            else
                            {
                                /* It isn't a whole word, so jump it */
                                l_p_search = &(l_p_search[ll_old_domain_name_len]);
                            }
                        }
                    }
                }
                strncpy(l_domainname, l_cp, ll_domain_name_len);
            }
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
            else
                IPLIB_ERROR(("No enough space available in search list "\
                             "to add the new domainname.\n"));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
        }
        /* Writing the file resolv.conf... */
        if (strlen(l_domainname) == 0)
            IPLIB_FREE(l_domainname);
        if (strlen(l_searchlist) == 0)
            IPLIB_FREE(l_searchlist);
        if (strlen(l_sortlist) == 0)
            IPLIB_FREE(l_sortlist);
        if (strlen(l_optionslist) == 0)
            IPLIB_FREE(l_optionslist);
#ifdef _NETWORK_HELPER_DEBUG
        l_ret =
#endif
            WriteResolvConf(l_nsResolvConf,
                            l_nbServResolv,
                            l_domainname,
                            l_searchlist,
                            l_sortlist,
                            l_optionslist);
#ifdef _NETWORK_HELPER_DEBUG
        if (l_ret < 0)
        {
            IPLIB_ERROR(("Can't update the domain name in resolv.conf.\n"));
            errno = ENOMEM;
        }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
        PrintResolvConf();
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
#endif /* _NETWORK_HELPER_DEBUG */
    }
#endif /* _IPHLP_WITH_DOMAIN */
end:
    if (l_nsResolvConf != NULL)
        IPLIB_FREE(l_nsResolvConf);
    if (l_domainname != NULL)
        IPLIB_FREE(l_domainname);
    if (l_searchlist != NULL)
        IPLIB_FREE(l_searchlist);
    if (l_sortlist != NULL)
        IPLIB_FREE(l_sortlist);
    if (l_optionslist != NULL)
        IPLIB_FREE(l_optionslist);
    IPLIB_RETURN(INFO, l_ret);
}


int32_t xnet_dns_set_servers(
    const struct sockaddr_storage   * const addresses,
    const uint8_t                           numAddresses)
{
    struct sockaddr_storage     *l_nsResolvConf = NULL;
#ifdef _NETWORK_HELPER_DEBUG
    int8_t                       l_nbServResolv = 0, l_i = 0;
#endif
    char                        *l_domainname = NULL, *l_searchlist = NULL;
    char                        *l_sortlist = NULL, *l_optionslist = NULL;
    int32_t                      l_ret = 0;

    IPLIB_ENTER(INFO, ("xnet_dns_set_server"));

#ifdef _NETWORK_HELPER_DEBUG
#if 0 /* SMA REMOVE FROM ICD Issue2 */
    /* Checking if we can do privileged operations */
    if (!IsSuperUser())
    {
        IPLIB_ERROR(("Insufficient privileges.\n"));
        errno = EPERM;
        l_ret = (-1);
        goto end;
    }
#endif /* SMA REMOVE FROM ICD Issue2 */
    /* Checking the parameters */
    if ((addresses == NULL) &&
        (numAddresses != 0))
    {
        IPLIB_ERROR(("Invalid parameter: addresses = NULL.\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
    if (numAddresses > XNET_DNS_MAX_NAMESERVERS)
    {
        IPLIB_ERROR(("Invalid parameter: numAddresses > XNET_DNS_MAX_NAMESERVERS.\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
#define ALLOC_AND_CHECK( pointer , size ) \
    do { \
        pointer = IPLIB_MALLOC( size ); \
        if (! pointer ) \
        { \
            IPLIB_ERROR(("Insufficient memory.\n")); \
            errno = ENOMEM; \
            l_ret = (-1); \
            goto end; \
        } \
        memset( pointer, 0,  size ); \
    } while(0)

    /*
     * Allocating all required structures to collect
     * all information from the file resolv.conf...
     */
    ALLOC_AND_CHECK(l_nsResolvConf,
    XNET_DNS_MAX_NAMESERVERS * sizeof(struct sockaddr_storage));
    ALLOC_AND_CHECK(l_domainname, HOST_NAME_MAX);
    ALLOC_AND_CHECK(l_searchlist, XNET_BUFSIZ);
    ALLOC_AND_CHECK(l_sortlist, XNET_BUFSIZ);
    ALLOC_AND_CHECK(l_optionslist, XNET_BUFSIZ);

#undef ALLOC_AND_CHECK

    /* Get all information already in the resolv.conf file */
#ifdef _NETWORK_HELPER_DEBUG
    l_nbServResolv =
#endif
    GetNSInfos( l_nsResolvConf, XNET_DNS_MAX_NAMESERVERS,
                    l_domainname, HOST_NAME_MAX,
                    l_searchlist, XNET_BUFSIZ,
                    l_sortlist, XNET_BUFSIZ,
                    l_optionslist, XNET_BUFSIZ);
#ifdef _NETWORK_HELPER_DEBUG
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    PrintResolvConf();
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
    if (l_nbServResolv < 0)
    {
        IPLIB_ERROR(("The resolv.conf file contains error ?!\n"));
        IPLIB_RETURN(INFO, -1);
    }

    IPLIB_TRACE(("In resolv.conf:\n"));
    IPLIB_TRACE((" - Nb Servers = %d.\n", l_nbServResolv));
    if (l_nbServResolv > 0)
    {
        char addr[INET6_ADDRSTRLEN];

        for (l_i = 0; l_i < l_nbServResolv; l_i++)
        {
            memset(addr, 0, sizeof(addr));

            switch (l_nsResolvConf[l_i].ss_family)
            {
                case AF_INET:
                {
                   inet_ntop(l_nsResolvConf[l_i].ss_family,
                       (const void *)&(((struct sockaddr_in *)&l_nsResolvConf[l_i])->sin_addr),
                        addr, INET_ADDRSTRLEN);
                    IPLIB_TRACE((" - Server %d = %s.\n", l_i, addr));
                    break;
                }
                case AF_INET6:
                {
                    inet_ntop(l_nsResolvConf[l_i].ss_family,
                        (const void *)&(((struct sockaddr_in6 *)&l_nsResolvConf[l_i])->sin6_addr),
                        addr, INET6_ADDRSTRLEN);
                    IPLIB_TRACE((" - Server %d = %s.\n", l_i, addr));
                    break;
                }
            }
        }
    }
#endif /* _NETWORK_HELPER_DEBUG */

#if 0 /* SMA REMOVE */
    /* We update the local structure s_NSList in case where it is empty */
    /* with the file resolv.conf                                        */
    memset(&s_NSList, 0, sizeof(s_NSList));
    s_NbNSServ = nbServResolv;
    for (i = 0; i < nbServResolv; i++)
    {
printf("copying nsResolvConf in s_NSList for index %d.\n",i);
        memcpy( (void *)&s_NSList[i],
                    (void *)&nsResolvConf[i],
                    sizeof(nsResolvConf[i]));
        s_NSList[i].ss_family = AF_INET;
    }

    /* Set the new ns server information in the local structure */
    s_NSList[priority].Family = AF_INET;
    memcpy( &(s_NSList[priority].u.Sin),
            &(serverAddr->address),
            sizeof((s_NSList[priority].u.Sin)));
    s_NSList[priority].Port = port;
#endif

    if (strlen(l_domainname) == 0)
        IPLIB_FREE(l_domainname);
    if (strlen(l_searchlist) == 0)
        IPLIB_FREE(l_searchlist);
    if (strlen(l_sortlist) == 0)
        IPLIB_FREE(l_sortlist);
    if (strlen(l_optionslist) == 0)
        IPLIB_FREE(l_optionslist);
    /* Update resolv.conf */
#ifdef _NETWORK_HELPER_DEBUG
    l_ret =
#endif
        WriteResolvConf(addresses,
                        numAddresses <= XNET_DNS_MAX_NAMESERVERS ? numAddresses : XNET_DNS_MAX_NAMESERVERS,
                        l_domainname,
                        l_searchlist,
                        l_sortlist,
                        l_optionslist);
#ifdef _NETWORK_HELPER_DEBUG
    if (l_ret < 0)
    {
        IPLIB_ERROR(("Internal error.\n"));
        errno = ENOMEM;
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    PrintResolvConf();
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
#endif /* _NETWORK_HELPER_DEBUG */
end:
    if (l_nsResolvConf != NULL)
        IPLIB_FREE(l_nsResolvConf);
    if (l_domainname != NULL)
        IPLIB_FREE(l_domainname);
    if (l_searchlist != NULL)
        IPLIB_FREE(l_searchlist);
    if (l_sortlist != NULL)
        IPLIB_FREE(l_sortlist);
    if (l_optionslist != NULL)
        IPLIB_FREE(l_optionslist);
    IPLIB_RETURN(INFO, l_ret);
}


#if 0 /* SMA REMOVE */

int32_t xnet_dns_clear_server(uint8_t priority)
{
    IPLIB_ENTER(INFO, ("xnet_dns_clear_server"));

#if 0 /* SMA REMOVE FROM ICD Issue2 */
    /* Check if we can do privileged operations */
    if (!IsSuperUser())
    {
        IPLIB_ERROR(("Insufficient privileges.\n"));
        errno = EPERM;
        IPLIB_RETURN(INFO, -1);
    }
#endif /* SMA REMOVE FROM ICD Issue2 */
    if ( ( priority != XNET_DNS_SRV_HIGH_PRIORITY ) &&
        ( priority != XNET_DNS_SRV_LOW_PRIORITY ) )
    {
        IPLIB_ERROR(("Invalid priority.\n"));
        errno = EINVAL;
        IPLIB_RETURN(INFO, -1);
    }
    memset( &(s_NSList[priority]),
            0,
            sizeof(t_NameServer) );
    /* Update resolv.conf */
    IPLIB_MESSAGE(("Writing the file resolv.conf...\n"));
    IPLIB_RETURN(INFO, WriteResolvConf((t_NameServer *) & s_NSList));
}



int32_t xnet_dns_gethostbyname(
    XNetHostName        hostName,
    XNetHostEntry       *entry)
{
    struct hostent *phost;

    IPLIB_ENTER(INFO, ("xnet_dns_gethostbyname"));

    /* Search in the cache in the entry is present */
    phost = MhwDNSCacheGetHostByName(hostName);

    /* If not, we need to make a DNS request */
    if (!phost)
    {
        IPLIB_MESSAGE(("Host not found in the cache, => DNS query...\n"));
        phost = gethostbyname(hostName);

        /* If it is successful, we add the entry to the cache */
        if (phost)
        {
            IPLIB_MESSAGE(("Host found and added to the DNS cache.\n"));
            MhwDNSCacheAddAddressWithoutTTL(DNS_CACHE_TYPE_BIND, phost, 0 /* priority */ , 0xFFFFFFFF /* origin */ );
        }
        else
        {
            /*pthread_mutex_unlock( &s_mtx );*/
            IPLIB_ERROR(("Host not found by gethostbyname, h_errno=%d.\n",
                        errno));
            errno = ENOENT;
            IPLIB_RETURN(INFO, -1);
        }
    }
    else
    {
        IPLIB_MESSAGE(("Host found in the cache.\n"));
    }

    IPLIB_RETURN(INFO, xnet_dns_fill_entries( entry, phost ) );
}




int32_t xnet_dns_gethostbyaddr(
    XNetHostAddress     *address,
    XNetHostEntry       *entry)
{
    struct hostent *phost;

    IPLIB_ENTER(INFO, ("xnet_dns_gethostbyaddr"));

    /* Search in the cache in the entry is present */
    phost = MhwDNSCacheGetHostByAddr(&(address->address[0]), 4, -1);

    /* If not, we need to make a DNS request */
    if (!phost)
    {
        IPLIB_MESSAGE(("Host not found in the cache, => DNS query...\n"));
        phost = gethostbyaddr(address, 4, AF_INET);

        /* If it is successful, we add the entry to the cache */
        if (phost)
        {
            IPLIB_MESSAGE(("Host found and added to the DNS cache.\n"));
            MhwDNSCacheAddAddressWithoutTTL(DNS_CACHE_TYPE_BIND, phost, 0 /* priority */ , 0xFFFFFFFF /* origin */ );
        }
        else
        {
            /*pthread_mutex_unlock( &s_mtx );*/
            IPLIB_ERROR(("Host not found by gethostbyaddr, h_errno=%d.\n",
                        errno));
            errno = ENOENT;
            IPLIB_RETURN(INFO, -1);
        }
    }
    else
    {
        IPLIB_MESSAGE(("Host found in the cache.\n"));
    }

    IPLIB_RETURN(INFO, xnet_dns_fill_entries( entry, phost ) );
}



int32_t xnet_dns_add_host(
    XNetHostName        hostName,
    XNetHostAddress     *hostAddr,
    uint32_t            priority,
    uint32_t            origin)
{
    struct hostentttl host;
    char *aliases[1], *addr[2];
    int ret;

    IPLIB_ENTER(INFO, ("xnet_dns_add_host"));

#if 0 /* SMA REMOVE FROM ICD Issue2 */
    /* Check if we can do privileged operations */
    if (!IsSuperUser())
    {
        IPLIB_ERROR(("Insufficient privileges.\n"));
        errno = EPERM;
        IPLIB_RETURN(INFO, -1);
    }
#endif /* SMA REMOVE FROM ICD Issue2 */
    /* Check the input parameters */
    if (!hostName || !hostAddr ||
        (origin == DNS_CACHE_RESERVED_ORIGIN))
    {
        IPLIB_ERROR(("Invalid parameter.\n"));
        errno = EPERM;
        IPLIB_RETURN(INFO, -1);
    }
    /*if (inet_pton(AF_INET, (char * )(&(hostAddr->address)), &sin) <= 0)
    {
        IPLIB_ERROR(("inet_pton pb.\n"));
        IPLIB_RETURN(INFO, -1);
    }*/

    /* Check the hostname format */
    if (!IsFQN(hostName))
    {
        IPLIB_ERROR(("The host_name parameter is not a FQN.\n"));
        errno = EINVAL;
        IPLIB_RETURN(INFO, -1);
    }

    /* Check if the hostname is already present in the cache */
    if (MhwDNSCacheIsHostnamePresent(DNS_CACHE_TYPE_USER, hostName, origin))
    {
        IPLIB_ERROR(("The host_name is already present in the cache.\n"));
        errno = EINVAL;
        IPLIB_RETURN(INFO, -1);
    }
    IPLIB_MESSAGE(("xnet_dns_add_host hostName %s not present !!!\n",hostName));


    /* No alias */
    aliases[0] = NULL;

    /* Set the host IP address */
    addr[0] = (char *)&(hostAddr->address);
    addr[1] = NULL;

    /* Create a struct hostent to give to the cache */
    host.hp.h_name = (char *)hostName;
    host.hp.h_aliases = aliases;
    host.hp.h_addrtype = AF_INET;
    host.hp.h_length = 4;
    host.hp.h_addr_list = addr;
    host.ttl = -1;              /* No TTL for user entry, always valid */

    /* Add the DNS entry to the USER cache */
    ret = MhwDNSCacheAddAddress(DNS_CACHE_TYPE_USER, &host, priority, origin);
    if (ret == DNS_CACHE_NO_MEMORY)
    {
        IPLIB_ERROR(("Add cache problem (allocation or cache full).\n"));
        errno = ENOMEM;
        IPLIB_RETURN(INFO, -1);
    }

    if (ret < 0)
    {
        IPLIB_ERROR(("Internal error.\n"));
        IPLIB_RETURN(INFO, -1);
    }

    IPLIB_MESSAGE(("Host added to DNS cache.\n"));

    IPLIB_RETURN(INFO, 0);
}






/* the host_name could is in FQN format (not an IP address) */
int32_t xnet_dns_delete_host(
    XNetHostName    hostName,
    uint32_t        origin)
{
    IPLIB_ENTER(INFO, ("xnet_dns_del_host"));

#if 0 /* SMA REMOVE FROM ICD Issue2 */
    /* Check if we can do privileged operations */
    if (!IsSuperUser())
    {
        IPLIB_ERROR(("Insuffucient privileges.\n"));
        errno = EPERM;
        IPLIB_RETURN(INFO, -1);
    }
#endif /* SMA REMOVE FROM ICD Issue2 */
    /* Check input parameters */
    if (!hostName)
    {
        IPLIB_ERROR(("Invalid parameter.\n"));
        errno = EINVAL;
        IPLIB_RETURN(INFO, -1);
    }

    /* Check the hostname format */
    if (!IsFQN(hostName))
    {
        IPLIB_ERROR(("The host_name parameter is not a FQN.\n"));
        errno = EINVAL;
        IPLIB_RETURN(INFO, -1);
    }

    /* Remove the hostname from the DNS cache */
    if (MhwDNSCacheRemoveByNameAndOrigin(DNS_CACHE_TYPE_USER, hostName, origin) < 0)
    {
        IPLIB_ERROR(("Hostname not found.\n"));
        IPLIB_RETURN(INFO, -1);
    }
    else
    {
        IPLIB_MESSAGE(("Host removed from the DNS cacke.\n"));
    }

    IPLIB_RETURN(INFO, 0);
}

#endif

#if 0 /* SMA REMOVE FROM ICD Issue2 */
void xnet_dns_flush(void)
{
    IPLIB_ENTER(INFO, ("xnet_dns_flush"));

#if 0 /* SMA REMOVE FROM ICD Issue2 */
#ifdef _NETWORK_HELPER_DEBUG
    IPLIB_MESSAGE(("Checking if we can do privileged operations.\n"));
    if (!IsSuperUser())
    {
        IPLIB_ERROR(("Insuffucient privileges.\n"));
        errno = EPERM;
        IPLIB_VOID_RETURN(INFO);
    }
#endif /* _NETWORK_HELPER_DEBUG */
#endif /* SMA REMOVE FROM ICD Issue2 */

    IPLIB_MESSAGE(("Flush not yet supported.\n"));

    IPLIB_VOID_RETURN(INFO);
}
#endif /* SMA REMOVE FROM ICD Issue2 */



int32_t xnet_dns_get_servers(
    struct sockaddr_storage   * const addresses,
    const uint8_t                     numAddresses,
    uint8_t                   * const numAddressesReturned)
{
    struct sockaddr_storage       *l_nsResolvConf = NULL;
    int32_t                        l_ret = 0;
    uint8_t                        l_i = 0;
#ifdef _NETWORK_HELPER_DEBUG
    int8_t                         l_nbDNSServ = 0;
#endif

    IPLIB_ENTER(INFO, ("xnet_dns_get_servers"));

#ifdef _NETWORK_HELPER_DEBUG
#if 0
    /* Checking if we can do privileged operations */
    if (!IsSuperUser())
    {
        IPLIB_ERROR(("Insufficient privileges.\n"));
        errno = EPERM;
        l_ret = -1;
        goto error;
    }
#endif

    /* Checking the input parameters */
    if ((addresses == NULL) &&
        (numAddresses != 0))
    {
        IPLIB_ERROR(("Invalid parameter: addresses = NULL whereas numAddresses != 0.\n"));
        errno = EINVAL;
        l_ret = -1;
        goto error;
    }
    if (numAddressesReturned == NULL)
    {
        IPLIB_ERROR(("Invalid parameter: numAddressesReturned = NULL.\n"));
        errno = EINVAL;
        l_ret = -1;
        goto error;
    }
    if (numAddresses > XNET_DNS_MAX_NAMESERVERS)
    {
        IPLIB_ERROR(("Invalid parameter: numAddresses > XNET_DNS_MAX_NAMESERVERS.\n"));
        errno = EINVAL;
        l_ret = -1;
        goto error;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    l_nsResolvConf = IPLIB_MALLOC( XNET_DNS_MAX_NAMESERVERS * sizeof(struct sockaddr_storage) );
    if (! l_nsResolvConf )
    {
        IPLIB_ERROR(("Insufficient memory to alloc l_nsResolvConf.\n"));
        errno = ENOMEM;
        l_ret = (-1);
        goto error;
    }
    memset( l_nsResolvConf, 0,  XNET_DNS_MAX_NAMESERVERS * sizeof(struct sockaddr_storage) );

    /* Get all information from the resolv.conf file */
#ifdef _NETWORK_HELPER_DEBUG
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    PrintResolvConf();
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
    l_nbDNSServ =
#else
    *numAddressesReturned = (uint8_t)
#endif
        GetNSInfos( l_nsResolvConf, XNET_DNS_MAX_NAMESERVERS,
                                        NULL, 0,
                                        NULL, 0,
                                        NULL, 0,
                                        NULL, 0);
#ifdef _NETWORK_HELPER_DEBUG
    if (l_nbDNSServ < 0)
    {
        IPLIB_ERROR(("The resolv.conf file contains error ?!\n"));
        l_ret = -1;
        goto error;
    }
    *numAddressesReturned = l_nbDNSServ;
#endif /* _NETWORK_HELPER_DEBUG */

    if (*numAddressesReturned > numAddresses) {
        IPLIB_ERROR(("The client has not allocated enough space "\
        "to get back all DNS server addresses!\n"));
        errno = EOVERFLOW;
        l_ret = -1;
        /* goto error; NO GOTO ERROR: First fill as we can the addresses list */
    }

    /* Set default values for nameservers */
    if (addresses != NULL)
        memset( addresses, 0, numAddresses * sizeof(struct sockaddr_storage) );
    
    for(l_i = 0;
        l_i < (*numAddressesReturned > numAddresses ? 
        numAddresses : 
        *numAddressesReturned);
        l_i++)
        memcpy((void *)&addresses[l_i],
               (void *)&l_nsResolvConf[l_i],
               sizeof(struct sockaddr_storage));
#if 0 /* SMA REMOVE */
    /* Update the output parameters */
    if (nbServResolv >= 1)
    {
        /* For the high priority server */
        dnsInfo->highPriority.address.addressType = AF_INET;
            &(dnsInfo->highPriority.address.address),
            &nsResolvConf[0].u.Sin,
            4);
        dnsInfo->highPriority.port = XNET_DNS_DEFAULT_PORT;
        if (nbServResolv >= 2)
        {
            /* For the low priority server */
            dnsInfo->lowPriority.address.addressType = AF_INET;
            memcpy(
                &(dnsInfo->lowPriority.address.address),
                &nsResolvConf[1].u.Sin,
                4);
            dnsInfo->lowPriority.port = XNET_DNS_DEFAULT_PORT;
        }
    }
#endif

error:
    if (l_nsResolvConf != NULL)
        IPLIB_FREE(l_nsResolvConf);
    IPLIB_RETURN(INFO, l_ret);
}
