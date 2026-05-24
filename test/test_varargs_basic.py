def sum_all(first: int, *rest: int) -> int:
    total = first
    for value in rest:
        total = total + value
    return total


def main():
    print(sum_all(1, 2, 3, 4))
