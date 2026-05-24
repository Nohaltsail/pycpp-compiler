import json


def load_float_lists() -> dict[str, Optional[list[float]]]:
    return json.loads('{"a":[3.0,4.5],"b":null}')


def load_bool_lists() -> dict[str, Optional[list[bool]]]:
    return json.loads('{"x":[true,false],"y":null}')


def main():
    a: dict[str, Optional[list[float]]] = load_float_lists()
    b: dict[str, Optional[list[bool]]] = load_bool_lists()
    print("ok")
