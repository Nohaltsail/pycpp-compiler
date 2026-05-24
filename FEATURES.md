# PyCPP 当前特性总览

## 1) 语言与类型

- 基础类型: `int`、`float`、`bool`、`str`、`None`
- 容器类型: `list[T]`、`tuple[...]`、`set[T]`、`dict[K, V]`
- 可选类型: `Optional`、`Optional[T]`
- 类型推断: 支持字面量、表达式、函数调用、部分容器推断
- 约束: 非动态语言模式（变量绑定后不支持任意重绑定到不同类型）

## 2) 表达式与运算符

- 算术: `+`、`-`、`*`、`/`、`%`、`//`、`**`
- 比较: `==`、`!=`、`<`、`>`、`<=`、`>=`
- 逻辑: `and`、`or`、`not`
- 成员: `in`、`not in`
- 身份: `is`、`is not`
- 集合/字典并集: `|`
- 赋值: `=`、`+=`、`-=`、`*=`、`/=`、`%=`、`//=`、`**=`、`|=`
- 一元: `-x`、`not x`、`await expr`（受 async 语义约束）

## 3) 控制流与语句

- 分支与循环: `if/elif/else`、`while`、`for-in`
- 循环控制: `break`、`continue`、`pass`
- 异常: `try/except/finally`、`raise`
- 上下文管理: `with expr as name`（单上下文）
- 断言: `assert cond` / `assert cond, msg`
- 导入系统: `import`、`from ... import ...`、别名、`from ... import *`
- 作用域指令:
  - `global a, b`
  - `nonlocal a, b`
  - `del name1, name2`（删除当前静态语义中的名字绑定）
  - `local a, b`（**PyCPP 扩展语法**，非标准 Python；强制名字绑定到当前函数局部作用域）

## 4) 函数能力

- 函数定义/调用（支持类型注解）
- 参数形态: 普通参数、`*args`、`**kwargs`、关键字实参
- `lambda`（表达式体，支持参数类型注解）
- 嵌套函数（基础闭包）
- `yield expr`（MVP: 语义降级为返回 `list`）
- `async def` / `await`（MVP: 顺序执行，无事件循环）

## 5) 类与对象

- 类定义、实例化、成员访问
- 单继承
- 构造函数映射（`__init__` → C++构造函数）
- 访问级别前缀映射（`__` → private、`_` → protected、无前缀 → public）
- 装饰器（已支持子集）:
  - `@staticmethod`
  - `@classmethod`
  - `@property`
  - `@x.setter`
  - 自定义装饰器（基础链式）

## 6) 容器与字符串

- 列表方法: `append`、`insert`、`extend`、`pop`、`remove`、`clear`、`index`、`count`、`reverse`、`sort`、`copy`
- 字典方法: `get`、`pop`、`update`
- 集合方法: `add`、`remove`、`union`、`update`
- 索引/切片:
  - 列表与字符串切片 `x[start:stop:step]`（支持负索引和步长）
  - 字典键索引 `d[key]`
- 推导式（基础形态）:
  - 列表推导式: `[expr for x in iterable]`
  - 字典推导式: `{k: v for x in iterable}`
- 字符串方法: `split`、`join`、`strip`

## 7) 内置函数（高频子集）

- `print(...)`
- `range(stop)` / `range(start, stop)` / `range(start, stop, step)`
- `enumerate(iterable)`
- `len(container)`
- `sum(iterable)`
- `min(iterable)` / `max(iterable)`
- `sorted(iterable)`
- `any(iterable)` / `all(iterable)`
- `abs(x)`
- `round(x[, ndigits])`
- `reversed(iterable)`
- `zip(list, list)`（当前以双列表迭代场景为主）
- `open(path[, mode])`（文本模式 `r/w/a/x/r+/w+/a+/x+` + 文件对象常用方法）

## 8) 标准库模块（项目实现子集）

- `json`（MVP）
  - `json.dumps(dict[str, scalar])`：scalar 支持 `str/int/float/bool`
  - `json.loads(str)`：支持 typed target 的子集
    - 默认返回 `dict[str, str]`
    - 若目标标注为 `dict[str, T]`，支持 `T = str/int/float/bool/list[str|int|float|bool]/Optional[...]`
    - `Optional` 内支持 `str/int/float/bool/list[str|int|float|bool]`
- `re`（MVP，PCRE2 后端）
  - 模块 API: `match/search/fullmatch/findall/finditer/split/sub/escape/purge/compile`
  - `Pattern` / `Match` / `RegexIterator` 子集方法
  - flags: `re.I/IGNORECASE`、`re.M/MULTILINE`、`re.S/DOTALL`、`re.X/VERBOSE`、`re.A/ASCII`、`re.U/UNICODE`
  - `Match.groups(default)` 与 `groupdict(default)` 在未匹配分组时返回 `default`（默认值为空串）
  - `Match.expand(template)` 支持 `\\`、`\1`、`\g<name|index>`
  - `re.sub` 支持 `\1` 与 `\g<name|index>` 替换
  - `re.split` 当前不注入捕获组分隔符
- `os`（子集）
  - `listdir([path])` / `list_dir([path])`
  - `makedirs(path[, exist_ok])`
  - `remove(path)`、`rename(src, dst)`
  - `stat(path)`、`environ`、`getcwd()`、`chdir(path)`
- `os.path`（子集）
  - `join(path1, ...)`、`dirname(path)`、`basename(path)`
  - `abspath(path)`、`normpath(path)`
  - `split(path)`、`splitext(path)`（返回 `list[str]`，长度为 2）
  - `exists(path)`、`isfile(path)`、`isdir(path)`
  - `realpath(path)`、`relpath(path[, start])`、`isabs(path)`

## 9) 关键字支持说明

- 已实现并有语义的关键字（核心）:
  - `def`、`if`、`elif`、`else`、`while`、`for`、`in`、`return`、`break`、`continue`、`pass`
  - `try`、`except`、`finally`、`raise`、`with`、`as`
  - `class`、`import`、`from`
  - `and`、`or`、`not`、`is`
  - `lambda`、`async`、`await`、`yield`
  - `global`、`nonlocal`、`del`
  - `True`、`False`、`None`
- 扩展关键字:
  - `local`（PyCPP 自定义扩展）
- 说明:
  - Python 关键字全集并未全部实现（如 `match/case` 未实现）
  - `assert` 已实现
  - `delattr` 等内建/语义仍按项目子集

## 10) 当前主要限制

- 不支持多继承
- `with` 仅单上下文（不支持 `with a, b:`）
- `finally` 中 `return` 仍有限制
- 生成器表达式 `(x for x in ...)` 未实现
- `async/await` 无并发调度器，仅顺序语义
- 标准库仅项目实现子集，不等同 CPython 全量标准库
- `del` 当前实现为静态语义删除名字绑定，不是 CPython 运行时对象模型的完整等价实现
- `threading` / `multiprocessing` 暂不支持
- 使用 `re.*` 的生成 C++ 代码在独立编译时需要链接 PCRE2（例如 `-lpcre2-8`）
- `re/json/os` 模块调用前需要显式 `import`
- 属性装饰器体系扩展（如 `@x.deleter`）暂不支持

## 11) 快速验证建议

```cmd
"D:\ProgramData\wkps\opensource\pycpp-compiler"
.\build\pycpp.exe check .\test\test_scope_directives_basic.py
.\build\pycpp.exe check .\test\test_operator_new_features.py
.\build\pycpp.exe check .\test\test_dict_pop_missing_runtime.py
```


