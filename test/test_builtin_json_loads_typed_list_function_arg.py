import json


def consume(values: dict[str, list[float]]) -> void:
    pass


def main():
    consume(json.loads('{"scores":[1.5,2.25,3.75]}'))
    print("ok")
