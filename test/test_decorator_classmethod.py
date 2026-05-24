class Counter:
    @classmethod
    def next(cls, x: int) -> int:
        return x + 1


def main():
    print(Counter.next(4))
