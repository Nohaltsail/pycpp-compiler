import json


def bad() -> dict[int, int]:
    return json.loads('{"a":1}')


def main():
    print(1)
