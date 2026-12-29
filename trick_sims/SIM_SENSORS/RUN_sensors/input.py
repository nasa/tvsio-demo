trick.var_server_set_port(17000)
trick.real_time_enable()
trick.itimer_enable()
trick.var_allow_connections()
trick.var_resolve_hostname()
# Must match Sensors::update()'s 0.1s job cycle: TVSIO requires any tvm
# "rate" on this connection (sensors.tvm) to be an exact multiple of this
# frame, or it will warn and clamp back to the frame rate.
trick.exec_set_software_frame(0.1)

print("Starting SIM_SENSORS...")
