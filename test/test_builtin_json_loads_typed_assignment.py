import json


def main():
    data: dict[str, int] = {"seed": 0}
    data = json.loads('{"a":1,"b":2}')
    print(data["a"])
    print(data["b"])
