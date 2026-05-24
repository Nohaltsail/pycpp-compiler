def outer(base: int) -> int:
    def add(v: int) -> int:
        return base + v

    return add(3)


def main():
    print(outer(7))
