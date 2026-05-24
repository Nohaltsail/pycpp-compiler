import re


def main():
    p = re.compile("([a-z]+)([0-9]+)")
    m = p.search("xxab12yy")
    if m != None:
        print(m.group())
        print(m.group(1))
        print(m.group(2))
        gs: list[str] = m.groups()
        print(gs[0])
        print(gs[1])
        print(m.start())
        print(m.end())
        print(m.start(1))
        print(m.end(1))

    n = p.fullmatch("ab")
    if n == None:
        print("none")
