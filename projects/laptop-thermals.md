# Fixing an overheating laptop

Lenovo ThinkPad P15v Gen 2i, Intel i5-11400H, Linux. I diagnosed this with AI help and ran the changes and tests on my own machine.

![Before and after chart](../images/thermals.png)

## The problem
Temperature jumped to 93 °C within seconds and the fan was always audible.

**Result:** the peak under load went from 93 °C to 69-72 °C, with no thermal throttling.

## What was wrong

| Finding | Why it mattered |
|---|---|
| CPU allowed to draw 83 W, though it is a 45 W part | Far more heat than the cooler could remove |
| Turbo boost fired on tiny background tasks | Sudden jumps of 15 to 30 °C |
| The NVIDIA graphics chip never slept | It shares the cooler with the CPU |
| A virtual machine and a stuck app in the background | Constant load |

## How to check it yourself

```bash
sensors                     # temperatures and fan speed
top -o %CPU                 # what is using the processor
cat /sys/class/powercap/intel-rapl:0/constraint_0_power_limit_uw   # power limit
cat /sys/bus/pci/devices/0000:01:00.0/power/runtime_status         # is the GPU asleep?
```

## The fix
An [example configuration](../configs/laptop-power.md) shows how such limits are applied at every boot. My settings:

| Line | Effect |
|---|---|
| `hwp_dynamic_boost 0` | No instant boost on small wake-ups |
| `max_perf_pct 88` | Top speed about 4.0 GHz instead of 4.5 |
| `tcc_offset 15` | Temperature ceiling of 85 °C |
| `35 W` and `45 W` | Long-term and short-burst power limits |

The idle graphics chip was also set to power off.

An earlier attempt on another install used a systemd service with a power cap.

**Undo:** delete the config file and reboot.

**Trade-off:** lower limits mean slightly less top speed.
