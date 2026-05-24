import re


def main():
    p = re.compile("a+")
    m = p.match(1)
    print(m)
