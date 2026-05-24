import re


def main():
    bad: bool = re.search(1, "abc")
    print(bad)
