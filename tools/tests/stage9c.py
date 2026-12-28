"""Opt-in Stage 9C. Qualify the C cohort first, then add only optional C++ inputs."""
import stage9a
import stage9b

RANKING = "d696d463ffd7d2bb6e4244078c8d1e19dbcdf8657b501a4001bf4c4f02eefeb8"
CORE = set(range(1, 101)) - {53, 83}


def inputs(report, wave):
    ranks = CORE | set(range(101, {1: 218, 2: 237}[wave]))
    return stage9a.cohort(report, "ranking.tsv", RANKING, ranks)


def qualify(rows, provider, derive):
    c = [r for r in rows if r["rank"] < 218]
    cpp = [r for r in rows if r["rank"] >= 218]
    optional = {r["source"] for r in c if r["rank"] > 100}
    graph, excluded = stage9b.qualify(c, provider, derive, optional=optional)
    if not cpp:
        return graph, excluded

    # Reproduce the C-only decision before adding any C++ input. Start from
    # the original providers, since plan() rebinds their imports for each link.
    base = [r for r in c if r["source"] not in excluded]
    graph, rejected = stage9b.qualify(base + cpp, provider, derive, optional={r["source"] for r in cpp})
    return graph, excluded | rejected


if __name__ == "__main__":
    stage9a.main(__doc__, stage="9C", select=inputs, qualify=qualify)
