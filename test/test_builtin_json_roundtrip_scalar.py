import json


def main():
    d: dict[str, int] = {"a": 1}
    s = json.dumps(d)
    back: dict[str, str] = json.loads(s)
    print(back["a"])
