class Resource:
    value: int

    def __init__(self):
        self.value = 1

    def __enter__(self) -> int:
        print("enter")
        return 11

    def __exit__(self) -> void:
        print("exit")


def use() -> int:
    with Resource() as value:
        return value


def main():
    print(use())
