import re


def main():
    p = re.compile("(?P<word>[a-z]+)(?P<num>[0-9]+)?")
    m = p.search("xxabyy")
    if m != None:
        print(m.group("word"))
        print(m.start("word"))
        print(m.end("word"))
        d: dict[str, str] = m.groupdict("-")
        print(d["word"])
        print(d["num"])

    changed: str = re.sub("(?P<a>[a-z]+)-(?P<b>[a-z]+)", "\\g<b>/\\g<a>", "ab-cd")
    print(changed)
