import csv
import json
import statistics
from pathlib import Path

base = Path(__file__).parent / "results"
def rows(name):
    with (base / name).open(newline="", encoding="utf-8-sig") as source:
        return list(csv.DictReader(source))

landing = rows("landing.csv")
loading = rows("loading.csv")
assert len(landing) == 12
passes = {policy: sum(int(r["pass"]) for r in landing if r["policy"] == policy)
          for policy in ("legacy", "revalidate")}
assert passes == {"legacy": 2, "revalidate": 6}

timings = {}
fields = ("startup_ms", "transition_ms", "first_entry_ms", "repeat_entry_ms",
          "walk_misses", "peak_payload_mib", "total_read_mib")
for policy in ("preload", "demand", "prefetch"):
    trials = [r for r in loading if r["policy"] == policy]
    assert len(trials) == 15
    timings[policy] = {field: statistics.median(float(r[field]) for r in trials)
                       for field in fields}
assert [r["peak_payload_mib"] for r in timings.values()] == [96, 24, 24]
(base / "summary.json").write_text(json.dumps({"landing_passes": passes, "loading": timings},
                                              indent=2) + "\n", encoding="utf-8")
print((base / "summary.json").read_text())
