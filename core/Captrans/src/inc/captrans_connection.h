#ifndef CAPTRANS_CONNECTION_H_
#define CAPTRANS_CONNECTION_H_


/**
  * @brief Holds the connection type of a caption client connection.
  */
typedef enum
{
    CAPTRANS_CONNECTION_TYPE_UNDEF = 0,
    CAPTRANS_CONNECTION_TYPE_HTTP,
    CAPTRANS_CONNECTION_TYPE_LOCAL,
#ifdef CAPTRANS_TEST
    CAPTRANS_CONNECTION_TYPE_TEST,
#endif
    CAPTRANS_CONNECTION_TYPE_LAST
}CAPTRANS_CONNECTION_TYPE;

typedef CAPTRANS_Handle CAPTRANS_CONNECTION_Handle;

/*===========================================================================*/
/**  @brief A callback function, supplied to CAPTRANS HTTP, called when
  *  HTTP recieves a request from an external client over HTTP. Control will
  *  either assign the request to an existing control job, or add the
  *  request to the pending requests cue. When assigned to a control job, Control
  *  will call CAPTRANS_HTTP_ConectionEstablished.
  *
  *  @param[in] job_handle       - identifies the connection job request
  *  @param[in] connection_type  - identifies the connection job type
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
typedef SYSTEM_STATUS (*CAPTRANS_CONNECTION_ConnectionRequest)(CAPTRANS_CONNECTION_Handle job_handle, CAPTRANS_CONNECTION_TYPE connection_type);

/*===========================================================================*/
/**  @brief A callback function, supplied to CAPTRANS HTTP, called when
  *  HTTP detects a HTTP connection has closed.
  *
  *  @param[in] job_handle       - identifies the connection job request
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
typedef SYSTEM_STATUS (*CAPTRANS_CONNECTION_ConnectionClosed)(CAPTRANS_CONNECTION_Handle job_handle);


#endif  /* CAPTRANS_CONNECTION_H_ */



