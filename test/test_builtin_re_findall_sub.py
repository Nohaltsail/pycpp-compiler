import re


def main():
    words: list[str] = re.findall("[a-z]+", "ab12cd34")
    changed: str = re.sub("[0-9]+", "#", "ab12cd34")
    if len(words) == 2:
        print(changed)
