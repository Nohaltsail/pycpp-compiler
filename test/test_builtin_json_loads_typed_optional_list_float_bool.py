import json


def main():
    f: dict[str, Optional[list[float]]] = json.loads('{"a":[1.5,2.25],"b":null}')
    b: dict[str, Optional[list[bool]]] = json.loads('{"x":[true,false,true],"y":null}')
    print("ok")
