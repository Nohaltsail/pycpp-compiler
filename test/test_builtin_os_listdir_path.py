import os


def main():
    names: list[str] = os.listdir("test")
    print(len(names) > 0)

    names2: list[str] = os.list_dir("test")
    print(len(names2) > 0)
