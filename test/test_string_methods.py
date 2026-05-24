def test_string_slice():
    s = "Hello World"
    print(s[0])
    print(s[6])


def test_string_split():
    s = "a,b,c,d"
    parts = s.split(",")
    for part in parts:
        print(part)


def test_string_join():
    parts = ["Hello", "World"]
    result = " ".join(parts)
    print(result)


def test_string_strip():
    s = "  Hello World  "
    print(s.strip())


def main():
    test_string_slice()
    test_string_split()
    test_string_join()
    test_string_strip()
