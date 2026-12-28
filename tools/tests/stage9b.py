"""Opt-in Stage 9B qualification. Use private, read-only Stage 8 compiler inputs."""
import stage9a
from kl2lib import batch
from kl2lib.ownership import require

TOP = "05900e88822d8a8f69fafc16766311ace05c23c9ee70e57cbd839b55f4fc9882"
PILOTS = {43, 44, 45, 48, 49, 52}
FIRST = set(range(1, 43)) | PILOTS


def inputs(report, wave):
    return stage9a.cohort(report, "top100.tsv", TOP, FIRST if wave == 1 else range(1, 101))


def qualify(rows, provider, derive, *, optional=None):
    """Only additional ranks may be excluded. Recompute the whole graph after a cut changes."""
    if optional is None:
        optional = {r["source"] for r in rows if r["rank"] > 42 and r["rank"] not in PILOTS}
    excluded, units = {}, {}
    for row in rows:
        source = row["source"]
        try:
            units[source] = provider(row)
        except ValueError as exc:
            if source not in optional:
                raise
            excluded[source] = str(exc)
    while True:
        try:
            graph = derive(list(units.values()))
            break
        except batch.UnprovenReference as exc:
            if exc.source not in optional:
                raise
            del units[exc.source]
            excluded[exc.source] = str(exc)
    require(len(units) >= 51 and len(units) + len(excluded) == len(rows), "incomplete qualification")
    for source, reason in excluded.items():
        print(f"Excluded {source}: {reason}")
    return graph, excluded


if __name__ == "__main__":
    stage9a.main(__doc__, stage="9B", select=inputs, qualify=qualify)
