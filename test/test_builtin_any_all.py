def main():
    flags1: list[bool] = [True, False, True]
    flags2: list[bool] = [True, True]

    print(any(flags1))
    print(all(flags1))
    print(all(flags2))
