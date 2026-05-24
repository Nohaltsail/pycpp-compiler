import json


def main():
    bad: dict[str, Optional] = json.loads('{"a":1,"b":null}')
    print(bad)
