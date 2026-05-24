import re as r


def main():
    m = r.search("a+", "caaab")
    if m != None:
        print(m.group())
