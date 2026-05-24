def test_simple_slice():
    s = "Hello World"
    print(s[0])
    print(s[6])


def test_full_slice_syntax():
    s = "Hello World"
    print(s[0::])
    print(s[::2])
    print(s[0:5:2])


def main():
    test_simple_slice()
    test_full_slice_syntax()
