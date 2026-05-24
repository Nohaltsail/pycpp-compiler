import test_module


def main() -> void:
    result: int = test_module_add(3, 4)
    print("3 + 4 =")
    print(result)

    product: int = test_module_multiply(5, 6)
    print("5 * 6 =")
    print(product)
