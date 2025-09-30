
#if 0
typedef enum EVOLUTION_RunLevelRequest_Tag{
  EVOLUTION_RunLevelRequestUndef=0, /*!< @brief Undefined value.*/
  EVOLUTION_RunLevelRequestInitialise, /*!< @brief This is a request for the server side of the component to intialise IPC (if used) and begin listening on its IPC interfaces.*/
  EVOLUTION_RunLevelRequestPrepare, /*!< @brief This is a request for the component to enter Initialised state.*/
  EVOLUTION_RunLevelRequestActive, /*!< @brief This is a request for the component to enter Active state.*/
  EVOLUTION_RunLevelRequestStandby, /*!< @brief This is a request for the component to enter Standby state.*/
  EVOLUTION_RunLevelRequestShutdown, /*!< @brief This is a request for the component to enter Shutdown state.*/
  EVOLUTION_RunLevelRequestLastValue /*!< @brief LastValue*/
} EVOLUTION_RunLevelRequest;

typedef uint32_t EVOLUTION_ComponentHandle;   /*!< @brief Handle used to identify a specific component. */
#endif

