def test_basic_dict_comprehension():
    squares = {x: x * x for x in range(5)}
    for key in squares:
        print(key)


def test_complex_dict_comprehension():
    mapping = {x: x + 10 for x in range(3)}
    for key in mapping:
        print(key)


def main():
    test_basic_dict_comprehension()
    test_complex_dict_comprehension()
