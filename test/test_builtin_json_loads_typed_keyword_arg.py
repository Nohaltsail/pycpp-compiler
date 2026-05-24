import json


def consume(values: dict[str, bool]) -> void:
    print(values["ok"])


def main():
    consume(values=json.loads('{"ok": true, "ready": false}'))
