import os


def main():
    p: str = os.path.join("a", "b", "c.txt")
    print(os.path.basename(p))
    print(os.path.dirname(p))

    q: str = os.path.join("x", "y", "z")
    print(os.path.basename(os.path.normpath(q)))

    abs_test: str = os.path.abspath("test")
    print(os.path.basename(abs_test))

    parts: list[str] = os.path.split("a/b/c.txt")
    print(parts[0])
    print(parts[1])

    ext_parts: list[str] = os.path.splitext("main.tar.gz")
    print(ext_parts[0])
    print(ext_parts[1])
