def test_none_basic():
    x = None
    print(x)


def test_optional_type():
    name: Optional = None
    print(name)


def main():
    test_none_basic()
    test_optional_type()
