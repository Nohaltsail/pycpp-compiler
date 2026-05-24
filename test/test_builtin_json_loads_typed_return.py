import json


def parse_ints() -> dict[str, int]:
    return json.loads('{"a":1,"b":2}')


def consume(values: dict[str, int]) -> void:
    print(values["a"])


def main():
    data: dict[str, int] = parse_ints()
    print(data["b"])
    consume(values=parse_ints())
