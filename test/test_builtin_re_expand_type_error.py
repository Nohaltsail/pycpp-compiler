import re


def main():
    p = re.compile("(a+)")
    m = p.search("aaa")
    if m != None:
        x = m.expand(True)
        print(x)
