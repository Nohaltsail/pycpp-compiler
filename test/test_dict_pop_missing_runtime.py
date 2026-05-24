def main():
    scores: dict[str, int] = {"a": 1}
    try:
        scores.pop("missing")
        print("bad")
    except Exception as e:
        print("ok")
