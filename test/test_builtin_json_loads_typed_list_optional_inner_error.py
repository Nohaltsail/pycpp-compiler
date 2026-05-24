import json


def main():
    bad: dict[str, list[Optional[int]]] = json.loads('{"x":[1,2]}')
    print(bad)
