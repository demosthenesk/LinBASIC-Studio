#!/usr/bin/env python3
"""ocxevnames.py - writes ocx_evnames.inc: the events of the ActiveX controls of the type libraries of data/vb6/typelibs as
their libraries name them (the name and its parameters), for the ObjectEvent of a VBControlExtender (EventInfo.Name,
EventParameter.Name: VB6 oracle VB-TESTS/DEV-26X/objev). The runtime fires the events of its own controls with
lower-case names; this table gives them back their case.
    python3 runtime/forms/ocxevnames.py        (from the source tree; ocx_evnames.inc next to this file)
Copyright (C) 2026 Demosthenes Koptsis.
GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION)."""
import glob
import json
import os

HERE = os.path.dirname(os.path.abspath(__file__))
TL = os.path.join(HERE, "..", "..", "data", "vb6", "typelibs")


def main():
    rows, seen = [], set()
    for f in sorted(glob.glob(os.path.join(TL, "*.json"))):
        if os.path.basename(f) == "index.json":
            continue
        try:
            d = json.load(open(f, encoding="utf-8"))
        except (OSError, ValueError):
            continue
        if not isinstance(d, dict):
            continue
        types = {t["name"]: t for t in d.get("types", [])}
        for t in d.get("types", []):
            if t.get("kind") != "coclass" or "control" not in t.get("flags", []):
                continue                        # (ActiveX controls only: what Controls.Add makes)
            src = [i["name"] for i in t.get("implements", []) if i.get("source") and i.get("default")]
            src = [s.split(".")[-1] for s in src]
            ev = types.get(src[0]) if src else None
            if not ev:
                continue
            for m in ev.get("members", []):
                if m.get("kind") != "func":
                    continue
                key = (t["name"].lower(), m["name"].lower())
                if key in seen:
                    continue
                seen.add(key)
                ps = ",".join(p["name"] for p in m.get("params", []))
                rows.append(f'    {{ "{key[0]}", "{key[1]}", "{m["name"]}", "{ps}" }},')
    out = os.path.join(HERE, "ocx_evnames.inc")
    with open(out, "w", encoding="utf-8", newline="\n") as fh:
        fh.write("/* ocx_evnames.inc - written by ocxevnames.py from data/vb6/typelibs: the events of the controls with the\n"
                 " * names of their type libraries (coclass, event in lower case, the event's name, its parameters).\n"
                 " * Included by vbforms.cpp (ObjectEvent of a VBControlExtender). */\n")
        fh.write("struct OcxEvName { const char *type, *lname, *name, *params; };\n")
        fh.write("static const OcxEvName OCX_EVNAMES[] = {\n" + "\n".join(rows) + "\n    { nullptr, nullptr, nullptr, nullptr }\n};\n")
    print(f"{out}: {len(rows)} events")


if __name__ == "__main__":
    main()
