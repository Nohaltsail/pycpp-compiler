def main() -> void:
    x: int = 10

    if x > 10:
        print("x is greater than 10")
    elif x == 10:
        print("x equals 10")
    else:
        print("x is less than 10")

    y: int = 5

    if y > 10:
        print("y is greater than 10")
    elif y == 10:
        print("y equals 10")
    elif y > 5:
        print("y is between 5 and 10")
    else:
        print("y is less than or equal to 5")
