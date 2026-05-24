class Resource:
    value: int

    def __init__(self):
        self.value = 1

    def __enter__(self) -> int:
        print("enter")
        return 3

    def __exit__(self) -> void:
        print("exit")


def main():
    try:
        with Resource() as value:
            print(value)
            raise "boom"
    except Exception as err:
        print("caught")
