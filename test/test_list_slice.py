def test_list_slice():
    numbers = [1, 2, 3, 4, 5, 6, 7, 8, 9, 10]

    result = numbers[0::]
    for n in result:
        print(n)

    result2 = numbers[::2]
    for n in result2:
        print(n)

    result3 = numbers[0:5:2]
    for n in result3:
        print(n)


def main():
    test_list_slice()
