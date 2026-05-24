def accept(opt: Optional[list[int]]) -> void:
    if opt != None:
        print("has")


def make() -> Optional[list[int]]:
    return [1, 2, 3]


def main():
    a: Optional[list[int]] = [7, 8]
    b: Optional[list[int]] = None
    accept(a)
    accept(make())
    if b == None:
        print("none")
