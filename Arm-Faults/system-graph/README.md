# Sensor Node

Open `sensor-node-loop.system.json`.

**Initialize → Wait for request → Handle request → Wait**

One flat graph: three states and four transitions, including the idle loop.
Each state has exactly one symbol-specific source association, with no source association on the root:

- **Initialize** → `main()` in `main.c:119`; initialization is at lines 122–123.
- **Wait for request** → `fault_ready()` in `main.c:114`.
- **Handle request** → `run_demo()` in `main.c:91`.

Accept these three links in **Review proposals**. There are no helper-function memberships, nested modules, or separate diagrams. Symbol targets are recorded explicitly; Studio controls how its source navigation presents them.
Injected faults are omitted; completion means the selected operation returned normally.

Regenerate: `python system-graph/generate_sensor_node.py`
Check: `python system-graph/generate_sensor_node.py --check`

Legacy Studio review/view sidecars are preserved but are not used by this graph.
