"""Read local Winter Lake JSONL. Controlled sessions require an explicit switch."""
import argparse
from collections import Counter
import json
from math import ceil
from pathlib import Path
from statistics import median


def summarize(rows):
    start, end = rows[0], rows[-1]
    cash = start["wallet_cents"]
    supply = start["units_left"]
    casts, paid = {}, set()
    issues = []
    first, shop, rod, ready, both = [None] * 5
    targets = set()
    shopping = 0
    opened = first_cast = None
    buys = 0
    anchovies = 0
    pike = 0
    for row in rows:
        kind, t = row["event"], row["seconds"]
        if kind == "shop_open":
            opened = t
        elif kind == "shop_close" and opened is not None:
            shopping += t - opened
            opened = None
        elif kind == "settled":
            if first_cast is None:
                first_cast = t
            if row["cast"] in paid:
                issues.append("duplicate settlement")
            paid.add(row["cast"])
            supply -= 1
        elif kind == "shop":
            cash += row["delta_cents"]
            buys += int(row["delta_cents"] < 0)
            if shop is None:
                shop = t
            if row["item"] == "Rod":
                rod = t
            elif row["item"] != "Finder" and row["delta_cents"] <= 0:
                supply += row["quantity"]
        elif kind == "cast":
            if row["cast"] not in paid or row["cast"] in casts or row["bait_spent"] != 1:
                issues.append("unmatched cast")
            casts[row["cast"]] = row
            if both is None and row["bait"] == "Anchovies":
                anchovies += 1
                if row["species"] == "Pike":
                    pike += row["reel_s"]
            if row["lift"] == "success":
                if first is None:
                    first = t
                targets.add(row["species"])
                if both is None and {"Beluga", "Angler"} <= targets:
                    both = t
        if cash != row["wallet_cents"] or supply != row["units_left"]:
            issues.append("wallet or bait mismatch")
        if rod is not None and ready is None and (supply or cash >= 1000):
            ready = t
    elapsed = end["seconds"] - start["seconds"]
    if opened is not None:
        shopping += end["seconds"] - opened
    complete = end["event"] == "end" and not paid.difference(casts)
    if not complete:
        issues.append("incomplete")
    # Include the whole outing, including walking, drilling and shopping.
    # Split the elapsed time at the upgrade. A sale draws on earlier catches,
    # so attribute fixed sale value to the landing, never to the shop visit.
    earnings = Counter()
    for c in casts.values():
        earnings[c["rod"]] += c["sale_cents"] - c.get("bait_cost_cents", 0)
    durations = {start["rod"]: elapsed}
    if rod is not None:
        durations = {1: rod - start["seconds"], 2: end["seconds"] - rod}
    rates = {}
    if not issues and elapsed >= 1 and all("bait_cost_cents" in c for c in casts.values()):
        rates = {level: round(earnings[level] * 0.6 / duration, 2)
                 for level, duration in durations.items() if duration > 0}
    return dict(session=start["session"], build=start["build"], controlled=start["controlled"],
                seconds=round(elapsed, 2), paid=len(paid), terminal=len(casts),
                outcomes=dict(Counter(c["outcome"] for c in casts.values())),
                areas=dict(Counter(c.get("area", "Winter Lake") for c in casts.values())),
                wallet_delta=(end["wallet_cents"] - start["wallet_cents"]) / 100,
                supply_delta=end["units_left"] - start["units_left"],
                longest_hold_s=max((c["longest_hold_s"] for c in casts.values()), default=0),
                shop_seconds=round(shopping, 2), purchases=buys, first_cast_s=first_cast,
                first_landing_s=first, first_shop_s=shop, rod_s=rod, rod_and_bait_s=ready,
                net_value_per_minute_by_rod=rates, anchovies=anchovies,
                both_s=both, pike_minutes=round(pike / 60, 2), issues=sorted(set(issues)))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("paths", nargs="*", type=Path)
    parser.add_argument("--controlled", action="store_true", help="Read only controlled runs")
    args = parser.parse_args()
    base = Path(__file__).resolve().parents[1] / "Saved" / "LakeSessions"
    files = args.paths or (base / ("Controlled" if args.controlled else "Play")).glob("*.jsonl")
    count = incomplete = unfinished = 0
    completed = []
    for path in sorted(files):
        try:
            rows = [json.loads(line) for line in path.read_text(encoding="utf-8-sig").splitlines()]
            if not rows or rows[0]["event"] != "start":
                raise ValueError("missing start")
            if rows[0]["controlled"] != args.controlled:
                continue
            result = summarize(rows)
        except (ValueError, KeyError) as exc:
            print(path.name, "unreadable", exc)
            incomplete += 1
            continue
        count += 1
        print(json.dumps(result, sort_keys=True))
        if result["issues"]:
            incomplete += 1
        elif result["anchovies"]:
            if result["both_s"] is not None:
                completed.append(result["anchovies"])
            else:
                unfinished += 1
    print("Sessions", count, "incomplete or inconsistent", incomplete,
          "rare pair complete", len(completed), "unfinished anchovy runs", unfinished)
    if completed:
        print("Anchovy casts to both, median", median(completed),
              "p95", sorted(completed)[ceil(.95 * len(completed)) - 1])


if __name__ == "__main__":
    main()
