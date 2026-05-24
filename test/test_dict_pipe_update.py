def main():
    left: dict[str, int] = {"a": 1, "b": 2}
    right: dict[str, int] = {"b": 20, "c": 3}

    merged = left | right
    print(merged["a"])
    print(merged["b"])
    print(merged["c"])

    left.update({"a": 10, "d": 4})
    print(left["a"])
    print(left["d"])
