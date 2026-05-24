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
