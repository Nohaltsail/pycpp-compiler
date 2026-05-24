import os


def main():
    x: list[str] = os.path.splitext("a.txt", "extra")
    print(x)
