def test_enumerate():
    # Test enumerate with list
    numbers = [10, 20, 30, 40, 50]
    print("Enumerate with list:")
    for index, value in enumerate(numbers):
        print(index)
        print(value)


def test_enumerate_operations():
    # Test enumerate with operations on index and value
    items = [5, 10, 15, 20]
    print("Enumerate with operations:")
    for i, v in enumerate(items):
        result = i * v
        print(result)


def main():
    test_enumerate()
    test_enumerate_operations()
