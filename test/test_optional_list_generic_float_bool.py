def take_float_list(v: Optional[list[float]]) -> void:
    if v != None:
        print("float")


def make_float_list() -> Optional[list[float]]:
    return [1.5, 2.5]


def take_bool_list(v: Optional[list[bool]]) -> void:
    if v != None:
        print("bool")


def make_bool_list() -> Optional[list[bool]]:
    return [True, False]


def main():
    a: Optional[list[float]] = [3.5, 4.5]
    b: Optional[list[float]] = None
    c: Optional[list[bool]] = [True, False]
    d: Optional[list[bool]] = None

    take_float_list(a)
    take_float_list(make_float_list())
    take_bool_list(c)
    take_bool_list(make_bool_list())

    if b == None:
        print("none_float")
    if d == None:
        print("none_bool")
