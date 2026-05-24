from test_module import add as my_add, multiply as my_multiply


def main() -> void:
    result: int = my_add(3, 4)
    print("3 + 4 =")
    print(result)

    product: int = my_multiply(5, 6)
    print("5 * 6 =")
    print(product)
