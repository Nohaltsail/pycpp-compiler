def main():
    scores: dict[str, int] = {"a": 1}
    scores.pop("a", "bad")
