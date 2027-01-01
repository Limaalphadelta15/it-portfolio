# Example: laptop CPU and graphics power limits

Intel laptops only. The right values depend on the model.

File: `/etc/tmpfiles.d/laptop-thermals.conf`

```text
# type path                                                        mode uid gid age value
w /sys/devices/system/cpu/intel_pstate/max_perf_pct                 -   -   -   -   90
w /sys/devices/system/cpu/intel_pstate/hwp_dynamic_boost            -   -   -   -   0
w /sys/class/powercap/intel-rapl:0/constraint_0_power_limit_uw      -   -   -   -   40000000
w /sys/class/powercap/intel-rapl:0/constraint_1_power_limit_uw      -   -   -   -   50000000
```

| Setting | Meaning |
|---|---|
| `max_perf_pct` | Highest speed allowed, as a percentage |
| `hwp_dynamic_boost` | Extra boost when a task wakes up |
| `constraint_0` | Long-term power limit, in microwatts |
| `constraint_1` | Short-burst power limit |

File: `/etc/modprobe.d/nvidia-power.conf` lets an idle NVIDIA chip sleep

```text
options nvidia NVreg_DynamicPowerManagement=0x02
```

Check with `sensors`. Undo by deleting the files and rebooting.
