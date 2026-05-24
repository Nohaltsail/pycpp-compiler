def add(a: int, b: int) -> int:
    result: int = a + b
    return result


def factorial(n: int) -> int:
    if n <= 1:
        return 1
    else:
        return n * factorial(n - 1)


def main() -> void:
    x: int = 5
    y: int = 10
    sum_val: int = add(x, y)
    print("Sum is:")
    print(sum_val)
    print("Factorial of 5:")
    print(factorial(5))

    count: int = 0
    while count < 3:
        print(count)
        count = count + 1

    flag: bool = True
    if flag and sum_val > 10:
        print("Condition met!")
