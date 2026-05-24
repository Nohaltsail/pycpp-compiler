def test_optional_int():
    x: Optional[int] = None
    if x == None:
        print("x is None")

    y: Optional[int] = 42
    if y != None:
        print(y)


def test_optional_str():
    name: Optional[str] = None
    if name == None:
        print("name is None")

    greeting: Optional[str] = "Hello"
    if greeting != None:
        print(greeting)


def test_optional_float():
    val: Optional[float] = None
    if val == None:
        print("val is None")

    pi: Optional[float] = 3.14
    if pi != None:
        print(pi)


def main():
    test_optional_int()
    test_optional_str()
    test_optional_float()
