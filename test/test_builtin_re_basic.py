import re


def main():
    a = re.match("^abc", "abcdef")
    b = re.search("cd", "abcdef")
    c = re.fullmatch("[0-9]+", "12345")
    d = re.fullmatch("[0-9]+", "12a45")
    if a != None and b != None and c != None and d == None:
        print("ok")
