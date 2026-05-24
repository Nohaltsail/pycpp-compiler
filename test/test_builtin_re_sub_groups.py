import re


def main():
    changed: str = re.sub("(ab)(cd)", "\\2-\\1", "xxabcdyyabcd")
    print(changed)
