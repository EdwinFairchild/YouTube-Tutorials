"""Generate the sensor request loop and preserve Studio review files."""
import argparse
import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUTPUT = ROOT / "system-graph/sensor-node-loop.system.json"


def generate():
    def node(key, label, description, contacts):
        return {
            "id": key, "revision": "1", "label": label,
            "display": {"description": description},
            "contacts": [{"id": name, "label": text, "access": "logical"}
                         for name, text in contacts],
        }

    nodes = [
        node("initialize", "Initialize", "Set up the LED and button once at startup.",
             [("done", "Ready to poll")]),
        node("wait", "Wait for request",
             "Read the request number. If it is zero, toggle the LED, increment the idle counter and poll again.",
             [("enter", "Check for a request"), ("idle", "Blink and check again"),
              ("request", "Send request number")]),
        node("handle", "Handle request",
             "Clear the pending request and run one task, such as averaging sensor readings or measuring the battery.",
             [("request", "Select task by number"), ("done", "Task returned")]),
    ]
    transitions = [
        ("initialized", "initialize", "done", "wait", "enter"),
        ("idle", "wait", "idle", "wait", "enter"),
        ("requested", "wait", "request", "handle", "request"),
        ("completed", "handle", "done", "wait", "enter"),
    ]
    root = {
        "id": "root", "revision": "1", "label": "Sensor Node",
        "display": {
            "description": "A simulated sensor node blinks while idle and runs one task per request.",
            "stages": [
                {"id": "startup", "label": "Startup"},
                {"id": "idle", "label": "Idle loop"},
                {"id": "dispatch", "label": "On request"},
            ],
            "stage_of": {"initialize": "startup", "wait": "idle", "handle": "dispatch"},
        },
        "slots": [{"id": n["id"], "definition": {"id": n["id"], "revision": "1"}}
                  for n in nodes],
        "relations": [{"id": key, "role": "link", "kind": "functional_transfer",
                       "from": {"slot": start, "contact": output},
                       "to": {"slot": end, "contact": entry}, "evidence": "main"}
                      for key, start, output, end, entry in transitions],
    }
    return {
        "schema": "bkpt.system-design.v1", "name": "Sensor Node",
        "root": {"id": "root", "revision": "1"}, "definitions": [root, *nodes],
        "evidence": {"main": {
            "origin": "inference", "review": "unreviewed", "source": "main.c",
            "locator": "main.c:122-123 setup, 114-117 and 125-130 polling, 132-133 dispatch, 91-110 task selection",
            "sha256": hashlib.sha256((ROOT / "main.c").read_bytes()).hexdigest(),
        }},
    }


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    data = (json.dumps(generate(), indent=2) + "\n").encode("utf-8")
    if args.check:
        if not OUTPUT.exists() or OUTPUT.read_bytes() != data:
            raise SystemExit("Graph needs regeneration")
        print("Three-box graph is up to date")
    else:
        OUTPUT.write_bytes(data)
        print("Wrote", OUTPUT.relative_to(ROOT))
