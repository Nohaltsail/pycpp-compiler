# PyCPP - Python to C++ 编译器

[![Build Status](https://img.shields.io/badge/build-passing-brightgreen)]()
[![Language](https://img.shields.io/badge/language-Python%20%7C%20C++-blue)]()
[![License](https://img.shields.io/badge/license-MIT-green)]()

一个功能完整的Python到C++源码编译器，支持原生Python语法和可选类型注解，将Python代码编译为高性能的C++代码。

---

## 目录

- [项目概述](#项目概述)
- [核心特性](#核心特性)
- [特性总览（最新版）](#特性总览最新版)
- [当前实现](#当前实现)
- [待实现](#待实现)
- [编译器架构](#编译器架构)
- [类型系统](#类型系统)
- [支持的特性](#支持的特性)
- [使用示例](#使用示例)
- [构建与运行](#构建与运行)
- [测试与特性覆盖](#测试与特性覆盖)
- [命令行工具](#命令行工具)
- [技术细节](#技术细节)

---

## 项目概述

PyCPP是一个学习实战性质的编译器项目，旨在探索如何将动态类型的Python代码转换为静态类型的C++代码。编译器实现了完整的编译流水线，包括词法分析、语法分析、语义分析和代码生成四个阶段。

### 设计理念

- **渐进式类型系统**: 支持无类型注解的原生Python语法，也支持显式类型注解
- **智能类型推断**: 能够从上下文自动推断变量和表达式的类型
- **语义保持**: 确保生成的C++代码与Python源代码语义一致
- **高性能输出**: 生成符合C++17标准的现代C++代码

## 特性总览（最新版）

- 当前版本支持矩阵（语言/运算符/关键字/内置函数/模块子集/限制）统一维护在 `FEATURES.md`
- `README.md` 保留项目介绍与使用说明，避免与特性清单重复维护导致偏差

---

## 当前实现

- 语言与类型：`int/float/bool/str/None`、`Optional[T]`、`list/tuple/set/dict`、静态类型推断
- 运算与表达式：算术/比较/逻辑/成员/身份运算（含 `//`、`**`、`in`、`is`、复合赋值、`dict|dict`、`set|set`）
- 控制流与语句：`if/elif/else`、`while`、`for-in`、`break/continue/pass`、`try/except/finally`、`with`、`raise`、`assert`
- 作用域语句：`global`、`nonlocal`、`del`，以及扩展语法 `local`
- 函数能力：类型注解、`lambda`、`*args/**kwargs`、关键字参数、嵌套函数、`yield`（MVP）、`async/await`（MVP）
- 类系统：类定义、实例化、单继承、访问级别前缀、`@staticmethod/@classmethod/@property/@x.setter`
- 容器与字符串：常用 list/dict/set 方法、索引/切片、字符串 `split/join/strip`、列表/字典推导式（基础形态）
- 内置函数：`print/range/enumerate/len/sum/min/max/sorted/any/all/abs/round/reversed/zip/open`
- 导入系统：`import`、`from ... import ...`、别名、`from ... import *`
- 模块子集：`json`、`re`（PCRE2 后端）、`os`、`os.path`
- 构建与输出：支持 CMake Release/Debug 构建，生成 C++17 代码

> 详细支持矩阵（含参数细节与边界）统一维护在 `FEATURES.md`。

## 待实现

- 多继承与接口体系
- 更完整的 Python 标准库支持（当前仅实现高频子集）
- 生成器表达式 `(x for x in ...)`
- 完整的 async 事件循环/并发调度（当前为顺序语义）
- `with a, b:` 多上下文形式
- 属性装饰器体系扩展（如 `@x.deleter`）
- 多文件/大型项目编译体验与工具链增强
- 更深层的代码生成优化、调试与性能分析工具

---

## 核心特性

###  双模式支持

编译器支持两种编程模式：

**原生Python模式**（无类型注解）：
```python
def fibonacci(n):
    if n <= 0:
        return 0
    if n == 1:
        return 1
    return fibonacci(n - 1) + fibonacci(n - 2)

def main():
    x = 10          # 自动推断为 int
    y = 3.14        # 自动推断为 float
    print(fibonacci(x))
```

**类型注解模式**：
```python
def fibonacci(n: int) -> int:
    if n <= 0:
        return 0
    return fibonacci(n - 1) + fibonacci(n - 2)

def main() -> void:
    x: int = 10
    y: float = 3.14
    print(fibonacci(x))
```

###  完整的语言特性

| 特性类别 | 支持内容 | 说明 |
|---------|---------|------|
| **基本类型** | `int`, `float`, `bool`, `str`, `void`, `None` | 基础数据类型，支持类型推断，新增None类型 |
| **可选类型** | `Optional`, `Optional[int]`, `Optional[str]`, `Optional[float]` | 泛型可选类型注解，支持类型参数，C++映射为std::optional<T> |
| **容器类型** | `list`, `tuple`, `set`, `dict` | 完整支持容器字面量和操作 |
| **推导式** | 列表推导式、字典推导式 | 支持基础形态：`[expr for x in iterable]`、`{k: v for x in iterable}` |
| **容器操作** | `list.append/insert/extend/pop/remove/clear/index/count/reverse/sort/copy`，`dict.get/pop/update`，`set.add/remove/union/update`，`dict|dict`，`set|set`，索引访问 | 容器方法调用和元素访问 |
| **字符串切片** | `s[start:stop:step]`, 负索引 | 完整Python切片语法 |
| **字符串方法** | `split`, `join`, `strip` | 字符串分割、连接、去空格 |
| **循环控制** | `range`, `enumerate`, `for-in`, `while` | 多种循环方式，支持range和enumerate |
| **控制流** | `if/elif/else`, `while`, `for-in` | 条件语句和循环语句 |
| **循环控制** | `break`, `continue`, `pass` | 循环控制语句 |
| **函数** | 定义、调用、参数、返回值、静态方法 | 支持类型注解可选 |
| **嵌套函数** | 函数体内 `def` | MVP：支持基础闭包（按引用捕获） |
| **可变参数** | `*args`, `**kwargs`, 关键字实参 | 基础形态，按静态类型检查 |
| **Lambda** | `lambda x: expr`, `lambda a:int, b:int: expr` | 基础形态，表达式体，支持关键字调用 |
| **Yield** | 函数内 `yield expr` | MVP：非惰性，降级为返回 `list` |
| **Async/Await** | `async def`、`await async_call(...)` | MVP：顺序执行，无调度器 |
| **高频内置函数** | `len`, `sum`, `min`, `max`, `sorted`, `any`, `all`, `abs`, `round`, `reversed`, `zip`, `open` | MVP：`len(list/str)`、`sum(list[int/float])`、`min/max(list|str)`、`sorted(list[int/float/str])`、`any/all(list[bool])`、`abs(int/float)`、`round(int/float[, ndigits])`、`reversed(list|str)`、`zip(list,list)`、`open(path[, mode])`（文本模式 `r/w/a/r+/w+/a+`，支持 `read([size])`、`readline([size])`、`readlines()`、`write(str)`、`writelines(list[str])`、`flush()`、`seek(offset[, whence])`、`tell()`、`close()`） |
| **正则（MVP）** | `re.match`, `re.search`, `re.fullmatch`, `re.findall`, `re.finditer`, `re.split`, `re.sub`, `re.escape`, `re.purge`, `re.compile` | 使用 PCRE2（8-bit）后端；支持 `Pattern`、`Match` 与 `RegexIterator` 对象；`re.sub` 支持 `\1` 与 `\g<name|index>` 替换 |
| **JSON（MVP）** | `json.dumps(dict[str, scalar])`, `json.loads(str)` | `scalar` 当前支持 `str/int/float/bool`；`loads` 支持解析 `str/int/float/bool/null`，默认返回 `dict[str,str]`，当目标显式标注为 `dict[str, T]` 时支持 `T = str/int/float/bool/list[str|int|float|bool]/Optional[...]`（`Optional` 内支持 `str/int/float/bool/list[str|int|float|bool]`）并执行对应类型转换 |
| **类和对象** | 类定义、属性、方法、对象创建、成员访问、继承、访问控制 | 完整面向对象编程 |
| **异常处理** | `try-except`, `try-finally`, `try-except-finally`, `with`, `raise` | 基础错误处理与资源管理 |
| **导入系统** | `import`, `from-import`, `from-import *`, 别名 | 模块导入功能 |
| **运算符** | 算术、比较、逻辑、一元运算 | 完整运算符支持 |
| **类型推断** | 字面量、表达式、函数调用 | 智能类型推断 |
| **None类型** | `None` 字面量、可选类型、None比较 | 支持空值和可选类型 |

---

## 编译器架构

PyCPP采用经典的编译器四阶段架构：

### 1. 词法分析器 (Lexer)

**位置**: `lexer.cpp`, `lexer.h`

**功能**:
- 将源代码字符串转换为Token序列
- 支持Python缩进语法（INDENT/DEDENT）
- 处理注释和空白字符
- 支持字符串转义字符

**Token类型**:
- 字面量: `INT_LITERAL`, `FLOAT_LITERAL`, `STRING_LITERAL`, `BOOL_LITERAL`, `NONE_LITERAL`
- 关键字: `DEF`, `IF`, `ELSE`, `ELIF`, `WHILE`, `FOR`, `IN`, `RETURN`, `PRINT`, `IMPORT`, `FROM`, `AS`
- 类型关键字: `TYPE_INT`, `TYPE_FLOAT`, `TYPE_BOOL`, `TYPE_STRING`, `TYPE_VOID`, `TYPE_LIST`, `TYPE_TUPLE`, `TYPE_SET`, `TYPE_DICT`, `TYPE_OPTIONAL`
- 运算符: `PLUS`, `MINUS`, `STAR`, `SLASH`, `PERCENT`, `EQ`, `NE`, `LT`, `GT`, `LE`, `GE`, `AND`, `OR`, `NOT`
- 分隔符: `LPAREN`, `RPAREN`, `LBRACKET`, `RBRACKET`, `LBRACE`, `RBRACE`, `COLON`, `COMMA`, `DOT`, `ARROW`
- 结构: `NEWLINE`, `INDENT`, `DEDENT`, `END`

**示例输出**:
```
输入: def main(): print(42)
输出: DEF IDENTIFIER(main) LPAREN RPAREN COLON NEWLINE INDENT PRINT LPAREN INT_LITERAL(42) RPAREN DEDENT END
```

### 2. 语法分析器 (Parser)

**位置**: `parser.cpp`, `parser.h`

**功能**:
- 将Token序列转换为抽象语法树(AST)
- 递归下降解析器实现
- 支持Python语法的所有结构

**AST节点类型**:

**表达式节点**:
- `IntLiteral`, `FloatLiteral`, `BoolLiteral`, `StringLiteral` - 字面量
- `VariableExpr` - 变量引用
- `BinaryOpExpr` - 二元运算
- `UnaryOpExpr` - 一元运算
- `CallExpr` - 函数调用
- `ListLiteral`, `TupleLiteral`, `SetLiteral`, `DictLiteral` - 容器字面量
- `IndexExpr` - 索引访问
- `MethodCallExpr` - 方法调用

**语句节点**:
- `BlockStmt` - 语句块
- `VarDeclStmt` - 变量声明
- `AssignStmt` - 赋值语句
- `IfStmt` - 条件语句
- `WhileStmt` - while循环
- `ForLoopStmt` - for循环
- `ReturnStmt` - 返回语句
- `PrintStmt` - 打印语句
- `ExprStmt` - 表达式语句

**顶层节点**:
- `FunctionDef` - 函数定义
- `ImportDecl` - 导入声明
- `Program` - 程序根节点

**解析优先级** (从低到高):
```
or          (逻辑或)
and         (逻辑与)
== !=       (相等性比较)
< > <= >=   (关系比较)
+ -         (加减)
* / %       (乘除模)
not -       (一元运算)
primary     (字面量、变量、调用)
```

### 3.语义分析器 (SemanticAnalyzer)

**位置**: `semantic.cpp`, `semantic.h`

**功能**:
- 类型检查和类型推断
- 作用域管理
- 符号表构建
- 语义错误检测

**分析流程**:
1. **第一遍扫描**: 注册所有函数签名到全局作用域
2. **第二遍扫描**: 分析每个函数体
   - 进入函数作用域
   - 注册参数符号
   - 分析语句和表达式
   - 类型检查和推断
   - 退出函数作用域
3. **验证**: 检查是否存在main函数

**类型推断规则**:
- **字面量推断**: `42` → `int`, `3.14` → `float`, `true` → `bool`, `"hello"` → `str`
- **表达式推断**: 根据运算符和操作数类型推断结果类型
- **函数调用推断**: 根据函数返回类型推断
- **容器推断**: 根据元素类型推断容器类型

**语义检查**:
- 变量重复声明检查
- 未定义变量使用检查
- 类型匹配检查
- 函数参数数量和类型检查
- 条件表达式布尔类型检查
- 循环迭代器类型检查

### 4.代码生成器 (CodeGenerator)

**位置**: `codegen.cpp`, `codegen.h`

**功能**:
- 将AST转换为C++源代码
- 管理变量声明和作用域
- 类型映射到C++ STL类型

**C++类型映射表**:

| Python类型 | C++类型 |
|-----------|---------|
| `int` | `int` |
| `float` | `float` |
| `bool` | `bool` |
| `str` | `std::string` |
| `void` | `void` |
| `None` | `std::nullopt` (值) / `auto` (类型) |
| `Optional` | `std::optional<int>` |
| `list[T]` | `std::vector<T>` |
| `tuple[T1, T2, ...]` | `std::tuple<T1, T2, ...>` |
| `set[T]` | `std::unordered_set<T>` |
| `dict[K, V]` | `std::map<K, V>` |

**运算符映射**:

| Python运算符 | C++运算符 |
|-------------|----------|
| `and` | `&&` |
| `or` | `||` |
| `not` | `!` |
| `==`, `!=`, `<`, `>`, `<=`, `>=` | 保持不变 |

**方法映射**:

| Python方法 | C++方法 |
|-----------|---------|
| `list.append(x)` | `vector.push_back(x)` |
| `list.insert(i, x)` | `vector.insert(i, x)` |
| `dict.get(k)` | `map.find(k)` (生成查找代码) |

**生成代码结构**:
```cpp
#include <iostream>
#include <string>
#include <vector>
#include <tuple>
#include <unordered_set>
#include <map>

// 函数声明
int fibonacci(int n);
void main();

// 函数实现
int fibonacci(int n) {
    if (n <= 0) {
        return 0;
    }
    ...
}
```

---

## 类型系统

### 基本类型

PyCPP支持6种基本数据类型：

```python
x: int = 42          # 整数
y: float = 3.14      # 浮点数
flag: bool = True    # 布尔值
name: str = "Alice"  # 字符串
nothing = None       # None空值
# void 仅用于函数返回类型
```

**类型推断示例**:
```python
x = 42        # 推断为 int
y = 3.14      # 推断为 float
flag = True   # 推断为 bool
name = "Alice" # 推断为 str
z = None      # 推断为 None类型
```

### 可选类型 (Optional)

PyCPP支持泛型可选类型注解，允许变量存储特定类型的值或None：

#### 泛型Optional类型

```python
# 泛型Optional类型：指定内部类型
x: Optional[int] = None
y: Optional[str] = "Hello"
z: Optional[float] = 3.14

# 生成的C++代码
// std::optional<int> x = std::nullopt;
// std::optional<std::string> y = "Hello";
// std::optional<float> z = 3.140000;
```

**泛型Optional类型特性**:
- **类型安全**: `Optional[int]` 只能接受 `int` 或 `None`，不能接受 `str`
- **类型推导**: 泛型参数自动推断并传递到C++类型系统
- **C++映射**: `Optional[T]` → `std::optional<T>`
- **语义分析**: 完整的类型兼容性检查，确保类型安全

#### 基础Optional类型

```python
# 基础Optional类型：不带类型参数
name: Optional = None
age: Optional = 25

# 生成的C++代码
// std::optional<int> name = std::nullopt;
// std::optional<int> age = 25;
```

**Optional值检查**:
```python
# ✅ 允许：Optional类型接受None值
result: Optional[int] = None

# ✅ 允许：Optional类型接受内部类型值
value: Optional[int] = 42

# ✅ 允许：None可与任意类型比较
if x == None:
    print("x is None")

if result != None:
    print("result has a value")

# ✅ 允许：Optional值比较
if y != None:
    print("y has a value")
    print(y)  # 自动调用 optional_to_string 处理打印
```

**类型兼容性规则**:
- `Optional[int]` 可以接受 `int` 或 `None`
- `Optional[str]` 可以接受 `str` 或 `None`
- `Optional[float]` 可以接受 `float` 或 `None`
- 类型不匹配会在语义分析阶段报错

**Optional打印支持**:
- 自动使用 `optional_to_string` 辅助函数
- 有值时打印该值，为空时打印 "None"
- 支持所有基本类型的Optional值打印

### 容器类型

#### List (列表)

```python
numbers = [1, 2, 3, 4, 5]       # list[int]
numbers.append(6)               # 添加元素
numbers.insert(0, 0)            # 在索引0插入0
print(numbers[0])               # 索引访问
```

**生成C++代码**:
```cpp
std::vector<int> numbers = {1, 2, 3, 4, 5};
numbers.push_back(6);
numbers.insert(numbers.begin() + 0, 0);
std::cout << numbers[0] << std::endl;
```

#### Tuple (元组)

```python
coords = (10, 20, 30)           # tuple[int, int, int]
print(coords)
```

**生成C++代码**:
```cpp
std::tuple<int, int, int> coords = std::make_tuple(10, 20, 30);
std::cout << coords << std::endl;
```

#### Set (集合)

```python
unique_ids = {1, 2, 3, 4, 5}    # set[int]
print(unique_ids)
```

**生成C++代码**:
```cpp
std::unordered_set<int> unique_ids = {1, 2, 3, 4, 5};
std::cout << unique_ids << std::endl;
```

#### Dict (字典)

```python
person = {"name": "Alice", "age": 30}  # dict[str, int]
print(person["name"])
print(person["age"])
```

**生成C++代码**:
```cpp
std::map<std::string, int> person = {{std::string("name"), 30}};
std::cout << person[std::string("name")] << std::endl;
std::cout << person[std::string("age")] << std::endl;
```

### 类型兼容性

PyCPP的类型系统遵循以下规则：

**算术运算**:
```python
int + int → int
int + float → float
float + float → float
```

**比较运算**:
```python
所有比较运算 → bool
```

**逻辑运算**:
```python
bool and bool → bool
bool or bool → bool
not bool → bool
```

---

## 支持的特性

### ✅ 完整支持

#### 控制流

**if/elif/else**:
```python
def classify(n):
    if n < 0:
        print("negative")
    elif n == 0:
        print("zero")
    else:
        print("positive")
```

**while循环**:
```python
def countdown():
    i = 10
    while i > 0:
        print(i)
        i = i - 1
```

**for-in循环**:
```python
def sum_list():
    numbers = [1, 2, 3, 4, 5]
    for num in numbers:
        print(num)
```

#### 函数

**基本函数**:
```python
def add(a: int, b: int) -> int:
    return a + b
```

**无类型注解函数**:
```python
def multiply(a, b):      # 参数和返回值自动推断
    return a * b
```

**混合类型注解**:
```python
def process(data: list, index):  # 部分参数有注解
    return data[index]
```

**Lambda（基础形态）**:
```python
def main():
    square = lambda x: x * x
    add = lambda a:int, b:int: a + b
    print(square(6))
    print(add(b=2, a=5))
```

#### 导入系统

PyCPP支持三种导入方式：

**简单导入**:
```python
import math_module

def main():
    result = math_module_add(3, 4)   # 使用模块名_函数名的方式
    print(result)
```

**from-import**:
```python
from math_module import add, multiply

def main():
    result = add(1, 2)
    print(result)
```

**from-import with alias**:
```python
from math_module import add as sum_func

def main():
    result = sum_func(5, 6)
    print(result)
```

**from-import ***:
```python
from math_module import *

def main():
    # 导入模块的所有函数
    result = add(1, 2)
    product = multiply(3, 4)
```

#### 运算符

**算术运算符**:
```python
a = 10 + 5    # 加法
b = 10 - 5    # 减法
c = 10 * 5    # 乘法
d = 10 / 5    # 除法
e = 10 % 3    # 模运算
```

**比较运算符**:
```python
a == b        # 等于
a != b        # 不等于
a < b         # 小于
a > b         # 大于
a <= b        # 小于等于
a >= b        # 大于等于
```

**逻辑运算符**:
```python
a and b       # 逻辑与
a or b        # 逻辑或
not a         # 逻辑非
```

**一元运算符**:
```python
-x            # 负号
not x         # 逻辑非
```

#### 方法调用

**List方法**:
```python
numbers = [1, 2, 3]
numbers.append(4)       # 添加到末尾
numbers.insert(0, 0)    # 在指定位置插入
```

**Dict方法**:
```python
person = {"name": "Alice"}
value = person.get("name")      # 获取值
value = person.get("age", 0)    # 获取值（带默认值）
```

**字符串方法**:
```python
s = "a,b,c,d"
parts = s.split(",")    # 分割字符串
for part in parts:
    print(part)

words = ["Hello", "World"]
result = " ".join(words)  # 连接字符串
print(result)             # 输出: Hello World

s = "  Hello World  "
clean = s.strip()        # 去除首尾空格
print(clean)             # 输出: Hello World
```

**字符串切片**:
```python
s = "Hello World"

# 完整切片语法: s[start:stop:step]
print(s[0::])      # Hello World  (从索引0到末尾)
print(s[6:])       # World        (从索引6到末尾)
print(s[::2])      # HloWrd       (从开头到末尾，步长2)
print(s[0:5:2])    # Hlo          (从0到5，步长2)
print(s[::-1])     # dlroW olleH  (反转字符串)

# 列表切片也支持相同语法
numbers = [1, 2, 3, 4, 5, 6, 7, 8, 9, 10]
result = numbers[::2]  # [1, 3, 5, 7, 9]
```

#### 索引访问

```python
numbers = [1, 2, 3, 4, 5]
print(numbers[0])       # 列表索引

person = {"name": "Alice", "age": 30}
print(person["name"])   # 字典键访问
```

---

## 使用示例

### 示例 1: Fibonacci数列

**Python源码** (`test/native_python.py`):
```python
def fibonacci(n):
    if n <= 0:
        return 0
    if n == 1:
        return 1
    return fibonacci(n - 1) + fibonacci(n - 2)

def main():
    i = 0
    while i < 10:
        print(fibonacci(i))
        i = i + 1
```

**生成的C++代码**:
```cpp
#include <iostream>
#include <string>

int fibonacci(int n);
int main();

int fibonacci(int n) {
    if ((n <= 0)) {
        return 0;
    }
    if ((n == 1)) {
        return 1;
    }
    return (fibonacci((n - 1)) + fibonacci((n - 2)));
}

int main() {
    int i = 0;
    while ((i < 10)) {
        std::cout << fibonacci(i) << std::endl;
        i = (i + 1);
    }
    return 0;
}
```

**生成的C++代码**:
```cpp
#include <iostream>
#include <string>
#include <optional>

void test_none_literal();
void test_optional_type();
void main();

void test_none_literal() {
    auto x = std::nullopt;
    std::cout << "None" << std::endl;
}

void test_optional_type() {
    std::optional<int> name = std::nullopt;
    std::cout << name << std::endl;
}

int main() {
    test_none_literal();
    test_optional_type();
    return 0;
}
```

### 示例 2: 容器类型

**Python源码** (`test/containers.py`):
```python
def test_containers():
    numbers = [1, 2, 3, 4, 5]
    print(numbers[0])
    numbers.append(6)
    
    coords = (10, 20, 30)
    print(coords)
    
    unique_ids = {1, 2, 3, 4, 5}
    print(unique_ids)
    
    person = {"name": "Alice", "age": 30}
    print(person["name"])

def main():
    test_containers()
```

### 示例 3: 导入系统

**Python源码** (`test/import_main.py`):
```python
import math_module

def main() -> void:
    result: int = add(3, 4)
    print("3 + 4 =")
    print(result)
    
    product: int = multiply(5, 6)
    print("5 * 6 =")
    print(product)
```

**导入的模块** (`test/math_module.py`):
```python
def add(a: int, b: int) -> int:
    return a + b

def multiply(a: int, b: int) -> int:
    return a * b
```

### 示例 4: 类和对象

**Python源码**:
```python
class Person:
    name: str
    age: int

    def __init__(self, name, age):
        self.name = name
        self.age = age

    def greet(self):
        print(self.name)

    def introduce(self):
        print(self.age)

def main():
    p = Person("Alice", 30)
    p.greet()
    p.introduce()
```

**生成的C++代码**:
```cpp
#include <iostream>
#include <string>

class Person {
public:
    std::string name;
    int age;

    Person(std::string name, int age) {
        this->name = name;
        this->age = age;
    }

    void greet() {
        std::cout << name << std::endl;
    }

    void introduce() {
        std::cout << age << std::endl;
    }
};

int main() {
    Person p = Person(std::string("Alice"), 30);
    p.greet();
    p.introduce();
    return 0;
}
```

**说明**: Python 中的 `__init__` 方法被编译为 C++ 的构造函数，方法名与类名相同，不包含返回类型和 `self` 参数。

### 示例 5: 类继承

**Python源码**:
```python
class Animal:
    name: str
    age: int

class Dog(Animal):
    breed: str

    def __init__(self, name, age, breed):
        self.name = name
        self.age = age
        self.breed = breed

def main():
    dog = Dog("Buddy", 5, "Golden Retriever")
    print(dog.breed)
```

**生成的C++代码**:
```cpp
#include <iostream>
#include <string>

class Animal {
public:
    std::string name;
    int age;
};

class Dog : public Animal {
public:
    std::string breed;

    Dog(std::string name, int age, std::string breed) {
        this->name = name;
        this->age = age;
        this->breed = breed;
    }
};

int main() {
    Dog dog = Dog(std::string("Buddy"), 5, std::string("Golden Retriever"));
    std::cout << dog.breed << std::endl;
    return 0;
}
```

**说明**: 继承类中的 `__init__` 方法同样被编译为构造函数，需要初始化父类和子类的属性。

### 示例 6: 静态方法

**Python源码**:
```python
class MathHelper:
    static def add(a: int, b: int) -> int:
        return a + b

    static def multiply(a: int, b: int) -> int:
        return a * b

def main():
    result1 = MathHelper.add(10, 20)
    print(result1)
    
    result2 = MathHelper.multiply(5, 6)
    print(result2)
```

**生成的C++代码**:
```cpp
#include <iostream>

class MathHelper {
public:
    static int add(int a, int b) {
        return (a + b);
    }

    static int multiply(int a, int b) {
        return (a * b);
    }
};

int main() {
    int result1 = MathHelper::add(10, 20);
    std::cout << result1 << std::endl;
    
    int result2 = MathHelper::multiply(5, 6);
    std::cout << result2 << std::endl;
    return 0;
}
```

### 示例 7: 访问控制

**Python源码**:
```python
class BankAccount:
    __owner: str          # private
    _balance: int         # protected
    account_number: int   # public

    def __init__(self, owner, account_number):
        self.__owner = owner
        self._balance = 0
        self.account_number = account_number

def main():
    account = BankAccount("Alice", 12345)
    print(account.account_number)
```

**生成的C++代码**:
```cpp
#include <iostream>
#include <string>

class BankAccount {
private:
    std::string __owner;
protected:
    int _balance;
public:
    int account_number;

    BankAccount(std::string owner, int account_number) {
        this->__owner = owner;
        this->_balance = 0;
        this->account_number = account_number;
    }
};

int main() {
    BankAccount account = BankAccount(std::string("Alice"), 12345);
    std::cout << account.account_number << std::endl;
    return 0;
}
```

**说明**: `__init__` 方法被编译为构造函数 `BankAccount()`，放置在 public 部分的最前面。

### 示例 9: 异常处理

**Python源码**:
```python
def divide(a, b):
    try:
        result = a / b
        print(result)
    except Exception as e:
        print("Error:")

def main():
    divide(10, 0)
```

**生成的C++代码**:
```cpp
#include <iostream>
#include <string>
#include <stdexcept>

void divide(int a, int b);
int main();

void divide(int a, int b) {
    try {
        int result = (a / b);
        std::cout << result << std::endl;
    } catch (const std::exception& e) {
        std::cout << "Error:" << std::endl;
    }
}

int main() {
    divide(10, 0);
    return 0;
}
```

### 示例 10: Range循环

**Python源码**:
```python
def test_range():
    # range(stop) - 从0到stop
    for i in range(10):
        print(i)

def test_range_with_start():
    # range(start, stop) - 从start到stop
    for i in range(5, 10):
        print(i)

def test_range_with_step():
    # range(start, stop, step) - 带步长
    for i in range(0, 10, 2):
        print(i)

def main():
    test_range()
    test_range_with_start()
    test_range_with_step()
```

**生成的C++代码**:
```cpp
void test_range() {
    for (int i = 0; i < 10; ++i) {
        std::cout << i << std::endl;
    }
}

void test_range_with_start() {
    for (int i = 5; i < 10; ++i) {
        std::cout << i << std::endl;
    }
}

void test_range_with_step() {
    for (int i = 0; i < 10; i += 2) {
        std::cout << i << std::endl;
    }
}
```

### 示例 11: Enumerate循环

**Python源码**:
```python
def test_enumerate():
    numbers = [10, 20, 30, 40, 50]
    for index, value in enumerate(numbers):
        print(index)
        print(value)

def test_enumerate_operations():
    items = [5, 10, 15, 20]
    for i, v in enumerate(items):
        result = i * v
        print(result)

def main():
    test_enumerate()
    test_enumerate_operations()
```

**生成的C++代码**:
```cpp
void test_enumerate() {
    std::vector<int> numbers = {10, 20, 30, 40, 50};
    for (size_t index = 0; index < numbers.size(); ++index) {
        auto value = numbers[index];
        std::cout << index << std::endl;
        std::cout << value << std::endl;
    }
}

void test_enumerate_operations() {
    std::vector<int> items = {5, 10, 15, 20};
    for (size_t i = 0; i < items.size(); ++i) {
        auto v = items[i];
        int result = (i * v);
        std::cout << result << std::endl;
    }
}
```

### 示例 12: 容器操作

**Python源码**:
```python
def test_list_operations():
    numbers = [1, 2, 3]
    numbers.append(4)       # 添加元素
    numbers.insert(0, 0)    # 插入元素
    print(numbers[0])       # 索引访问

def test_dict_operations():
    person = {"name": "Alice", "age": 30}
    print(person["name"])   # 键访问
    value = person.get("age", 0)  # get方法

def main():
    test_list_operations()
    test_dict_operations()
```

**生成的C++代码**:
```cpp
void test_list_operations() {
    std::vector<int> numbers = {1, 2, 3};
    numbers.push_back(4);   // append → push_back
    numbers.insert(numbers.begin() + 0, 0);  // insert
    std::cout << numbers[0] << std::endl;
}

void test_dict_operations() {
    std::map<std::string, int> person = {{std::string("name"), 30}};
    std::cout << person[std::string("name")] << std::endl;
    int value = person.count(std::string("age")) ? person[std::string("age")] : 0;
}
```

### 示例 13: Break 和 Continue

**Python源码**:
```python
def test_break():
    for i in range(10):
        if i == 5:
            break
        print(i)

def test_continue():
    for i in range(10):
        if i % 2 == 0:
            continue
        print(i)

def main():
    test_break()
    test_continue()
```

**生成的C++代码**:
```cpp
void test_break() {
    for (int i = 0; i < 10; ++i) {
        if ((i == 5)) {
            break;
        }
        std::cout << i << std::endl;
    }
}

void test_continue() {
    for (int i = 0; i < 10; ++i) {
        if (((i % 2) == 0)) {
            continue;
        }
        std::cout << i << std::endl;
    }
}

int main() {
    test_break();
    test_continue();
    return 0;
}
```

### 示例 14: 字符串切片和字符串方法

**Python源码**:
```python
def test_string_slice():
    s = "Hello World"
    print(s[0::])       # 从0开始到末尾
    print(s[6:])        # 从6开始到末尾
    print(s[::2])       # 步长2
    print(s[0:5:2])     # 从0到5，步长2
    print(s[::-1])      # 反转字符串

def test_list_slice():
    numbers = [1, 2, 3, 4, 5, 6, 7, 8, 9, 10]
    result = numbers[::2]  # 每隔一个
    for n in result:
        print(n)

def test_string_methods():
    s = "a,b,c,d"
    parts = s.split(",")    # 分割
    for part in parts:
        print(part)

    words = ["Hello", "World"]
    result = " ".join(words)  # 连接
    print(result)

    s = "  Hello World  "
    clean = s.strip()        # 去空格
    print(clean)

def main():
    test_string_slice()
    test_list_slice()
    test_string_methods()
```

**生成的C++代码**:
```cpp
void test_string_slice() {
    std::string s = "Hello World";
    std::cout << slice_string(s, 0, 2147483647, 1) << std::endl;
    std::cout << slice_string(s, 6, 2147483647, 1) << std::endl;
    std::cout << slice_string(s, 0, 2147483647, 2) << std::endl;
    std::cout << slice_string(s, 0, 5, 2) << std::endl;
    std::cout << slice_string(s, 0, 2147483647, -1) << std::endl;
}

void test_list_slice() {
    std::vector<int> numbers = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    std::vector<int> result = slice_vector(numbers, 0, 2147483647, 2);
    for (auto n : result) {
        std::cout << n << std::endl;
    }
}

void test_string_methods() {
    std::string s = "a,b,c,d";
    std::vector<std::string> parts = split(s, ",");
    for (auto part : parts) {
        std::cout << part << std::endl;
    }

    std::vector<std::string> words = {"Hello", "World"};
    std::string result = join(" ", words);
    std::cout << result << std::endl;

    std::string s = "  Hello World  ";
    std::string clean = strip(s);
    std::cout << clean << std::endl;
}

int main() {
    test_string_slice();
    test_list_slice();
    test_string_methods();
    return 0;
}
```

### 示例 15: 可选类型和None类型

**Python源码**:
```python
def test_none_literal():
    x = None
    print("x is None")

def test_optional_none():
    name: Optional = None
    print("name is None")

def test_optional_with_value():
    result: Optional = 42
    if result != None:
        print(result)

def main():
    test_none_literal()
    test_optional_none()
    test_optional_with_value()
```

**生成的C++代码**:
```cpp
#include <iostream>
#include <string>
#include <optional>

void test_none_literal();
void test_optional_type();
void test_optional_with_value();
void main();

void test_none_literal() {
    auto x = std::nullopt;
    std::cout << "x is None" << std::endl;
}

void test_optional_type() {
    std::optional<int> name = std::nullopt;
    std::cout << "name is None" << std::endl;
}

void test_optional_with_value() {
    std::optional<int> result = 42;
    if ((result != std::nullopt)) {
        std::cout << result << std::endl;
    }
}

int main() {
    test_none_literal();
    test_optional_type();
    test_optional_with_value();
    return 0;
}
```

**说明**:
- `None` 字面量被编译为 `std::nullopt`
- `Optional` 类型被编译为 `std::optional<int>`
- None值打印时会输出字符串 `"None"`
- Optional类型可以进行None比较检查

### 示例 16: 泛型Optional类型

**Python源码** (`test/test_optional_generic.py`):
```python
def test_optional_int():
    x: Optional[int] = None
    if x == None:
        print("x is None")

    y: Optional[int] = 42
    if y != None:
        print(y)


def test_optional_str():
    name: Optional[str] = None
    if name == None:
        print("name is None")

    greeting: Optional[str] = "Hello"
    if greeting != None:
        print(greeting)


def test_optional_float():
    val: Optional[float] = None
    if val == None:
        print("val is None")

    pi: Optional[float] = 3.14
    if pi != None:
        print(pi)


def main():
    test_optional_int()
    test_optional_str()
    test_optional_float()
```

**生成的C++代码**:
```cpp
#include <iostream>
#include <string>
#include <optional>

template<typename T>
std::string optional_to_string(const std::optional<T>& opt) {
    if (opt.has_value()) {
        std::ostringstream oss;
        oss << opt.value();
        return oss.str();
    }
    return "None";
}

void test_optional_int();
void test_optional_str();
void test_optional_float();
int main();


void test_optional_int() {
    std::optional<int> x = std::nullopt;
    if ((x == std::nullopt)) {
        std::cout << "x is None" << std::endl;
    }
    std::optional<int> y = 42;
    if ((y != std::nullopt)) {
        std::cout << optional_to_string(y) << std::endl;
    }
}

void test_optional_str() {
    std::optional<std::string> name = std::nullopt;
    if ((name == std::nullopt)) {
        std::cout << "name is None" << std::endl;
    }
    std::optional<std::string> greeting = "Hello";
    if ((greeting != std::nullopt)) {
        std::cout << optional_to_string(greeting) << std::endl;
    }
}

void test_optional_float() {
    std::optional<float> val = std::nullopt;
    if ((val == std::nullopt)) {
        std::cout << "val is None" << std::endl;
    }
    std::optional<float> pi = 3.140000;
    if ((pi != std::nullopt)) {
        std::cout << optional_to_string(pi) << std::endl;
    }
}

int main() {
    test_optional_int();
    test_optional_str();
    test_optional_float();
    return 0;
}
```

**说明**:
- `Optional[int]` → `std::optional<int>`：类型安全的泛型Optional
- `Optional[str]` → `std::optional<std::string>`：支持字符串的Optional
- `Optional[float]` → `std::optional<float>`：支持浮点数的Optional
- `optional_to_string` 辅助函数：自动处理Optional值的打印
- 有值时打印该值，为空时打印 "None"

---

## 构建与运行

### 编译器构建

**使用g++编译**:
```bash
g++ -std=c++17 -O2 -o pycpp.exe main.cpp lexer.cpp parser.cpp semantic.cpp codegen.cpp
```

**使用CMake构建** (推荐):
```bash
# Release构建（默认，最高优化）
mkdir build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build .

# Debug构建（调试用）
mkdir build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Debug
cmake --build .
```

**编译优化选项**:
- **Release模式**: `-O3 -DNDEBUG`（最高优化级别，推荐生产环境）
- **Debug模式**: `-g -O0`（调试信息，无优化，适合开发调试）
- **额外警告**: `-Wall -Wextra -Wpedantic`（全面的编译警告）
- **默认构建类型**: Release（如未指定则自动使用Release）

**Windows批处理**:
```bash
build.bat
```

### 编译Python文件

**生成C++代码到stdout**:
```bash
./pycpp.exe compile test/native_python.py
```

**生成C++代码到文件**:
```bash
./pycpp.exe build test/native_python.py -o output.cpp
```

**编译并执行**:
```bash
# 生成C++代码
./pycpp.exe build test/native_python.py -o output.cpp

# 编译C++代码（建议使用优化选项）
g++ -std=c++17 -O3 -o program.exe output.cpp

# 执行
./program.exe
```

若脚本使用 `re.*`，编译生成的 C++ 时需要链接 PCRE2（示例）：

```bash
g++ -std=c++17 -O3 -o program.exe output.cpp -lpcre2-8
```

---

## 测试与特性覆盖

`test/` 目录包含按语言能力划分的用例，可用于回归验证“词法/语法/语义/代码生成”链路。

### 特性与测试文件映射

- 基础语法与控制流：`test_for.py`、`test_elif.py`、`test_pass.py`、`test_not.py`
- 容器与切片：`all_containers.py`、`test_list_slice.py`、`test_string_slice.py`
- 推导式：`test_list_comprehension.py`、`test_dict_comprehension.py`、`test_simple_comp.py`
- 导入系统：`test_import_simple.py`、`test_from_import.py`、`test_import_alias.py`
- 类与继承/访问控制：`test_class_features.py`、`test_inheritance.py`、`test_access_levels.py`
- 类构造关键字参数：`test_ctor_kwargs_basic.py`、`test_ctor_kwargs_mixed.py`
- Optional/None：`test_none_basic.py`、`test_optional.py`、`test_optional_generic.py`
- 范围与枚举：`test_range.py`、`test_enumerate.py`、`enumerate_simple.py`
- Lambda：`test_lambda_basic.py`、`test_lambda_multi_args.py`、`test_lambda_typed_params.py`、`test_lambda_container_typed_params.py`
- Yield：`test_yield_basic.py`、`test_yield_in_loop.py`、`test_yield_assignment_iter.py`
- 嵌套函数/闭包：`test_nested_function_basic.py`、`test_nested_function_closure.py`
- Async/Await：`test_async_basic.py`、`test_async_await_chain.py`
- 高频内置函数：`test_builtin_len.py`、`test_builtin_sum.py`、`test_builtin_min_max.py`、`test_builtin_sorted.py`、`test_builtin_any_all.py`、`test_builtin_abs_round.py`、`test_builtin_round_ndigits.py`、`test_builtin_reversed.py`、`test_builtin_zip.py`、`test_builtin_open_basic.py`
- JSON：`test_builtin_json_basic.py`、`test_builtin_json_dumps_scalar_types.py`、`test_builtin_json_loads_scalar_values.py`
- 正则表达式：`test_builtin_re_basic.py`、`test_builtin_re_compile_match_object.py`
- OS模块：`test_builtin_os_filesystem_methods.py`、`test_builtin_os_path_relpath_type_error.py`
- Path模块：`test_builtin_path_methods.py`

### 快速测试（代表性）

```powershell
Set-Location "D:\ProgramData\wkps\opensource\pycpp-compiler"
.\build\pycpp.exe check .\test\test_for.py
.\build\pycpp.exe check .\test\all_containers.py
.\build\pycpp.exe check .\test\test_list_comprehension.py
.\build\pycpp.exe check .\test\test_dict_comprehension.py
.\build\pycpp.exe check .\test\test_import_simple.py
.\build\pycpp.exe check .\test\test_optional_generic.py
.\build\pycpp.exe check .\test\test_lambda_basic.py
.\build\pycpp.exe check .\test\test_lambda_typed_params.py
.\build\pycpp.exe check .\test\test_yield_basic.py
.\build\pycpp.exe check .\test\test_nested_function_basic.py
.\build\pycpp.exe check .\test\test_ctor_kwargs_basic.py
.\build\pycpp.exe check .\test\test_async_await_chain.py
.\build\pycpp.exe check .\test\test_builtin_len.py
.\build\pycpp.exe check .\test\test_builtin_round_ndigits.py
.\build\pycpp.exe check .\test\test_builtin_zip.py
.\build\pycpp.exe check .\test\test_builtin_open_basic.py
.\build\pycpp.exe check .\test\test_builtin_json_basic.py
.\build\pycpp.exe check .\test\test_builtin_json_dumps_scalar_types.py
.\build\pycpp.exe check .\test\test_builtin_json_loads_scalar_values.py
.\build\pycpp.exe check .\test\test_builtin_re_basic.py
.\build\pycpp.exe check .\test\test_builtin_os_filesystem_methods.py
.\build\pycpp.exe check .\test\test_builtin_path_methods.py
```

### 全量语义检查（批量）

```powershell
Set-Location "D:\ProgramData\wkps\opensource\pycpp-compiler"
$compiler = if (Test-Path ".\build\pycpp.exe") { ".\build\pycpp.exe" } else { ".\pycpp.exe" }
$files = Get-ChildItem ".\test" -Filter "*.py" | Sort-Object Name
$ok = 0
$fail = 0
foreach ($f in $files) {
    & $compiler check $f.FullName *> $null
    if ($LASTEXITCODE -eq 0) { $ok++ } else { $fail++ }
}
"TOTAL=$($files.Count); PASS=$ok; FAIL=$fail"
```

### 当前基线（2026-05-22）

在当前仓库快照上执行上述全量检查，统计为：`TOTAL=61`，`PASS=41`，`FAIL=20`。这表示测试集已覆盖主要能力，但仍有一部分用例在当前实现下未通过。

> 说明：`test_error.py` 这类文件可能是“预期报错”用例，建议在持续集成中区分“应通过”和“应失败”两类集合。

---

## 命令行工具

PyCPP提供多种命令用于不同阶段的输出：

### `lex` - 词法分析
```bash
./pycpp.exe lex test/native_python.py
```

输出Token序列：
```
DEF IDENTIFIER(fibonacci) LPAREN IDENTIFIER(n) RPAREN COLON NEWLINE INDENT ...
```

### `parse` - 语法分析
```bash
./pycpp.exe parse test/native_python.py
```

输出：
```
Parsed 4 function(s)
  Function: fibonacci -> int
  Function: greet -> void
  Function: circle_area -> float
  Function: main -> void
```

### `check` - 语义检查
```bash
./pycpp.exe check test/native_python.py
```

输出：
```
Semantic analysis passed!
```

### `compile` - 编译到stdout
```bash
./pycpp.exe compile test/native_python.py
```

输出完整的C++代码到控制台。

### `build` - 编译到文件
```bash
./pycpp.exe build test/native_python.py -o output.cpp
```

输出：
```
Successfully generated output.cpp
```

---

## 当前限制

### 暂不支持

1. **动态类型**: 所有变量类型在声明后固定，不支持运行时类型改变
   ```python
   x = 10       # 类型确定为 int
   x = "hello"  # ❌ 错误：类型不匹配
   ```

2. **类和对象限制**:
   - ✅ 已支持基础类定义（属性、方法）
   - ✅ 已支持对象创建和成员访问
   - ✅ 已支持类构造关键字参数（基础形态，如 `User(name="a", age=1)`）
   - ✅ 已支持类继承 (`class Child(Parent):`)
   - ✅ 已支持静态方法 (`static def method():`)
   - ✅ 已支持访问控制（通过属性名前缀）
     - `__attr` (双下划线) → private
     - `_attr` (单下划线) → protected
     - `attr` (无前缀) → public
   - ❌ 不支持多继承
   - ✅ 已支持类方法 (`@classmethod`)（仅类内）
   - ✅ 已支持 `@staticmethod`（仅类内）
   - ✅ 已支持自定义装饰器（基础形态）：将装饰器函数按链式方式应用到被装饰函数返回值
   - ✅ 已支持 `@property`（基础形态）
   - ✅ 已支持 `@x.setter`（基础形态）
   - ❌ 不支持属性装饰器族其余能力（如 `@x.deleter`）
   ```python
   class Person:  # ✅ 支持
       def __init__(self, name):
           self.name = name

       def greet(self):
           print(self.name)
   
   class Student(Person):  # ✅ 支持继承
       grade: int
   
   class MathHelper:  # ✅ 支持静态方法
       static def add(a: int, b: int) -> int:
           return a + b
   ```

3. **异常处理**: ✅ 已支持基础 `try-except` / `try-finally` / `try-except-finally` / `with` / `raise`
   ```python
   try:          # ✅ 支持
       risky_operation()
   except Exception as e:  # ✅ 支持
       print(e)

   with Resource() as r:  # ✅ 支持单上下文
       print(r)
   ```
   - `with` 当前要求对象实现 `__enter__(self)` 与 `__exit__(self)`
   - `finally` 中暂不支持 `return`

4. **嵌套函数**: ✅ 已支持函数内定义函数（基础形态）
   - 支持基础闭包访问外层变量
   - 暂不支持在嵌套函数上使用装饰器

5. **高级数据结构**: 
   - 列表推导式: `[x for x in range(10)]` ✅（基础形态）
   - 字典推导式: `{k: v for x in iterable}` ✅（基础形态）
   - 生成器函数 `yield expr` ✅（MVP：非惰性，返回 `list`）
   - 生成器表达式: `(x for x in ...)` ❌

6. **标准库函数**: 当前仅支持小范围高频内置：`print`、`range`、`enumerate`、`len`、`sum`、`min`、`max`、`sorted`、`any`、`all`、`abs`、`round`、`reversed`、`zip`、`open`
   - `open(path[, mode])`：当前支持文本模式 `r/w/a/x/r+/w+/a+/x+`，并兼容关键字参数 `mode=`、`encoding=`（当前为文本实现，`encoding` 参数接受但不做编码转换）
   - 文件对象方法：`read([size])`、`readline([size])`、`readlines()`、`write(str)`、`writelines(list[str])`、`flush()`、`seek(offset[, whence])`、`tell()`、`close()`
   - `json`：当前支持 `json.dumps(dict[str, str|int|float|bool])` 与 `json.loads(str)`（可解析 `str/int/float/bool/null`；默认 `dict[str,str]`，若目标标注为 `dict[str,T]`，支持 `T = str/int/float/bool/list[str|int|float|bool]/Optional[...]`，其中 `Optional` 内支持 `str/int/float/bool/list[str|int|float|bool]`）
   - `re`：当前支持 `re.match(pattern, string[, pos[, endpos[, flags]]])`、`re.search(pattern, string[, pos[, endpos[, flags]]])`、`re.fullmatch(pattern, string[, pos[, endpos[, flags]]])`、`re.findall(pattern, string[, pos[, endpos[, flags]]])`、`re.finditer(pattern, string[, pos[, endpos[, flags]]])`（返回 `RegexIterator`）、`re.split(pattern, string[, maxsplit[, flags]])`、`re.sub(pattern, repl, string[, count[, flags]])`（支持 `\1` 与 `\g<name|index>`）、`re.escape(string)`、`re.purge()`、`re.compile(pattern[, flags])`
   - `os`：当前支持 `listdir([path])` / `list_dir([path])`、`makedirs(path[, exist_ok])`、`remove(path)`、`rename(src, dst)`、`stat(path)`、`environ`、`getcwd()`、`chdir(path)`
   - `os.path`：当前支持 `join(path1, ...)`、`dirname(path)`、`basename(path)`、`abspath(path)`、`normpath(path)`、`split(path)`、`splitext(path)`、`exists(path)`、`isfile(path)`、`isdir(path)`、`realpath(path)`、`relpath(path[, start])`、`isabs(path)`（其中 `split/splitext` 返回 `list[str]`，长度为 2）
   - `re` flags 常量：`re.I/IGNORECASE`、`re.M/MULTILINE`、`re.S/DOTALL`、`re.X/VERBOSE`、`re.A/ASCII`、`re.U/UNICODE`
   - `Pattern`：当前支持 `match/search/fullmatch(string[, pos[, endpos]])`、`findall/finditer(string[, pos[, endpos]])`、`split(string[, maxsplit])`、`sub(repl, string[, count])`
   - `Match`（简化）：当前支持 `group([index|name])`、`groups([default])`、`groupdict([default])`、`expand(template)`、`start([index|name])`、`end([index|name])`、`span([index|name])`，并支持与 `None` 比较判断是否匹配
   - `file`：当前支持 `read([size])`、`readline([size])`、`readlines()`、`write(str)`、`writelines(list[str])`、`flush()`、`seek(offset[, whence])`、`tell()`、`truncate([size])`、`readable()`、`writable()`、`seekable()`、`close()`
a   - `re/json/os` 使用前必须显式 `import re` / `import json` / `import os`
   - `threading` / `multiprocessing`：暂不支持
   - `RegexIterator` 当前通过 `has_next()` / `next()` 访问元素；`next()` 返回 `Match`（耗尽时返回未匹配 `Match`）
   - `re.split` 当前不注入捕获组分隔符；`re.sub` 当前重点支持 `\\` 与 `\1`/`\2`… 形式的数字分组替换
   - `Match.groups(default)` 与 `groupdict(default)` 在未匹配分组时都返回 `default`（默认值为空串）；`Match.expand(template)` 支持 `\\`、`\1`、`\g<name|index>`

7. **模块系统限制**:
   - 导入必须使用模块名（如`import module`）
   - 不支持Python标准库模块导入
   - 导入的模块必须与主文件在同一目录或指定相对路径

8. **控制流限制**:
    - ✅ 已支持`break`和`continue`
    - ✅ 已支持`pass`语句

9. **类型系统限制**:
    - ✅ 已支持None类型
    - ✅ 已支持Optional可选类型
     - ✅ 已支持泛型Optional类型参数（如 `Optional[int]`）
    - ✅ 支持None与任意类型的相等性比较
    - `**kwargs` 的值类型当前建议显式注解（如 `**kwargs: int`）
    - 类构造关键字参数当前按 `__init__` 形参做静态绑定检查（缺失/重复/未知参数会报错）
    - `lambda` 支持表达式体、`name:type` 参数注解（包含 `list[int]` 等容器注解）和变量关键字调用；未注解参数按 `int` 推断
    - `lambda` 关键字调用时，参数名必须与定义一致（如 `add(a=1, b=2)`）
    - `async/await` 当前为 MVP：`await` 仅允许出现在 `async def` 内，且仅支持 `await async_function_call(...)`
    - `async/await` 代码生成按顺序执行，不包含事件循环或并发调度
    - `zip` 当前为 MVP：仅支持 `zip(list, list)` 且主要用于 `for a, b in zip(...)` 迭代

---

## 文档说明

- `README.md` 聚焦项目说明、架构、构建与使用。
- 具体能力清单统一维护请看 `FEATURES.md`。
- 原生Python语法的使用说明请看 `README_NATIVE_PYTHON.md`。
---

**最后更新**: 2026年5月24日