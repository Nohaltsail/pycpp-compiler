import json


def main():
    bad: dict[str, list[list[int]]] = json.loads('{"x":[[1],[2]]}')
    print(bad)
