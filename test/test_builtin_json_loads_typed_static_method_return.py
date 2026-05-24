import json


class JsonUtil:
    @staticmethod
    def parse_nums() -> dict[str, int]:
        return json.loads('{"n":7}')

    @classmethod
    def parse_flags(cls) -> dict[str, bool]:
        return json.loads('{"ok": true}')


def main():
    nums: dict[str, int] = JsonUtil.parse_nums()
    flags: dict[str, bool] = JsonUtil.parse_flags()
    print(nums["n"])
    print(flags["ok"])
