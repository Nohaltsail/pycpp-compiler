import re


def main():
    p = re.compile("abc", re.I)
    m = p.search("xxAbCyy")
    if m != None:
        print(m.group())
