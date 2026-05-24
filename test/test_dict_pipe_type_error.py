def main():
    left: dict[str, int] = {"a": 1}
    right: set[int] = {1, 2}
    merged = left | right
    print(merged)
