def main():
    x = 5
    x += 3
    y = 2**3
    z = 7 // 2

    if "a" in "apple":
        print("in")
    if "z" not in "apple":
        print("not in")
    if 3 in (1, 2, 3):
        print("tuple")
    if None is None:
        print("none")

    assert x == 8
    print(x)
    print(y)
    print(z)
