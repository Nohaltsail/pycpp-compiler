def score(base: int, **extras: int) -> int:
    return base


def main():
    print(score(5, x=2, y=3))
    print(score(base=7, bonus=4))
