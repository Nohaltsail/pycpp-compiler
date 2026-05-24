import json


class JsonUtil:
    @staticmethod
    def parse_ints() -> dict[str, list[int]]:
        return json.loads('{"nums":[1,2,3]}')

    @classmethod
    def parse_flags(cls) -> dict[str, list[bool]]:
        return json.loads('{"flags":[true,false]}')


def main():
    ints: dict[str, list[int]] = JsonUtil.parse_ints()
    flags: dict[str, list[bool]] = JsonUtil.parse_flags()
    print("ok")
