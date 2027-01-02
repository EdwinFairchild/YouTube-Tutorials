# Sensor Node

Open the `Arm-Faults` folder in Studio, then open `system-graph/sensor-node-loop.system.json`. The links use paths relative to that folder.

**Initialize → Wait for request → Handle request → Wait**

One flat graph: three states and four transitions, including the idle loop.
Each state has exactly one symbol-specific source association, with no source association on the root:

- **Initialize** → `main()` in `main.c:119`; initialization is at lines 122–123.
- **Wait for request** → `fault_ready()` in `main.c:114`.
- **Handle request** → `run_demo()` in `main.c:91`.

The accepted function links travel with the design in `sensor-node-loop.system.links.json`. Open a function from its state to see its code, callers and callees. Git review notes and checkmarks stay local.
Injected faults are omitted; completion means the selected operation returned normally.

Regenerate: `python system-graph/generate_sensor_node.py`
Check: `python system-graph/generate_sensor_node.py --check`

Legacy Studio review/view sidecars are preserved but are not used by this graph.
