import json


def main():
    bad: dict[str, Optional[list]] = json.loads('{"x":1}')
    print(bad)
