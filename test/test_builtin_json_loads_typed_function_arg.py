import json


def consume(values: dict[str, float]) -> void:
    print(values["pi"])


def main():
    consume(json.loads('{"pi":3.5,"e":2.0}'))
