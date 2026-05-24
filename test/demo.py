def fibonacci(n: int) -> int:
    if n <= 0:
        return 0
    if n == 1:
        return 1
    return fibonacci(n - 1) + fibonacci(n - 2)


def greet(name: str) -> void:
    print("Hello, ")
    print(name)


def circle_area(radius: float) -> float:
    pi: float = 3.14159
    return pi * radius * radius


def main() -> void:
    greet("World")

    r: float = 2.5
    area: float = circle_area(r)
    print("Circle area:")
    print(area)

    print("Fibonacci sequence:")
    i: int = 0
    while i < 10:
        print(fibonacci(i))
        i = i + 1

    a: int = 10
    b: int = 20
    if a < b and b > 15:
        print("Logical operators work!")

    if not (a > b):
        print("Negation works too!")
