import json


def main():
    ints: dict[str, Optional[list[int]]] = json.loads('{"a":[1,2],"b":null}')
    names: dict[str, Optional[list[str]]] = json.loads(
        '{"team":["ada","bob"],"other":null}'
    )
    print("ok")
