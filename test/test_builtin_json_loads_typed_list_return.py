import json


def parse_names() -> dict[str, list[str]]:
    return json.loads('{"names":["ada","bob"]}')


def consume(values: dict[str, list[str]]) -> void:
    pass


def main():
    data: dict[str, list[str]] = parse_names()
    consume(values=parse_names())
    print("ok")
