"""Cross-check the current EDA project and manufacturing tables without an EDA install."""
from collections import Counter
import csv
import json
from pathlib import Path


BOARD = Path(__file__).resolve().parents[1] / "hardware"


def designators(path, uuid, kind):
    """Read only the indexed document, skipping embedded libraries."""
    refs = []
    found = False
    with path.open(encoding="utf-8-sig") as records:
        for line in records:
            if not line.strip():
                continue
            header, body = line.rstrip("\r\n").removesuffix("|").split("||", 1)
            record_type = json.loads(header)["type"]
            if record_type == "DOCHEAD":
                if found:
                    break
                doc = json.loads(body)
                found = (doc["uuid"], doc["docType"]) == (uuid, kind)
            elif found and record_type == "ATTR":
                attr = json.loads(body)
                if attr.get("key") == "Designator":
                    refs.append(attr["value"])
    if not found:
        raise ValueError(f"{path.name} does not contain {kind} {uuid}")
    return refs


def table(path, delimiter=","):
    with path.open("rb") as f:
        encoding = "utf-16" if f.read(2) in (b"\xff\xfe", b"\xfe\xff") else "utf-8-sig"
    with path.open(encoding=encoding, newline="") as f:
        return list(csv.DictReader(f, delimiter=delimiter))


def check(board):
    indexes = [p for p in board.glob("*/*.eprj3") if not p.parent.name.endswith("_backup")]
    if len(indexes) != 1:
        raise ValueError(f"Expected one EDA project in {board}, found {len(indexes)}")
    index = indexes[0]
    project = index.parent
    metadata = json.loads(index.read_text(encoding="utf-8-sig"))
    if not (project.name == index.stem == metadata["name"]):
        raise ValueError(f"Project folder, .eprj3 filename and project name must match: {index}")
    profile = metadata["profile"]
    (board_id,) = profile["boards"]
    sheets, pcb = [], []
    for uuid, sch in profile["schematics"].items():
        if sch["board"] != board_id:
            raise ValueError("Schematic board mismatch")
        name = sch["name"]
        designators(project / "sch" / name / f"{name}.ecfg", uuid, "SCH")
    for uuid, sheet in profile["sheets"].items():
        name = profile["schematics"][sheet["schematic_uuid"]]["name"]
        path = project / "sch" / name / (sheet["title"] + ".esch2")
        sheets.extend(designators(path, uuid, "SCH_PAGE"))
    for uuid, layout in profile["pcbs"].items():
        if layout["board"] != board_id:
            raise ValueError("PCB board mismatch")
        path = project / "pcb" / (layout["title"] + ".epcb2")
        pcb.extend(designators(path, uuid, "PCB"))
    for uuid, panel in profile["panels"].items():
        designators(project / "panel" / (panel["title"] + ".epan2"), uuid, "PANEL")

    bom = []
    for row in table(board / "assembly" / "BOM.csv"):
        refs = row["位号"].split()
        if len(refs) != int(row["数量"]):
            raise ValueError(f"BOM quantity mismatch for {refs}")
        bom.extend(refs)
    placement = table(board / "assembly" / "Placement.csv", "\t")
    placed = [row["Designator"] for row in placement]
    if not pcb or len(set(pcb)) != len(pcb):
        raise ValueError("Empty PCB or duplicate PCB designators")
    expected = Counter(pcb)
    for name, refs in (("schematic", sheets), ("BOM", bom), ("placement", placed)):
        actual = Counter(refs)
        if actual != expected:
            raise ValueError(f"{name} vs PCB: missing {list((expected-actual).elements())}, "
                             f"extra {list((actual-expected).elements())}")

    vias = table(board / "fabrication" / "Thermal-vias.csv")
    pads = [(row["散热焊盘"], row["孔序号"]) for row in vias]
    if not pads or len(set(pads)) != len(pads) or any(p.split(".")[0] not in expected for p, _ in pads):
        raise ValueError("Invalid thermal via table: check pad names and hole numbers")
    print(f"{index.stem} OK | {len(pcb)} matching designators | {len(vias)} thermal via entries")


if __name__ == "__main__":
    try:
        check(BOARD)
    except (OSError, ValueError, KeyError, csv.Error) as exc:
        raise SystemExit(f"Hardware check failed: {exc}") from exc
