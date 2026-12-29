"""List the gauges of a gauge module: headers, elements, tables and mouse areas in address order.

The output uses the member names and macros of include/fs6/gauges.h.
"""
import argparse
import re
from pathlib import Path
from struct import unpack_from

import pefile

ROOT = Path(__file__).resolve().parents[2]
TYPES = ("STATIC", "NEEDLE", "STRING", "SLIDER", "ICON", "MOVING", "SPRITE")
# Word index of members behind the element header: name -> (index, format).
VARIABLES = {
    "NEEDLE": {"source": 0},
    "SLIDER": {"source_x": 0, "source_y": 11},
    "ICON": {"source": 0},
    "MOVING": {"source_x": 0, "source_y": 13},
    "SPRITE": {"source_x": 0, "source_y": 10, "source_0": 20},
}
MEMBERS = {
    "NEEDLE": {"source_var_cb": (7, "I"), "display_value_fn": (8, "I"), "angle_fn": (9, "I"), "lag_fn": (10, "I"),
               "reference": (11, "ii"), "nonlinearity_table": (13, "I"), "table_size": (14, "I"),
               "max_degrees_per_tick": (15, "i"), "update_cb": (41, "I")},
    "SLIDER": {"source_var_x_cb": (7, "I"), "scale_x": (8, "d"), "lag_fn_x": (10, "I"), "source_var_y_cb": (18, "I"),
               "scale_y": (19, "d"), "lag_fn_y": (21, "I"), "update_x_cb": (27, "I"), "update_y_cb": (28, "I")},
    "ICON": {"source_var_cb": (7, "I"), "switch_type": (8, "I"), "scale": (10, "d"), "offset": (12, "i"),
             "num_icons": (13, "i"), "update_cb": (18, "I")},
    "MOVING": {"source_var_x_cb": (7, "I"), "min_x": (8, "d"), "max_x": (10, "d"), "lag_x": (12, "I"),
               "source_var_y_cb": (20, "I"), "min_y": (21, "d"), "max_y": (23, "d"), "lag_y": (25, "I"),
               "update_x_cb": (46, "I"), "update_y_cb": (47, "I")},
    "SPRITE": {"source_var_x_cb": (7, "I"), "scale_x": (8, "d"), "source_var_y_cb": (17, "I"), "scale_y": (18, "d"),
               "source_var_0_cb": (27, "I"), "scale_0": (28, "d"), "texture_scale": (30, "ff"),
               "update_x_cb": (64, "I"), "update_y_cb": (65, "I"), "update_0_cb": (66, "I")},
    "STATIC": {},
}
SIZES = {"STATIC": 0x5c, "NEEDLE": 0xe4, "SLIDER": 0xb0, "ICON": 0x88, "MOVING": 0xfc, "SPRITE": 0x148}
HEADER_SIZE = 0x3c


