# TVSIO Demo

This is a sample Core Flight Software (cFS) project demonstrating how [Trick Variable Server IO (TVS-IO)](https://github.com/nasa/tvsio) can be used to connect cFS to live Trick simulations. Beyond the basic telemetry/command flow, it deliberately exercises every data type and feature TVSIO supports: `float`, `double`, `int`, `uint`, and `char[N]`/string members; the `rate` and `latency` message-shaping features; multiple independent Trick sim connections; and multiple command structures sharing one message ID, differentiated purely by command code.

TVSIO is included as a submodule at [`apps/tvsio`](apps/tvsio). See the [TVS-IO App Wiki](https://github.com/nasa/tvsio/wiki) for details on how TVS-IO itself works, including its `*.tvm` mapping file format.

## Architecture

This demo models a very small slice of a GNC system: a sensor sim feeding a flight app that commands a thruster sim.

```
 SIM_SENSORS (Trick, port 17000)         cFS                      SIM_THRUSTERS (Trick, port 17001)
┌──────────────────────┐          ┌──────────────┐          ┌────────────────────────┐
│ gyro/accel/health/   │ -- TLM ->│              │          │ angular momentum,      │
│ status telemetry     │          │   TVSIO      │<- TLM -- │ propellant mass,       │
│                      │          │     ↕        │          │ valve state telemetry  │
└──────────────────────┘          │  GNC_PROP    │          │                        │
                                  │              │ -- CMD ->│ thruster fire command, │
                                  └──────────────┘          │ enable/mode            │
                                                            └────────────────────────┘
```

- **SIM_SENSORS** is a Trick sim that produces simulated IMU-style data (gyro rates, accelerometer readings, health/status fields, a couple of sub-packets) at a 0.1s native cycle.
- **SIM_THRUSTERS** is a Trick sim with simulated thruster/valve state and propellant mass, and accepts a thruster-fire command plus a one-shot config command.
- **GNC_PROP** is a cFS app that watches the sensor gyro magnitude; when it exceeds a threshold it commands SIM_THRUSTERS to fire (in `PULSED` or `DISCRETE` mode, picked from accelerometer magnitude), and watches thruster telemetry for status. Once connected, it also sends a one-time command configuring the thruster's max force authority and hardware ID.
- **TVSIO** is the messenger in between: it connects to each sim's Trick Variable Server, and reads/writes values as defined by the `*.tvm` files in [`apps/inc/tvm_files`](apps/inc/tvm_files), configured for this mission via [`target_defs/tvsio_config.cmake`](target_defs/tvsio_config.cmake).

### `rate` and `latency`

The three `*.tvm` files in this demo also show off two TVSIO message-shaping features that are independent of how fast the Trick sim itself is running:

| File | Direction | `rate` | `latency` | Demonstrates |
|---|---|---|---|---|
| [`sensors.tvm`](apps/inc/tvm_files/sensors.tvm) | Trick → cFS | 0.5s | — | Throttling telemetry well below the sim's native 0.1s cycle |
| [`thrusters_tlm.tvm`](apps/inc/tvm_files/thrusters_tlm.tvm) | Trick → cFS | 0.2s | 1.0s | Rate throttling and transport latency combined on one message |
| [`thrusters_cmd.tvm`](apps/inc/tvm_files/thrusters_cmd.tvm) | cFS → Trick | — | 0.5s | Latency on the command path (TVSIO's latency queue applies in both directions) |

`rate` only applies to Trick→cFS (telemetry) mappings; TVSIO will warn if it's set on a cFS→Trick (command) mapping. `latency` applies in either direction. Because the sensor telemetry is throttled and the resulting thruster command is delayed, there's a visible lag in the console output between a gyro event crossing the threshold and SIM_THRUSTERS reporting that it fired — that lag is TVSIO's configured rate/latency, not simulation lag. Adjust the values in the `*.tvm` files to see the effect change.

### Data types and command differentiation

The four `*.tvm` files cover every primitive type `tvmc.py` supports:

| Type | Example field |
|---|---|
| `double` | `gyro_x`, `amom_x` |
| `float` | `prop_mass`, `thr_cmd_0` |
| `int` | `valve0`, `enable_fire` |
| `uint` | `health_counter` (see note below) |
| `char[N]` / string | `status_msg`, `info_msg` |

A `char[N]` member's `cfsType` must literally be `"char[N]"` (matching `trickType`), not a descriptive alias like `"string"` — `tvmc.py` matches a regex against `cfsType` to detect byte-array members, and silently skips (no warning) any member where it doesn't match. The `uint`/`int` distinction only matters on Trick→cFS (telemetry) mappings, where it selects signed vs. unsigned unpacking; on cFS→Trick (command) mappings it only changes a `%d`/`%u` format specifier, which is cosmetically identical for non-negative values.

[`thrusters_cmd.tvm`](apps/inc/tvm_files/thrusters_cmd.tvm) and [`thrusters_config_cmd.tvm`](apps/inc/tvm_files/thrusters_config_cmd.tvm) both target `GNC_THRUSTER_CMD_MID` but use different `commandCode`s (1 and 2) and different C structs (`GNC_THRUSTER_CMD_t` vs `GNC_THRUSTER_CONFIG_CMD_t`) — TVSIO matches incoming commands on `(messageId, commandCode)` together, so this is a clean way to route multiple distinct command structures through one message ID.

## Building
### CFS[^1]
At the top level of the repo:
```bash
make SIMULATION=native install
```
### Trick[^2]

The sims are located in the [trick_sims](trick_sims) folder:

1. #### SIM_SENSORS
   Produces gyro/accelerometer/health telemetry, mapped by [`sensors.tvm`](apps/inc/tvm_files/sensors.tvm) and sent to GNC_PROP via TVSIO.

2. #### SIM_THRUSTERS
   Models thruster/valve state and propellant mass, reports telemetry via [`thrusters_tlm.tvm`](apps/inc/tvm_files/thrusters_tlm.tvm), and accepts a fire command via [`thrusters_cmd.tvm`](apps/inc/tvm_files/thrusters_cmd.tvm).

For both, the same process builds each sim:
```bash
cd trick_sims/SIM_...
trick-CP
```
This command will build the executable, which will be named `S_main_<platform>.exe`. For example on 64bit linux it might be named `S_main_Linux_4.8_x86_64.exe`

## Running
You will need three terminals, one for cFS and one for each sim:
1. Start cFS
   ```bash
   cd build/exe/cpu1
   ./core-cpu1
   ```
2. Start each sim:
   ```bash
   cd trick_sims/SIM_SENSORS
   ./S_main_Linux_4.8_x86_64.exe RUN_sensors/input.py
   ...
   cd trick_sims/SIM_THRUSTERS
   ./S_main* RUN_thrusters/input.py
   ```
If you built cFS with `SIMULATION=native`, OSAL should be put in a "permissive" state which allows for msg queue size errors to be non-fatal. However if you see an error running cFS which looks like this:
```
Your queue depth may be too large for the
OS to handle. Please check the msg_max
parameter located in /proc/sys/fs/mqueue/msg_max
on your Linux file system and raise it if you
need to or run as root
```
You may need to increase your message queue limit.

Increase the limit using
```bash
sudo sysctl -w fs.mqueue.msg_max=256 | sudo tee -a /etc/sysctl.conf
sudo sysctl --system
```
Note this limit is an artifact of how cFS works, it is NOT TVSIO specific

### What you should see
If everything is running correctly, when CFS is started, you should see a bunch of initialization messages followed by TVSIO periodically attempting to connect to each trick sim.

When each trick sim is started, you should see a successful connection message. Once both sims are connected:

- SIM_SENSORS periodically prints a status line showing time, gyro rates, and status, along with a message when its gyro magnitude crosses the `GYRO_MAG_THRUSTER_ENABLE` threshold.
- Shortly after connecting, GNC_PROP sends the one-shot thruster config command; SIM_THRUSTERS prints a line confirming its max force authority and hardware ID changed.
- GNC_PROP receives the (throttled, every 0.5s) sensor telemetry, and whenever the gyro magnitude exceeds the threshold it sends a thruster-fire command through TVSIO — delayed by 0.5s per [`thrusters_cmd.tvm`](apps/inc/tvm_files/thrusters_cmd.tvm)'s `latency`. It prints a periodic status heartbeat (including the thruster's `info_msg` and the sensor's `status_msg`/`health_counter`) and an activation/deactivation message when the thruster state changes.
- SIM_THRUSTERS prints a message when it receives the (delayed) fire command and begins/stops firing, and reports its own telemetry (rate-throttled to 0.2s, delayed by another 1.0s per [`thrusters_tlm.tvm`](apps/inc/tvm_files/thrusters_tlm.tvm)) back through TVSIO. Its `info_msg` reads `DISCRETE_FIRE` or `PULSED_FIRE` while firing, depending on accelerometer magnitude.

Because of the gyro waveform in SIM_SENSORS, thruster activation toggles on and off periodically — watch for the delay between the gyro threshold message in the SIM_SENSORS terminal and the corresponding activation message in the SIM_THRUSTERS terminal; that delay is the combined `rate`/`latency` configuration described above, not sim-to-sim lag.

[^1]: For the cFS portion of this project [CFS-101](https://github.com/nasa/CFS-101) is recommended. That will teach you the basics of cFS.
[^2]: It is necessary to build and install Trick. Please visit [Trick Github](https://github.com/nasa/trick) and follow the installation guide.
