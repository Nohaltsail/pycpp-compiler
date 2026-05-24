import json


def main():
    data: dict[str, Optional[int]] = json.loads('{"a":1,"b":null}')
    print("ok")
