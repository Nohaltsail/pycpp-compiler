def test_none_assignment():
    x = None
    print("x is None")


def test_optional_none():
    name: Optional = None
    print("name is None")


def main():
    test_none_assignment()
    test_optional_none()
