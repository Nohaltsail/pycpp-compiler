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


def test_while_break():
    i = 0
    while i < 10:
        if i == 5:
            break
        print(i)
        i = i + 1


def test_while_continue():
    i = 0
    while i < 10:
        i = i + 1
        if i % 2 == 0:
            continue
        print(i)


def main():
    test_break()
    test_continue()
    test_while_break()
    test_while_continue()
