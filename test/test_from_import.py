from test_module import add, multiply


def main() -> void:
    result: int = add(3, 4)
    print("3 + 4 =")
    print(result)

    product: int = multiply(5, 6)
    print("5 * 6 =")
    print(product)
