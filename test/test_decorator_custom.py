def times2(x: int) -> int:
    return x * 2


def add_one(x: int) -> int:
    return x + 1


@add_one
@times2
def base() -> int:
    return 3


def main():
    print(base())
