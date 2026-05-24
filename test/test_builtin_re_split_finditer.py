import re


def main():
    parts: list[str] = re.split("[0-9]+", "ab12cd34")
    it = re.finditer("[a-z]+", "ab12cd34")
    print(parts[0])
    print(parts[1])
    print(parts[2])
    while it.has_next():
        m = it.next()
        print(m.group())
