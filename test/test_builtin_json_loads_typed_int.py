import json


def main():
    data: dict[str, int] = json.loads('{"a":1,"b":2}')
    print(data["a"])
    print(data["b"])
