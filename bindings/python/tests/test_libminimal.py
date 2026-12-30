import gc
import importlib
import json
import math
import threading
from pathlib import Path

import pytest

import libminimal
from libminimal import basics, external, finance, global_, utility
from libminimal.intermediate import config, data, data_container

ROOT = Path(__file__).resolve().parents[3]
CONTRACT = ROOT / "bindings" / "contract"
API = json.loads((CONTRACT / "api.json").read_text())
GOLDEN = json.loads((CONTRACT / "golden.json").read_text())


def resolve(path):
    target = libminimal
    for name in filter(None, path.split(".")):
        target = getattr(target, name)
    return target


def public_names(target):
    return sorted(name for name in dir(target) if not name.startswith("_"))


# --- contract shared with C++ and TypeScript ---------------------------------


@pytest.mark.parametrize("path", [*API["modules"], *API["classes"]])
def test_public_names_match_contract(path):
    expected = {**API["modules"], **API["classes"]}[path]
    assert public_names(resolve(path)) == sorted(expected)


def test_submodules_are_importable_and_named_after_the_package():
    module = importlib.import_module("libminimal.intermediate.data_container")
    assert module is libminimal.intermediate.data_container
    assert finance.Risk.__module__ == "libminimal.finance"


@pytest.mark.parametrize(
    "function",
    [basics.add, basics.check_anormaly, basics.try_ouptut_is_tuple, utility.vector2vector],
    ids=lambda f: f.__name__,
)
def test_golden_functions(function):
    for case in GOLDEN[function.__name__]:
        result = function(*case["args"])
        assert (list(result) if isinstance(result, tuple) else result) == case["expected"]


@pytest.mark.parametrize("case", GOLDEN["risk"], ids=lambda c: c["name"])
def test_golden_risk(case):
    assert finance.Risk(*case["args"]).all_performance() == pytest.approx(case["all_performance"], rel=1e-9)


def test_golden_read_trading_data():
    expected = GOLDEN["read_trading_data"]
    rows = data.read_trading_data(str(ROOT / expected["path"]))
    assert len(rows) == expected["row_count"]
    assert next(iter(rows)) == expected["first_key"]
    assert rows[expected["first_key"]] == tuple(expected["first_row"])


# --- type conversion ----------------------------------------------------------


def test_wrong_argument_types_raise_type_error():
    with pytest.raises(TypeError):
        basics.add(1.5, 2)
    with pytest.raises(TypeError):
        basics.add(2**31, 0)
    with pytest.raises(TypeError):
        utility.vector2vector(["x"], 2.0)
    with pytest.raises(TypeError):
        data_container.Select_Not(None)
    with pytest.raises(TypeError):
        data_container.Select_Contains(None, "a", "b")


def test_keyword_arguments_and_defaults():
    risk = finance.Risk(returns=[0.1, 0.1], benchmark_returns=[])
    assert risk.return_rate() == pytest.approx(0.21)
    assert config.ProjectConfig(hidden_size=8).to_json()["hidden_size"] == 8


def test_overloads():
    stock = make_stock()
    assert stock.getPercentageChange(0) == pytest.approx(0.1)
    assert stock.getPercentageChange(0, 1) == pytest.approx(1.0)


def test_global_variable_is_live():
    original = global_.clock_rate
    try:
        global_.clock_rate = 42
        assert global_.clock_rate == 42
    finally:
        global_.clock_rate = original


# --- error translation --------------------------------------------------------


def test_invalid_argument_becomes_value_error():
    with pytest.raises(ValueError, match="greater than 3"):
        basics.NaiveClass([1.0], 0)
    with pytest.raises(ValueError, match="same length"):
        finance.Risk([0.1, 0.2], [0.1])
    with pytest.raises(ValueError, match="unknown frequency 'hourly'"):
        finance.Risk([0.1, 0.2], [], 0.0, "hourly")


def test_out_of_range_becomes_index_error():
    with pytest.raises(IndexError):
        make_stock().getOpen(99)
    with pytest.raises(IndexError):
        make_stock().getOpen(-1)
    with pytest.raises(IndexError):
        data_container.Spreadsheet().cell_data(0, 0)


