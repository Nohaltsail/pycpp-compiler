import json


def main():
    a: dict[str, Optional[str]] = json.loads('{"x":"hi","n":null}')
    b: dict[str, Optional[float]] = json.loads('{"pi":3.5,"n":null}')
    c: dict[str, Optional[bool]] = json.loads('{"ok":true,"n":null}')
    print("ok")