class Module:
    def __init__(self, path):
        pe = pefile.PE(path)
        self.base = pe.OPTIONAL_HEADER.ImageBase
        self.image = pe.get_memory_mapped_image()
        self.exports = {e.name.decode(): self.base + e.address for e in pe.DIRECTORY_ENTRY_EXPORT.symbols}
        self.data = next(self.base + s.VirtualAddress for s in pe.sections if s.Name.startswith(b".data"))
        self.objects = {}
        self.constants = {}
        header = (ROOT / "include/fs6/gauges.h").read_text(encoding="utf-8")
        for name, value in re.findall(r"^    ([A-Z]\w+) = (0x[0-9a-f]+),?$", header, re.M):
            self.constants[int(value, 0)] = name

    def read(self, form, address):
        return unpack_from("<" + form, self.image, address - self.base)

    def word(self, address):
        return self.read("I", address)[0]

    def text(self, address):
        start = address - self.base
        return self.image[start:self.image.index(b"\0", start)].decode("cp1252")

    def add(self, address, size, text):
        if address in self.objects:
            return False
        self.objects[address] = (size, text)
        return True

    def element(self, address):
        if address in self.objects:
            return
        kind, resource, x, y, _, _, ofs_x, ofs_y, _, _, following, failures, flags, special, _ = \
            self.read("IiiiiiiiIIIIIII", address)
        kind = TYPES[kind]
        lines = [f"{kind} resource={resource} position=({x}, {y}) ofs=({ofs_x}, {ofs_y}) next={following:#x} "
                 f"failure={failures:#x} flags={flags:#x} special={special}"]
        body = address + HEADER_SIZE
        for name, index in VARIABLES.get(kind, {}).items():
            token = self.word(body + 4 * index)
            lines.append(f"{name} = {self.constants.get(token, 'MODULE_VAR_NONE' if not token else 'UNKNOWN')} ({token:#x})")
        for name, (index, form) in MEMBERS[kind].items():
            values = self.read(form, body + 4 * index)
            if any(values):
                shown = f"{values[0]:#x}" if form == "I" and values[0] > 0xffff else ", ".join(f"{v!r}" for v in values)
                lines.append(f"{name} = {shown}")
        self.add(address, SIZES[kind], "\n    ".join(lines))
        if kind == "NEEDLE":
            table, count = self.read("II", body + 4 * 13)
            if table:
                rows = [self.read("iidd", table + 24 * i) for i in range(count)]
                self.add(table, 24 * count, "NONLINEARITY " + " ".join(
                    f"{{{{{a}, {b}}}, {value!r}, {degrees!r}}}" for a, b, value, degrees in rows))
        if failures:
            rows = [self.read("III", failures)]
            while rows[-1][0]:
                rows.append(self.read("III", failures + 12 * len(rows)))
            self.add(failures, 12 * len(rows), f"FAILURE_RECORD {rows}")
        if following:
            entries = []
            while entry := self.word(following + 4 * len(entries)):
                entries.append(entry)
            self.add(following, 4 * len(entries) + 4, "LIST " + " ".join(f"{e:#x}" for e in entries))
            for entry in entries:
                self.element(entry)

    def mouse(self, address):
        rows, depth = [], 0
        while not rows or self.word(address + 44 * (len(rows) - 1)):
            kind, x, y, width, height, cursor, help_id, flags, event, function, _ = \
                self.read("IiiiiiIIIII", address + 44 * len(rows))
            depth -= kind == 3
            text = {0: "EOL", 1: "PARENT", 2: "CHILD", 3: "END_PARENT"}[kind]
            if kind in (1, 2):
                text += (f" ({x}, {y}, {width}, {height}) cursor={cursor} help={help_id:#x} flags={flags:#x} "
                         f"event={event:#x} function={function:#x}")
            rows.append("  " * depth + text)
            depth += kind == 1
        self.add(address, 44 * len(rows), "MOUSE\n    " + "\n    ".join(rows))

    def gauge(self, address):
        version, name, elements = self.read("III", address)
        x_mm, y_mm = self.read("II", address + 0x2c)
        mouse, callback, user, parameters, usage = self.read("IIIII", address + 0x50)
        self.add(name, 0, f"NAME {self.text(name)!r}")
        self.add(address, 0x6c, f"GAUGE {self.text(name)} version={version} width_mm={x_mm} height_mm={y_mm} "
                 f"elements={elements:#x} mouse={mouse:#x} callback={callback:#x} user_data={user} "
                 f"parameters={parameters:#x} usage={usage:#x}")
        self.add(elements, 4, f"TOP {self.word(elements):#x}")
        self.element(self.word(elements))
        if mouse:
            self.mouse(mouse)

    def list_objects(self):
        entry = self.exports["Linkage"] + 0x18
        gauges = []
        while gauge := self.word(entry):
            gauges.append(gauge)
            entry += 4
        self.add(self.exports["Linkage"], 0x1c + 4 * len(gauges), f"Linkage with {len(gauges)} gauges")
        self.add(self.exports["ImportTable"], 16, "ImportTable")
        for gauge in gauges:
            self.gauge(gauge)

    def report(self):
        self.list_objects()
        end = self.data
        for address, (size, text) in sorted(self.objects.items()):
            if text.startswith("NAME"):
                size = len(self.text(address)) + 2
            # Anything between two known objects is a variable that only the code uses.
            gap = [a for a in range((end + 3) & ~3, address - 3, 4) if self.word(a)]
            if gap:
                words = " ".join(f"{self.word(a):#x}" for a in range(gap[0], address, 4))
                print(f"{gap[0]:#x} UNREFERENCED WORDS {words}")
            print(f"{address:#x} {text}")
            end = max(end, address + size)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("module", type=Path)
    Module(str(parser.parse_args().module)).report()
