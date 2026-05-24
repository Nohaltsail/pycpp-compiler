import re


def main():
    ok = re.search("x+", "abcxx")
    if ok != None:
        print("ok")
