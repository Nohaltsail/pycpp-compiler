import re


def main():
    m = re.search("abc", "xxAbCyy", 0, -1, re.IGNORECASE)
    changed: str = re.sub("ab", "X", "xxAbyy", 0, re.IGNORECASE)
    vals: list[str] = re.findall("ab", "abAB", 0, -1, re.IGNORECASE)
    if m != None and len(vals) == 2:
        print(changed)
