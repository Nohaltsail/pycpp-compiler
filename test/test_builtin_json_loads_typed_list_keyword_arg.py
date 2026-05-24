import json


def consume(values: dict[str, list[bool]]) -> void:
    pass


def main():
    consume(values=json.loads('{"flags":[true,false,true]}'))
    print("ok")
