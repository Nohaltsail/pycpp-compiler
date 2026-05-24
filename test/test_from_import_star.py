from test_module import *


def main() -> void:
    result: int = add(3, 4)
    print("3 + 4 =")
    print(result)

    product: int = multiply(5, 6)
    print("5 * 6 =")
    print(product)

    diff: int = subtract(10, 3)
    print("10 - 3 =")
    print(diff)
