import re


def main():
    escaped: str = re.escape("a+b.c?")
    re.purge()
    print(escaped)
