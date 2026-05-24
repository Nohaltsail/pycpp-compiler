import re


def main():
    bad: bool = re.match("a", "abc", "0")
    print(bad)
