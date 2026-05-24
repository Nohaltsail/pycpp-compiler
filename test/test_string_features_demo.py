def test_string_slice():
    s = "Hello World"
    print("=== String Slice Tests ===")
    print(s[0::])
    print(s[6::])
    print(s[::2])
    print(s[0:5:2])


def test_list_slice():
    numbers = [1, 2, 3, 4, 5, 6, 7, 8, 9, 10]
    print("=== List Slice Tests ===")

    result = numbers[::2]
    for n in result:
        print(n)

    result2 = numbers[0:5:2]
    for n in result2:
        print(n)


def test_string_split():
    s = "a,b,c,d"
    print("=== String Split Test ===")

    parts = s.split(",")
    for part in parts:
        print(part)


def test_string_join():
    words = ["Hello", "World"]
    print("=== String Join Test ===")

    result = " ".join(words)
    print(result)


def test_string_strip():
    s = "  Hello World  "
    print("=== String Strip Test ===")

    clean = s.strip()
    print(clean)


def main():
    test_string_slice()
    test_list_slice()
    test_string_split()
    test_string_join()
    test_string_strip()
