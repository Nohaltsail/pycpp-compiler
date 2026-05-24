import json


def main():
    bad: dict[str, list] = json.loads('{"x":[1,2]}')
    print(bad)
