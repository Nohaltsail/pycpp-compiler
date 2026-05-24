def seed_global():
    global g
    g = 10


def bump_global():
    global g
    g += 5


def outer_nonlocal():
    x = 1

    def inner():
        nonlocal x
        x += 1

    inner()
    print(x)


def outer_local_extension():
    x = 100

    def inner_local():
        local x
        x = 7
        print(x)

    inner_local()
    print(x)


def del_rebind():
    y = 3
    del y
    y = 9
    print(y)


def main():
    seed_global()
    bump_global()
    global g
    print(g)

    outer_nonlocal()
    outer_local_extension()
    del_rebind()

