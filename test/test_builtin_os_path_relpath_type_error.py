import os


def main():
    x: str = os.path.relpath("a", 1)
    print(x)
