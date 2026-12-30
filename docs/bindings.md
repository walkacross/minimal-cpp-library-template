# 多语言绑定：约定与扩展步骤

## 分层

```
Python 代码            TypeScript 代码
    │                       │
libminimal/*.pyi        index.d.ts           类型声明
    │                       │
bindings/python/src     bindings/node/src    只做类型转换和异常翻译
    └───────────┬───────────┘
           libminimal/                       全部业务逻辑，不知道绑定的存在
```

判断代码该放哪一层：如果两个绑定都需要它，它就属于核心。例如“基准收益必须与收益等长”的检查在 `Risk` 的构造函数里，
C++ 用户同样受益，两端也不会各写一份、慢慢变得不一致。

`pyproject.toml` 和 `package.json` 放在仓库根目录，因为 sdist 和 npm 包都不能包含清单所在目录以外的文件，
而两者都要带上核心源码才能在用户机器上编译。

## 约定

### 命名

三端同名，包括大小写风格。这样 C++ 的文档和示例可以直接对照使用。

`bindings/contract/api.json` 列出全部公开名称，Python 和 Node 的测试都会拿实际导出与它比较，漏绑、多绑或拼错都会失败。

与 C++ 不同的只有这些：

| C++ | Python / TypeScript | 原因 |
|---|---|---|
| `libminimal::global` | `global_` | `global` 是 Python 关键字，两端统一加下划线 |
| `cell_data(row, column) = value` | `set_cell_data(row, column, value)` | 两种语言都不能对函数返回值赋值 |
| `print_selection(std::ostream&)` | `print_selection()` 返回字符串 | 没有对应的流类型 |

没有绑定的：

- `Portfolio`、`CheckSymbol`、`CheckDate`：通过 `std::cin` 与用户交互，会阻塞 Node 的事件循环，输入结束时还会死循环。
- `Stock::readStock`：只有声明，没有实现。
- 在 Python 或 JavaScript 中继承 `Select`：目前不支持，请用现有的条件类组合。

### 类型

| C++ | Python | TypeScript |
|---|---|---|
| `int` | `int` | `number`，必须是 32 位整数 |
| `double` | `float` | `number` |
| `std::string` | `str` | `string` |
| `std::vector<T>` | 接收序列，返回 `list` | 接收数组，返回数组；`vector<double>` 也接收 `Float64Array` |
| `std::tuple<...>` | `tuple` | 定长数组 `[A, B]` |
| `std::map<std::string, T>` | `dict` | 普通对象 `Record<string, T>` |
| `nlohmann::json` | `dict` | 普通对象 |

容器都是复制，修改返回值不会影响 C++ 对象。

### 异常

核心只抛标准库异常，由绑定层翻译。C++ 异常绝不能穿过 C 接口，否则进程会直接终止。

| C++ | Python | JavaScript |
|---|---|---|
| 参数类型不符（由绑定层检查） | `TypeError` | `TypeError` |
| `std::invalid_argument` | `ValueError` | `Error` |
| `std::out_of_range` | `IndexError` | `RangeError` |
| `std::runtime_error` 及其他 `std::exception` | `RuntimeError` | `Error` |

### 所有权

跨语言共享的对象用 `std::shared_ptr`，公开接口不接收需要由被调用方 `delete` 的裸指针。

原因：Python 和 JavaScript 的对象何时回收由各自的垃圾回收器决定。如果 C++ 也认为自己拥有同一个裸指针，就会释放两次。
`Spreadsheet` 与 `Select` 是完整的例子，两端的测试都覆盖了“脚本对象先被回收”和“同一个条件用于多个表格”。

Node 端还给每个类设置了 type tag，传错对象时得到 `TypeError`，而不是把内存当成别的类型读取。

### 线程

- Python：不接触 Python 对象的耗时函数用 `py::gil_scoped_release` 释放 GIL，例如 `read_trading_data`。
- Node：扩展不保存全局的 JavaScript 状态，可以在多个 `worker_threads` 中加载。同步函数会阻塞事件循环，处理大文件时请放进 worker。

### 打包

- 核心静态链接进扩展，每个包只有一个二进制文件，不需要处理 rpath。
- Node 使用 Node-API 8，同一个二进制适用于之后的所有 Node 版本；Python 每个次版本各构建一个 wheel。
- 版本号只写在 `CMakeLists.txt`。Python 构建时读取它；npm 要求写在 `package.json` 里，由测试检查两者一致。

## 新增一个函数

以 `libminimal::utility::foo` 为例：

1. 在核心实现，并在 `test/` 中写 C++ 测试。
2. 在 `bindings/contract/api.json` 的 `utility` 中加上 `foo`。此时两端的测试都会失败，提醒你还没有绑定。
3. Python：在 `bindings/python/src/utility.cpp` 加 `m.def("foo", &libminimal::utility::foo, py::arg("x"));`，
   在 `utility.pyi` 加声明。
4. Node：在 `bindings/node/src/utility.cpp` 加 `define<&libminimal::utility::foo>(m, "foo");`，在 `index.d.ts` 加声明。
5. 结果可以用固定数据表示时，在 `generate_golden.py` 里按公式独立计算期望值，再运行它更新 `golden.json`。
   不要直接复制库的输出，那只能证明绑定与库一致，不能证明库是对的。

## 新增一个类

除上面的步骤外：

- 类名写进 `api.json` 的 `modules`，成员写进 `classes`。抽象基类只写进 `modules`。
- Python：`py::class_<T>`。会被其他 C++ 对象持有的类加上 `std::shared_ptr<T>`，它的基类和派生类也必须一致。
- Python：把类名加进 `bindings/python/tests/stubtest_allowlist.txt`，原因见文件内的注释。
- Node：特化 `TypeTag<T>`（编号不能重复）和 `Construct<T>`，再用 `Class<T>::define` 列出成员。
- Node：有抽象基类时，在 `index.js` 中接上原型链，使 `instanceof` 可用。

## 新增一个命名空间

两端各加一个同名源文件，在 `bindings.h` 声明，在 `module.cpp` / `addon.cpp` 中调用，并加入各自的 `CMakeLists.txt`。
顶层命名空间还要写进 `__init__.py`、`__init__.pyi` 和 `index.js`。

## 新增一种语言

新建 `bindings/<语言>/`，在根 `CMakeLists.txt` 加 `LIBMINIMAL_BUILD_<语言>` 选项，
测试读取 `bindings/contract/` 下的两个文件。核心不需要改动。

## 发布

推送与 `CMakeLists.txt` 版本一致的 tag（如 `v0.1.0`），`release.yml` 会构建 wheel、sdist 和带预编译文件的 npm 包，
可在该次运行的 Artifacts 中下载。没有预编译文件的平台会在安装时从源码编译。

默认不会上传到 PyPI 或 npm。需要正式发布时：

1. 确认包名在 PyPI 和 npm 上可用，并为仓库添加 LICENSE。
2. 删除 `pyproject.toml` 中的 `Private :: Do Not Upload` 和 `package.json` 中的 `"private": true`。它们会让上传直接失败，以防误发。
3. 在两个平台配置 Trusted Publishing，再给 `release.yml` 增加上传任务，权限为 `id-token: write`。
