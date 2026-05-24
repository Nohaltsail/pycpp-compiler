def mixed(a: int, b: int, *rest: int, **extra: int) -> int:
    total = a + b
    for x in rest:
        total = total + x
    return total


def main():
    print(mixed(1, 2, 3, z=4))
