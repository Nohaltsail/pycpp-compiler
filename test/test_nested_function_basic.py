def outer(x: int) -> int:
    def add_one(y: int) -> int:
        return y + 1

    return add_one(x)


def main():
    print(outer(4))
