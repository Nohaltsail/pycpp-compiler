import re


def main():
    a = re.search("cd", "xxcdyy", 2, 6)
    b = re.search("yy", "xxcdyy", 0, 4)
    vals: list[str] = re.findall("[a-z]+", "11ab22cd33", 2, 8)
    changed: str = re.sub("[0-9]+", "#", "ab12cd34", 1)
    parts: list[str] = re.split("[0-9]+", "ab12cd34ef", 1)
    if a != None and b == None and len(vals) == 2:
        print(changed)
        print(parts[0])
        print(parts[1])
