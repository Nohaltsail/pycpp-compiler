import re


def main():
    bad: str = re.escape("a", "b")
    print(bad)
