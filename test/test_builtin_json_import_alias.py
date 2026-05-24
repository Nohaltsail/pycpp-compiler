import json as j


def main():
    s: str = j.dumps({"name": "alice", "age": "20"})
    d: dict[str, str] = j.loads(s)
    print(d["name"])
