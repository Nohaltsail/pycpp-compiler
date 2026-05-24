import re


def main():
    p = re.compile("[0-9]+")
    vals: list[str] = p.findall("a12b34c")
    it = p.finditer("a12b34c")
    parts: list[str] = p.split("a12b34c", 1)
    changed: str = p.sub("#", "a12b34c", 1)
    count: int = 0
    while it.has_next():
        m = it.next()
        if m != None:
            count = count + 1
    if len(vals) == 2 and count == 2:
        print(parts[0])
        print(parts[1])
        print(changed)
