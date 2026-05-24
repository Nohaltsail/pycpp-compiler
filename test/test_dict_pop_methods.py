def main():
    scores: dict[str, int] = {"a": 1, "b": 2}
    print(scores.pop("a"))
    print(scores.pop("missing", 99))
    print(scores["b"])