def test_runtime_error_stays_runtime_error(tmp_path):
    with pytest.raises(RuntimeError, match="Could not open file"):
        data.read_trading_data(str(tmp_path / "missing.csv"))

    bad = tmp_path / "bad.csv"
    bad.write_text("header\n\n2020-01-01,1,2\n")
    with pytest.raises(RuntimeError, match=r"bad\.csv:3: expected 7 columns, got 3"):
        data.read_trading_data(str(bad))


# --- objects and ownership ----------------------------------------------------


def make_stock():
    return finance.Stock(
        ["2020-01-01", "2020-01-02"], ["10", "20"], ["12", "24"], ["9", "18"], ["11", "22"], ["100", "200"], ["A", "A"]
    )


def make_sheet():
    sheet = data_container.Spreadsheet()
    sheet.set_column_names(["name"])
    for name in ("flippity", "dippity", "hoppity"):
        sheet.add_row([name])
    return sheet


def test_stock():
    stock = make_stock()
    assert (stock.getSymbol(), stock.getClose(1), stock.getStockPrice()) == ("A", 22.0, 22.0)
    assert finance.Stock(["2020-01-01"], ["1"], ["1"], ["1"], ["1"], ["1"], ["B"]).getSymbol() == "B"
    assert stock.isValidDate("2020-01-02") and not stock.isValidDate("2021-01-01")


def test_select_outlives_its_python_objects():
    sheet = make_sheet()
    sheet.set_selection(
        data_container.Select_Or(
            data_container.Select_Contains(sheet, "name", "hop"),
            data_container.Select_Not(data_container.Select_Contains(sheet, "name", "ipp")),
        )
    )
    gc.collect()
    assert sheet.print_selection() == "hoppity \n"


def test_select_is_shared_between_owners():
    first, second = make_sheet(), make_sheet()
    dip = data_container.Select_Contains(first, "name", "dip")
    first.set_selection(dip)
    second.set_selection(data_container.Select_And(dip, dip))
    del first
    gc.collect()
    assert second.print_selection() == "dippity \n"
    second.set_selection(None)
    assert second.print_selection().count("\n") == 3
    assert dip.select("dippity") and dip.select(second, 1) and not dip.select(second, 0)


def test_spreadsheet_cells():
    sheet = make_sheet()
    sheet.set_cell_data(0, sheet.get_column_by_name("name"), "数据")
    assert sheet.cell_data(0, 0) == "数据"
    assert sheet.get_column_by_name("missing") == -1


def test_abstract_classes():
    for cls in (data_container.Select, data_container.Select_Column, config.PretrainedConfig):
        with pytest.raises(TypeError):
            cls()
    assert issubclass(data_container.Select_Contains, data_container.Select_Column)
    assert issubclass(config.ProjectConfig, config.PretrainedConfig)


def test_config_round_trip(tmp_path):
    saved = config.ProjectConfig(10, 6, 3, 0.25)
    saved.model_type = "GRU"
    saved.save_pretrained(str(tmp_path))

    loaded = config.ProjectConfig()
    assert loaded.from_pretrained(str(tmp_path)) is loaded
    assert loaded.to_json() == saved.to_json()
    assert loaded.from_json({**saved.to_json(), "seq_length": 9}) is loaded
    assert loaded.seq_length == 9


# --- runtime integration ------------------------------------------------------


def test_cpp_output_goes_to_sys_stdout(capsys):
    basics.NaiveClass([1.0, 2.0, 3.0], 1).show()
    assert external.understand_external_internal_linkage(1) == 501
    output = capsys.readouterr().out
    assert "a_protected_var_" in output and "remote_access" in output


def test_reading_from_several_threads():
    path = str(ROOT / GOLDEN["read_trading_data"]["path"])
    sizes = []
    threads = [threading.Thread(target=lambda: sizes.append(len(data.read_trading_data(path)))) for _ in range(4)]
    for thread in threads:
        thread.start()
    for thread in threads:
        thread.join()
    assert sizes == [GOLDEN["read_trading_data"]["row_count"]] * 4


def test_empty_risk_is_nan_not_a_crash():
    assert math.isnan(finance.Risk([], []).volatility())
