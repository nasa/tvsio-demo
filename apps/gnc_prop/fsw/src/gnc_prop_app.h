#ifndef GNC_PROP_APP_H
#define GNC_PROP_APP_H

#include "cfe.h"
#include "gnc_prop_app_msg.h"
#include "gnc_prop_app_msgids.h"
#include "gnc_prop_app_msgdefs.h"
#include "gnc_prop_app_events.h"
#include "gnc_prop_app_version.h"

#define GNC_PROP_TVSIO_PIPE_DEPTH  20
#define GYRO_MAG_THRUSTER_ENABLE   0.02

/* Thruster fire_mode values (mirrors Trick-side FireMode enum in thrusters.hh;
   not shared directly since that header is C++-only and Trick-specific) */
#define GNC_THRUSTER_FIRE_MODE_DISCRETE 0
#define GNC_THRUSTER_FIRE_MODE_PULSED   1

/* Above this combined accelerometer magnitude, command PULSED firing instead
   of DISCRETE -- gives fire_mode an actual effect to demonstrate */
#define ACCEL_MAG_PULSED_MODE_THRESHOLD 0.15

/* One-shot thruster config values sent at startup (commandCode 2). Chosen to
   differ from thrusters.cpp's built-in defaults (max_force=1.0, id=101) so
   the command's effect is visible in SIM_THRUSTERS output. */
#define GNC_THRUSTER_CONFIG_MAX_FORCE 0.75
#define GNC_THRUSTER_CONFIG_ID        202

typedef struct
{
    /* cFS runtime fields */
    CFE_ES_RunStatus_Enum_t  RunStatus;

    /* Command counters */
    uint16 CmdCounter;
    uint16 ErrCounter;

    /* TVSIO Pipe */
    CFE_SB_PipeId_t TvsioPipeId;
    uint16          TvsioPipeDepth;
    char            TvsioPipeName[OS_MAX_API_NAME];

    /* Output control vars */
    uint32 PrintCounter;
    bool   ThrustersWereFiring;
    bool   ThrusterConfigSent;

    /* Cached telemetry from SIM_SENSORS */
    GNC_SENSORS_TLM_t   SensorsTlm;

    /* Cached telemetry from SIM_THRUSTERS */
    GNC_THRUSTER_TLM_t  ThrusterTlm;

    /* Outgoing command packets (to Trick via TVSIO) */
    GNC_THRUSTER_CMD_t        ThrusterCmd;
    GNC_THRUSTER_CONFIG_CMD_t ThrusterConfigCmd;

} GNC_PROP_AppData_t;


extern GNC_PROP_AppData_t g_GNC_PROP_AppData;

/* Entry point */
void GNC_PROP_AppMain(void);

/* Init */
int32 GNC_PROP_AppInit(void);

/* Command dispatcher */
void GNC_PROP_ProcessCommandPacket(CFE_MSG_Message_t *Msg);

/* Send the one-shot thruster config command (commandCode 2) */
void GNC_PROP_SendThrusterConfig(void);

#endif