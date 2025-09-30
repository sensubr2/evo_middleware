#ifndef sfm_internal_common_h
#define sfm_internal_common_h

#define VALIDATE_POINTER(x)     if (x == NULL) \
                                    return SFM_API_STATUS_FAILURE


#define SFM_PARTITION_SIZE ( 2*1024 )  /* TODO:: read from config file */

/** \brief Internal representation of sessions
     Note: Add any new fields at the end.This structure is mapped with core. */
typedef struct SFM_SessionTag
{
  struct SFM_SessionTag *   next;           /*!< \brief Pointer to next session */
  uint32_t                  handle;         /*!< \brief Session memory handle */
  uint32_t                  media_connection;
  SFM_API_SESSION_SECTION_LISTENER section_listener;/*!< \brief Listener to be called upon reception of a section */
} SFM_Session;

/** \brief Structure representing a request
     Note: Add any new fields at the end.This structure is mapped with core. */
typedef struct SFM_RequestTag
{
    SFM_API_MPEG_UserDefinedSectionFilter *user_defined_params; /*!< \brief Pointer to parameters for a User Defined request */
    SFM_Session *session;               /*!< \brief Pointer to session owning this request */
    bool persistent_request;            /*!< \brief If true, this request will remain on a section filter until it is explicitly cancelled by the client */
    MEMMAN_API_Handle*  handle;         /*!< \brief memory Handle of this request */
    struct SFM_RequestTag *next;        /*!< \brief Pointer to next request in Client Interface's list of requests */
}SFM_Request;


#endif


