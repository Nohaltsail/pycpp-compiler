import json


def main():
    flags: dict[str, bool] = json.loads('{"ok": true, "ready": false}')
    nums: dict[str, float] = json.loads('{"pi": 3.5, "e": 2.0}')
    print(flags["ok"])
    print(nums["pi"])
