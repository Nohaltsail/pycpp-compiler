import json


def main():
    data: dict[str, str] = json.loads('{"n": 7, "pi": 3.5, "ok": true, "none": null}')
    print(data["n"])
    print(data["pi"])
    print(data["ok"])
    print(data["none"])
