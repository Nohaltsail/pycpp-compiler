import json


def main():
    bad: dict[int, int] = json.loads('{"x":1}')
    print(bad)
