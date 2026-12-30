# minimal-cpp-library-template

A template for a C++ library that is also used from Python and TypeScript. The library is called `libminimal` in all
three languages, and namespaces, classes and functions keep their C++ names.

| | Install | Use |
|---|---|---|
| C++ | `cmake --install build` | `libminimal::finance::Risk risk(returns, {});` |
| Python ≥ 3.10 | `pip install .` | `from libminimal.finance import Risk` |
| TypeScript, Node ≥ 22 | `npm install <path or .tgz>` | `import { finance } from 'libminimal'` |

## Layout

~~~
libminimal/              the C++ library, knows nothing about the bindings
test/  example/          C++ tests and examples
third_party/             the source of nlohmann_json
bindings/contract/       public names and expected results, checked by the tests of every language
bindings/python/         pybind11 module, type stubs, tests   (pyproject.toml is in the root)
bindings/node/           Node-API addon, index.d.ts, tests    (package.json is in the root)
docs/bindings.md         conventions, and how to add a function, a class or a language (in Chinese)
.github/workflows/       CI and package builds for Linux, macOS and Windows
~~~

## Get the source

~~~
git clone https://github.com/walkacross/minimal-cpp-library-template.git
~~~

The only dependency, nlohmann_json, is included. CMake downloads googletest (1 MB) when the C++ tests are enabled.

## C++

~~~
cmake -S . -B build \
    -DCMAKE_BUILD_TYPE=Release \
    --install-prefix ~/.local
cmake --build build --parallel
cmake --install build
~~~

`example/find_package_example` shows how another project uses the installed library.

| Option | Default | |
|---|---|---|
| `LIBMINIMAL_BUILD_SHARED` | `ON`, `OFF` on Windows | shared or static library |
| `LIBMINIMAL_BUILD_EXAMPLES` | `ON` if this is the top-level project | |
| `LIBMINIMAL_BUILD_TESTS` | `OFF` | |

Run the tests (needs CMake ≥ 3.21; use the preset `asan` for a build with sanitizers):

~~~
cmake --preset dev
cmake --build --preset dev --parallel
ctest --preset dev
~~~

Package into `build/libminimal-0.1.0-Linux-x86_64.tar.gz`:

~~~
cmake --build build --target package
~~~

## Python

~~~
pip install ".[test]"
python -m pytest
~~~

~~~python
from libminimal.finance import Risk
from libminimal.intermediate.data import read_trading_data

rows = read_trading_data("example/intermediate/data_reader/data/AAPL.csv")
closes = [row[3] for row in rows.values()]
returns = [b / a - 1 for a, b in zip(closes, closes[1:])]

print(Risk(returns, []).all_performance())
~~~

## TypeScript

~~~
npm install    # compiles the addon unless a prebuilt binary matches
npm test
~~~

~~~ts
import { finance, intermediate } from 'libminimal'

const rows = intermediate.data.read_trading_data('example/intermediate/data_reader/data/AAPL.csv')
const closes = Object.values(rows).map((row) => row[3])
const returns = closes.slice(1).map((close, i) => close / closes[i] - 1)

console.log(new finance.Risk(returns, []).all_performance())
~~~

After changing C++ code, run `pip install .` or `npm run build:native` again.
