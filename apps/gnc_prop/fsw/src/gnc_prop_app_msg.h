#ifndef GNC_PROP_APP_MSG_H
#define GNC_PROP_APP_MSG_H

#include "cfe.h"

/**********************************************
 *  Sensors Telemetry (SIM_SENSORS → cFS)
 **********************************************/
typedef struct
{
    CFE_MSG_TelemetryHeader_t TlmHeader;

    double gyro_x;
    double gyro_y;
    double gyro_z;

    double accel_x;
    double accel_y;
    double accel_z;

    uint32 health_counter;
    int32  sensor_mode;
    int32  sun_visible;

    char   status_msg[32];

    double timestamp;

    double pkt0_temp;
    double pkt0_volt;
    int32  pkt0_fault;

    double pkt1_temp;
    double pkt1_volt;
    int32  pkt1_fault;

} GNC_SENSORS_TLM_t;


/**********************************************
 *  Thruster Telemetry (SIM_THRUSTERS → cFS)
 **********************************************/
typedef struct
{
    CFE_MSG_TelemetryHeader_t TlmHeader;

    double amom_x;
    double amom_y;
    double amom_z;

    float  prop_mass;

    int32  valve0;
    int32  valve1;
    int32  valve2;
    int32  valve3;

    char   info_msg[32];

} GNC_THRUSTER_TLM_t;


/**********************************************
 *  Thruster Fire Command Packet (cFS → Trick)
 *  GNC_THRUSTER_CMD_MID, commandCode 1 — sent continuously to drive firing.
 **********************************************/
typedef struct
{
    CFE_MSG_CommandHeader_t CommandHeader;

    float  thr_cmd_0;
    float  thr_cmd_1;
    float  thr_cmd_2;
    float  thr_cmd_3;

    int32  enable_fire;
    int32  fire_mode;

} GNC_THRUSTER_CMD_t;

/**********************************************
 *  Thruster Config Command Packet (cFS → Trick)
 *  GNC_THRUSTER_CMD_MID, commandCode 2 — same MID as the fire command above,
 *  distinguished by TVSIO purely by command code. Sent once at startup to
 *  set the thruster's max force authority and hardware ID.
 **********************************************/
typedef struct
{
    CFE_MSG_CommandHeader_t CommandHeader;

    double config_maxf;
    uint32 config_id;

} GNC_THRUSTER_CONFIG_CMD_t;

#endif