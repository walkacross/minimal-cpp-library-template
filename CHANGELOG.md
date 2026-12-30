# Changelog

## 0.1.0

### Added

- Python and TypeScript/JavaScript bindings, both named `libminimal`, with the same names as the C++ API.
- CI for C++, Python and Node on Linux, macOS and Windows, and a workflow that builds wheels and an npm package.
- `CMakePresets.json` with the presets `dev`, `asan` and `release`.

### Changed (breaking)

- `Stock`, `Portfolio`, `CheckSymbol` and `CheckDate` moved from the global namespace to `libminimal::finance`.
- `Spreadsheet` and the `Select` classes moved from the global namespace to `libminimal::intermediate::data_container`.
- `Spreadsheet::set_selection`, `Select_Not`, `Select_And` and `Select_Or` take `std::shared_ptr<Select>` instead of an
  owning raw pointer. Replace `new Select_X(...)` with `std::make_shared<Select_X>(...)`.
- The alias `json` moved from the global namespace to `libminimal::intermediate::config`.
- `Risk` annualizes daily returns with 252 trading days. It used 21, the number per month, so annualized daily figures
  were too small. **Results differ from 0.0.2.**
- `Risk` throws `std::invalid_argument` for an unknown frequency. It used to return 0 for every annualized figure, also
  for `"yearly"`, which now works.
- `Risk` throws `std::invalid_argument` if `benchmark_returns` is neither empty nor as long as `returns`. It used to read
  out of bounds.
- `read_trading_data` skips blank lines and throws `std::runtime_error` with the file and line number for malformed
  ones. It used to read out of bounds.
- `save_pretrained` and `from_pretrained` throw `std::runtime_error` if the file cannot be opened.
- `Portfolio::getStock` returns `std::shared_ptr<Stock>` instead of `Stock*`.
- libminimal no longer links spdlog, which it never used. Projects that relied on getting it through libminimal have to
  add it themselves.
- The CMake option `ENABLE_UNITTEST` is now `LIBMINIMAL_BUILD_TESTS`. All options start with `LIBMINIMAL_BUILD_`.
- `find_package(libminimal)` treats minor versions as incompatible while the major version is 0.
- The default library type on Windows is static, because no symbols are exported.

### Fixed

- `vector2vector` was declared without its `number` parameter and could not be linked.
- A fresh clone could not be configured, because the dependencies were git links without a `.gitmodules` file.
  nlohmann_json is now part of the repository.
- Building from source downloaded about 170 MB, the latest commit of every nlohmann_json branch. The library now builds
  without network access; only the C++ tests download googletest, a 1 MB archive with a pinned SHA-256.
- `Stock::getSymbol` threw for a stock with a single row.
- `Portfolio` leaked every stock, and `RemoveStock` accepted a number one past the last stock and erased out of bounds.
- The CPack settings had no effect because they came after `include(CPack)`.
