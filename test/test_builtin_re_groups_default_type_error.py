import re


def main():
    p = re.compile("(a+)")
    m = p.search("aaa")
    if m != None:
        x = m.groups(1)
        print(x)
