import re


def main():
    bad: list[str] = re.finditer(1, "abc")
    print(bad)
