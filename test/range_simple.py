def test_range():
    for i in range(10):
        print(i)


def test_range_with_start():
    for i in range(5, 10):
        print(i)


def test_range_with_step():
    for i in range(0, 10, 2):
        print(i)


def main():
    test_range()
    test_range_with_start()
    test_range_with_step()
