def test_range():
    # Test range(10) - single argument
    print("Range with single argument:")
    for i in range(10):
        print(i)


def test_range_with_start():
    # Test range(5, 10) - two arguments
    print("Range with start and end:")
    for i in range(5, 10):
        print(i)


def test_range_with_step():
    # Test range(0, 10, 2) - three arguments with step
    print("Range with step:")
    for i in range(0, 10, 2):
        print(i)


def test_range_calculated():
    # Test range with calculated values
    start = 2
    end = 8
    print("Range with calculated values:")
    for i in range(start, end):
        print(i)


def main():
    test_range()
    test_range_with_start()
    test_range_with_step()
    test_range_calculated()
