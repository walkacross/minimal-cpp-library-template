"""Regenerate golden.json, the test vectors shared by C++, Python and TypeScript.

The expected values are computed here from the textbook formulas, on purpose
without calling libminimal: copying the library's own output would only prove
that the bindings agree with the library, not that the library is right.

Usage: python bindings/contract/generate_golden.py
"""

import csv
import json
import math
import statistics
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
CSV_PATH = "example/intermediate/data_reader/data/AAPL.csv"

PERIODS_PER_YEAR = {"daily": 252, "weekly": 52, "monthly": 12, "yearly": 1}


def read_rows():
    with open(ROOT / CSV_PATH, newline="") as f:
        rows = list(csv.reader(f))[1:]
    return {row[0]: [float(x) for x in row[1:7]] for row in rows}


def total_return(returns):
    return math.prod(1 + r for r in returns) - 1


def annualized(total, periods, count):
    return (1 + total) ** (periods / count) - 1


def max_drawdown(returns):
    price = peak = 1.0
    worst = 0.0
    for r in returns:
        price *= 1 + r
        peak = max(peak, price)
        worst = min(worst, price / peak - 1)
    return worst


def performance(returns, benchmark, frequency):
    periods, count = PERIODS_PER_YEAR[frequency], len(returns)
    baseline = benchmark or [0.0] * count
    excess = [r - b for r, b in zip(returns, baseline)]
    result = {}
    for prefix, series, total_key in (
        ("", returns, "return_rate"),
        ("benchmark_", baseline, "benchmark_return_rate"),
        ("excess_", excess, "excess_return"),
    ):
        total = total_return(series)
        volatility = statistics.stdev(series)
        result[total_key] = total
        result[f"{prefix}annual_return"] = annualized(total, periods, count)
        result[f"{prefix}volatility"] = volatility
        result[f"{prefix}annual_volatility"] = volatility * math.sqrt(periods)
    result["max_drawdown"] = max_drawdown(returns)
    result["excess_max_drawdown"] = max_drawdown(excess)
    result["win_rate"] = sum(x >= 0 for x in excess) / count
    del result["excess_volatility"]  # all_performance() does not report it
    return result


def risk_case(name, returns, benchmark, frequency):
    return {
        "name": name,
        "args": [returns, benchmark, 0.0, frequency],
        "all_performance": performance(returns, benchmark, frequency),
    }


def main():
    rows = read_rows()
    closes = [rows[day][3] for day in sorted(rows)]
    aapl = [b / a - 1 for a, b in zip(closes, closes[1:])]
    returns = [0.01, -0.02, 0.015, 0.03, -0.01, 0.005]
    benchmark = [0.005, -0.01, 0.01, 0.02, -0.015, 0.0]
    first_day = min(rows)

    golden = {
        "add": [
            {"args": [3, 5], "expected": 8},
            {"args": [-7, 2], "expected": -5},
        ],
        "check_anormaly": [
            {"args": [1, 1], "expected": True},
            {"args": [1, 2], "expected": False},
        ],
        "try_ouptut_is_tuple": [{"args": [5, 3], "expected": [8, 2]}],
        "vector2vector": [
            {"args": [[1.0, -2.5, 0.0], 2.0], "expected": [2.0, -5.0, 0.0]},
            {"args": [[], 3.0], "expected": []},
        ],
        "read_trading_data": {
            "path": CSV_PATH,
            "row_count": len(rows),
            "first_key": first_day,
            "first_row": rows[first_day],
        },
        "risk": [
            risk_case("daily", returns, benchmark, "daily"),
            risk_case("weekly", returns, benchmark, "weekly"),
            risk_case("monthly without benchmark", returns, [], "monthly"),
            risk_case("yearly", returns, benchmark, "yearly"),
            risk_case("AAPL daily", aapl, [], "daily"),
        ],
    }
    (HERE / "golden.json").write_text(json.dumps(golden, indent=2) + "\n")


if __name__ == "__main__":
    main()
