import re


def main():
    p = re.compile("(?P<word>[a-z]+)(?P<num>[0-9]+)?")
    m = p.search("ab")
    if m != None:
        g0: list[str] = m.groups()
        g1: list[str] = m.groups("-")
        print(g0[0])
        print(g0[1])
        print(g1[0])
        print(g1[1])
        print(m.expand("W=\\g<word>,N=\\g<num>,G1=\\1,G2=\\2,BS=\\\\"))
