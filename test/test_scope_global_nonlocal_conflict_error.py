def outer():
    x = 1

    def bad_conflict():
        global x
        nonlocal x
        print(1)

    bad_conflict()


def main():
    outer()
