import re


def main():
    bad: str = re.sub("[0-9]+", "#", "ab12", "1")
    print(bad)
