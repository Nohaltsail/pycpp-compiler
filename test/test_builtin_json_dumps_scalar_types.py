import json


def main():
    a: dict[str, int] = {"n": 7}
    b: dict[str, float] = {"pi": 3.5}
    c: dict[str, bool] = {"ok": True}
    d: dict[str, str] = {"s": "x"}

    print(json.dumps(a))
    print(json.dumps(b))
    print(json.dumps(c))
    print(json.dumps(d))
