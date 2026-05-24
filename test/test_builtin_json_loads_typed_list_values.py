import json


def main():
    ints: dict[str, list[int]] = json.loads('{"a":[1,2],"b":[3]}')
    names: dict[str, list[str]] = json.loads('{"team":["ada","bob"]}')
    print("ok")
