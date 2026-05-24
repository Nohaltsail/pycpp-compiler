def test_basic_comprehension():
    numbers = [x for x in range(10)]
    for n in numbers:
        print(n)


def test_expression_comprehension():
    squares = [x * x for x in range(5)]
    for sq in squares:
        print(sq)


def test_nested_expression():
    doubles = [x * 2 for x in range(3)]
    for d in doubles:
        print(d)


def main():
    test_basic_comprehension()
    test_expression_comprehension()
    test_nested_expression()
