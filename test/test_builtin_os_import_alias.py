import os as o


def main():
    p: str = o.path.join("a", "b", "c.txt")
    parts: list[str] = o.path.split(p)
    print(parts[1])
    print(o.path.basename(o.getcwd()))
