def fibonacci(n):
    if n <= 0:
        return 0
    if n == 1:
        return 1
    return fibonacci(n - 1) + fibonacci(n - 2)


def greet(name):
    print("Hello, ")
    print(name)


def circle_area(radius):
    pi = 3.14159
    return pi * radius * radius


def main():
    greet("World")

    r = 2.5
    area = circle_area(r)
    print("Circle area:")
    print(area)

    print("Fibonacci sequence:")
    i = 0
    while i < 10:
        print(fibonacci(i))
        i = i + 1

    a = 10
    b = 20
    if a < b and b > 15:
        print("Logical operators work!")

    if not (a > b):
        print("Negation works too!")
