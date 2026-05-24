class Resource:
    value: int

    def __init__(self):
        self.value = 1

    def __enter__(self) -> int:
        print("enter")
        return 7

    def __exit__(self) -> void:
        print("exit")


def main():
    with Resource() as value:
        print(value)
