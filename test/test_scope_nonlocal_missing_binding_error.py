def outer():
    x = 1

    def inner():
        nonlocal y
        print(x)

    inner()


def main():
    outer()
