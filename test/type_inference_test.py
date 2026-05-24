def main():
    # Case 1: Direct initialization with literals - WORKS
    numbers = [1, 2, 3]
    print(numbers[0])

    # Case 2: Empty list - FAILS (cannot infer element type)
    empty_list = []
    # print(empty_list)

    # Case 3: Assignment without initializer - FAILS
    # uninitialized_list: list
    # uninitialized_list = [1, 2, 3]

    # Case 4: Function return - NEEDS element type info
    result = get_list()
    print(result[0])


def get_list():
    return [10, 20, 30]
