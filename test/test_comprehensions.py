# 测试列表推导式和字典推导式


def test_list_comprehension_basic():
    # 基本列表推导式：[x for x in list]
    numbers = [1, 2, 3, 4, 5]
    result = [x for x in numbers]
    for r in result:
        print(r)


def test_list_comprehension_with_operation():
    # 带运算的列表推导式
    numbers = [1, 2, 3, 4, 5]
    squares = [x * x for x in numbers]
    for s in squares:
        print(s)


def test_list_comprehension_with_range():
    # 使用 range 的列表推导式
    result = [i for i in range(10)]
    for r in result:
        print(r)


def test_dict_comprehension_basic():
    # 基本字典推导式
    numbers = [1, 2, 3, 4, 5]
    squares = {x: x * x for x in numbers}
    for key in squares:
        print(key)
        print(squares[key])


def test_dict_comprehension_with_range():
    # 使用 range 的字典推导式
    squares = {i: i * i for i in range(5)}
    for key in squares:
        print(key)
        print(squares[key])


def test_dict_comprehension_string_keys():
    # 字符串键的字典推导式
    names = ["Alice", "Bob", "Charlie"]
    name_lengths = {name: len(name) for name in names}
    for name in names:
        print(name)
        print(name_lengths[name])


def main():
    test_list_comprehension_basic()
    test_list_comprehension_with_operation()
    test_list_comprehension_with_range()
    test_dict_comprehension_basic()
    test_dict_comprehension_with_range()
    test_dict_comprehension_string_keys()
