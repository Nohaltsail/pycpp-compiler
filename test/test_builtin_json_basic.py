import json


def main():
    data: dict[str, str] = {"name": "alice", "age": "20"}
    text: str = json.dumps(data)
    print(text)

    parsed: dict[str, str] = json.loads('{"x":"1","y":"2"}')
    print(parsed["x"])
