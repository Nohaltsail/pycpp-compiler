def test_none_literal():
    x = None
    if x == None:
        print("x is None")


def test_optional_declaration():
    name: Optional = None
    if name == None:
        print("name is None")


def test_optional_with_value():
    result: Optional = 42
    if result != None:
        print(result)


def main():
    test_none_literal()
    test_optional_declaration()
    test_optional_with_value()
