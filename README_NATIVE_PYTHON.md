# PyCPP - Python to C++ 编译器（原生Python支持）

[![Build Status](https://img.shields.io/badge/build-passing-brightgreen)]()
[![Language](https://img.shields.io/badge/language-Python%20%7C%20C++-blue)]()
[![License](https://img.shields.io/badge/license-MIT-green)]()

## 文档定位

- 目标: 将 Python 子集编译为 C++17 源码
- 命令入口: `lex` / `parse` / `check` / `compile` / `build`
- 详细支持矩阵（能力边界、参数细节、限制）统一维护在 `FEATURES.md`
- 本文档聚焦于原生Python语法的使用说明

## 当前实现

- 类型与容器: `int/float/bool/str/None`、`Optional[T]`、`list/tuple/set/dict`
- 运算与表达式: 算术/比较/逻辑/成员/身份运算（含 `//`、`**`、`in`、`is`、复合赋值、`dict|dict`、`set|set`）
- 控制流与语句: `if/elif/else`、`while`、`for-in`、`break/continue/pass`、`try/except/finally`、`with`、`raise`、`assert`
- 作用域与删除: `global`、`nonlocal`、`del`，以及扩展语法 `local`
- 函数能力: 类型注解、`lambda`、`*args/**kwargs`、关键字参数、嵌套函数、`yield`（MVP）、`async/await`（MVP）
- 类系统: 类定义、对象创建、单继承、访问控制前缀映射、构造关键字参数（基础形态）
- 装饰器: `@classmethod`、`@staticmethod`、`@property`、`@x.setter`、自定义装饰器（基础形态）
- 推导式与字符串: 列表/字典推导式（基础形态）、`split/join/strip`、字符串与列表切片
- 内置函数: `print/range/enumerate/len/sum/min/max/sorted/any/all/abs/round/reversed/zip/open`（高频子集）
- 导入系统: `import`、`from ... import ...`、别名、`from ... import *`
- 模块子集: `json`、`re`（PCRE2后端）、`os`、`os.path`

> 详细支持矩阵（含参数细节与边界）统一维护在 `FEATURES.md`。

## 待实现

- 多继承与接口体系
- `with a, b:` 多上下文形式
- 生成器表达式 `(x for x in ...)`
- 完整 async 事件循环/并发调度（当前为顺序语义）
- 更完整的 Python 标准库支持（当前仅实现高频子集）
- 属性装饰器体系扩展（如 `@x.deleter`）
- 更多容器/字符串内置能力与模块系统增强
- 多文件项目编译体验、调试与性能分析工具

最小 lambda 示例：

```python
def main():
    square = lambda x: x * x
    add = lambda a:int, b:int: a + b
    print(square(6))
    print(add(b=2, a=5))
```

## 当前限制

- 不支持动态类型重绑定（变量类型确定后不可切换）
- 嵌套函数暂不支持装饰器（如在函数体内 `@staticmethod def ...`）
- 不支持多继承
- `finally` 中暂不支持 `return`
- `with` 暂仅支持单上下文形式，不支持 `with a, b:`
- 类构造关键字参数按 `__init__` 形参做静态绑定检查（缺失/重复/未知参数会报错）
- `lambda` 参数支持 `name:type` 注解（含容器注解如 `list[int]`）；未注解参数按 `int` 推断
- `lambda` 关键字调用时，参数名必须与定义一致
- `yield` 当前仅支持函数内 `yield expr`；生成器表达式 `(x for x in ...)` 暂不支持
- `await` 仅允许在 `async def` 内，且当前仅支持 `await async_function_call(...)`
- async/await 当前不包含事件循环或并发调度（按顺序执行）
- `zip` 当前仅支持两参数列表形式 `zip(list, list)`，主要用于 `for a, b in zip(...)`
- `open` 当前支持文本模式 `r/w/a/x/r+/w+/a+/x+`，兼容 `mode=`、`encoding=` 关键字参数（`encoding` 当前仅做参数校验，不执行编码转换）；文件对象支持 `read/readline/readlines/write/writelines/flush/seek/tell/truncate/readable/writable/seekable/close`
- `threading` / `multiprocessing` 暂不支持
- `os` 当前支持 `listdir/list_dir`、`makedirs`、`remove`、`rename`、`stat`、`environ`、`getcwd`、`chdir`
- `os.path` 当前支持 `join/dirname/basename/abspath/normpath/split/splitext/exists/isfile/isdir/realpath/relpath/isabs`（`split/splitext` 返回 `list[str]`，长度为 2）
- `re/json/os` 模块调用前需要显式 `import`
- 不支持属性装饰器体系扩展（如 `@x.deleter`）
- Python 标准库模块并非完整支持（按项目实现的导入能力为准）；内置函数当前以高频子集为主
- 使用 `re.*` 的生成 C++ 代码在独立编译时需要链接 PCRE2（例如 `-lpcre2-8`）
- 模块级 `re.finditer` 当前返回 `RegexIterator`；`re.split` 当前不注入捕获组分隔符
- 已支持的可选位置参数：`match/search/fullmatch/findall/finditer` 的 `pos/endpos`，`split` 的 `maxsplit`，`sub` 的 `count`
- 已支持 flags 常量：`re.I/IGNORECASE`、`re.M/MULTILINE`、`re.S/DOTALL`、`re.X/VERBOSE`、`re.A/ASCII`、`re.U/UNICODE`（可用于 `re.compile(pattern, flags)` 及模块级 `re.*` 可选 `flags` 参数）
- `Match.groups(default)` 与 `groupdict(default)` 在未匹配分组时返回 `default`（默认值为空串）；`Match.expand(template)` 支持 `\\`、`\1`、`\g<name|index>`



## 构建编译器（详细）

### 方式 A（推荐）：CMake 构建

```cmd
"D:\ProgramData\wkps\opensource\pycpp-compiler"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

构建后可执行文件通常在：`build\pycpp.exe`

### 方式 B：Debug 构建（便于调试）

```cmd
"D:\ProgramData\wkps\opensource\pycpp-compiler"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

### 方式 C：直接 g++ 编译（无 CMake）

```cmd
"D:\ProgramData\wkps\opensource\pycpp-compiler"
g++ -std=c++17 -O2 -o pycpp.exe main.cpp lexer.cpp parser.cpp semantic.cpp codegen.cpp
```

## 修改编译器源码后如何重新编译

当你改动了 `lexer.cpp`、`parser.cpp`、`semantic.cpp`、`codegen.cpp` 等源码后，执行：

```cmd
"D:\ProgramData\wkps\opensource\pycpp-compiler"
cmake --build build
```

说明：
- 这会做增量编译，只重编受影响的文件。
- 如果你改了 `CMakeLists.txt` 或想切构建类型，建议重新配置：

```cmd
"D:\ProgramData\wkps\opensource\pycpp-compiler"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## 用编译器编译并运行 Python 脚本（详细）

这里用 `test\example.py` 演示完整流程。

### 1) 词法 / 语法 / 语义检查

```cmd
"D:\ProgramData\wkps\opensource\pycpp-compiler"
.\build\pycpp.exe lex test\example.py
.\build\pycpp.exe parse test\example.py
.\build\pycpp.exe check test\example.py
```

### 2) 生成 C++ 代码

```cmd
"D:\ProgramData\wkps\opensource\pycpp-compiler"
.\build\pycpp.exe build test\example.py -o output.cpp
```

### 3) 编译生成的 C++ 并运行

```cmd
"D:\ProgramData\wkps\opensource\pycpp-compiler"
g++ -std=c++17 -O2 output.cpp -o output.exe
.\output.exe
```

### 4) 一条链路（常用）

```cmd
"D:\ProgramData\wkps\opensource\pycpp-compiler"
.\build\pycpp.exe check test\example.py
.\build\pycpp.exe build test\example.py -o output.cpp
g++ -std=c++17 -O2 output.cpp -o output.exe
.\output.exe
```

## 常用命令速查

- `lex <file.py>`: 输出 Token 序列
- `parse <file.py>`: 输出解析结果摘要
- `check <file.py>`: 做语义分析与类型检查
- `compile <file.py>`: 将 C++ 打印到 stdout
- `build <file.py> -o <out.cpp>`: 生成 C++ 文件

## 建议测试入口

回归测试脚本：

- `test\example.py`
- `test\test_list_comprehension.py`
- `test\test_dict_comprehension.py`
- `test\test_decorator_staticmethod.py`
- `test\test_decorator_classmethod.py`
- `test\test_optional_generic.py`
- `test\test_lambda_basic.py`
- `test\test_lambda_typed_params.py`
- `test\test_yield_basic.py`
- `test\test_yield_in_loop.py`
- `test\test_nested_function_basic.py`
- `test\test_nested_function_closure.py`
- `test\test_async_basic.py`
- `test\test_async_await_chain.py`
- `test\test_ctor_kwargs_basic.py`
- `test\test_builtin_len.py`
- `test\test_builtin_sum.py`
- `test\test_builtin_min_max.py`
- `test\test_builtin_sorted.py`
- `test\test_builtin_any_all.py`
- `test\test_builtin_abs_round.py`
- `test\test_builtin_round_ndigits.py`
- `test\test_builtin_reversed.py`
- `test\test_builtin_zip.py`
- `test\test_builtin_open_basic.py`
- `test\test_builtin_json_basic.py`
- `test\test_builtin_json_dumps_scalar_types.py`
- `test\test_builtin_json_loads_scalar_values.py`
